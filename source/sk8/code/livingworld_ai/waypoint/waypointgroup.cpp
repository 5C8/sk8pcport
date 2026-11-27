// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::WaypointGroup: the living world prop that owns the waypoints of one world waypoint group.

#include "waypointgroup.h"
#include "debug/debugoverlay.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "pegasus/waypointdata.h"

static cVarBoolRef kDebugDrawWaypoint("AI_Prop", "kDebugDrawWaypoint", "Debug Draw Waypoint Groups", false, NULL);

namespace Sk8 {

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

enum
{
    kMaxWaypoints = 64,     ///< Size of mWaypoint: further waypoints of the world group are ignored.
};

// 0x82B7DC58
WaypointGroup::WaypointGroup(unsigned __int64 entityKey)
    : Prop(entityKey, 0),
      IWaypointGroup(this)
{
    mpData = NULL;
    mNumWaypoints = 0;
    mpGroupData = NULL;
}

// 0x82B7DD68
WaypointGroup::~WaypointGroup()
{
    mNumWaypoints = 0;
    mpData = NULL;
}

/**
  \brief Constructs a WaypointGroup in pBlock (the living world entity factory's callback).
  \param pBlock     The memory for the prop, or NULL.
  \param entityKey  The prop's entity key (the first key; the generator had named the second).
  \param modelKey   Not used.
  \param info       Not used.
  \return           The prop, or NULL without memory.
*/
// 0x82B7DE50
ILivingEntity *WaypointGroup::Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo *info)
{
    return new (pBlock) WaypointGroup(entityKey);
}

/**
  \brief Sets up the group's waypoints from the world data (at most kMaxWaypoints of them), all unlocked.
  \param numWaypoints  Number of waypoints in pData.
  \param pData         The world's waypoints of the group; nothing is done when NULL.
  \param pGroupData    The world's group data.
*/
// 0x82B7DE70
void WaypointGroup::RegisterWaypointList(unsigned int numWaypoints, const pegasus::tWayPoint *pData, const pegasus::tWayPointGroup *pGroupData)
{
    if (pData != NULL)
    {
        mpGroupData = pGroupData;
        mpData = pData;
        mNumWaypoints = numWaypoints;

        for (unsigned int i = 0; i < numWaypoints && i < kMaxWaypoints; ++i)
        {
            Waypoint &waypoint = mWaypoint[i];
            waypoint.mData = &pData[i];
            waypoint.mState.waypointId = i;
            waypoint.mState.pGroup = this;
            waypoint.mState.pLockingEntity = NULL;
        }
    }
}

/**
  \brief The centroid of the world's waypoint group.
*/
// 0x82B7DEF0
rw::math::vpu::Vector3 WaypointGroup::GetCentroid()
{
    return rw::math::vpu::Vector3(mpGroupData->m_Centroid);
}

/**
  \brief The number of the group's waypoints a pedestrian has locked.
*/
// 0x82B912F0
unsigned int WaypointGroup::GetNumLockedWaypoints()
{
    unsigned int numLocked = 0;
    for (unsigned int i = 0; i < mNumWaypoints; ++i)
    {
        if (mWaypoint[i].IsLocked())
        {
            ++numLocked;
        }
    }
    return numLocked;
}

/**
  \brief The waypoint with index id, or NULL past the group's waypoints.
*/
// 0x82B7DF08
Waypoint *WaypointGroup::GetWaypoint(unsigned int id)
{
    if (id < mNumWaypoints)
    {
        return &mWaypoint[id];
    }
    return NULL;
}

/**
  \brief The first waypoint no pedestrian has locked, or NULL when all are locked.
*/
// 0x82B91340
Waypoint *WaypointGroup::GetFirstUnlockedWaypoint()
{
    for (unsigned int i = 0; i < mNumWaypoints; ++i)
    {
        if (!mWaypoint[i].IsLocked())
        {
            return &mWaypoint[i];
        }
    }
    return NULL;
}

