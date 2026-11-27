// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Predictor: queued trajectory predictions, swept as chains of fat line tests against the static
/// world (each query's bounding box first culls the world volumes); results go to futures.
#include "physicsprediction.h"

#include "physicsworld.h"
#include "debug/debugoverlay.h"
#include "EASTL/internal/smart_ptr.h"
#include "job/jobmanager.h"
#include "job_manager/job_scheduler.h"
#include "job_util/batch.h"
#include "job_util/parallel_for_each.h"
#include "physics/physicsisland.h"
#include "rw/collision/volumelinequery.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"

#include <math.h>

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > TheJobManager;

/**
  \brief Allocates the line query (128 volumes, 128 results) and readies the bounding box job.
*/
// 0x82D3DD18
#line 28
Predictor::Implementation::Implementation(World &world)
    : mPhysicsWorld(world)
    , mVolLineQuery(NULL)
    , mBBoxEntryPoint(_BuildBBox_Job)
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    const rw::ResourceDescriptor desc = rw::collision::VolumeLineQuery::GetResourceDescriptor(128, 128);
    mVolLineQueryResource = allocator.Allocate(desc);
    mVolLineQuery = rw::collision::VolumeLineQuery::Initialize(mVolLineQueryResource, 128, 128);
    mBBoxResults.reserve(128);
    mBBoxEntryPoint.SetAffinity(EA::Jobs::JOB_AFFINITY_0);
    mBBoxEntryPoint.SetName("Predictor_BuildBBoxes");
}

// 0x82D2F010
Predictor::Implementation::~Implementation()
{
    TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Free(mVolLineQueryResource);
}

// 0x82D1F3E0
Predictor::Implementation::tInternalQuery::tInternalQuery(tTrajectory _traj, future<PredictionResults,1> *_predout)
    : mTrajectory(_traj)
    , mRadius(_predout->_GetResult().mRadius)
    , mOutput(_predout)
{
}

/**
  \brief Job entry: builds the bounding boxes of one batch of queries.
*/
// 0x82D2F0D0
#line 111
void Predictor::Implementation::_BuildBBox_Job(unsigned int BatchDescriptorEA, unsigned int JobIndex, unsigned int param2, unsigned int param3)
{
    char buffer[0xA000];
    EA::Jobs::Batch batch(BatchDescriptorEA, JobIndex, buffer, sizeof(buffer));
    for (batch.First(); !batch.Done(); batch.Next())
    {
        tInternalQuery *queries = batch.GetArray<tInternalQuery>(0);
        const int numQueries = batch.GetNumElements();
        for (int queryIndex = 0; queryIndex < numQueries; ++queryIndex)
        {
            _BuildBBox(queries[queryIndex]);
        }
    }
}

/**
  \brief The box around a query's trajectory: start, apex and end, grown by the query's radius.
*/
// 0x82D2A850
void Predictor::Implementation::_BuildBBox(Predictor::Implementation::tInternalQuery &inout)
{
    const tTrajectory &trajectory = inout.mTrajectory;
    const rw::math::vpu::Vector3 p0 = trajectory.Get_p0();
    float timeAtApex;
    const rw::math::vpu::Vector3 pA = trajectory.GetHeighestPosition(timeAtApex);
    const rw::math::vpu::Vector3 pEnd = trajectory.GetPositionAtT(trajectory.Get_T());

    inout.mAABBox.m_min = rw::math::vpu::Min(rw::math::vpu::Min(p0, pA), pEnd);
    inout.mAABBox.m_max = rw::math::vpu::Max(rw::math::vpu::Max(p0, pA), pEnd);
    // Scale returns the scaled box, which is dropped: the box is never grown (binary bug, kept).
    inout.mAABBox.Scale(rw::math::vpu::VecFloat(0.01f) + inout.mRadius);
}

// 0x82D3DEC8
#line 151
Predictor::Predictor(World &world)
{
    pimpl = new (kMemCategory_Physics, "Predictor", 1) Implementation(world);
}

// 0x82D37298
#line 157
Predictor::~Predictor()
{
    delete pimpl;
}

