// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLivingWorldSpatialAdjust: keeps a living world pedestrian on the ground (up vector, vertical shift, sliding).
#include "livingworldspatialadjust.h"

#include "command/commanddata.h"
#include "debug/debugoverlay.h"
#include "livingworld/collision/livingworldcollision.h"
#include "livingworld/collision/livingworldcollisionbody.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/physics/assembly.h"
#include "rw/physics/part.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"

namespace Sk8 {
namespace LivingWorld {

#line 9
static cVarBoolRef kDebugNavMeshSpacialAdjustOverride("AI", "kDebugNavMeshSpacialAdjustOverride", "Debug NavMesh SpaCial Adjust Override", false, NULL);
static cVarFloatRef kYShiftTimeValue("AI_SpatialAdjust", "kYShiftTimeValue", "Y Shift Time", 0.12f, 0.001f, 1.0, NULL);

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

/**
  \brief Starts upright (up and ground normal along Y) with no ground position, shift or locked position.
*/
// 0x82ACBAC0
#line 20
cLivingWorldSpatialAdjust::cLivingWorldSpatialAdjust()
{
    const rw::math::vpu::Vector3 zero = rw::math::vpu::GetVector3_Zero();
    GroundNormal = rw::math::vpu::GetVector3_YAxis(); GroundPos = zero; UpVector = rw::math::vpu::GetVector3_YAxis(); IsPositionLocked = false; UpShiftVal = 0.0f; LockedPosition = zero; HasValidGroundPosition = false;
}

// 0x82ACBB38
#line 24
cLivingWorldSpatialAdjust::~cLivingWorldSpatialAdjust()
{
}

/**
  \brief Aligns the pedestrian with the ground: tilts the up vector a tenth of the way towards the ground normal
         (straight up unless applyCollisionGroundOffset), moves the position along it towards the ground position
         (the full height difference over kYShiftTimeValue seconds), lets the skater collision body push it sideways
         while colliding (applySliding; at most 1 in X and Z, and not past the nav rig's reach), or holds the locked
         position, then writes the position into updatedOrientation. Does nothing before a ground position is set.
  \param dT                          The frame time.
  \param updatedOrientation          The pedestrian's transform: its Y axis is the current up, its W the position.
  \param collisionObject             The pedestrian's collision.
  \param applyCollisionGroundOffset  Align with the stored ground normal instead of straight up.
  \param pNavRig                     The pedestrian's nav rig (debug drawing reads it even when NULL).
  \param applySliding                Follow the skater collision body while it is colliding.
*/
// 0x82AE6F78
#line 29
void cLivingWorldSpatialAdjust::Update(float dT, rw::math::vpu::Matrix44Affine &updatedOrientation, const cLivingWorldCollision &collisionObject, bool applyCollisionGroundOffset, Pathogen::NavRig *pNavRig, bool applySliding)
{
#line 32
    if (HasValidGroundPosition)
    {
        rw::math::vpu::Vector3 position = updatedOrientation.GetW();
        rw::math::vpu::Vector3 groundNormal = rw::math::vpu::GetVector3_YAxis();
        const rw::math::vpu::VecFloat alignRate(0.1f);
        const rw::math::vpu::Vector3 groundOffset = GroundPos - position;
        if (applyCollisionGroundOffset)
        {
            groundNormal = GroundNormal;
        }

        const rw::math::vpu::Vector3 currentUp = updatedOrientation.GetY();
        const rw::math::vpu::VecFloat upShift = (1.0f / kYShiftTimeValue) * groundOffset.GetY() * dT;
        UpVector = rw::math::vpu::Normalize(currentUp + (groundNormal - currentUp) * alignRate);
        position += UpVector * upShift;
#line 59
        XCORE_ASSERT(! Math::IsAnyNaN(position));

        if (applySliding)
        {
            if ((collisionObject.IsRequiredToBeginColliding() || collisionObject.IsColliding())
                && !collisionObject.IsWorldCollisionBodyPartColliding(0)
                && collisionObject.IsSkaterCollisionBodyPartColliding(1))
            {
                // Follow the skater collision body's part 1 where collisions pushed it, at most 1 in X and Z.
                const rw::math::vpu::Matrix44Affine currentPhysTransform = collisionObject.GetSkaterCollisionBody()->GetAssembly()->Part(1).GetTransform();
#line 68
                XCORE_ASSERT(! Math::IsAnyNaN(currentPhysTransform));

                const rw::math::vpu::Vector3 slideMin(-1.0f, 0.0f, -1.0f);
                const rw::math::vpu::Vector3 slideMax(1.0f, 0.0f, 1.0f);
                rw::math::vpu::Vector3 adjustmentVector = rw::math::vpu::Clamp(currentPhysTransform.GetW() - position, slideMin, slideMax);
                if (pNavRig != NULL)
                {
                    if (Math::CompareMagnitude(adjustmentVector, 0.0f) > 0.0f)
                    {
                        // No adjustmentVector further than the nav rig reaches in that direction (off the nav mesh).
                        const rw::math::vpu::VecFloat navRigDistance = pNavRig->GetNavRigDistance(adjustmentVector);
                        if (Math::CompareMagnitude(adjustmentVector, navRigDistance) > 0.0f)
                        {
                            adjustmentVector = rw::math::vpu::GetVector3_Zero();
                        }
                    }
                }

                position += adjustmentVector;
#line 91
                XCORE_ASSERT(! Math::IsAnyNaN(position));
            }
        }

        if (IsPositionLocked)
        {
            position = LockedPosition;
#line 98
            XCORE_ASSERT(! Math::IsAnyNaN(position));
        }

        // Debug: on entering the nav mesh, an arrow from the previous cell position and the current (red) and previous
        // (green) cells. pNavRig is used without the NULL check the sliding makes (shipped).
        Pathogen::NavRig::tMeshInfo &meshInfo = pNavRig->GetMeshInfo();
        if (meshInfo.mPathogenCell.IsValid() && meshInfo.mCellScore > 0.0f && meshInfo.mPreviousCellScore == 0.0f)
        {
            if (kDebugNavMeshSpacialAdjustOverride)
            {
                Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                const rw::math::vpu::Vector3 posCurrent = position + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f);
                const rw::math::vpu::Vector3 posPrev = meshInfo.mPreviousPathogenCellPosition + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f);
                debugOverlay.DrawArrow(posCurrent, posPrev, xcore::tRGBA::kBlack, xcore::tRGBA::kGray, 12);

                if (meshInfo.mPathogenCell.IsValid())
                {
                    rw::math::vpu::Vector3 point[3];
                    point[0] = meshInfo.mPathogenCell.GetPoint(0) + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f);
                    point[1] = meshInfo.mPathogenCell.GetPoint(1) + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f);
                    point[2] = meshInfo.mPathogenCell.GetPoint(2) + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f);
                    debugOverlay.DrawLine3D(point[0], point[1], 1, xcore::tRGBA::kRed, 12);
                    debugOverlay.DrawLine3D(point[1], point[2], 1, xcore::tRGBA::kRed, 12);
                    debugOverlay.DrawLine3D(point[2], point[0], 1, xcore::tRGBA::kRed, 12);
                }

