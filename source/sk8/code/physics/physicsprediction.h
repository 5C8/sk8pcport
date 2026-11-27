// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Physics prediction: trajectory collision queries against the static world and their results.

#ifndef PHYSICS_PHYSICSPREDICTION_H
#define PHYSICS_PHYSICSPREDICTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "interfaces/irenderobject.h"
#include "physics/physdata.h"
#include "scaffold/core/math/angle.h"
#include "util/future.h"
#include "job_manager/entry_point.h"
#include "rw/collision/volumelinequery.h"

namespace Sk8 {
namespace Physics {

/// Collision found by the physics prediction: position, normal, time along the prediction, frame
/// and surface id.
struct tCollisionData
{
    rw::math::vpu::Vector3 mCollisionPos;
    rw::math::vpu::Vector3 mCollisionNormal;
    rw::math::vpu::VecFloat mCollisionT;
    int mCollisionFrame;
    unsigned int mSurfaceID;
};

} // namespace Physics
} // namespace Sk8

namespace Sk8 {
namespace Physics {

class World;

} // namespace Physics
} // namespace Sk8

namespace rw {
namespace collision {

class Volume;

} // namespace collision
} // namespace rw

namespace Sk8 {
namespace Physics {

/// What a physics prediction query found: the first collision along the trajectory (if any), the
/// trajectory and radius swept, the allowed position errors at its start and end, and whether to
/// draw it.
struct PredictionResults
{
    tCollisionData mCollisionInfo;
    tTrajectory mTrajectory;
    float mRadius;
    float mMaxErrorStart;
    float mMaxErrorEnd;
    bool mDrawTrue;

    // (#line: the members sit on the lines of the original header, where TimeToCollision's assert
    // reports them.)

    /// The time of the collision along the trajectory (seconds; negative when none was found).
    // 0x82969590
#line 100
    float TimeToCollision() const
    {
        const float collisionTime = mCollisionInfo.mCollisionT;
        XCORE_ASSERT_MSG(rw::math::vpu::Abs(collisionTime) < 100.0f, "Bad collision Time %0.5f", collisionTime);
        return collisionTime;
    }

    /// Whether the query found a collision (its time is not negative).
    // 0x82DBF208
#line 108
    bool CollisionFound() const
    {
        return mCollisionInfo.mCollisionT >= 0.0f ? true : false;
    }

    // 0x82DBDFD8
#line 117
    int CollisionIndex() const
    {
        return mCollisionInfo.mCollisionFrame;
    }

    /// Sets the physics frame of the collision; its time is that many update steps.
    // 0x82DD1648
#line 125
    void SetCollisionIndex(int newindex)
    {
        mCollisionInfo.mCollisionFrame = newindex;
        mCollisionInfo.mCollisionT = rw::math::vpu::VecFloat((float)newindex) * rw::math::vpu::VecFloat(kUpdateTime);
    }

    /// Where the trajectory is at the time of the collision.
    // 0x82DBF270
#line 134
    rw::math::vpu::Vector3 GetCollisionPosition() const
    {
        return mTrajectory.GetPositionAtT(TimeToCollision());
    }

    /// The contact point of the collision, or the origin when none was found.
    // 0x82DD16A8
#line 142
    rw::math::vpu::Vector3 GetContactPosition() const
    {
        if (CollisionFound())
        {
            return mCollisionInfo.mCollisionPos;
        }
        return rw::math::vpu::GetVector3_Zero();
    }

    // 0x82DD1720
#line 157
    rw::math::vpu::Vector3 GetCollisionNormal() const
    {
        return mCollisionInfo.mCollisionNormal;
    }

    // 0x82DCF9B8
#line 162
    unsigned int GetCollisionSurfaceID() const
    {
        return mCollisionInfo.mSurfaceID;
    }

    // 0x82DD1738
#line 170
    void SetCollisionNormal(const rw::math::vpu::Vector3 &normal)
    {
        mCollisionInfo.mCollisionNormal = normal;
    }

