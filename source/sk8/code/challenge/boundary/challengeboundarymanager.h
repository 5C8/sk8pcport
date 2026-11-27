// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The challenge boundary manager: boundaries made of World Painter areas or trigger volumes that challenge
/// players must stay inside, and the out-of-bounds effect.

#ifndef CHALLENGE_BOUNDARY_CHALLENGEBOUNDARYMANAGER_H
#define CHALLENGE_BOUNDARY_CHALLENGEBOUNDARYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "assman/assetid.h"
#include "challenge/challengestatus.h"
#include "eventsys/runtime/hermes.h"
#include "util/WorldPainter/quadtree.h"
#include "generated/eventsys/messages/cmsgtriggerentercollision.h"
#include "generated/eventsys/messages/cmsgtriggerexitcollision.h"
class cMsgTriggerEnterCollision;
class cMsgTriggerExitCollision;
class cMsgWorldPainter_KeyChange;

namespace Sk8 {
namespace Challenge {

/// One area of a boundary: a World Painter area key or a trigger volume asset.
struct tBoundaryArea
{
    eBoundaryType BoundaryType;
    unsigned __int64 AreaKey;
    assman::cAssetID AssetID;

    // 0x829E6ED0
    tBoundaryArea(eBoundaryType boundaryType, unsigned __int64 key, unsigned __int64 assetID)
    {
        BoundaryType = boundaryType;
        AreaKey = key;
        AssetID = assetID;
    }
};

/// A player a boundary applies to, whether the player is inside, and the quad tree node last found for the player.
struct tBoundaryPlayerInfo
{
    int PlayerID;
    bool IsInside;
    pegasus::tWorldPainterQuadTreeData::tNode *CachedNode;

private:
    tBoundaryPlayerInfo();

public:
    // 0x829E6EF8
    tBoundaryPlayerInfo(int playerID, bool isInside)
        : PlayerID(playerID), IsInside(isInside), CachedNode(NULL)
    {
    }
};

/// A challenge boundary: its areas and the players it applies to.
struct tBoundary
{
    bool Active;
    int BoundaryID;
    eBoundaryType BoundaryType;
    WorldPainter::eLayerID LayerID;
    eastl::fixed_vector<tBoundaryArea,2,1,eastl::allocator> AreaList;
    eastl::fixed_vector<tBoundaryPlayerInfo,2,1,eastl::allocator> PlayerList;

    // 0x829FAD18
    tBoundary(int id, eBoundaryType boundaryType)
    {
        Active = false;
        BoundaryID = id;
        BoundaryType = boundaryType;
    }

    tBoundary();
};

/// Keeps the challenge boundaries, tests the players against them (World Painter key changes, trigger volume
/// enter/exit messages) and runs the out-of-bounds effect.
class cChallengeBoundaryManager
{
    typedef eastl::fixed_vector<tBoundary,1,1,eastl::allocator> tBoundaryList;
    Hermes::SmartHandle worldPainterMessageHandler;
    Hermes::SmartHandle volumeTriggerEnterMessageHandler;
    Hermes::SmartHandle volumeTriggerExitMessageHandler;
    bool mOOBEffect;
    int mOOBTimerID;
    float mOOBTotalTime;
    eastl::fixed_vector<tBoundary,1,1,eastl::allocator> mBoundaryList;
    float mSmartMonitorTimer;
    bool mDirtyBoundaryData;

public:
    cChallengeBoundaryManager();

    // 0x829D7700
    ~cChallengeBoundaryManager()
    {
    }

    void Init();

    void DeInit();

    void Update(float dT);

    void WorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg);

    void TriggerEnterCollisionMessageHandler(const cMsgTriggerEnterCollision &msg);

    void TriggerExitCollisionMessageHandler(const cMsgTriggerExitCollision &msg);

    void StartOOBEffect(int playerID, int timerID, float totalTime);

    void ResetOOBEffect();

    int CreateWPBoundary(WorldPainter::eLayerID layerID);

    int CreateVTBoundary();

    void DestoryBoundary(int boundaryID);

    void DestoryAllBoundarys();

    void SetBoundaryActive(int boundaryID, bool active);

    void AddPlayerToBoundary(int boundaryID, int playerID);

    void RemovePlayerFromBoundary(int boundaryID, int playerID);

    void AddWPBoundaryArea(int boundaryID, unsigned __int64 key);

    void RemoveWPBoundaryArea(int boundaryID, unsigned __int64 key);

    void AddVTBoundaryArea(int boundaryID, unsigned __int64 volumeAssetID);

    void RemoveVTBoundaryArea(int boundaryID, unsigned __int64 volumeAssetID);

private:
    int findMaxBoundaryID();

    bool IsPlayerInBoundary(int boundaryID, int playerID);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_BOUNDARY_CHALLENGEBOUNDARYMANAGER_H
