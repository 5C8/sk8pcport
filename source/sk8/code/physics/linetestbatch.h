// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LineTestBatch: batched line-segment collision queries against the physics world.

#ifndef PHYSICS_LINETESTBATCH_H
#define PHYSICS_LINETESTBATCH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "rw/collision/volume.h"
#include "rw/core/resource/resourcetarget.h"
#include "physics/clusteredmeshqueryinstancingtask.h"
namespace Sk8 {
namespace Physics {

class Island;
class World;

} // namespace Physics
} // namespace Sk8

namespace rw {
namespace collision {

class VolumeLineQuery;

} // namespace collision
} // namespace rw

namespace Sk8 {
namespace Physics {

/// A batch of line (and fat line) tests against a physics world: tests are added in sub-batches, run as one
/// VolumeLineQuery job, synced, and then read back as intersection results with their surface IDs.
class LineTestBatch
{
public:
    /// One queued line test: segment end points and the line's fatness (radius).
    struct LineTestEntry
    {
        rw::math::vpu::Vector3 start;
        rw::math::vpu::Vector3 end;
        float fatness;

        LineTestEntry(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, float fatness)
            : start(start)
            , end(end)
            , fatness(fatness)
        {
        }
    };

    typedef eastl::fixed_vector<LineTestBatch::LineTestEntry,100,0,eastl::allocator> TestsVector;
    typedef eastl::fixed_vector<rw::collision::VolumeLineSegIntersectResult,100,0,eastl::allocator> ResultsVector;
    typedef eastl::fixed_vector<bool,100,0,eastl::allocator> ValidityVector;
    typedef eastl::fixed_vector<unsigned int,100,0,eastl::allocator> SurfaceIDVector;
    enum State
    {
        UNDEFINED = 0,
        ADDING_TO_BATCH = 1,
        ADDING_TO_SUBBATCH = 2,
        WAITING_FOR_SYNC = 3,
        READING_RESULTS = 4,
    };

    static const unsigned int MAXSUBBATCHES = 10;
    static const unsigned int MAX_LINE_TESTS = 100;
private:
    eastl::fixed_vector<LineTestBatch::LineTestEntry,100,0,eastl::allocator> mTests;
    eastl::fixed_vector<rw::collision::VolumeLineSegIntersectResult,100,0,eastl::allocator> mResults;
    eastl::fixed_vector<bool,100,0,eastl::allocator> mResultsValid;
    eastl::fixed_vector<unsigned int,100,0,eastl::allocator> mResultsSurfaceID;
    World *mWorld;
    bool mIsSynced;
    rw::collision::VolumeLineQuery *mLineQuery;
    rw::Resource mLineQueryResource;
    unsigned int mNumSubBatches;
    unsigned int mSubBatchIndices[11];
    LineTestBatch::State mState;

public:
    LineTestBatch();

    ~LineTestBatch();

    void BeginBatch();

    void EndBatch(Island *island);

    void BeginSubBatch();

    void EndSubBatch();

    bool AddTest(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, float fatness);

    void Sync();

    void SetWorld(World *world)
    {
        mWorld = world;
    }

    const rw::collision::VolumeLineSegIntersectResult *GetResult(unsigned int index) const;

    unsigned int GetResultSurfaceID(unsigned int index) const;
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_LINETESTBATCH_H
