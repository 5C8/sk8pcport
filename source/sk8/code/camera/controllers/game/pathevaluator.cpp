// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera path evaluator: predicts when the subject's path collides, statically (a physics prediction against the
/// world) and dynamically (swept spheres against nearby pedestrians and vehicles).

#include "pathevaluator.h"

#include "debug/debugoverlay.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/livingworldmanager.h"
#include "physics/physicsworld.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

static cVarBoolRef kbPedestrianAvoidance("Camera_Avoidance", "kbPedestrianAvoidance", "Pedestrian avoidance", true, NULL);
static cVarBoolRef kbVehicleAvoidance("Camera_Avoidance", "kbVehicleAvoidance", "Vehicle avoidance", true, NULL);
static cVarBoolRef kbShowDynamicAvoidance("Camera_Debug", "kbShowDynamicAvoidance", "Show dynamic avoidance", false, NULL);

namespace Sk8 {
namespace Camera {

// Defined (static) in CameraManager.cpp, which the camera_lib unity build includes before this file: debug drawing
// is skipped while the camera updates in jobs.
extern cVarBoolRef kbEnableMultithreadedCamera;

/**
  \brief An evaluator with no query running and no valid output.
*/
// 0x829A1F70
PathEvaluator::PathEvaluator()
: mStaticQueryState(QS_NONE)
, mDynamicQueryState(QS_NONE)
, mWasInAir(false)
{
    mOutput.mCollisionTime = rw::math::fpu::MAX_FLOAT;
    mOutput.mValid = false;
}

/**
  \brief Updates the output collision time from both evaluators.
  \param dT  The frame time.
*/
// 0x829AB748
void PathEvaluator::Update(const float dT)
{
    mOutput.mCollisionTime = rw::math::fpu::MAX_FLOAT;
    UpdateStaticEvaluator(dT);
    UpdateDynamicEvaluator(dT);
}

// 0x82969710
bool PathEvaluator::IsInputValid() const
{
    return true;
}

/**
  \brief Runs the static query: starts a physics prediction of the subject (a fake body in the air, a look-around
         prediction on the ground) and, once its result is ready, takes its time to collision.
  \param dT  The frame time (unused).
*/
// 0x8298F630
void PathEvaluator::UpdateStaticEvaluator(const float dT)
{
    Sk8::Physics::Predictor &predictor = TheSimulation::Get().GetPhysicsWorld().GetPredictor();

    switch (mStaticQueryState)
    {
    case QS_NONE:
        if (mInput.mIsInAir)
        {
            predictor.SetupFakeBodyPrediction(mStaticQuery, mInput.mPos, mInput.mVelocity, mInput.mRadius, mInput.mLookaheadTime, mInput.mDebug, 1.0f, 1.0f);
        }
        else
        {
            predictor.SetupLookAroundPrediction(mStaticQuery, mInput.mPos, mInput.mVelocity, mInput.mRadius, mInput.mLookaheadTime, mInput.mDebug, 1.0f, 1.0f);
        }
        mWasInAir = mInput.mIsInAir;
        mStaticQueryState = QS_WAITING;
        break;

    case QS_WAITING:
        if (mStaticQuery.IsReady())
        {
            // A negative time means no collision.
            float t_of_collision = mStaticQuery.GetResult().TimeToCollision();
            const float &collisionTime = (t_of_collision < 0.0f) ? rw::math::fpu::MAX_FLOAT : t_of_collision;
            mOutput.mWasInAir = mWasInAir;
            mOutput.mValid = true;
            mStaticQueryState = QS_NONE;
            mOutput.mCollisionTime = rw::math::fpu::Min(mOutput.mCollisionTime, collisionTime);
        }
        break;
    }
}

/**
  \brief Runs the dynamic query: gathers the nearby pedestrians and vehicles as obstacles and takes the first
         collision within the lookahead time.
  \param dT  The frame time (unused).
*/
// 0x829A9068
void PathEvaluator::UpdateDynamicEvaluator(const float dT)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    mObstacles.clear();
    if (kbPedestrianAvoidance)
    {
        AddPedestrianObstacles(mObstacles);
    }
    if (kbVehicleAvoidance)
    {
        AddVehicleObstacles(mObstacles);
    }

