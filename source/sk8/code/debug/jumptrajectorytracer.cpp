// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The jump trajectory tracer: draws a jump's predicted parabola as a line strip, and builds its landing circle.

#include "jumptrajectorytracer.h"

#include "receffects/statedefinitions.h"
#include "receffects/stateman.h"
#include "render/debugdraw.h"
#include "render/debugobjects.h"
#include "render/graphicsman.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "render/RenderView.h"
#include "render/simpledraw.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/core/memory/memcategories.h"

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

namespace Sk8 {
namespace Debug {

/**
  \brief A hidden, invalid tracer at the origin with no gravity: a two-segment gray trajectory and a gray landing
         area drawn with three segments.
*/
// 0x82A1F1E0
JumpTrajectoryTracer::JumpTrajectoryTracer()
{
    mValid = false;
    mVisible = false;
    mJumpPosition = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    mFlatDirection = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    mGravity = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    mTrajectoryResolution = 2;
    mTrajectoryHeight = 0.0f;
    mTrajectoryLineWidth = 1;
    mTrajectoryColor = xcore::tRGBA::kGray;
    mLandingAreaResolution = 3;
    mLandingAreaRadius = 0.0f;
    mLandingAreaPositionOffset = 0.0f;
    mLandingAreaColor = xcore::tRGBA::kGray;
}

/**
  \brief Draws the trajectory when shown and valid: mTrajectoryResolution + 1 segments of the parabola from the
         jump position that rises to mTrajectoryHeight under mGravity and comes back down, moving along
         mFlatDirection. The landing circle is built at the jump position but never drawn (binary, kept).
*/
// 0x82A2DFD8
void JumpTrajectoryTracer::Draw()
{
    if (!mVisible || !mValid)
        return;

    // Rising to height h under gravity g takes sqrt(2h / |g|); the flight is twice that.
    const rw::math::vpu::VecFloat riseTimeSquared = mTrajectoryHeight * 2.0f / rw::math::vpu::Magnitude(mGravity);
    const float flightTime = sqrtf(riseTimeSquared) * 2.0f;
    const int numSegments = mTrajectoryResolution + 1;
    const float timeStep = flightTime / (float)numSegments;
    const rw::math::vpu::Vector3 jumpPosition = mJumpPosition;
    // Launch velocity: what gravity takes away by the top of the jump.
    const rw::math::vpu::Vector3 upVelocity = mGravity * -(flightTime * 0.5f);

    rw::math::vpu::Vector4 *verts = new (kMemCategory_Debug, "JumpTrajectoryTracer::Draw", 0) rw::math::vpu::Vector4[mTrajectoryResolution + 2];
    verts[0] = rw::math::vpu::Vector4(jumpPosition, 1.0f);

    rw::math::vpu::Vector3 nextpos;
    float time = timeStep;
    for (int i = 0; i <= mTrajectoryResolution; ++i)
    {
        nextpos = mJumpPosition + (mFlatDirection + upVelocity) * time + mGravity * (time * time * 0.5f);
        verts[i + 1] = rw::math::vpu::Vector4(nextpos, 1.0f);
        time += timeStep;
    }

    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
    {
        Render::SimpleDraw::LineStrip draw(mTrajectoryResolution + 2, verts, mTrajectoryColor);
        draw.Draw();
    }
    delete[] verts;

    // The landing point (lowered by the offset) is computed but the circle is placed at the jump position.
    nextpos.Y() -= mLandingAreaPositionOffset;
    rw::math::vpu::Matrix44 mtx(rw::math::vpu::GetMatrix44_Identity());
    mtx.Pos() = rw::math::vpu::Vector4(jumpPosition, 1.0f);
    Render::Debug::FlatCircle landingArea(mtx, mLandingAreaRadius, mLandingAreaColor);
}

} // namespace Debug
} // namespace Sk8