                if (meshInfo.mPreviousPathogenCell.IsValid())
                {
                    rw::math::vpu::Vector3 pointPrev[3];
                    pointPrev[0] = meshInfo.mPreviousPathogenCell.GetPoint(0) + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f);
                    pointPrev[1] = meshInfo.mPreviousPathogenCell.GetPoint(1) + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f);
                    pointPrev[2] = meshInfo.mPreviousPathogenCell.GetPoint(2) + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f);
                    debugOverlay.DrawLine3D(pointPrev[0], pointPrev[1], 1, xcore::tRGBA::kGreen, 12);
                    debugOverlay.DrawLine3D(pointPrev[1], pointPrev[2], 1, xcore::tRGBA::kGreen, 12);
                    debugOverlay.DrawLine3D(pointPrev[2], pointPrev[0], 1, xcore::tRGBA::kGreen, 12);
                }
            }
        }

        updatedOrientation.SetW(position);
#line 164
        XCORE_ASSERT(! Math::IsAnyNaN(updatedOrientation));
    }
}

/**
  \brief Whether the collision ground offset applies: while colliding, only for a knockdown.
  \param collisionObject  The pedestrian's collision.
  \param collisionInfo    The skater collision.
  \return                 True when colliding and the collision knocks the pedestrian down.
*/
// 0x82ACBB50
#line 168
bool cLivingWorldSpatialAdjust::ApplyGroundCollisionOffset(const cLivingWorldCollision &collisionObject, const Sk8::tPedSkaterCollisionInfo &collisionInfo)
{
    if (collisionObject.IsColliding())
    {
        return collisionInfo.Force == ePedCollisionForce_Knockdown;
    }
    return false;
}

} // namespace LivingWorld
} // namespace Sk8