/**
  \brief Sweeps a query along its trajectory: chords no shorter than the start error are tested as
         fat lines against the world volumes the query's box overlaps; the first hit becomes the
         result's collision.
  \note    The step grows from the time step of the start error to that of the end error.
*/
// 0x82D43008
#line 170
void Predictor::Implementation::CollideWithStaticGeometry(Predictor::Implementation::tInternalQuery &query)
{
    PROFILE_SCOPE(Predictor_CollideWithStaticGeometry);
    PredictionResults &results = query.mOutput->_GetResult();
    results.mCollisionInfo.mCollisionT = -1.0f;
    results.mCollisionInfo.mCollisionPos = rw::math::vpu::GetVector3_Zero();
    results.mCollisionInfo.mCollisionNormal = rw::math::vpu::GetVector3_Zero();
    results.mCollisionInfo.mCollisionFrame = -1;
    results.mCollisionInfo.mSurfaceID = 0;

    mBBoxResults.clear();
    mPhysicsWorld.GetVisualIsland().BBoxWorldTestOctree(mBBoxResults, query.mAABBox, false);
    if (!mBBoxResults.empty())
    {
        const tTrajectory &trajectory = results.mTrajectory;
        rw::math::vpu::VecFloat dTStart = trajectory.Get_T();
        rw::math::vpu::VecFloat dTEnd = trajectory.Get_T();
        if (rw::math::vpu::VecFloat(0.0f) > trajectory.Get_G().GetY())
        {
            dTStart = trajectory.Get_dTWithErrorR(results.mMaxErrorStart * results.mRadius);
            dTEnd = trajectory.Get_dTWithErrorR(results.mMaxErrorEnd * results.mRadius);
        }

        // Chords shorter than the start error are not worth a line test: they are joined to the next.
        const rw::math::vpu::VecFloat minChordLengthSq(results.mRadius * results.mRadius * results.mMaxErrorStart * results.mMaxErrorStart);
        const rw::math::vpu::VecFloat duration = trajectory.Get_T();
        rw::math::vpu::VecFloat t(0.0f);
        rw::math::vpu::Vector3 lineStart = trajectory.GetPositionAtT(t);
        rw::math::vpu::Vector3 lineEnd = trajectory.GetPositionAtT(t + dTStart);
        while (duration > t)
        {
            if (rw::math::vpu::MagnitudeSquared(lineEnd - lineStart) > minChordLengthSq)
            {
                rw::collision::VolumeLineSegIntersectResult *hit;
                {
#line 220
                    PROFILE_SCOPE(Predictor_LineCollisionTest);
                    mVolLineQuery->InitQuery(&mBBoxResults[0], NULL, mBBoxResults.size(), lineStart, lineEnd, results.mRadius);
                    hit = mVolLineQuery->GetNearestIntersection();
                }

                if (hit != NULL && !rw::math::vpu::IsAnyNaN(hit->position))
                {
                    tTimeOfCollision colinfo;
                    CalculateActualTimeOfCollision(results, hit->position, t, colinfo);
#line 233
                    XCORE_ASSERT_MSG(colinfo.Collision_Time >= 0.0f && trajectory.Get_T() >= colinfo.Collision_Time, "Bad Time coming out of CalculateActualTimeOfCollision = %f", (float)colinfo.Collision_Time);
                    XCORE_ASSERT_MSG(colinfo.Collision_Frame >= 0 && colinfo.Collision_Frame <= rw::math::vpu::IntCeil(trajectory.Get_T() * (1.0f / kUpdateTime)), "Bad Frame coming out of CalculateActualTimeOfCollision = %d", colinfo.Collision_Frame);
                    results.mCollisionInfo.mCollisionT = colinfo.Collision_Time;
                    results.mCollisionInfo.mCollisionPos = hit->position;
                    results.mCollisionInfo.mCollisionNormal = hit->normal;
                    results.mCollisionInfo.mCollisionFrame = colinfo.Collision_Frame;
                    results.mCollisionInfo.mSurfaceID = hit->vRef.volume->GetSurface();
                    break;
                }
                lineStart = lineEnd;
            }

            // Blend the step from the start error's to the end error's as t runs to the end.
            const rw::math::vpu::VecFloat fraction = t / duration;
            const rw::math::vpu::VecFloat dT = fraction * dTEnd + (rw::math::vpu::VecFloat(1.0f) - fraction) * dTStart;
            t += dT;
            lineEnd = trajectory.GetPositionAtT(t + dT);
        }
    }

    if (results.mDrawTrue)
    {
        DrawTrajectory(results);
    }
}

