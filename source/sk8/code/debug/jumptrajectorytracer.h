// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The debug drawing of a predicted jump: its trajectory from the jump position and a landing circle.

#ifndef DEBUG_JUMPTRAJECTORYTRACER_H
#define DEBUG_JUMPTRAJECTORYTRACER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "interfaces/irenderobject.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/colour.h"

namespace Sk8 {
namespace Debug {

/// Render object that draws a jump's predicted path (a parabola under gravity reaching mTrajectoryHeight) and
/// the landing area; drawn while shown and valid.
class JumpTrajectoryTracer : public Sk8::Render::IRenderObject
{
    bool mVisible;
    bool mValid;
    rw::math::vpu::Vector3 mJumpPosition;
    rw::math::vpu::Vector3 mFlatDirection;
    rw::math::vpu::Vector3 mGravity;
    float mTrajectoryHeight;
    unsigned char mTrajectoryResolution;
    int mTrajectoryLineWidth;
    xcore::tRGBA mTrajectoryColor;
    float mLandingAreaRadius;
    unsigned short mLandingAreaResolution;
    float mLandingAreaPositionOffset;
    xcore::tRGBA mLandingAreaColor;

public:
    JumpTrajectoryTracer();

    virtual ~JumpTrajectoryTracer()
    {
    }

    void Show(bool visible)
    {
        mVisible = visible;
    }

    void SetValid(bool valid)
    {
        mValid = valid;
    }

    virtual void Draw();

    void SetJumpPosition(const rw::math::vpu::Vector3 &jumpPosition)
    {
        mJumpPosition = jumpPosition;
    }

    void SetFlatDirection(const rw::math::vpu::Vector3 &flatDirection)
    {
        mFlatDirection = flatDirection;
    }

    void SetGravity(const rw::math::vpu::Vector3 &gravity)
    {
        mGravity = gravity;
    }

    void SetTrajectoryHeight(float trajectoryHeight)
    {
        mTrajectoryHeight = trajectoryHeight;
    }

    void SetTrajectoryResolution(unsigned char trajectoryResolution)
    {
        mTrajectoryResolution = trajectoryResolution;
    }

    void SetTrajectoryColor(xcore::tRGBA c)
    {
        mTrajectoryColor = c;
    }

    void SetTrajectoryLineWidth(int trajectoryLineWidth)
    {
        mTrajectoryLineWidth = trajectoryLineWidth;
    }

    void SetLandingAreaRadius(float landingAreaRadius)
    {
        mLandingAreaRadius = landingAreaRadius;
    }

    void SetLandingAreaResolution(unsigned short landingAreaResolution)
    {
        mLandingAreaResolution = landingAreaResolution;
    }

    void SetLandingAreaPositionOffset(float landingAreaPositionOffset)
    {
        mLandingAreaPositionOffset = landingAreaPositionOffset;
    }

    void SetLandingAreaColor(xcore::tRGBA c)
    {
        mLandingAreaColor = c;
    }
};

} // namespace Debug
} // namespace Sk8

#endif // DEBUG_JUMPTRAJECTORYTRACER_H
