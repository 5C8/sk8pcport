// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cChallengeBoundaryManager: challenge boundaries made of World Painter areas or trigger volumes,
/// the tests of their players against them (cMsgBoundaryTriggered when a player crosses one) and
/// the out-of-bounds effect (cMsgOutOfBoundaryAmount).

#include "challengeboundarymanager.h"

#include "be/be.h"
#include "be/be_game.h"
#include "camera/cameramanager.h"
#include "challenge/challengetimermanager.h"
#include "challenge/sk8challengesystem.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgboundarytriggered.h"
#include "generated/eventsys/messages/cmsgoutofboundaryamount.h"
#include "generated/eventsys/messages/cmsgtriggerentercollision.h"
#include "generated/eventsys/messages/cmsgtriggerexitcollision.h"
#include "generated/eventsys/messages/cmsgworldpainter_keychange.h"
#include "interfaces/icamera.h"
#include "rw/core/stdc/string.h"
#include "sim/sim.h"
#include "trigger/triggervolumemanager.h"
#include "trigger/triggervolumeutils.h"
#include "util/WorldPainter/layerman.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;

/// Most boundaries at a time.
#define MAXBOUNDARYCOUNT 3
/// Most players of one boundary.
#define MAXBOUNDARYPLAYERCOUNT 8
/// Most areas of one boundary.
#define MAXBOUNDARYAREACOUNT 3

/// Seconds between two tests of the players against the boundaries.
static const float SMARTMONITORDELAYTIME = 0.1f;

static cVarBoolRef kbUseBBoxForBoundaryManager("Challenge_TriggerVolumes", "kbUseBBoxForBoundaryManager", "Use OBB for collision in Boundary Manager", true, NULL);

/**
  \brief Creates the manager with no boundaries and no out-of-bounds effect.
*/
// 0x82A023B8
cChallengeBoundaryManager::cChallengeBoundaryManager()
: mOOBEffect(false)
, mOOBTimerID(-1)
, mOOBTotalTime(0.0f)
, mSmartMonitorTimer(0.0f)
, mDirtyBoundaryData(false)
{
}

/**
  \brief Runs the out-of-bounds effect (sends how far its timer has run, cMsgOutOfBoundaryAmount,
         and ends it when the timer has run out) and, every SMARTMONITORDELAYTIME seconds once a
         boundary changed, tests the players of the active boundaries again: a player who crossed a
         boundary is reported by a cMsgBoundaryTriggered.
  \param dT  Seconds since the last update.
*/
// 0x829F7118
void cChallengeBoundaryManager::Update(float dT)
{
    // Debug switch: print the World Painter keys under the game camera.
    static bool print_wplayers = false;

    if (mOOBEffect)
    {
        const float countdownTime = SimulationSingleton::Get().GetChallengeSys().GetTimerManager().GetCountdownTime(mOOBTimerID);
        cMsgOutOfBoundaryAmount msg((mOOBTotalTime - countdownTime) / mOOBTotalTime);
        SimulationSingleton::Get().GetBroadcaster().SendMsg(msg);

        if (countdownTime < 0.001f)
            ResetOOBEffect();

        Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Always);
        char buffer[64];
        rw::core::stdc::Sprintf(buffer, "cMsgOutOfBoundaryAmount:%f", (mOOBTotalTime - countdownTime) / mOOBTotalTime);
        DebugOverlaySingleton::Get().DrawText2D(500, 300, xcore::tRGBA::kRed, true, buffer);
    }

    mSmartMonitorTimer += dT;
    if (mSmartMonitorTimer > SMARTMONITORDELAYTIME)
    {
        mSmartMonitorTimer = 0.0f;
        const Sk8::SkaterManager &skaterManager = SimulationSingleton::Get().GetSkaterManager();

        if (print_wplayers)
        {
            const Sk8::Camera::ICamera *camera = SimulationSingleton::Get().GetCameraManager().GetCamera(Sk8::Camera::CameraManager::eCameraID_Game);
            if (camera != NULL)
            {
                const rw::math::vpu::Vector2 xzPos(camera->GetPosition().GetX(), camera->GetPosition().GetZ());

                unsigned __int64 key = SimulationSingleton::Get().GetWorldPainter().GetAttribData(WorldPainter::eChallengeZone_Races, xzPos, NULL);
#line 84
                XCORE_PRINT("Challenge", "eChallengeZone_Races pos( %f, %f) testkey= %x\n", (float)xzPos.GetX(), (float)xzPos.GetY(), key);

                key = SimulationSingleton::Get().GetWorldPainter().GetAttribData(WorldPainter::eDistricts, xzPos, NULL);
                XCORE_PRINT("Challenge", "eDistricts pos( %f, %f) testkey= %x\n", (float)xzPos.GetX(), (float)xzPos.GetY(), key);

                key = SimulationSingleton::Get().GetWorldPainter().GetAttribData(WorldPainter::eNPC_Census, xzPos, NULL);
                XCORE_PRINT("Challenge", "eNPC_Census pos( %f, %f) testkey= %x\n", (float)xzPos.GetX(), (float)xzPos.GetY(), key);
            }
        }

        if (mDirtyBoundaryData)
        {
            mDirtyBoundaryData = false;
            for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
            {
                if (!(*b).Active)
                    continue;

                for (tBoundaryPlayerInfo *player = (*b).PlayerList.begin(); player != (*b).PlayerList.end(); ++player)
                {
                    const int playerID = player->PlayerID;
                    if (skaterManager.FindByIndex(playerID) == NULL)
                        continue;

                    const bool isInside = IsPlayerInBoundary((*b).BoundaryID, playerID);
                    if (isInside != player->IsInside)
                    {
                        player->IsInside = isInside;
                        cMsgBoundaryTriggered msg((*b).BoundaryID, playerID, isInside);
                        SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                    }
                }
            }
        }
    }
}

