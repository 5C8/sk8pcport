// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutModule_Juice: sends the local skater's gameplay events to the Juice telemetry hooks: tricks landed and
/// wiped out, line score ranges, completed sequences, wipeouts (landing force, duration, start position and
/// velocity), jump apexes and grinds.

#include "juicephys.h"

#include "challenge/sk8challengesystem.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "juice/juicehookmanager.h"
#include "juicecore/juicecore.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_scoring.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "rw/core/stdc/string.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "challenge/stategraph/activity.h"

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

/**
  \brief Constructs the module: no wipeout running, the next grind is a start.
*/
// 0x82D56BC0
#line 38
PhysOutModule_Juice::PhysOutModule_Juice()
    : mWipeoutDuration(0.0f), mLocalPlayerHasWipedOut(false), mInitWipeoutPos(0.0f, 0.0f, 0.0f), mInitGrindPos(0.0f, 0.0f, 0.0f), mIsGrindStart(true)
{
}

// 0x82D56C58
#line 44
PhysOutModule_Juice::~PhysOutModule_Juice()
{
}

/**
  \brief Reports this update's events of the local skater to Juice (when Juice is connected): a trick wiped out
         or landed, the score range of a completed line, the trick count of a completed sequence, the wipeout
         information once the wipeout is over (largest contact force while wiping out, duration, start position
         and velocity), a jump apex, and the end of a grind (success or wipeout, speed, distance, start and end
         positions).
  \param updateMask  The simulation flags of the actors to update.
*/
// 0x82D5FAE8
#line 47
void PhysOutModule_Juice::Update(Sk8::SimulationFlags updateMask)
{
    using namespace Juice::HookManager;

    // Juice is a debug connection: nothing is gathered while it is off.
    if (Juice::JuiceHook::Instance()->IsConnected())
    {
        SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();

        // Only the local skater is reported.

        const Actor *localSkater = skaterManager.GetLocal();

        if (localSkater != NULL && (localSkater->GetFlags() & updateMask))
        {
            const PhysOut *physOut = localSkater->GetPhysOut();

            const PhysOut_State *physOutState = physOut->GetState();
            const PhysOut_Filtered *physOutFiltered = physOut->GetFiltered();
            const PhysOut_Scoring *physOutScoring = physOut->GetScoring();
            const PhysOut_Air *physOutAir = physOut->GetAir();
            const PhysOut_Collision *physOutCollision = physOut->GetCollision();
            const PhysOut_Skeleton *physOutSkeleton = physOut->GetSkeleton();

            // The events name the main challenge running, if any.
            char activityName[64];
            const ChallengeRuntime::cActivity *mainChallenge = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetMainChallenge();
            if (mainChallenge != NULL)
            {
                rw::core::stdc::Snprintf(activityName, sizeof(activityName), "%s", mainChallenge->Name());
            }
            else
            {
                activityName[0] = 0;
            }

            const Sk8::Score::Output::TrickData *wipedoutTrickData = physOutScoring->GetWipedoutTrickData();
            if (wipedoutTrickData != NULL)
            {
                char event[128];
                rw::core::stdc::Snprintf(event, sizeof(event), "%s Wiped Out", JuiceHookManager::GetHookTypeCStr(wipedoutTrickData->GetType()));
                char outcomeString[128];
                rw::core::stdc::Snprintf(outcomeString, sizeof(outcomeString), "Trick: %s by Player: Local", wipedoutTrickData->GetNameHal());

                JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kCHALLENGE, JuiceLevels::kENABLED, "BE-Gameplay", event, outcomeString, wipedoutTrickData->GetScore(),
                                                                   GetLineDataCompletedMultiplier(physOutScoring), activityName, "WorldMap",
                                                                   physOutSkeleton->GetSkeletonHipsPos(), JuiceGroups::kEVENTS);
            }
            else
            {
                const Sk8::Score::Output::TrickData *completedTrickData = physOutScoring->GetCompletedTrickData();
                if (completedTrickData != NULL)
                {
                    char event[128];
                    rw::core::stdc::Snprintf(event, sizeof(event), "%s Landed", JuiceHookManager::GetHookTypeCStr(completedTrickData->GetType()));
                    char outcomeString[128];
                    rw::core::stdc::Snprintf(outcomeString, sizeof(outcomeString), "Trick: %s by Player: Local", completedTrickData->GetNameHal());

                    JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kCHALLENGE, JuiceLevels::kENABLED, "BE-Gameplay", event, outcomeString, completedTrickData->GetScore(),
                                                                       GetLineDataCompletedMultiplier(physOutScoring), activityName, "WorldMap",
                                                                       physOutSkeleton->GetSkeletonHipsPos(), JuiceGroups::kEVENTS);
                }

                const Sk8::Score::Output::LineData *completedLineData = physOutScoring->GetCompletedLineData();
                if (completedLineData != NULL)
                {
                    // A line that ended in a wipeout scores nothing.
                    if (!physOutScoring->WipedOut())
                    {
                        // The line score as a range, from "lt 100 gt 0" up to "gt 5000".
                        char str[64];
                        rw::core::stdc::MemFill8(str, 0, sizeof(str));
                        const unsigned int lineScore = completedLineData->GetScore();

                        if (lineScore < 100) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 100 gt 0 Achieved");
                        else if (lineScore < 500) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 500 gt 100 Achieved");
                        else if (lineScore < 1000) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 1000 gt 500 Achieved");
                        else if (lineScore < 1500) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 1500 gt 1000 Achieved");
                        else if (lineScore < 2000) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 2000 gt 1500 Achieved");
                        else if (lineScore < 2500) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 2500 gt 2000 Achieved");
                        else if (lineScore < 3000) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 3000 gt 2500 Achieved");
                        else if (lineScore < 3500) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 3500 gt 3000 Achieved");
                        else if (lineScore < 4000) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 4000 gt 3500 Achieved");
                        else if (lineScore < 4500) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 4500 gt 4000 Achieved");
                        else if (lineScore < 5000) rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score lt 5000 gt 4500 Achieved");
                        else rw::core::stdc::Snprintf(str, sizeof(str), "%s", "Line Score gt 5000 Achieved");

                        JuiceHookManagerSingleton::Get().JuiceDynamicAsset(JuiceChannels::kCHALLENGE, JuiceLevels::kLEVEL3, "BE-Scoring", str, JuiceGroups::kASSET_COVERAGE);
                    }
                }

                const Sk8::Score::Output::SequenceData *completedSequenceData = physOutScoring->GetCompletedSequenceData();
                if (completedSequenceData != NULL)
                {
                    char str[64];
                    rw::core::stdc::MemFill8(str, 0, sizeof(str));
                    rw::core::stdc::Snprintf(str, sizeof(str), "%d Tricks In Sequence Completed", completedSequenceData->GetTotalTrickCount());
                    JuiceHookManagerSingleton::Get().JuiceDynamicAsset(JuiceChannels::kCHALLENGE, JuiceLevels::kLEVEL3, "BE-Scoring", str, JuiceGroups::kASSET_COVERAGE);
                }
            }

            if (physOutState->GetIsWipingOut())
            {
                if (!mLocalPlayerHasWipedOut)
                {
                    // The wipeout starts: remember when, where and how fast.
                    mLocalPlayerHasWipedOut = true;
                    const unsigned int startTime = Juice::JuiceHook::Instance()->GetCurrentSystemTime();
                    mWipeoutDuration = (float)startTime;
                    mInitWipeoutPos = physOutSkeleton->GetSkeletonHipsPos();
                    mInitWipeoutVelocity = localSkater->GetVelocity();
                }
                else
                {
                    // While wiping out, keep the largest contact force of any body part.
                    SkeletonCollisionInfo skeletonCollisionInfo = physOutCollision->GetSkeletonCollisionInfo();

                    for (SkeletonCollisionPart part = SKELETON_COLLISION_HEAD; part < NUM_SKELETON_COLLISION_PARTS; part = (SkeletonCollisionPart)(part + 1))
                    {
                        mWipeoutLandingForce = rw::math::fpu::Max(mWipeoutLandingForce, skeletonCollisionInfo.GetContactForce(part));
                    }
                }
            }
            else if (mLocalPlayerHasWipedOut == true)
            {
                // The wipeout is over: report it.
                char wipeoutVelocity[64];
                rw::core::stdc::Snprintf(wipeoutVelocity, sizeof(wipeoutVelocity), "Init Velocity=%.2f, %.2f, %.2f", (float)mInitWipeoutVelocity.GetX(),
                         (float)mInitWipeoutVelocity.GetY(), (float)mInitWipeoutVelocity.GetZ());

                const unsigned int endTime = Juice::JuiceHook::Instance()->GetCurrentSystemTime();
                const int landingForce = (int)(mWipeoutLandingForce * 1000.0f);
                mWipeoutDuration = (float)endTime - mWipeoutDuration;
                JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kPHYSICS, JuiceLevels::kENABLED, "Player_Physics", "Wipeout_Info", wipeoutVelocity, landingForce,
                                                                   mWipeoutDuration, activityName, "WorldMap", mInitWipeoutPos,
                                                                   physOutSkeleton->GetSkeletonHipsPos(), JuiceGroups::kEVENTS);

                mLocalPlayerHasWipedOut = false;
                mWipeoutLandingForce = 0.0f;
            }

            if (physOutAir->GetIsAtApex())
            {
                JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kPHYSICS, JuiceLevels::kENABLED, "Player_Physics", "Jump", "Apex", 0, physOutAir->GetJumpHeight(),
                                                                   activityName, "WorldMap", physOutSkeleton->GetSkeletonHipsPos(), JuiceGroups::kEVENTS);
            }

            if (physOutFiltered->GetIsGrinding() && mIsGrindStart)
            {
                // A grind starts: remember where.
                mInitGrindPos = GetPhysOutVar(physOut, SkateboardReckoning, DeckPosition);
                mIsGrindStart = false;
            }
            else if (!physOutFiltered->GetIsGrinding() && !mIsGrindStart)
            {
                // The grind is over: report it with the skater's speed and the grind distance.
                const int speed = (int)rw::math::vpu::Magnitude(GetPhysOutVar(physOut, SystemReckoning, DampedCentreOfMassVelocity));
                const rw::math::vpu::Vector3 grindEndPos = GetPhysOutVar(physOut, SkateboardReckoning, DeckPosition);
                const float grindDistance = physOutFiltered->GetLastGrindDist();

                const char *outcome = "GRIND_WIPEOUT";
                if (!physOutState->GetIsWipingOut())
                {
                    outcome = "GRIND_SUCCESS";
                }

                JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kPHYSICS, JuiceLevels::kENABLED, "Player_Physics", "Grind", outcome, speed, grindDistance, "",
                                                                   "WorldMap", mInitGrindPos, grindEndPos, JuiceGroups::kEVENTS);
                mIsGrindStart = true;
            }
        }
    }
}