/**
  \brief Finds when a trajectory reaches a collision point.
  \param results             The prediction (its trajectory).
  \param colPoint            Where the line test hit.
  \param t_before_collision  The start of the chord that hit.
  \param output              The time and frame of the collision.
  \note    Without gravity the time is distance over speed; with it, the frame closest to the point,
           searched forward from t_before_collision.
*/
// 0x82D2F298
#line 270
void Predictor::Implementation::CalculateActualTimeOfCollision(PredictionResults &results, const rw::math::vpu::Vector3 &colPoint, rw::math::vpu::VecFloat t_before_collision, Predictor::Implementation::tTimeOfCollision &output)
{
    PROFILE_SCOPE(Predictor_CalculateActualTimeOfCollision);
    const tTrajectory &trajectory = results.mTrajectory;
    if (rw::math::vpu::Abs(trajectory.Get_G().GetY() / rw::math::vpu::VecFloat(2.0f)) <= rw::math::vpu::VecFloat(0.0001f))
    {
        // A straight line.
        const rw::math::vpu::VecFloat distance = rw::math::vpu::Magnitude(colPoint - trajectory.Get_p0());
        if (rw::math::vpu::IsZero(distance, rw::math::vpu::VecFloat(0.0001f)))
        {
            output.Collision_Frame = 0;
            output.Collision_Time = 0.0f;
        }
        else
        {
            const rw::math::vpu::VecFloat speed = rw::math::vpu::Magnitude(trajectory.Get_v0());
            if (rw::math::vpu::IsZero(speed, rw::math::vpu::VecFloat(0.0001f)))
            {
                output.Collision_Frame = 0;
                output.Collision_Time = 0.0f;
            }
            else
            {
                const rw::math::vpu::VecFloat time = distance / speed;
                // The frame is the time in seconds rounded down, and the time is scaled by a
                // frame's length: seconds taken for frames (binary bug, kept).
                output.Collision_Frame = rw::math::vpu::IntFloor(time);
                output.Collision_Time = time * rw::math::vpu::VecFloat(kUpdateTime);
            }
        }
    }
    else
    {
        // Step a frame at a time until the distance to the point starts growing again.
        rw::math::vpu::VecFloat t = t_before_collision;
        bool found = false;
        const rw::math::vpu::VecFloat duration = trajectory.Get_T();
        const rw::math::vpu::VecFloat frameTime(kUpdateTime);
        rw::math::vpu::VecFloat closestDistanceSq(rw::math::MAX_FLOAT);
        for (; duration >= t; t += frameTime)
        {
            const rw::math::vpu::VecFloat distanceSq = rw::math::vpu::MagnitudeSquared(colPoint - trajectory.GetPositionAtT(t));
            if (closestDistanceSq >= distanceSq)
            {
                closestDistanceSq = distanceSq;
            }
            else if (distanceSq > closestDistanceSq)
            {
                found = true;
                t -= frameTime;
                break;
            }
        }

        if (found)
        {
            output.Collision_Frame = rw::math::vpu::IntCeil(t / frameTime);
            output.Collision_Time = t;
        }
        else
        {
            output.Collision_Frame = rw::math::vpu::IntCeil(duration / frameTime);
            output.Collision_Time = duration;
        }
    }
}

// 0x82D444E8
#line 344
void Predictor::Update()
{
    pimpl->DoPrediction();
}

/**
  \brief Queues a prediction whose trajectory is already in the result.
  \param g  Not read (the callers pass the start position or an unset vector).
  \return   Whether the query fit in the queue.
*/
// 0x82D3DF60
#line 350
bool Predictor::Implementation::PostSetTrajectory_AddQuery(future<PredictionResults,1> &results, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &g, float r, float maxerror_start, float maxerror_end, float t, bool drawFlag)
{
    XCORE_ASSERT_MSG(!rw::math::vpu::IsAnyNaN(p0), "Bad p0 input : (%0.3f, %0.3f, %0.3f)\n", (float)p0.GetX(), (float)p0.GetY(), (float)p0.GetZ());
    XCORE_ASSERT_MSG(!rw::math::vpu::IsAnyNaN(v0), "Bad v0 input : (%0.3f, %0.3f, %0.3f)\n", (float)v0.GetX(), (float)v0.GetY(), (float)v0.GetZ());
    PredictionResults &prediction = results._GetResult();
    prediction.mRadius = r;
    prediction.mMaxErrorStart = maxerror_start;
    prediction.mMaxErrorEnd = maxerror_end;
    prediction.mDrawTrue = drawFlag;
    results.SetReady(false);

    const tQueries::size_type queryCount = mPredictionQueries.size();
    mPredictionQueries.push_back(tInternalQuery(prediction.mTrajectory, &results));
    return mPredictionQueries.size() != queryCount;
}

