// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::ChaseManager: the pedestrians warning and chasing the skater, the chase camera, and jacking
/// the skater when a dangerous security guard catches the bailed skater.
#include "chasemanager.h"

#include "be/be.h"
#include "be/be_game.h"
#include "be/be_tricks.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/activitymanager.h"
#include "challenge/ai/challengeaimanager.h"
#include "challenge/challengestatus.h"
#include "challenge/locationmanager.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/stategraph/activity.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/breadcrumbmanager.h"
#include "entity/SkaterManager.h"
#include "fe/fe_indicator.h"
#include "generated/attribsys/classes/challenges.h"
#include "generated/eventsys/messages/cmsgenabledirectionindicator.h"
#include "interfaces/isecurityguard.h"
#include "livingworld/entity/pedestrian/securityguard.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/physdata.h"
#include "presentation/presentation.h"
#include "sim/sim.h"
#include "util/hashname.h"

namespace Sk8 {
namespace LivingWorld {

/// The local skater (the skater manager's local index).
#define CHASEMANAGER_LOCAL_SKATER() \
    TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex())

// 0x82BBC768
#line 21
ChaseManager::ChaseManager()
    : kJackedDistance(4.0f),
      mJackedTimer(0.0f),
      mNumChasers(0),
      mNumWarners(0),
      mIsJackedTimerActive(false),
      mDisplayOverlay(false),
      mIsChasePaused(false),
      mClosestJackedSpawnPoint(rw::math::vpu::GetMatrix44Affine_Identity()),
      mIsSpawnPointValid(false)
#line 22
{
    // mChaseType is set by the first RegisterChaser (and ForceBreakOffChase).
}

// 0x82BB89D8
#line 26
ChaseManager::~ChaseManager()
{
}

/**
  \brief Breaks off any chase and unpauses chasing.
*/
// 0x82BDC810
#line 31
void ChaseManager::Reset()
{
    ForceBreakOffChase();
    mIsChasePaused = false;
}

/**
  \brief Whether any pedestrian chases the skater.
*/
// 0x82B7BB50
#line 37
bool ChaseManager::ChaseIsOn()
{
    return mNumChasers > 0;
}

/**
  \brief Whether the chase camera is wanted: while pedestrians chase or warn the skater, or the jacked timer runs.
*/
// 0x82B7BB70
#line 42
bool ChaseManager::UseChaseCamera()
{
    return mNumChasers > 0 || mNumWarners > 0 || mIsJackedTimerActive;
}

/**
  \brief Whether one of the chasers has its chase glue active.
*/
// 0x82BAD610
#line 47
bool ChaseManager::IsChaseGlueActive()
{
    if (!ChaseIsOn())
        return false;

    for (chaserlist_t::iterator it = mChaserList.begin(); it != mChaserList.end(); ++it)
    {
        const unsigned int chaserId = *it;
        Pedestrian *chaser = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(chaserId);
        if (chaser != NULL && chaser->IsChaseGlueActive())
            return true;
    }

    return false;
}

/**
  \brief Updates the chase: a single chaser leads; the chase breaks off when the skater leaves the chasing
         guard's area, and a dangerous guard jacks the bailed skater within kJackedDistance. Without chasers,
         warners whose area the skater left are unregistered. When the jacked timer runs out while the skater
         is down, the skater is respawned (repositioned to the challenge start in photo and pro challenges).
  \param dT  Frame time.
*/
// 0x82BDC858
#line 68
void ChaseManager::Update(float dT)
{
    if (mNumChasers != 0)
    {
        if (mNumChasers == 1)
        {
            for (chaserlist_t::iterator it = mChaserList.begin(); it != mChaserList.end(); ++it)
            {
                const unsigned int chaserId = *it;
                Pedestrian *chaser = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(chaserId);
                if (chaser != NULL)
                    chaser->SetChaseMode(Pedestrian::eChaseMode_Lead);
            }
        }

        if (!mIsJackedTimerActive)
        {
            Actor *skater = CHASEMANAGER_LOCAL_SKATER();
            chaserlist_t::iterator firstChaser = mChaserList.begin();
#line 101
            XCORE_ASSERT_MSG(firstChaser != mChaserList.end(), "ChaseManager -- No Chasers found!");

            // The first chaser decides: the chase only goes on while the skater is in its guard area or buffer
            // (a chaser that is not a security guard breaks it off at once).
            Pedestrian *chaser = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(*firstChaser);
            SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(chaser));
            if (guard != NULL)
            {
                const bool inGuardArea = guard->PositionIsInGuardArea(skater->GetPosition());
                const bool inGuardBuffer = guard->PositionIsInGuardBuffer(skater->GetPosition());
                if (inGuardArea || inGuardBuffer)
                {
                    if (skater->GetPhysOut()->GetFiltered()->GetFilteredPhysicsState() == Physics::FILTERED_PHYSICS_STATE_WIPEOUT
                        && guard->GetAIStateStorage().mbSGIsDangerous)
                    {
                        const rw::math::vpu::Vector3 offset = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass() - guard->GetPosition();
                        const float distanceSquaredBeyondJacked = rw::math::vpu::MagnitudeSquared(offset) - kJackedDistance * kJackedDistance;
                        if (distanceSquaredBeyondJacked < 0.0f)
                            JackSkater(skater, guard);
                    }
                }
                else
                {
                    ForceBreakOffChase();
                }
            }
            else
            {
                ForceBreakOffChase();
            }
        }
    }
    else if (mNumWarners > 0)
    {
        // Binary bug, kept: UnRegisterWarner erases from mWarnerList while this loop walks it with the end
        // iterator taken before the loop (the next warner is skipped and the old last entry read again).
        for (chaserlist_t::iterator it = mWarnerList.begin(), end = mWarnerList.end(); it != end; ++it)
        {
            Pedestrian *warner = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(*it);
            SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(warner));
            if (guard != NULL)
            {
                Actor *skater = CHASEMANAGER_LOCAL_SKATER();
                const bool inGuardArea = guard->PositionIsInGuardArea(skater->GetPosition());
                const bool inGuardBuffer = guard->PositionIsInGuardBuffer(skater->GetPosition());
                if (!inGuardArea && !inGuardBuffer)
                    UnRegisterWarner(*guard);
            }
        }
    }

    if (mIsJackedTimerActive)
    {
        mJackedTimer -= dT;
        Actor *skater = CHASEMANAGER_LOCAL_SKATER();
        if (skater->GetPhysOut()->GetFiltered()->GetFilteredPhysicsState() == Physics::FILTERED_PHYSICS_STATE_WIPEOUT)
        {
            // Keep waiting while the skater is down and the timer runs.
            if (mJackedTimer > 0.0f)
                return;

            BE::TricksBackEnd *tricksBackEnd = static_cast<BE::TricksBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS));
            if (mDisplayOverlay)
                tricksBackEnd->SetCanShowJackedOverlay(true);
            else
                tricksBackEnd->SetIsJacked(false);

            ForceBreakOffChase();

            ChallengeRuntime::cActivity *mainChallenge = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetMainChallenge();
            if (mainChallenge != NULL
                && (mainChallenge->ChallengeType() == Challenge::eChallengeTypes_Photo || mainChallenge->ChallengeType() == Challenge::eChallengeTypes_Pro))
            {
                const Challenge::tLocationID &startLocation = mainChallenge->StartLocation();
                TheSimulation::Get().GetChallengeSys().GetAIManager().RepositionAI(skater->GetPlayerID(), &startLocation, skater->GetPlayerID(), false);
            }
            else
            {
                if (mIsSpawnPointValid)
                {
                    Skater::BreadCrumbManager *breadCrumbManager = skater->GetBreadCrumbSystem();
#line 202
                    XCORE_ASSERT(breadCrumbManager != 0);
                    breadCrumbManager->SetRespawnPosition(mClosestJackedSpawnPoint);
                }

                skater->TeleportSomewhereAppropriate();
            }

            mIsSpawnPointValid = false;
        }

        mIsJackedTimerActive = false;
    }
}

