// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Waypoint: one waypoint of a waypoint group, its world location and lock state.
#include "waypoint.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "pegasus/waypointdata.h"

namespace Sk8 {

/**
  \brief Whether a pedestrian has locked the waypoint.
*/
// 0x82B7DF40
bool Waypoint::IsLocked() const
{
    return mState.pLockingEntity != 0;
}

/**
  \brief Locks the waypoint for a pedestrian (it must not be locked).
  \param pPedestrian  The pedestrian.
*/
// 0x82B7DF60
#line 15
void Waypoint::LockWaypoint(Pedestrian *pPedestrian)
{
    XCORE_ASSERT(mState.pLockingEntity==NULL);
    mState.pLockingEntity = pPedestrian;
}

// 0x82B7DFD8
Pedestrian *Waypoint::GetLockingEntity()
{
    return mState.pLockingEntity;
}

/**
  \brief Unlocks the waypoint, whoever locked it.
  \param pPedestrian  The pedestrian unlocking it (not checked).
*/
// 0x82B7DFE8
void Waypoint::UnLockWaypoint(const Pedestrian *pPedestrian)
{
    mState.pLockingEntity = NULL;
}

/**
  \brief The waypoint's position in the world (x, y and z of the world data's position).
*/
// 0x82B7DFF8
rw::math::vpu::Vector3 Waypoint::GetLocation()
{
    // x, y and z are copied as one 12-byte block (an rw::math::fpu::Vector3); w is left undefined.
    __vector4 location;
    *reinterpret_cast<rw::math::fpu::Vector3 *>(&location) = *reinterpret_cast<const rw::math::fpu::Vector3 *>(&mData->m_Position);
    return rw::math::vpu::Vector3(location);
}

/**
  \brief The waypoint's orientation (the world data's orientation vector).
*/
// 0x82B7E030
rw::math::vpu::Vector3 Waypoint::GetOrientation()
{
    return reinterpret_cast<const rw::math::vpu::Vector3 &>(mData->m_Orientation);
}

} // namespace Sk8
