// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The path tracer: records position/velocity snapshots and draws them as a line coloured by speed.

#include "pathtracer.h"

#include "receffects/statedefinitions.h"
#include "receffects/stateman.h"
#include "render/debugobjects.h"
#include "render/graphicsman.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "render/simpledraw.h"

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

namespace Sk8 {
namespace Debug {

/**
  \brief A hidden tracer, blue when slow and red when fast, with room for maxPathPoints snapshots.
  \param maxPathPoints  Capacity of the snapshot ring buffer.
*/
// 0x82A35DC0
PathTracer::PathTracer(int maxPathPoints)
    : mVisible(false), mRGBASlow(0.0f, 0.0f, 1.0f, 1.0f), mRGBAFast(1.0f, 0.0f, 0.0f, 1.0f)
{
    mSnapshotBuffer.reserve(maxPathPoints);
}

/**
  \brief Records a snapshot unless the newest one is closer than mMinShotDistance.
  \param pos  Position to record.
  \param vel  Velocity at that position.
  \return     True when the snapshot was recorded.
*/
// 0x82A25CE8
bool PathTracer::TryAddingPathPoint(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &vel)
{
    const Snapshot snapshot(pos, vel);

    mLock.Lock();
    // push_front adds at the front, so front() is the newest snapshot.
    if (mSnapshotBuffer.empty() || Distance(mSnapshotBuffer.front(), snapshot) >= mMinShotDistance)
    {
        mSnapshotBuffer.push_front(snapshot);
        mLock.Unlock();
        return true;
    }

    mLock.Unlock();
    return false;
}

/**
  \brief Draws up to mLength - 1 segments between consecutive snapshots, newest first, each coloured from
         mRGBASlow to mRGBAFast by the segment's mean speed over mColorClampVel.
*/
// 0x82A2E4C0
void PathTracer::Draw()
{
    if (!mVisible)
        return;

    mLock.Lock();

    SnapshotBuffer::iterator prev = mSnapshotBuffer.begin();
    SnapshotBuffer::iterator next = prev;
    ++next;

    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);

    for (unsigned int i = 0; i < mLength - 1; ++i)
    {
        if (next == mSnapshotBuffer.end())
            break;

        float speedFraction = rw::math::vpu::Magnitude((prev->vel + next->vel) / 2.0f) / mColorClampVel;
        if (speedFraction > 1.0f)
            speedFraction = 1.0f;
        const xcore::tRGBA colour = mRGBASlow + (mRGBAFast - mRGBASlow) * speedFraction;

        AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
        AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
        Render::SimpleDraw::Line line(rw::math::vpu::Vector4(next->pos, 1.0f), rw::math::vpu::Vector4(prev->pos, 1.0f), colour);
        line.Draw();

        prev = next++;
    }

    mLock.Unlock();
}

} // namespace Debug
} // namespace Sk8