/**
  \brief Registers the handlers of the messages that make the boundary data dirty: World Painter
         key changes and trigger volume enter/exit collisions.
*/
// 0x829FEE48
void cChallengeBoundaryManager::Init()
{
    worldPainterMessageHandler = SimulationSingleton::Get().GetWorldPainter().GetBroadcaster().AddHandler(this, &cChallengeBoundaryManager::WorldPainterKeyChangeMessageHandler, 0);
    volumeTriggerEnterMessageHandler = SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().AddHandler(this, &cChallengeBoundaryManager::TriggerEnterCollisionMessageHandler, 0);
    volumeTriggerExitMessageHandler = SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().AddHandler(this, &cChallengeBoundaryManager::TriggerExitCollisionMessageHandler, 0);
}

/**
  \brief Destroys every boundary.
*/
// 0x82A02430
void cChallengeBoundaryManager::DeInit()
{
    DestoryAllBoundarys();
}

/**
  \brief A World Painter key changed: the players are tested again.
*/
// 0x829E7B70
void cChallengeBoundaryManager::WorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg)
{
    mDirtyBoundaryData = true;
}

/**
  \brief Something entered a trigger volume: the players are tested again.
*/
// 0x829E7B80
void cChallengeBoundaryManager::TriggerEnterCollisionMessageHandler(const cMsgTriggerEnterCollision &msg)
{
    mDirtyBoundaryData = true;
}

/**
  \brief Something left a trigger volume: the players are tested again.
*/
// 0x829E7B90
void cChallengeBoundaryManager::TriggerExitCollisionMessageHandler(const cMsgTriggerExitCollision &msg)
{
    mDirtyBoundaryData = true;
}

/**
  \brief Starts the out-of-bounds effect for a player (only for the local player, except in party
         play, where every player shares the screen).
  \param playerID   The player out of bounds.
  \param timerID    The challenge timer that counts down the time left to return.
  \param totalTime  The timer's full time.
*/
// 0x829F1B48
void cChallengeBoundaryManager::StartOOBEffect(int playerID, int timerID, float totalTime)
{
    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay
        || playerID == SimulationSingleton::Get().GetSkaterManager().GetLocalSimIndex())
    {
        mOOBTotalTime = totalTime;
        mOOBTimerID = timerID;
        mOOBEffect = true;
    }
}

