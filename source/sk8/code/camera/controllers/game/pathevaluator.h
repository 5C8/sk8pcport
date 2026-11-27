// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera path evaluator: predicts collisions along the subject's path.

#ifndef CAMERA_CONTROLLERS_GAME_PATHEVALUATOR_H
#define CAMERA_CONTROLLERS_GAME_PATHEVALUATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "shotparameterdefinitions.h"
#include "physics/physicsprediction.h"

namespace Sk8 {
namespace Camera {

/// Input of the camera path evaluator (PathEvaluator::SetInput): subject position, velocity and
/// radius, in-air flag and lookahead time.
struct PathEvaluatorInput
{
    rw::math::vpu::Vector3 mPos;
    rw::math::vpu::Vector3 mVelocity;
    bool mIsInAir;
    float mRadius;
    bool mDebug;
    float mLookaheadTime;
};

} // namespace Camera
} // namespace Sk8

namespace Sk8 {
namespace Camera {

/// Something moving the camera path must avoid: a sphere (position, velocity, radius) such as a
/// pedestrian or a vehicle.
class Obstacle
{
    rw::math::vpu::Vector3 mPos;
    rw::math::vpu::Vector3 mVelocity;
    float mRadius;

public:
    // 0x82969640
    Obstacle(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &velocity, float radius)
        : mPos(pos), mVelocity(velocity), mRadius(radius) {}

    // 0x82969668
    rw::math::vpu::Vector3 GetPos() const { return mPos; }
    // 0x82969678
    rw::math::vpu::Vector3 GetVelocity() const { return mVelocity; }
    // 0x82969690
    float GetRadius() const { return mRadius; }
};

/// Predicts whether the camera subject's path is about to collide: a static query against the world
/// (physics prediction) and a dynamic one against nearby pedestrians and vehicles; the output is
/// the time of the first collision.
class PathEvaluator
{
public:
    /// State of an asynchronous query.
    enum QueryState
    {
        QS_NONE = 0,
        QS_WAITING = 1,
    };

private:
    eastl::fixed_vector<Obstacle,100,0,eastl::allocator> mObstacles;
    future<Sk8::Physics::PredictionResults,1> mStaticQuery;
    PathEvaluator::QueryState mStaticQueryState;
    future<Sk8::Physics::PredictionResults,1> mDynamicQuery;
    PathEvaluator::QueryState mDynamicQueryState;
    PathEvaluatorInput mInput;
    PathEvaluatorOutput mOutput;
    bool mWasInAir;

public:
    PathEvaluator();

    // 0x82979000
    void SetInput(const PathEvaluatorInput &input) { mInput = input; }
    // 0x829696A0
    PathEvaluatorOutput GetOutput() const { return mOutput; }

    void Update(const float dT);

private:
    void UpdateStaticEvaluator(const float dT);

    void UpdateDynamicEvaluator(const float dT);

    void AddPedestrianObstacles(eastl::fixed_vector<Obstacle,100,0,eastl::allocator> &obstacles);

    void AddVehicleObstacles(eastl::fixed_vector<Obstacle,100,0,eastl::allocator> &obstacles);

    bool AddObstacle(eastl::fixed_vector<Obstacle,100,0,eastl::allocator> &obstacles, const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &velocity, float radius);

    float GetCollisionTime(eastl::fixed_vector<Obstacle,100,0,eastl::allocator> &obstacles);

    bool IsInputValid() const;

    bool SphereTest(const rw::math::vpu::Vector3 &posA, const rw::math::vpu::Vector3 &velA, float radiusA, const rw::math::vpu::Vector3 &posB, const rw::math::vpu::Vector3 &velB, float radiusB, float &collTime);
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_PATHEVALUATOR_H