/**
  \brief With kDebugDrawWaypoint, draws the prop's post and facing, its type and GUID, and each waypoint:
         a circle (red when free, black when locked), a line to the prop and its orientation.
*/
// 0x82BB60F8
void WaypointGroup::FullFPSDebugDraw()
{
    if (GetCullStatus() == tCoreEntityData::eCullStatus_Normal)
    {
        Prop::FullFPSDebugDraw();

        if (kDebugDrawWaypoint && mpData != NULL)
        {
            Debug::DebugOverlay &overlay = DebugOverlayHolder::Get();

            rw::math::vpu::Vector3 up(0.0f, 3.0f, 0.0f);
            overlay.DrawLine3D(GetPosition(), GetPosition() + up, 1, xcore::tRGBA::kPurple, 1);
            overlay.DrawLine3D(GetPosition() + up, GetPosition() + up + GetTransform().GetZ(), 1, xcore::tRGBA::kPurple, 1);
            overlay.DrawText3D(GetPosition() + up + rw::math::vpu::Vector3(0.0f, 0.3f, 0.0f), 100.0f, xcore::tRGBA::kYellow, "Type: > %s <", mpData->m_Name.Pointer);
            overlay.DrawText3D(GetPosition() + up + rw::math::vpu::Vector3(0.0f, 0.2f, 0.0f), 100.0f, xcore::tRGBA::kYellow, "Local GUID: %I64u [ 0x%016I64x ]", GetGUID(), GetGUID());

            for (unsigned int i = 0; i < mNumWaypoints; ++i)
            {
                Waypoint &waypoint = mWaypoint[i];
                if (waypoint.IsLocked())
                {
                    overlay.DrawCircle(waypoint.GetLocation(), 0.2f, 5, xcore::tRGBA::kGreen, xcore::tRGBA::kBlack, 1);
                }
                else
                {
                    overlay.DrawCircle(waypoint.GetLocation(), 0.2f, 5, xcore::tRGBA::kGreen, xcore::tRGBA::kRed, 1);
                }
                overlay.DrawLine3D(waypoint.GetLocation(), GetPosition(), 1, xcore::tRGBA::kGreen, 1);
                overlay.DrawLine3D(waypoint.GetLocation(), waypoint.GetLocation() + rw::math::vpu::Vector3(0.0f, 0.5f, 0.0f), 1, xcore::tRGBA::kGreen, 1);
                overlay.DrawLine3D(waypoint.GetLocation() + rw::math::vpu::Vector3(0.0f, 0.5f, 0.0f), waypoint.GetLocation() + rw::math::vpu::Vector3(0.0f, 0.5f, 0.0f) + waypoint.GetOrientation(), 1, xcore::tRGBA::kGreen, 1);
            }
        }
    }
}

/**
  \brief Deactivates the prop and releases its waypoints' pedestrians: each one is culled
         (eDeactivateOperation_CullLockedEntities) or allowed to cull, forgets its waypoint and the
         waypoint is unlocked.
  \param op  What to do with the pedestrians.
*/
// 0x82B913A8
void WaypointGroup::Deactivate(Prop::eDeactivateOperation op)
{
    Prop::Deactivate(op);

    for (unsigned int i = 0; i < GetNumWaypoints(); ++i)
    {
        Waypoint *pWaypoint = GetWaypoint(i);
        if (pWaypoint != NULL && pWaypoint->IsLocked())
        {
            if (op != Prop::eDeactivateOperation_CullLockedEntities)
            {
                pWaypoint->GetLockingEntity()->SetAllowCull(true);
            }
            else
            {
                pWaypoint->GetLockingEntity()->RequestExplicitCull();
            }
            pWaypoint->GetLockingEntity()->ClearCurrentWaypoint();
            pWaypoint->UnLockWaypoint(pWaypoint->GetLockingEntity());
        }
    }
}

} // namespace Sk8