/**
  \brief The multiplier of the completed line, else of the current line, as a number.
  \param pPhysOutScoring  The scoring output (may be NULL).
  \return                 1.0, 1.5, 2.0, 2.5 or 3.0; 1.0 without a line.
*/
// 0x82D56C70
#line 275
float PhysOutModule_Juice::GetLineDataCompletedMultiplier(const PhysOut_Scoring *pPhysOutScoring)
{
    float multiplier = 1.0f;

    if (pPhysOutScoring != NULL)
    {
        const Sk8::Score::Output::LineData *lineData = pPhysOutScoring->GetCompletedLineData();

        if (lineData != NULL || (lineData = pPhysOutScoring->GetCurrentLineData()) != NULL)
        {
            switch (lineData->GetMultiplier())
            {
            case Sk8::Score::eMultiplier_One:
                multiplier = 1.0f;
                break;
            case Sk8::Score::eMultiplier_ThreeHalves:
                multiplier = 1.5f;
                break;
            case Sk8::Score::eMultiplier_Two:
                multiplier = 2.0f;
                break;
            case Sk8::Score::eMultiplier_FiveHalves:
                multiplier = 2.5f;
                break;
            case Sk8::Score::eMultiplier_Three:
                multiplier = 3.0f;
                break;
            }
        }
    }

    return multiplier;
}

} // namespace Physics
} // namespace Sk8
