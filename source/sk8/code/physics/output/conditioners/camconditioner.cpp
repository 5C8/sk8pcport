// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutConditioner_GameCam: smooths the grind position the game camera targets.
#include "camconditioner.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"

/// How much of a grind position pop the camera target keeps per update.
static const float kGameCamPopSmoothness = 0.949999988f;

namespace Sk8 {
namespace Physics {

/**
  \brief Starts with no grind.
  \param physOut  The physics output it conditions.
*/
// 0x82D5EC38
#line 25
PhysOutConditioner_GameCam::PhysOutConditioner_GameCam(PhysOut *physOut)
    : IPhysOutConditioner(physOut), mGrindPosSmoother(rw::math::vpu::GetVector3_Zero(), kGameCamPopSmoothness)
{
    Reset();
}

/**
  \brief Forgets the last grind.
*/
// 0x82D561E0
#line 33
void PhysOutConditioner_GameCam::Reset()
{


    mWasGrinding = false;

    mLastPrimitiveMidpointX = 0.0f;
    mLastPrimitiveMidpointY = 0.0f;
    mLastPrimitiveMidpointZ = 0.0f;
    mLastGrindType = GRIND_TYPE_NONE;
}

/**
  \brief Updates the grind camera target.
*/
// 0x82D61C40
#line 45
void PhysOutConditioner_GameCam::Update(const PhysOutConditionerExternalInput &)
{
    UpdateGrindTarget();
}

/**
  \brief While grinding, sets the physics output's camera target root to the smoothed grind position; a change of
         grind type or grind primitive (its midpoint) counts as a pop, so the camera eases over to the new
         position.
*/
// 0x82D5ED68
#line 55
void PhysOutConditioner_GameCam::UpdateGrindTarget()
{
    if (GetPhysOutVar(GetPhysOut(), Grinds, IsGrinding))
    {



        const rw::math::vpu::Vector3 &grindPosition = GetPhysOutVar(GetPhysOut(), Grinds, GrindPosition);
        if (!mWasGrinding)
        {
            mGrindPosSmoother.Reset(grindPosition);
        }






        bool didPop = false;
        const eGrindType grindType = GetPhysOutVar(GetPhysOut(), Grinds, GrindType);
        if (mWasGrinding && grindType != mLastGrindType)
        {
            didPop = true;
        }







        mLastGrindType = grindType;




        const rw::math::vpu::Vector3 primitiveMidpoint = (GetPhysOutVar(GetPhysOut(), Grinds, PrimitiveStartPos) + GetPhysOutVar(GetPhysOut(), Grinds, PrimitiveEndPos)) * 0.5f;
        const float midpointX = primitiveMidpoint.GetX();
        const float midpointY = primitiveMidpoint.GetY();
        const float midpointZ = primitiveMidpoint.GetZ();
        if (mWasGrinding && (midpointX != mLastPrimitiveMidpointX || midpointY != mLastPrimitiveMidpointY || midpointZ != mLastPrimitiveMidpointZ))
        {
            didPop = true;
        }






        mLastPrimitiveMidpointX = midpointX;
        mLastPrimitiveMidpointY = midpointY;
        mLastPrimitiveMidpointZ = midpointZ;
        const rw::math::vpu::Vector3 target = mGrindPosSmoother.Update(grindPosition, didPop);
        GetPhysOut()->GetGrinds()->SetCamTargetRoot(target);

        mWasGrinding = true;
    }
    else
    {
        mWasGrinding = false;
    }
}

} // namespace Physics
} // namespace Sk8