// 0x82D3E1F0
#line 370
bool Predictor::Implementation::AddQuery(future<PredictionResults,1> &results, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &g, float r, float maxerror_start, float maxerror_end, float t, bool drawFlag)
{
    results._GetResult().mTrajectory.InitializeTrajectory(p0, v0, g, t);
    return PostSetTrajectory_AddQuery(results, p0, v0, g, r, maxerror_start, maxerror_end, t, drawFlag);
}

// 0x82D3E278
#line 377
bool Predictor::Implementation::AddQuery(future<PredictionResults,1> &results, const tTrajectory &InTrajectory, float r, float maxerror_start, float maxerror_end, float t, bool drawFlag)
{
    results._GetResult().mTrajectory.InitializeTrajectory(InTrajectory.Get_p0(), InTrajectory.Get_v0(), InTrajectory.Get_G(), t);
    return PostSetTrajectory_AddQuery(results, InTrajectory.Get_p0(), InTrajectory.Get_v0(), InTrajectory.Get_p0(), r, maxerror_start, maxerror_end, t, drawFlag);
}

// 0x82D3E320
#line 384
bool Predictor::Implementation::SetupFakeBodyPrediction(future<PredictionResults,1> &results, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, float r, float t, bool drawFlag, float maxerror_start, float maxerror_end)
{
    results._GetResult().mTrajectory.InitializeTrajectory(p0, v0, mPhysicsWorld.GetGravity(), t);
    return PostSetTrajectory_AddQuery(results, p0, v0, rw::math::vpu::Vector3(), r, maxerror_start, maxerror_end, t, drawFlag);
}

// 0x82D3E3B8
#line 391
bool Predictor::SetupFakeBodyPrediction(future<PredictionResults,1> &results, const tTrajectory &InTrajectory, float r, float t, bool drawFlag, float maxerror_start, float maxerror_end)
{
    // maxerror_start is passed for the end error too (binary bug, kept).
    return pimpl->AddQuery(results, InTrajectory, r, maxerror_start, maxerror_start, t, drawFlag);
}

// 0x82D3E470
#line 395
bool Predictor::SetupFakeBodyPrediction(future<PredictionResults,1> &results, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, float r, float t, bool drawFlag, float maxerror_start, float maxerror_end)
{
    // maxerror_start is passed for the end error too (binary bug, kept).
    return pimpl->SetupFakeBodyPrediction(results, p0, v0, r, t, drawFlag, maxerror_start, maxerror_start);
}

/**
  \brief Queues a straight (no gravity) prediction.
*/
// 0x82D3E500
#line 400
bool Predictor::SetupLookAroundPrediction(future<PredictionResults,1> &results, const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, float r, float t, bool drawFlag, float maxerror_start, float maxerror_end)
{
    results._GetResult().mTrajectory.InitializeTrajectory(p0, v0, rw::math::vpu::GetVector3_Zero(), t);
    // maxerror_start is passed for the end error too (binary bug, kept).
    return pimpl->PostSetTrajectory_AddQuery(results, p0, v0, rw::math::vpu::Vector3(), r, maxerror_start, maxerror_start, t, drawFlag);
}

/**
  \brief Runs every queued query (bounding boxes first) and marks its future ready.
*/
// 0x82D43748
#line 407
void Predictor::Implementation::DoPrediction()
{
    if (!mPredictionQueries.empty())
    {
#line 411
        PROFILE_FUNCTION();
        Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Default);
        _BuildBBoxes();
        for (tQueries::iterator it = mPredictionQueries.begin(), itEnd = mPredictionQueries.end(); it != itEnd; ++it)
        {
            if (it->mOutput->IsReady())
            {
#line 440
                XCORE_PRINT("Physics", "There is a finished query in the query structure!");
            }
            else
            {
                CollideWithStaticGeometry(*it);
                it->mOutput->SetReady(true);
            }
        }
        mPredictionQueries.clear();
    }
}

