// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::cLivingWorldSpatialAdjust: ground alignment and vertical shift of a living world pedestrian.

#ifndef LIVINGWORLD_SPATIALADJUST_LIVINGWORLDSPATIALADJUST_H
#define LIVINGWORLD_SPATIALADJUST_LIVINGWORLDSPATIALADJUST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"

namespace Pathogen {

class NavRig;

} // namespace Pathogen

namespace Sk8 {
namespace LivingWorld {

class cLivingWorldCollision;

} // namespace LivingWorld

struct tPedSkaterCollisionInfo;

namespace LivingWorld {

/// Ground alignment of a living world pedestrian: ground normal and position, up vector, the vertical shift
/// applied to the model (collision getup offsets), and an optional locked position.
class cLivingWorldSpatialAdjust
{
    rw::math::vpu::Vector3 GroundNormal;
    rw::math::vpu::Vector3 GroundPos;
    rw::math::vpu::Vector3 UpVector;
    float UpShiftVal;
    bool IsPositionLocked;
    rw::math::vpu::Vector3 LockedPosition;
    bool HasValidGroundPosition;

public:
    cLivingWorldSpatialAdjust();

    virtual ~cLivingWorldSpatialAdjust();

    // 0x82ACA068
    const rw::math::vpu::Vector3 &GetGroundNormal() const { return GroundNormal; }
    // 0x82B22C38
    void SetGroundNormal(const rw::math::vpu::Vector3 &normal) { GroundNormal = normal; }

    // 0x82ACA078
    const rw::math::vpu::Vector3 &GetGroundPos() const { return GroundPos; }
    // 0x82B22C50
    void SetGroundPos(const rw::math::vpu::Vector3 &pos) { HasValidGroundPosition = true; GroundPos = pos; }

    // 0x82ACA088
    const rw::math::vpu::Vector3 &GetUpVector() const { return UpVector; }
    // 0x82ACA098
    void SetUpVector(const rw::math::vpu::Vector3 &up) { UpVector = up; }

    float GetUpShiftVal() const;
    // 0x82B74668
    void SetUpShiftVal(float upShiftVal) { UpShiftVal = upShiftVal; }

    // 0x82B87138
    void LockPosition(rw::math::vpu::Vector3 position) { IsPositionLocked = true; LockedPosition = position; }
    // 0x82B76EA8
    void UnlockPosition() { IsPositionLocked = false; }

    void Update(float dT, rw::math::vpu::Matrix44Affine &updatedOrientation, const cLivingWorldCollision &collisionObject, bool applyCollisionGroundOffset, Pathogen::NavRig *pNavRig, bool applySliding);

    static bool ApplyGroundCollisionOffset(const cLivingWorldCollision &collisionObject, const Sk8::tPedSkaterCollisionInfo &collisionInfo);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_SPATIALADJUST_LIVINGWORLDSPATIALADJUST_H
