// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The anchor points of the game camera: the point on (or near) the skater the camera rig follows, with its
/// velocity, one class per anchor source (skateboard, hips, air, grind, world).

#ifndef CAMERA_CONTROLLERS_GAME_ANCHORPOINT_H
#define CAMERA_CONTROLLERS_GAME_ANCHORPOINT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "physics/output/data/physout.h"
#include "camera/controllers/game/framingtechnique.h"
#line 16

namespace Sk8 {
namespace Camera {

class CameraCompassOutput;
struct CamPlayerData;

} // namespace Camera

namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Camera {

/// Base of the anchor points: Update samples the raw position (GetRawPosition) and angular velocity of the
/// source and derives the velocity from the position change.
class AnchorPoint
{
protected:
    rw::math::vpu::Vector3 mPosition;
    rw::math::vpu::Vector3 mVelocity;
    rw::math::vpu::Vector3 mAngularVelocity;
    const CamPlayerData *mCamPlayerData;
    const Sk8::Physics::PhysOut *mPhysOut;
    CameraCompassOutput *mCameraCompassOutput;
    bool mWipingOut;

public:
    AnchorPoint();

    virtual ~AnchorPoint()
    {
    }

    void SetCamPlayerData(const CamPlayerData *camPlayerData)
    {
        mCamPlayerData = camPlayerData;
    }

    void SetPhysOut(const Sk8::Physics::PhysOut *physOut)
    {
        mPhysOut = physOut;
    }

    void SetCameraCompassOutput(CameraCompassOutput *output)
    {
        mCameraCompassOutput = output;
    }

    virtual void Update(const float dT, const bool AnchorTeleported);

    virtual void SetStanceOffset(const float offset)
    {
    }

    rw::math::vpu::Vector3 GetPosition() const
    {
        return mPosition;
    }

    rw::math::vpu::Vector3 GetVelocity() const
    {
        return mVelocity;
    }

    rw::math::vpu::Vector3 GetAngularVelocity() const;

    void SetWipingOut(bool wipingOut)
    {
        mWipingOut = wipingOut;
    }

protected:
    virtual rw::math::vpu::Vector3 GetRawPosition() = 0;

    virtual rw::math::vpu::Vector3 GetRawAngularVelocity() = 0;
};

/// Anchor in the air: below the centre of mass, along the skeleton root's up axis.
class AirAnchorPoint : public AnchorPoint
{
protected:
    virtual rw::math::vpu::Vector3 GetRawPosition();

    virtual rw::math::vpu::Vector3 GetRawAngularVelocity();
};

/// Anchor while grinding: the grind's camera target (the deck while not grinding), raised along the up vector.
class GrindAnchorPoint : public AnchorPoint
{
    rw::math::vpu::Vector3 mRawPosition;

protected:
    virtual void Update(const float dT, const bool AnchorTeleported);

    virtual rw::math::vpu::Vector3 GetRawPosition();

    virtual rw::math::vpu::Vector3 GetRawAngularVelocity();
};

/// Anchor at the skater's filtered position (camera compass output), a little above it.
class HipsAnchorPoint : public AnchorPoint
{
protected:
    virtual rw::math::vpu::Vector3 GetRawPosition();

    virtual rw::math::vpu::Vector3 GetRawAngularVelocity();
};

/// Anchor on the skateboard deck, raised along the up vector.
class SkateboardAnchorPoint : public AnchorPoint
{
    float mStanceOffset;

public:
    SkateboardAnchorPoint()
    : mStanceOffset(0.0f)
    {
    }

protected:
    virtual rw::math::vpu::Vector3 GetRawPosition();

    virtual rw::math::vpu::Vector3 GetRawAngularVelocity();

    virtual void SetStanceOffset(const float offset)
    {
        mStanceOffset = offset;
    }
};

/// Anchor at the world origin, not moving.
class WorldAnchorPoint : public AnchorPoint
{
protected:
    virtual rw::math::vpu::Vector3 GetRawPosition();

    virtual rw::math::vpu::Vector3 GetRawAngularVelocity();
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_ANCHORPOINT_H