#line 449
static cVarBoolRef kbUseJobsToCalcBBoxes("Physics_Jobs", "kbUseJobsToCalcBBoxes", "Use Jobs to Calc BBoxes", false, NULL);
static cVarBoolRef kbUseParallelJobsToCalcBBoxes("Physics_Jobs", "kbUseParallelJobsToCalcBBoxes", "Use Parallel Jobs", false, NULL);
static cVarIntRef kiNumParallelJobsToUse("Physics_Jobs", "kiNumParallelJobsToUse", "Num Parallel Jobs", 4, 1, 6, NULL);

/**
  \brief Builds the bounding box of every queued query: inline, or in jobs when the console
         variables ask for them.
*/
// 0x82D2F7B8
#line 457
void Predictor::Implementation::_BuildBBoxes()
{
    PROFILE_SCOPE(_BuildBBoxes);
    if (!kbUseJobsToCalcBBoxes)
    {
        for (tQueries::iterator it = mPredictionQueries.begin(), itEnd = mPredictionQueries.end(); it != itEnd; ++it)
        {
            _BuildBBox(*it);
        }
    }
    else
    {
        EA::Jobs::BatchDesc bd(mPredictionQueries.size());
        bd.SetArray<tInternalQuery>(0, &mPredictionQueries[0], &mPredictionQueries[0]);
        if (kbUseParallelJobsToCalcBBoxes)
        {
            EA::Jobs::ParallelForEach pfe(TheJobManager::Get().GetJobScheduler(), mBBoxEntryPoint, bd, kiNumParallelJobsToUse, EA::Jobs::BATCH_DIVISION_DYNAMIC);
            pfe.Run();
            pfe.WaitOn(NULL, NULL, -1);
        }
        else
        {
            EA::Jobs::ParallelForEach sfe(TheJobManager::Get().GetJobScheduler(), mBBoxEntryPoint, bd, 1, EA::Jobs::BATCH_DIVISION_EVEN);
            sfe.Run();
            sfe.WaitOn(NULL, NULL, -1);
        }
    }
}

/**
  \brief Draws a prediction: the swept chords in white, a red sphere where it ends (at the collision
         or the trajectory's end) and a blue one at the collision point.
*/
// 0x82D2A9A0
#line 494
void Predictor::Implementation::DrawTrajectory(PredictionResults &results)
{
    const tTrajectory &trajectory = results.mTrajectory;
    const float collisionTime = results.TimeToCollision();
    const float t_max = (collisionTime < 0.0f || collisionTime >= (float)trajectory.Get_T()) ? (float)trajectory.Get_T() : collisionTime;

    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    rw::math::vpu::VecFloat dTStart = trajectory.Get_T();
    rw::math::vpu::VecFloat dTEnd = trajectory.Get_T();
    if (rw::math::vpu::VecFloat(0.0f) > trajectory.Get_G().GetY())
    {
        dTStart = trajectory.Get_dTWithErrorR(results.mMaxErrorStart * results.mRadius);
        dTEnd = trajectory.Get_dTWithErrorR(results.mMaxErrorEnd * results.mRadius);
    }

    const rw::math::vpu::VecFloat duration = trajectory.Get_T();
    rw::math::vpu::VecFloat t(0.0f);
    rw::math::vpu::Vector3 p1 = trajectory.GetPositionAtT(t);
    rw::math::vpu::Vector3 p2 = trajectory.GetPositionAtT(t + dTStart);
    overlay.DrawSphere(trajectory.GetPositionAtT(t_max), results.mRadius, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
    overlay.DrawSphere(results.mCollisionInfo.mCollisionPos, results.mRadius * 0.9f, xcore::tRGBA::kBlue, xcore::tRGBA::kTransparent, 1);
    while (duration > t)
    {
        overlay.DrawLine3D(p1, p2, 1, xcore::tRGBA::kWhite, 10);
        p1 = p2;
        const rw::math::vpu::VecFloat fraction = t / duration;
        const rw::math::vpu::VecFloat dT = fraction * dTEnd + (rw::math::vpu::VecFloat(1.0f) - fraction) * dTStart;
        t += dT;
        p2 = trajectory.GetPositionAtT(t + dT);
    }
}

} // namespace Physics
} // namespace Sk8