/**
  \brief Jacks the skater: starts the jacked timer (and stops manual respawns), shows the jacked overlay in single
         player outside missions (or in own the spot) and picks the respawn point.
  \param skater   The bailed skater.
  \param pChaser  The guard that caught the skater.
*/
// 0x82BB89F0
#line 218
void ChaseManager::JackSkater(Sk8::Actor *skater, Sk8::Pedestrian *pChaser)
{
    if (!mIsJackedTimerActive)
    {
        mIsJackedTimerActive = true;
        mJackedTimer = 4.5f;
        skater->PreventManualRespawn();
    }

    BE::TricksBackEnd *tricksBackEnd = static_cast<BE::TricksBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS));
    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_SinglePlayer
        && (BE::MissionBackEndManager::IsMissionInactive() || BE::MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_OwnTheSpot))
    {
        mDisplayOverlay = true;
        tricksBackEnd->SetIsJacked(true);
    }
    else
    {
        mDisplayOverlay = false;
        tricksBackEnd->SetIsJacked(false);
    }

    SetJackedRespawnPosition(skater, pChaser);
}

/**
  \brief Makes every chaser break off its chase and unregisters it (IDs of pedestrians that no longer exist are
         dropped); no chase type is left.
*/
// 0x82BD85A0
#line 244
void ChaseManager::ForceBreakOffChase()
{
    chaserlist_t::iterator it = mChaserList.begin();
    while (it != mChaserList.end())
    {
        const unsigned int chaserId = *it;
        Pedestrian *chaser = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(chaserId);
        if (chaser != NULL)
        {
            chaser->ForceBreakOffChase();
            UnRegisterChaser(*chaser);
        }
        else
        {
            mChaserList.erase(it);
        }

        it = mChaserList.begin();
    }

    mChaseType = eChaseType_NONE;
}