/**
  \brief Ends the out-of-bounds effect.
*/
// 0x829E7BA0
void cChallengeBoundaryManager::ResetOOBEffect()
{
    mOOBTotalTime = 0.0f;
    mOOBEffect = false;
    mOOBTimerID = -1;
}

/**
  \brief Creates an (inactive) boundary of World Painter areas and activates its layer.
  \param layerID  The World Painter layer the areas are on.
  \return         ID of the boundary.
*/
// 0x82A147B8
int cChallengeBoundaryManager::CreateWPBoundary(WorldPainter::eLayerID layerID)
{
#line 178
    XCORE_ASSERT(MAXBOUNDARYCOUNT > mBoundaryList.size());
    const int boundaryID = findMaxBoundaryID();
    tBoundary boundary(boundaryID, eWorldPainter);
    boundary.LayerID = layerID;
    mBoundaryList.push_back(boundary);
    SimulationSingleton::Get().GetWorldPainter().SetLayerActive(layerID, true);
    return boundaryID;
}

/**
  \brief Creates an (inactive) boundary of trigger volumes.
  \return  ID of the boundary.
*/
// 0x82A149D8
int cChallengeBoundaryManager::CreateVTBoundary()
{
#line 189
    XCORE_ASSERT(MAXBOUNDARYCOUNT > mBoundaryList.size());
    const int boundaryID = findMaxBoundaryID();
    tBoundary boundary(boundaryID, eVolumeTrigger);
    mBoundaryList.push_back(boundary);
    return boundaryID;
}

/**
  \brief Destroys a boundary (and deactivates its World Painter layer).
  \param boundaryID  ID of the boundary.
*/
// 0x82A13CC0
void cChallengeBoundaryManager::DestoryBoundary(int boundaryID)
{
    for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
    {
        if ((*b).BoundaryID == boundaryID)
        {
            if ((*b).BoundaryType == eWorldPainter)
                SimulationSingleton::Get().GetWorldPainter().SetLayerActive((*b).LayerID, false);
            mBoundaryList.erase(b);
            return;
        }
    }
}

/**
  \brief Destroys every boundary (and deactivates their World Painter layers).
*/
// 0x829FF100
void cChallengeBoundaryManager::DestoryAllBoundarys()
{
    for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
    {
        if ((*b).BoundaryType == eWorldPainter)
            SimulationSingleton::Get().GetWorldPainter().SetLayerActive((*b).LayerID, false);
    }

    mBoundaryList.clear();
}

/**
  \brief Activates or deactivates a boundary; on activation, whether each of its players is
         inside is tested again (without a cMsgBoundaryTriggered).
  \param boundaryID  ID of the boundary.
  \param active      Whether the boundary is active.
*/
// 0x829F7820
void cChallengeBoundaryManager::SetBoundaryActive(int boundaryID, bool active)
{
    const Sk8::SkaterManager &skaterManager = SimulationSingleton::Get().GetSkaterManager();

    for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
    {
        if ((*b).BoundaryID != boundaryID)
            continue;

        (*b).Active = active;
        if (active)
        {
            for (tBoundaryPlayerInfo *player = (*b).PlayerList.begin(); player != (*b).PlayerList.end(); ++player)
            {
                const int playerID = player->PlayerID;
                if (skaterManager.FindByIndex(playerID) != NULL)
                    player->IsInside = IsPlayerInBoundary((*b).BoundaryID, playerID);
            }
        }
        return;
    }
}

/**
  \brief Adds a player to a boundary (taken as inside until tested).
  \param boundaryID  ID of the boundary.
  \param playerID    The player.
*/
// 0x82A02438
void cChallengeBoundaryManager::AddPlayerToBoundary(int boundaryID, int playerID)
{
    for (tBoundaryList::iterator i = mBoundaryList.begin(); i != mBoundaryList.end(); ++i)
    {
        if ((*i).BoundaryID == boundaryID)
        {
#line 254
            XCORE_ASSERT(MAXBOUNDARYPLAYERCOUNT > (*i).PlayerList.size());
            tBoundaryPlayerInfo player(playerID, true);
            (*i).PlayerList.push_back(player);
            return;
        }
    }
}