    // 0x82D050B0
#line 175
    float GetTrajectoryRadius() const
    {
        return mRadius;
    }

    // 0x82DBDFE8
#line 180
    const tTrajectory &GetTrajectory() const
    {
        return mTrajectory;
    }

    // 0x82D050C0
#line 184
    tTrajectory &GetTrajectory()
    {
        return mTrajectory;
    }
};

/// The physics prediction service: queues trajectory queries (look-around and fake-body
/// predictions), builds their bounding boxes in a job and collides them with the static world,
/// filling each query's future<PredictionResults,1>.
class Predictor
{
public:
    class Implementation
    {
        typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> tbbox;
        // Predictor::SetupLookAroundPrediction queues through the private PostSetTrajectory_AddQuery.
        friend class Predictor;
    public:
        struct tInternalQuery
        {
            typedef future<PredictionResults,1> tPredictionOutput;
            tTrajectory mTrajectory;
            AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> mAABBox;
            float mRadius;
            future<PredictionResults,1> *mOutput;

            tInternalQuery(tTrajectory _traj, future<PredictionResults,1> *_predout);
        };

        typedef eastl::fixed_vector<Predictor::Implementation::tInternalQuery,160,0,eastl::allocator> tQueries;
        typedef eastl::vector<rw::collision::Volume const *,eastl::allocator> tBboxToWorldResults;
        struct tTimeOfCollision
        {
            rw::math::vpu::VecFloat Collision_Time;
            int Collision_Frame;
        };

    private:
        World &mPhysicsWorld;
        rw::collision::VolumeLineQuery *mVolLineQuery;
        rw::Resource mVolLineQueryResource;
        eastl::vector<rw::collision::Volume const *,eastl::allocator> mBBoxResults;
        eastl::fixed_vector<Predictor::Implementation::tInternalQuery,160,0,eastl::allocator> mPredictionQueries;
        EA::Jobs::EntryPoint mBBoxEntryPoint;

    public:
        Implementation(World &world);

        ~Implementation();

        bool AddQuery(future<PredictionResults,1> &results, const tTrajectory &InTrajectory, float r, float maxerror_start, float maxerror_end, float t, bool drawFlag);

        bool AddQuery(future<PredictionResults,1> &results, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &g, float r, float maxerror_start, float maxerror_end, float t, bool drawFlag);

        bool SetupFakeBodyPrediction(future<PredictionResults,1> &results, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, float r, float t, bool drawFlag, float maxerror_start, float maxerror_end);

        void DoPrediction();

    private:
        bool PostSetTrajectory_AddQuery(future<PredictionResults,1> &results, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &g, float r, float maxerror_start, float maxerror_end, float t, bool drawFlag);

        void BuildBodyTrajectory(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, float, float);

        void CollideWithStaticGeometry(Predictor::Implementation::tInternalQuery &query);

        void CalculateActualTimeOfCollision(PredictionResults &results, const rw::math::vpu::Vector3 &colPoint, rw::math::vpu::VecFloat t_before_collision, Predictor::Implementation::tTimeOfCollision &output);

        void DrawTrajectory(PredictionResults &results);

        static void _BuildBBox_Job(unsigned int BatchDescriptorEA, unsigned int JobIndex, unsigned int param2, unsigned int param3);

        static void _BuildBBox(Predictor::Implementation::tInternalQuery &inout);

        void _BuildBBoxes();
    };

private:
    Predictor::Implementation *pimpl;

public:
    Predictor(World &world);

    ~Predictor();

    void Update();

    bool SetupLookAroundPrediction(future<PredictionResults,1> &results, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, float r, float t, bool drawFlag, float maxerror_start, float maxerror_end);

    bool SetupFakeBodyPrediction(future<PredictionResults,1> &results, const tTrajectory &InTrajectory, float r, float t, bool drawFlag, float maxerror_start, float maxerror_end);

    bool SetupFakeBodyPrediction(future<PredictionResults,1> &results, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, float r, float t, bool drawFlag, float maxerror_start, float maxerror_end);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_PHYSICSPREDICTION_H