    const float collisionTime = GetCollisionTime(mObstacles);
    if (collisionTime < mInput.mLookaheadTime)
    {
        mOutput.mCollisionTime = rw::math::fpu::Min(mOutput.mCollisionTime, collisionTime);
        if (kbShowDynamicAvoidance)
        {
            if (!kbEnableMultithreadedCamera)
                overlay.DrawCapsule(mInput.mPos, mInput.mPos + mInput.mVelocity * collisionTime, mInput.mRadius, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawText2D(400, 80, xcore::tRGBA::kOrange, false, "%0.2fs", collisionTime);
        }
    }
    else if (kbShowDynamicAvoidance && !kbEnableMultithreadedCamera)
    {
        overlay.DrawCapsule(mInput.mPos, mInput.mPos + mInput.mVelocity * mInput.mLookaheadTime, mInput.mRadius, xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
    }
}

/**
  \brief Whether two moving spheres touch, and when: at once when they already overlap, else at their closest
         approach while they are closing in.
  \param posA      The position of sphere A.
  \param velA      The velocity of sphere A.
  \param radiusA   The radius of sphere A.
  \param posB      The position of sphere B.
  \param velB      The velocity of sphere B.
  \param radiusB   The radius of sphere B.
  \param collTime  Set to the time of the closest approach (0 when they overlap); only when they are closing in.
  \return          The spheres touch.
*/
// 0x82969720
bool PathEvaluator::SphereTest(const rw::math::vpu::Vector3 &posA, const rw::math::vpu::Vector3 &velA, float radiusA, const rw::math::vpu::Vector3 &posB, const rw::math::vpu::Vector3 &velB, float radiusB, float &collTime)
{
    const rw::math::vpu::Vector3 relativePos = posB - posA;
    const rw::math::vpu::Vector3 relativeVel = velB - velA;
    const float radiusSum = radiusA + radiusB;
    const float separation = rw::math::vpu::Dot(relativePos, relativePos) - radiusSum * radiusSum;
    if (separation < 0.0f)
    {
        collTime = 0.0f;
        return true;
    }

    const float closingSpeed = rw::math::vpu::Dot(relativePos, relativeVel);
    if (closingSpeed >= 0.0f)
    {
        return false;
    }

    // The time of the closest approach, and whether the spheres touch then.
    const float relativeSpeedSquared = rw::math::vpu::Dot(relativeVel, relativeVel);
    const float inverseSpeedSquared = -1.0f / relativeSpeedSquared;
    collTime = inverseSpeedSquared * closingSpeed;
    return collTime * closingSpeed + separation < 0.0f;
}

/**
  \brief Adds an obstacle, unless the list is full.
  \param obstacles  The obstacle list.
  \param pos        The obstacle position.
  \param velocity   The obstacle velocity.
  \param radius     The obstacle radius.
  \return           The obstacle was added.
*/
// 0x829A7210
bool PathEvaluator::AddObstacle(eastl::fixed_vector<Obstacle,100,0,eastl::allocator> &obstacles, const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &velocity, float radius)
{
    if (obstacles.size() == obstacles.capacity())
    {
        return false;
    }

    obstacles.push_back(Obstacle(pos, velocity, radius));
    return true;
}

/**
  \brief Adds the pedestrians within 10 m that are not moving away faster than the subject and not behind it: three
         spheres each, at the feet, 0.7 m and 1.4 m up.
  \param obstacles  The obstacle list.
*/
// 0x829A7330
void PathEvaluator::AddPedestrianObstacles(eastl::fixed_vector<Obstacle,100,0,eastl::allocator> &obstacles)
{
    const float kPedestrianRadius = 0.35f;

    unsigned int numEntities = 0;
    const rw::math::vpu::Vector2 point2D(mInput.mPos.GetX(), mInput.mPos.GetZ());
    Sk8::ILivingEntity *pedList[20];
    float pedDistanceList[20];
    TheSimulation::Get().GetLivingWorldManager().GetPedestriansWithinRange(point2D, 10.0f, 20, pedList, pedDistanceList, numEntities);

    for (unsigned int i = 0; i < numEntities; ++i)
    {
        if (rw::math::vpu::Dot(pedList[i]->GetVelocity() - mInput.mVelocity, mInput.mVelocity) > 0.0f)
        {
            continue;
        }
        if (rw::math::vpu::Dot(mInput.mVelocity, mInput.mPos - pedList[i]->GetPosition()) > 0.0f)
        {
            continue;
        }

        Sk8::ILivingEntity *pedestrian = pedList[i];
        if (!AddObstacle(obstacles, pedestrian->GetPosition(), pedestrian->GetVelocity(), kPedestrianRadius))
        {
            break;
        }
        const rw::math::vpu::Vector3 chestPos = pedList[i]->GetPosition() + rw::math::vpu::GetVector3_YAxis() * 0.7f;
        if (!AddObstacle(obstacles, chestPos, pedList[i]->GetVelocity(), kPedestrianRadius))
        {
            break;
        }
        const rw::math::vpu::Vector3 headPos = pedList[i]->GetPosition() + rw::math::vpu::GetVector3_YAxis() * 1.4f;
        if (!AddObstacle(obstacles, headPos, pedList[i]->GetVelocity(), kPedestrianRadius))
        {
            break;
        }
    }
}

/**
  \brief Adds the vehicles within 20 m that are not moving away faster than the subject and not behind it: two
         spheres each (half the vehicle's width), 1 m up, towards the front and the back.
  \param obstacles  The obstacle list.
*/
// 0x829A77A0
void PathEvaluator::AddVehicleObstacles(eastl::fixed_vector<Obstacle,100,0,eastl::allocator> &obstacles)
{
    unsigned int numEntities = 0;
    const rw::math::vpu::Vector2 point2D(mInput.mPos.GetX(), mInput.mPos.GetZ());
    Sk8::ILivingEntity *vehicleList[20];
    float vehicleDistanceList[20];
    TheSimulation::Get().GetLivingWorldManager().GetVehiclesWithinRange(point2D, 20.0f, 20, vehicleList, vehicleDistanceList, numEntities);

    for (unsigned int i = 0; i < numEntities; ++i)
    {
        if (rw::math::vpu::Dot(vehicleList[i]->GetVelocity() - mInput.mVelocity, mInput.mVelocity) > 0.0f)
        {
            continue;
        }
        if (rw::math::vpu::Dot(mInput.mVelocity, mInput.mPos - vehicleList[i]->GetPosition()) > 0.0f)
        {
            continue;
        }

        // The spheres sit 70% of the way from the centre to the front and the back.
        const rw::math::vpu::VecFloat halfLength = vehicleList[i]->GetLength() * 0.5f;
        const rw::math::vpu::Vector3 offset = vehicleList[i]->GetTransform().GetZ() * halfLength * 0.7f;
        const float radius = vehicleList[i]->GetWidth() * 0.5f;
        const rw::math::vpu::Vector3 frontPos = vehicleList[i]->GetPosition() + offset + rw::math::vpu::GetVector3_YAxis();
        if (!AddObstacle(obstacles, frontPos, vehicleList[i]->GetVelocity(), radius))
        {
            break;
        }
        const rw::math::vpu::Vector3 rearPos = vehicleList[i]->GetPosition() - offset + rw::math::vpu::GetVector3_YAxis();
        if (!AddObstacle(obstacles, rearPos, vehicleList[i]->GetVelocity(), radius))
        {
            break;
        }
    }
}

/**
  \brief The earliest time within the lookahead time at which the subject's sphere touches an obstacle.
  \param obstacles  The obstacle list.
  \return           The time, or MAX_FLOAT for none.
*/
// 0x8298F7C8
float PathEvaluator::GetCollisionTime(eastl::fixed_vector<Obstacle,100,0,eastl::allocator> &obstacles)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    float collisionTime = rw::math::fpu::MAX_FLOAT;
    xcore::tRGBA rgba;

    for (eastl::fixed_vector<Obstacle,100,0,eastl::allocator>::iterator it = obstacles.begin(); it != obstacles.end(); ++it)
    {
        float collTime;
        if (SphereTest(mInput.mPos, mInput.mVelocity, mInput.mRadius, it->GetPos(), it->GetVelocity(), it->GetRadius(), collTime))
        {
            rgba = xcore::tRGBA::kRed;
            if (collTime < mInput.mLookaheadTime && collTime < collisionTime)
            {
                collisionTime = collTime;
            }
        }
        else
        {
            rgba = xcore::tRGBA::kWhite;
        }

        if (kbShowDynamicAvoidance && !kbEnableMultithreadedCamera)
        {
            overlay.DrawCapsule(it->GetPos(), it->GetPos() + it->GetVelocity() * mInput.mLookaheadTime, it->GetRadius(), rgba, xcore::tRGBA::kTransparent, 1);
        }
    }

    return collisionTime;
}

} // namespace Camera
} // namespace Sk8