/**
  \brief Registers a pedestrian chasing the skater: it stops warning, any other chase breaks off, it is no longer
         slideable and gets the chase direction indicator; the first chaser sets the chase type.
  \param entity  The chasing pedestrian.
*/
// 0x82BDD240
#line 270
void ChaseManager::RegisterChaser(Sk8::ILivingEntity &entity)
{
    if (eastl::find(mChaserList.begin(), mChaserList.end(), entity.GetID()) != mChaserList.end())
        return;

    UnRegisterWarner(entity);
    ForceBreakOffChase();
    mChaserList.push_back(entity.GetID());

    Pedestrian &pedestrian = static_cast<Pedestrian &>(entity);
    pedestrian.SetIsSlideable(false);

    cMsgEnableDirectionIndicator msg(FE::DIM_SecurityGuardChase, entity.GetID());
    Presentation::Get()->GetBroadcaster().SendMsg(msg);

    if (mNumChasers == 0)
    {
        if (pedestrian.IsPedCategory(Pedestrian::ePedType_Granny))
            mChaseType = eChaseType_Granny;
        else if (pedestrian.IsPedCategory(Pedestrian::ePedType_Jock))
            mChaseType = eChaseType_Jock;
        else if (pedestrian.IsPedCategory(Pedestrian::ePedType_Security))
            mChaseType = eChaseType_Security;
    }

    ++mNumChasers;
}