/**
  \brief Removes a player from a boundary.
  \param boundaryID  ID of the boundary.
  \param playerID    The player.
*/
// 0x829FF210
void cChallengeBoundaryManager::RemovePlayerFromBoundary(int boundaryID, int playerID)
{
    for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
    {
        if ((*b).BoundaryID == boundaryID)
        {
            for (tBoundaryPlayerInfo *player = (*b).PlayerList.begin(); player != (*b).PlayerList.end(); ++player)
            {
                if (player->PlayerID == playerID)
                {
                    (*b).PlayerList.erase(player);
                    return;
                }
            }
            return;
        }
    }
}

/**
  \brief Adds a World Painter area to a World Painter boundary.
  \param boundaryID  ID of the boundary.
  \param key         The area's World Painter key.
*/
// 0x82A02578
void cChallengeBoundaryManager::AddWPBoundaryArea(int boundaryID, unsigned __int64 key)
{
    for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
    {
        if ((*b).BoundaryID == boundaryID)
        {
#line 288
            XCORE_ASSERT((*b).BoundaryType == eWorldPainter);
            XCORE_ASSERT(MAXBOUNDARYAREACOUNT > (*b).AreaList.size());
            tBoundaryArea area(eWorldPainter, key, 0);
            (*b).AreaList.push_back(area);
            return;
        }
    }
}

/**
  \brief Removes a World Painter area from a World Painter boundary.
  \param boundaryID  ID of the boundary.
  \param key         The area's World Painter key.
*/
// 0x829FF288
void cChallengeBoundaryManager::RemoveWPBoundaryArea(int boundaryID, unsigned __int64 key)
{
    for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
    {
        if ((*b).BoundaryID == boundaryID)
        {
#line 303
            XCORE_ASSERT((*b).BoundaryType == eWorldPainter);
            for (tBoundaryArea *area = (*b).AreaList.begin(); area != (*b).AreaList.end(); ++area)
            {
                if (area->AreaKey == key)
                {
                    (*b).AreaList.erase(area);
                    return;
                }
            }
            return;
        }
    }
}

/**
  \brief Adds a trigger volume to a trigger volume boundary.
  \param boundaryID     ID of the boundary.
  \param volumeAssetID  The volume's local asset ID.
*/
// 0x82A026D8
void cChallengeBoundaryManager::AddVTBoundaryArea(int boundaryID, unsigned __int64 volumeAssetID)
{
    for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
    {
        if ((*b).BoundaryID == boundaryID)
        {
#line 323
            XCORE_ASSERT((*b).BoundaryType == eVolumeTrigger);
            XCORE_ASSERT(MAXBOUNDARYAREACOUNT > (*b).AreaList.size());
            tBoundaryArea area(eVolumeTrigger, 0, volumeAssetID);
            (*b).AreaList.push_back(area);
            return;
        }
    }
}

/**
  \brief Removes a trigger volume from a trigger volume boundary.
  \param boundaryID     ID of the boundary.
  \param volumeAssetID  The volume's local asset ID.
*/
// 0x829FF370
void cChallengeBoundaryManager::RemoveVTBoundaryArea(int boundaryID, unsigned __int64 volumeAssetID)
{
    for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
    {
        if ((*b).BoundaryID == boundaryID)
        {
#line 338
            XCORE_ASSERT((*b).BoundaryType == eVolumeTrigger);
            for (tBoundaryArea *area = (*b).AreaList.begin(); area != (*b).AreaList.end(); ++area)
            {
                if (area->AssetID == volumeAssetID)
                {
                    (*b).AreaList.erase(area);
                    return;
                }
            }
            return;
        }
    }
}

