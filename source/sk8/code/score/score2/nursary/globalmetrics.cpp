// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GlobalMetrics: tracks the takeoff normal (the normal of the surface the skater last stood or ground on).

#include "globalmetrics.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_state.h"
#include "physics/physdata.h"

namespace Sk8 {
namespace Score {

/**
  \brief Creates the metrics for a skater's physics output; the takeoff normal starts as the J axis.
  \param physOut  The physics output read each update.
*/
// 0x82F8F358
GlobalMetrics::GlobalMetrics(Sk8::Physics::PhysOut *physOut)
: mPhysOut(physOut)
{
    mTakeoffNormal = rw::math::vpu::GetVector3_YAxis();
}

// 0x82F8A5C0
GlobalMetrics::~GlobalMetrics()
{
}

/**
  \brief Resets the takeoff normal to the J axis.
*/
// 0x82F8C180
void GlobalMetrics::Reset()
{
    mTakeoffNormal = rw::math::vpu::GetVector3_YAxis();
}

/**
  \brief Takes the takeoff normal from the current physics state: the ground up vector on the
         ground, the grind normal on a grind, the J axis in every other state.
*/
// 0x82F8C1A0
void GlobalMetrics::Update()
{
    const Sk8::Physics::PhysOut *physOut = mPhysOut;

    switch (GetPhysOutVar(physOut, State, PhysicsStateCategory))
    {
    case Sk8::Physics::PHYSICS_CATEGORY_GROUND:
        mTakeoffNormal = GetPhysOutVar(physOut, Ground, GroundUpVector);
        break;
    case Sk8::Physics::PHYSICS_CATEGORY_GRIND:
        mTakeoffNormal = GetPhysOutVar(physOut, Grinds, GrindNormal);
        break;
    default:
        mTakeoffNormal = rw::math::vpu::GetVector3_YAxis();
        break;
    }
}

/**
  \brief Writes nothing: the global metrics have no physics output of their own.
*/
// 0x82F8A5C8
void GlobalMetrics::FillPhysOut()
{
}

} // namespace Score
} // namespace Sk8