/**
  \brief Unregisters a chasing pedestrian: it is slideable again and its direction indicator goes off.
  \param entity  The pedestrian.
*/
// 0x82BD1E58
#line 325
void ChaseManager::UnRegisterChaser(Sk8::ILivingEntity &entity)
{
    chaserlist_t::iterator it = eastl::find(mChaserList.begin(), mChaserList.end(), entity.GetID());
    if (it != mChaserList.end())
    {
        mChaserList.erase(it);
#line 331
        XCORE_ASSERT(mNumChasers>0);
        --mNumChasers;

        static_cast<Pedestrian &>(entity).SetIsSlideable(true);

        cMsgEnableDirectionIndicator msg(FE::DIM_None, entity.GetID());
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief Registers a pedestrian warning the skater (unless it already warns or chases) and turns on its warning
         direction indicator.
  \param entity  The warning pedestrian.
*/
// 0x82BDD458
#line 344
void ChaseManager::RegisterWarner(Sk8::ILivingEntity &entity)
{
    if (eastl::find(mWarnerList.begin(), mWarnerList.end(), entity.GetID()) == mWarnerList.end()
        && eastl::find(mChaserList.begin(), mChaserList.end(), entity.GetID()) == mChaserList.end())
    {
        mWarnerList.push_back(entity.GetID());

        cMsgEnableDirectionIndicator msg(FE::DIM_SecurityGuardWarn, entity.GetID());
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
        ++mNumWarners;
    }
}

/**
  \brief Unregisters a warning pedestrian and turns the direction indicator off.
  \param entity  The pedestrian.
*/
// 0x82BD1F88
#line 368
void ChaseManager::UnRegisterWarner(Sk8::ILivingEntity &entity)
{
    chaserlist_t::iterator it = eastl::find(mWarnerList.begin(), mWarnerList.end(), entity.GetID());
    if (it != mWarnerList.end())
    {
        mWarnerList.erase(it);
#line 374
        XCORE_ASSERT(mNumWarners>0);
        --mNumWarners;

        // The message carries id 0, not the warner's id (as the binary sends it).
        cMsgEnableDirectionIndicator msg(FE::DIM_None, 0);
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief Unregisters a pedestrian as chaser and as warner.
  \param entity  The pedestrian.
*/
// 0x82BD20C8
#line 384
void ChaseManager::UnRegister(Sk8::ILivingEntity &entity)
{
    UnRegisterChaser(entity);
    UnRegisterWarner(entity);
}

/**
  \brief Picks the respawn point for a jacked skater: the closest valid location among the no-skate zone respawn
         points of the challenge that owns the guard.
  \param skater      The jacked skater.
  \param pedestrian  The guard that jacked the skater.
*/
// 0x82BAD740
#line 391
void ChaseManager::SetJackedRespawnPosition(Sk8::Actor *skater, Sk8::Pedestrian *pedestrian)
{
    XCORE_ASSERT(skater != 0);
    XCORE_ASSERT(pedestrian != 0);

    const rw::math::vpu::Vector3 skaterPosition = skater->GetPosition();
    const ChallengeRuntime::cActivity *challengeOwner = pedestrian->GetChallengeOwner();
    if (challengeOwner == NULL)
        return;

    const unsigned int numRespawnPoints = challengeOwner->Num_NoSkateZoneRespawnPoint();
    if (numRespawnPoints == 0)
        return;

    rw::math::vpu::Matrix44Affine closestSpawnPoint = rw::math::vpu::GetMatrix44Affine_Identity();
    int closestIndex = -1;
    float closestDistanceSquared = 0.0f;
    cLocationManager &locationManager = TheSimulation::Get().GetLocationManager();
    for (unsigned int i = 0; i < numRespawnPoints; ++i)
    {
        const unsigned int locationKey = GetHashValue32(challengeOwner->NoSkateZoneRespawnPoint(i).LocationName);
        if (locationManager.IsValidLocation(locationKey))
        {
            const rw::math::vpu::Matrix44Affine &location = locationManager.GetLocationOrientation(locationKey);
            const rw::math::vpu::Vector3 offset = location.wAxis - skaterPosition;
            const float distanceSquared = rw::math::vpu::MagnitudeSquared(offset);
            if (closestIndex == -1 || distanceSquared < closestDistanceSquared)
            {
                closestSpawnPoint = location;
                closestDistanceSquared = distanceSquared;
                closestIndex = i;
            }
        }
    }

    if (closestIndex != -1)
    {
        mClosestJackedSpawnPoint = closestSpawnPoint;
        mIsSpawnPointValid = true;
    }
    else
    {
        mIsSpawnPointValid = false;
    }
}

/**
  \brief Draws the chase state: chase on/off, glue mode, chase camera and the jacked timer.
*/
// 0x82BADA28
#line 446
void ChaseManager::DebugDraw()
{
    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();

    if (mNumChasers != 0)
        debugOverlay.DrawText2D(400, 350, xcore::tRGBA::kOrange, true, "Chase On!! NumChasers: %d\n", mNumChasers);
    else
        debugOverlay.DrawText2D(400, 350, xcore::tRGBA::kOrange, true, "Chase OFF    \n");

    debugOverlay.DrawText2D(400, 380, xcore::tRGBA::kOrange, true, IsChaseGlueActive() ? "Glue mode ON\n" : "Glue mode OFF\n");

    // Binary bug, kept: the chase camera off line prints "Glue mode OFF".
    if (UseChaseCamera())
        debugOverlay.DrawText2D(400, 410, xcore::tRGBA::kOrange, true, "Chase Camera ON: W %d, C %d\n", mNumWarners, mNumChasers);
    else
        debugOverlay.DrawText2D(400, 410, xcore::tRGBA::kOrange, true, "Glue mode OFF\n");

    if (mIsJackedTimerActive)
        debugOverlay.DrawText2D(400, 440, xcore::tRGBA::kOrange, true, "Jacked Timer On : %.4f\n", mJackedTimer);
    else
        debugOverlay.DrawText2D(400, 440, xcore::tRGBA::kOrange, true, "Jacked Timer Off");
}

} // namespace LivingWorld
} // namespace Sk8
