// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PathTracer: a debug render object that draws a recorded path.

#ifndef DEBUG_PATHTRACER_H
#define DEBUG_PATHTRACER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/bonus/ring_buffer.h"
#include "eathread/eathread_spinlock.h"
#include "interfaces/irenderobject.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "xcore/impl/colour.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Debug {

/// A debug render object that draws the recent path of something (the camera rig's actual camera
/// path): a ring buffer of position/velocity snapshots, coloured from slow to fast.
class PathTracer : public Sk8::Render::IRenderObject
{
public:
    /// One recorded point: position and velocity.
    struct Snapshot
    {
        rw::math::vpu::Vector3 pos;
        rw::math::vpu::Vector3 vel;

        // 0x82A1F3B0
        Snapshot(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &vel) : pos(pos), vel(vel) {}

        // 0x82A1F3A8
        Snapshot() {}
    };

    typedef eastl::ring_buffer<PathTracer::Snapshot,eastl::vector<PathTracer::Snapshot,eastl::allocator> > SnapshotBuffer;
private:
    bool mVisible;
    float mMinShotDistance;
    unsigned int mLength;
    int mLineWidth;
    float mColorClampVel;
    xcore::tRGBA mRGBASlow;
    xcore::tRGBA mRGBAFast;
    EA::Thread::SpinLock mLock;
    eastl::ring_buffer<PathTracer::Snapshot,eastl::vector<PathTracer::Snapshot,eastl::allocator> > mSnapshotBuffer;

public:
    /// How far apart two snapshots' positions are.
    // 0x82A1F3D0
    static float Distance(const PathTracer::Snapshot &a, const PathTracer::Snapshot &b)
    {
        return rw::math::vpu::Magnitude(a.pos - b.pos);
    }

    PathTracer(int maxPathPoints);

    // 0x82A2BEC0
    virtual ~PathTracer() {}

    virtual void Draw();

    // 0x82963248
    void SetMinShotDistance(float minShotDistance)
    {
        mMinShotDistance = minShotDistance;
    }

    // 0x82A19738
    void SetLength(unsigned int length)
    {
        mLength = length;
    }

    // 0x82A19748
    void SetLineWidth(int lineWidth)
    {
        mLineWidth = lineWidth;
    }

    // 0x82963258
    void SetColorClampVel(float colorClampVel)
    {
        mColorClampVel = colorClampVel;
    }

    // 0x82972FD0
    void SetColorSlow(xcore::tRGBA rgba)
    {
        mRGBASlow = rgba;
    }

    // 0x82972FE8
    void SetColorFast(xcore::tRGBA rgba)
    {
        mRGBAFast = rgba;
    }

    bool TryAddingPathPoint(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &vel);

    // 0x82963268
    void Show(bool visible)
    {
        mVisible = visible;
    }
};

} // namespace Debug
} // namespace Sk8

#endif // DEBUG_PATHTRACER_H
