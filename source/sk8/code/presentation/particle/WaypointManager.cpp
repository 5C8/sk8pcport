// (c) Electronic Arts. All Rights Reserved.
/// \file WaypointManager.cpp
/// Sk8::Particle::cWaypointManager: the particle waypoints (leaf, steam, camera flash) of the
/// loaded waypoint blocks in three KD trees.
#include "waypointmanager.h"
#include "particleconstants.h"
#include "assets/gameassetmanager.h"
#include "receffects/stateman.h"
#include "render/debugdraw.h"
#include "render/materials/gameeffects.h"
#include "render/renderman.h"
#include "render/RenderView.h"
#include "scaffold/profiling/impl/profileimpl.h"

#include <string.h>

namespace Sk8 {
namespace Particle {

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

enum
{
    kMaxTreeNodes = 256,        ///< Nodes of each waypoint KD tree.
    kMaxWaypointBlocks = 256,   ///< Waypoint blocks mParticleWaypointBlockMap holds without growing.
};

/// Empty trees (kMaxTreeNodes nodes each) and the attribute keys of the three waypoint kinds.
// 0x82E44E30
#line 10
cWaypointManager::cWaypointManager()
{
    mLeafAttribKey = Attrib::StringToKey("waypoint_particle_leaves");
    mSteamAttribKey = Attrib::StringToKey("waypoint_particle_steam");
    mFlashAttribKeyN = Attrib::StringToKey("waypoint_particle_flashes_n");
    mFlashAttribKeyS = Attrib::StringToKey("waypoint_particle_flashes_s");
    mFlashAttribKeyE = Attrib::StringToKey("waypoint_particle_flashes_e");
    mFlashAttribKeyW = Attrib::StringToKey("waypoint_particle_flashes_w");

    mLeafWaypointTree.AllocBuffer(kMaxTreeNodes, kMemCategory_Particles, "Leaf Particle Waypoints KDTree MemStore");
    mSteamWaypointTree.AllocBuffer(kMaxTreeNodes, kMemCategory_Particles, "Steam Particle Waypoints KDTree MemStore");
    mFlashWaypointTree.AllocBuffer(kMaxTreeNodes, kMemCategory_Particles, "Flash Particle Waypoints KDTree MemStore");

    mIsLeafTreeFull = false;
    mIsSteamTreeFull = false;
    mIsFlashTreeFull = false;
}

// 0x82E44318
#line 26
cWaypointManager::~cWaypointManager()
{
    mLeafWaypointTree.Clear();
    mLeafWaypointTree.DeAllocBuffer();
    mSteamWaypointTree.Clear();
    mSteamWaypointTree.DeAllocBuffer();
    mFlashWaypointTree.Clear();
    mFlashWaypointTree.DeAllocBuffer();
    mParticleWaypointBlockMap.clear();
}

static cVarBoolRef kRenderDebugParticleLeafWaypoints("Render_Debug_Particle", "kRenderDebugParticleLeafWaypoints", "Show Leaf Waypoints", false, NULL);
static cVarBoolRef kRenderDebugParticleFlashWaypoints("Render_Debug_Particle", "kRenderDebugParticleFlashWaypoints", "Show Camera Flash  Waypoints", false, NULL);
static cVarBoolRef kRenderDebugParticleSteamWaypoints("Render_Debug_Particle", "kRenderDebugParticleSteamWaypoints", "Show Steam Waypoints", false, NULL);

/**
  \brief Draws a sphere at every waypoint of the kinds whose debug switch is on: leaf waypoints
         green, steam gray, camera flash white.
*/
// 0x82E41BE8
#line 40
void cWaypointManager::DebugDrawAllWaypointsInMemory()
{
    tParticleWaypointBlockMap::iterator waypointBlockIter = mParticleWaypointBlockMap.begin();
    tParticleWaypointBlockMap::iterator waypointBlockIterEnd = mParticleWaypointBlockMap.end();

    for (; waypointBlockIter != waypointBlockIterEnd; ++waypointBlockIter)
    {
        const pegasus::tWayPointData *pWaypointData = waypointBlockIter->second;

        // The kind of a group comes from its attribute key; groups of no kind are not drawn
        // (and keep the switch of the group before).
        bool drawGroup = false;
        pegasus::tWayPointGroup *pGroup = pWaypointData->m_WayPointGroups.Pointer;
        for (unsigned char groupIndex = 0; groupIndex < static_cast<unsigned char>(pWaypointData->m_uiNumWayPointGroups); ++groupIndex, ++pGroup)
        {
            xcore::tRGBA colour = xcore::tRGBA::kBlack;
            if (IsLeafWaypoint(pGroup->m_AttribKey.m_InstanceKey))
            {
                drawGroup = kRenderDebugParticleLeafWaypoints;
                colour = xcore::tRGBA::kGreen;
            }
            else if (IsSteamWaypoint(pGroup->m_AttribKey.m_InstanceKey))
            {
                drawGroup = kRenderDebugParticleSteamWaypoints;
                colour = xcore::tRGBA::kGray;
            }
            else if (IsFlashWaypoint(pGroup->m_AttribKey.m_InstanceKey))
            {
                drawGroup = kRenderDebugParticleFlashWaypoints;
                colour = xcore::tRGBA::kWhite;
            }

            if (drawGroup)
            {
                pegasus::tWayPoint *pWaypoint = pGroup->m_WayPoints.Pointer;
                unsigned char numWayPoints = static_cast<unsigned char>(pGroup->m_NumWayPoints);
                for (unsigned int waypointIndex = 0; waypointIndex < numWayPoints; ++waypointIndex, ++pWaypoint)
                {
                    rw::math::vpu::Matrix44 mat(rw::math::vpu::GetMatrix44_Identity());
                    mat.WAxis() = pWaypoint->m_Position;
                    mat.WAxis().SetW(1.0f);

                    AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
                    AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
                    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
                    Render::Debug::WireSphere wiresphere(mat, 1.0f, colour);
                    wiresphere.Draw();
                }
            }
        }
    }
}

/**
  \brief Adds the waypoints of a waypoint block asset to the trees, once, while a tree has room.
  \param assetID  The block's asset (a pegasus::tWayPointData in the asset registry).
*/
// 0x82E44408
#line 92
void cWaypointManager::AddWaypointData(assman::cAssetID assetID)
{
    if (mIsLeafTreeFull && mIsSteamTreeFull && mIsFlashTreeFull)
        return;

    // A block already added is not added again.
    tParticleWaypointBlockMap::iterator waypointDataBlockIter = mParticleWaypointBlockMap.find(assetID);
    if (waypointDataBlockIter != mParticleWaypointBlockMap.end())
        return;
    const pegasus::tWayPointData *pWaypointData = TheGameAssetManager::Get().GetRegistryObject<pegasus::tWayPointData>(assetID);
    if (pWaypointData != NULL)
    {
        // Only the KD tree build is profiled.

        PROFILE_FUNCTION();
        {
            PROFILE_SCOPE(AddBlockToParticleKDTree);
            if (AddBlockToKDTree(pWaypointData))
            {
                mParticleWaypointBlockMap[assetID] = pWaypointData;

                if (mParticleWaypointBlockMap.size() >= kMaxWaypointBlocks)
                {
                    XCORE_PRINT("Particle", "ERROR -- Maximum preallocated memory for waypoint block number in the map is reached");
                }
            }

        }
    }
}

/**
  \brief Removes a waypoint block and rebuilds the trees from the blocks left.
  \param assetID  The block's asset.
*/
// 0x82E445D0
#line 124
void cWaypointManager::RemWaypointData(assman::cAssetID assetID)
{
    tParticleWaypointBlockMap::iterator waypointDataBlockIter = mParticleWaypointBlockMap.find(assetID);
    if (waypointDataBlockIter != mParticleWaypointBlockMap.end())
    {
        mParticleWaypointBlockMap.erase(waypointDataBlockIter);

        PROFILE_FUNCTION();
        {
            PROFILE_SCOPE(RegenerateParticleKDTree);
            RegenerateKDTree();
        }
    }
}

/// Empties the trees and adds every waypoint block again.
// 0x82E42DE0
#line 141
void cWaypointManager::RegenerateKDTree()
{
    // The trees cannot remove nodes: rebuild them all.

    mLeafWaypointTree.Clear();
    mSteamWaypointTree.Clear();
    mFlashWaypointTree.Clear();

    mIsLeafTreeFull = false;
    mIsSteamTreeFull = false;
    mIsFlashTreeFull = false;
    tParticleWaypointBlockMap::iterator it = mParticleWaypointBlockMap.begin();
    tParticleWaypointBlockMap::iterator itEnd = mParticleWaypointBlockMap.end();
    for (; it != itEnd; ++it)
    {
        AddBlockToKDTree(it->second);
    }
}

/**
  \brief Adds the waypoint groups of a block to the tree of their kind, until a tree is full.
  \param pNewBlock  The waypoint block.
  \return           true when a group was added.
*/
// 0x82E42030
#line 158
bool cWaypointManager::AddBlockToKDTree(const pegasus::tWayPointData *pNewBlock)
{
    bool added = false;
    bool canAdd = !mIsLeafTreeFull && !mIsSteamTreeFull && !mIsFlashTreeFull;
    pegasus::tWayPointGroup *pGroup = pNewBlock->m_WayPointGroups.Pointer;
    unsigned char numGroups = static_cast<unsigned char>(pNewBlock->m_uiNumWayPointGroups);

    for (unsigned char groupIndex = 0; canAdd && groupIndex < numGroups; ++groupIndex, ++pGroup)
    {
        if (!mIsLeafTreeFull && IsLeafWaypoint(pGroup->m_AttribKey.m_InstanceKey))
        {
            added = AddGroupToKDTree(pGroup, &mLeafWaypointTree, &mIsLeafTreeFull) || added;
            canAdd = !mIsLeafTreeFull && !mIsSteamTreeFull && !mIsFlashTreeFull;
        }
        else if (!mIsSteamTreeFull && IsSteamWaypoint(pGroup->m_AttribKey.m_InstanceKey))
        {
            added = AddGroupToKDTree(pGroup, &mSteamWaypointTree, &mIsSteamTreeFull) || added;
            canAdd = !mIsLeafTreeFull && !mIsSteamTreeFull;     // the binary does not check mIsFlashTreeFull here
        }
        else if (!mIsFlashTreeFull && IsFlashWaypoint(pGroup->m_AttribKey.m_InstanceKey))
        {
            added = AddGroupToKDTree(pGroup, &mFlashWaypointTree, &mIsFlashTreeFull) || added;
            canAdd = !mIsLeafTreeFull && !mIsSteamTreeFull && !mIsFlashTreeFull;
        }
    }

    return added;
}

/**
  \brief Adds every waypoint of a group to a tree (at its x, z position), or none when the tree
         has no room for them all.
  \param pGroup      The waypoint group.
  \param pKDTree     The tree.
  \param isTreeFull  Set when the group did not fit and the tree is completely full.
  \return            true when waypoints were added.
*/
// 0x82E40338
#line 187
bool cWaypointManager::AddGroupToKDTree(pegasus::tWayPointGroup *pGroup, KDTree<Sk8::util::tListProxy<pegasus::tWayPoint>,rw::math::vpu::Vector2,2> *pKDTree, bool *isTreeFull)
{
    bool added = false;
    unsigned char numWayPoints = static_cast<unsigned char>(pGroup->m_NumWayPoints);
    pegasus::tWayPoint *pWayPoint = pGroup->m_WayPoints.Pointer;
    if (pKDTree->HasSpaceFor(numWayPoints))
    {
        for (unsigned int i = 0; i < numWayPoints; ++i, ++pWayPoint)
        {
            rw::math::vpu::Vector2 position(pWayPoint->m_Position.GetX(), pWayPoint->m_Position.GetZ());
            KDObject<Sk8::util::tListProxy<pegasus::tWayPoint>,rw::math::vpu::Vector2,2> obj(position, Sk8::util::tListProxy<pegasus::tWayPoint>(pWayPoint));
            pKDTree->Insert(obj);
        }
        added = numWayPoints > 0;
    }
    else
    {
        // A group is never split over the trees: this one is dropped. The tree only counts as
        // full when it has no free node left.
        *isTreeFull = pKDTree->IsFull();
    }
    return added;
}

/**
  \brief The leaf waypoints within a radius of a point, nearest first.
  \param point          The point (x, z).
  \param radius         The radius.
  \param maxWaypoints   Most waypoints to return (below kMaxWaypointReturns).
  \param pArray         Receives the waypoints.
  \param distanceArray  Receives their distances.
  \param numWaypoints   Receives the number of waypoints found.
*/
// 0x82E465C0
#line 209
void cWaypointManager::GetLeafWaypointsWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxWaypoints, pegasus::tWayPoint **pArray, float *distanceArray, unsigned int &numWaypoints)
{
    PROFILE_FUNCTION();
    {
        PROFILE_SCOPE(GetWayPointsWithinRange);
        XCORE_ASSERT(maxWaypoints < Sk8::Particle::kMaxWaypointReturns);
        mLeafWaypointTree.FindNear(point, radius, mProxyList, distanceArray, numWaypoints, maxWaypoints);
        memcpy(pArray, mProxyList, numWaypoints * sizeof(mProxyList[0]));
        memset(mProxyList, 0, numWaypoints * sizeof(mProxyList[0]));
    }
}

/// Like GetLeafWaypointsWithinRange, for the steam waypoints.
// 0x82E466F8
#line 221
void cWaypointManager::GetSteamWaypointsWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxWaypoints, pegasus::tWayPoint **pArray, float *distanceArray, unsigned int &numWaypoints)
{
    PROFILE_FUNCTION();
    {
        PROFILE_SCOPE(GetWayPointsWithinRange);
        XCORE_ASSERT(maxWaypoints < Sk8::Particle::kMaxWaypointReturns);
        mSteamWaypointTree.FindNear(point, radius, mProxyList, distanceArray, numWaypoints, maxWaypoints);
        memcpy(pArray, mProxyList, numWaypoints * sizeof(mProxyList[0]));
        memset(mProxyList, 0, numWaypoints * sizeof(mProxyList[0]));
    }
}

/// Like GetLeafWaypointsWithinRange, for the camera flash waypoints.
// 0x82E46830
#line 233
void cWaypointManager::GetFlashWaypointsWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxWaypoints, pegasus::tWayPoint **pArray, float *distanceArray, unsigned int &numWaypoints)
{
    PROFILE_FUNCTION();
    {
        PROFILE_SCOPE(GetWayPointsWithinRange);
        XCORE_ASSERT(maxWaypoints < Sk8::Particle::kMaxWaypointReturns);
        mFlashWaypointTree.FindNear(point, radius, mProxyList, distanceArray, numWaypoints, maxWaypoints);
        memcpy(pArray, mProxyList, numWaypoints * sizeof(mProxyList[0]));
        memset(mProxyList, 0, numWaypoints * sizeof(mProxyList[0]));
    }
}

} // namespace Particle
} // namespace Sk8