/**
  \brief The ID for a new boundary: one more than the highest ID in use (0 without boundaries).
*/
// 0x829EC080
int cChallengeBoundaryManager::findMaxBoundaryID()
{
    int maxid = -1;
    for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
    {
        if ((*b).BoundaryID > maxid)
            maxid = (*b).BoundaryID;
    }

#line 361
    XCORE_ASSERT((maxid+1) >= 0);
    return maxid + 1;
}

/**
  \brief Whether one of a boundary's players is inside it: for a World Painter boundary, the key
         of the boundary's layer under the player is one of its areas; for a trigger volume
         boundary, the player is inside the bounding box (x and z) of one of its volumes.
  \param boundaryID  ID of the boundary.
  \param playerID    The player (false when the boundary does not have the player).
*/
// 0x829F1C30
bool cChallengeBoundaryManager::IsPlayerInBoundary(int boundaryID, int playerID)
{
    const Sk8::SkaterManager &skaterManager = SimulationSingleton::Get().GetSkaterManager();
    bool isInside = false;

    for (tBoundaryList::iterator b = mBoundaryList.begin(); b != mBoundaryList.end(); ++b)
    {
        if ((*b).BoundaryID != boundaryID)
            continue;

        if ((*b).BoundaryType == eWorldPainter)
        {
            for (tBoundaryPlayerInfo *player = (*b).PlayerList.begin(); player != (*b).PlayerList.end(); ++player)
            {
                if (player->PlayerID != playerID)
                    continue;

                const Sk8::Actor *actor = skaterManager.FindByIndex(playerID);
                if (actor != NULL)
                {
                    const rw::math::vpu::Vector2 xzPos(actor->GetPosition().GetX(), actor->GetPosition().GetZ());
                    const unsigned __int64 key = SimulationSingleton::Get().GetWorldPainter().GetAttribData((*b).LayerID, xzPos, player->CachedNode);
                    if (key != 0)
                    {
                        for (tBoundaryArea *area = (*b).AreaList.begin(); area != (*b).AreaList.end(); ++area)
                        {
                            if (area->AreaKey == key)
                            {
                                isInside = true;
                                break;
                            }
                        }
                    }
                }
                break;
            }
            break;
        }

        if ((*b).BoundaryType == eVolumeTrigger)
        {
            const Sk8::cTriggerVolumeManager &triggerVolumeManager = SimulationSingleton::Get().GetTriggerVolumeManager();
            for (tBoundaryPlayerInfo *player = (*b).PlayerList.begin(); player != (*b).PlayerList.end(); ++player)
            {
                if (player->PlayerID != playerID)
                    continue;

                const Sk8::Actor *pSkater = skaterManager.FindByIndex(playerID);
                if (pSkater == NULL)
                {
#line 410
                    XCORE_ASSERT(pSkater != NULL);
                    break;
                }

                for (tBoundaryArea *area = (*b).AreaList.begin(); area != (*b).AreaList.end(); ++area)
                {
                    const pegasus::tTriggerInstance *instance = triggerVolumeManager.GetTriggerInstanceFromLocalAssetID(area->AssetID);
                    if (instance == NULL)
                        continue;

                    const rw::math::vpu::Vector4 min = instance->m_BBox.m_Min;
                    const rw::math::vpu::Vector4 max = instance->m_BBox.m_Max;
                    const rw::math::vpu::Vector3 pos = pSkater->GetPosition();
                    if (pos.GetX() > min.GetX() && pos.GetZ() > min.GetZ() && max.GetX() > pos.GetX() && max.GetZ() > pos.GetZ())
                    {
                        if (kbUseBBoxForBoundaryManager)
                        {
                            // The binary ignores the result of the finer test: the bounding box decides.
                            AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
                            Sk8::TriggerVolumeUtils::GenerateActorBBox(pSkater, bbox);
                            Sk8::TriggerVolumeUtils::IsColldingWithTriggerVolume(bbox, *instance, true, NULL);
                        }
                        isInside = true;
                        break;
                    }
                }
                break;
            }
            break;
        }
    }

    return isInside;
}

} // namespace Challenge
} // namespace Sk8
