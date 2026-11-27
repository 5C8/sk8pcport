// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ObstacleAvoider: collects the skaters, pedestrians, vehicles and test obstacles in an AI
/// skater's way and decides whether it goes ahead of, behind or around them.

#include "obstacleavoider.h"

#include "ai/aipaths/aipathmanager.h"
#include "ai/pathcontroller.h"
#include "ai/skater/aicontroller.h"
#include "ai/skater/aiskatermanager.h"
#include "ai/skater/output/data/aiout.h"
#include "ai/skater/output/data/aiout_audio.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/ai_skater.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/livingworldmanager.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "rw/core/stdc/string.h"
#include "rw/math/fpu/constants.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"
#include "util/globalattributecollection.h"
#include "util/stringutils.h"

namespace Sk8 {
namespace AI {

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

#line 20
static cVarBoolRef kbDrawCandidateObstacles("AI_Skater", "kbDrawCandidateObstacles", "kbDrawCandidateObstacles", false, NULL);

// The living world returns at most this many pedestrians or vehicles.
enum { kMaxLivingEntities = 20 };

// 0x828214E0
#line 33
ObstacleAvoider::ObstacleAvoider()
: mObstacleCount(0)
, mFirstPathWidthObstacleIndex(0)
, mDesiredSpeed(0.0f)
, mMinSpeedToPassInfrontOfAllObstacles(0.0f)
, mMaxSpeedToPassBehindOfAllObstacles(0.0f)
, mWidthRatioUsed(0.0f)
, mAvoidDecision(eAvoidDecisionNoAvoid)
, mPassAheadPossible(false)
, mPassBehindPossible(false)
, mPassAroundPossible(false)
, mImminentTrickLaunch(false)
{
}

// 0x82821690
#line 38
ObstacleAvoider::~ObstacleAvoider()
{
}

/**
    \brief Clears the obstacles and the decision for a new update.
*/
// 0x827F9338
#line 43
void ObstacleAvoider::Reset()
{
    mObstacleCount = 0;
    mFirstPathWidthObstacleIndex = 0;
    mMinSpeedToPassInfrontOfAllObstacles = 0.0f;
    mMaxSpeedToPassBehindOfAllObstacles = rw::math::fpu::MAX_FLOAT;
    mAvoidDecision = eAvoidDecisionNoAvoid;
}

/**
    \brief Adds an obstacle, unless the list is full.
    \param localActor        The local AI skater.
    \param obstacle          The obstacle's state.
    \param distance          Distance from the local skater to the obstacle.
    \param angleFromForward  Angle of the obstacle from the local skater's direction of travel.
*/
// 0x82817530
#line 53
void ObstacleAvoider::AddObstacle(const Sk8::Actor *localActor, const ProxyObstacle *obstacle, float distance, float angleFromForward)
{
    if (mObstacleCount < MAX_OBSTACLE_COUNT)
    {
        mObstacles[mObstacleCount].Set(localActor, obstacle, distance, angleFromForward);
        ++mObstacleCount;
    }
}

/**
    \brief Adds a candidate obstacle if it lies ahead of the local skater: within the avoidance
           angle of its direction of travel, or the wider close angle when it is near.
    \param localActor  The local AI skater.
    \param obstacle    The candidate.
    \param distance    Distance from the local skater to the candidate.
*/
// 0x828216F0
#line 64
void ObstacleAvoider::TestObstacle(const Sk8::Actor *localActor, const ProxyObstacle *obstacle, float distance)
{
    DrawCandidateObstacle(localActor, obstacle);

#line 68
    XCORE_ASSERT(localActor->GetAIController());
    const rw::math::vpu::Vector3 localVelocity = localActor->GetAIController()->GetPathController()->GetActorVelocity();
    const rw::math::vpu::VecFloat localSpeed = rw::math::vpu::Magnitude(localVelocity);
    if (localSpeed < 0.0001f)
    {
        return;
    }

    const float obstacleRadius = rw::math::fpu::Max(obstacle->GetWidth(), obstacle->GetLength()) * 0.5f;
    const rw::math::vpu::Vector3 localActorDirection = localVelocity / localSpeed;

    // The obstacle's far side, seen from the local skater.
    const rw::math::vpu::Vector3 toObstacle = obstacle->GetPosition() - localActor->GetPosition();
    const rw::math::vpu::Vector3 vectorToObstacleExtremity = toObstacle + localActorDirection * obstacleRadius;
    if (rw::math::vpu::MagnitudeSquared(vectorToObstacleExtremity) < 0.0001f)
    {
        return;
    }

    const float angleFromForward = MinimumAngleBetweenVectors(localActorDirection, vectorToObstacleExtremity, localActor->GetTransform().YAxis());
    const float absAngleFromForward = rw::math::fpu::Abs(angleFromForward);

    const Attrib::Gen::ai_skater *aiSkaterAttributes = TheGlobalAttributeCollection::Get().ai_skater_default;
    const float avoidanceAngle = aiSkaterAttributes->AvoidanceAngleInDegrees() * rw::math::fpu::DEGREES_TO_RADIANS;
    const float avoidanceAngleClose = aiSkaterAttributes->AvoidanceAngleInDegreesClose() * rw::math::fpu::DEGREES_TO_RADIANS;
    const float avoidanceRadiusClose = aiSkaterAttributes->AvoidanceRadiusClose();
    if (absAngleFromForward < avoidanceAngle || (absAngleFromForward < avoidanceAngleClose && distance < avoidanceRadiusClose))
    {
        AddObstacle(localActor, obstacle, distance, angleFromForward);
    }
}

/**
    \brief Tests the pedestrians within the avoidance radius.
    \param localActor  The local AI skater.
*/
// 0x82821A18
#line 108
void ObstacleAvoider::AddPedestrianObstacles(const Sk8::Actor *localActor)
{
    LivingWorld::Manager &livingWorldManager = TheSimulation::Get().GetLivingWorldManager();
    const float avoidanceRadius = TheGlobalAttributeCollection::Get().ai_skater_default->AvoidanceRadius();
    const rw::math::vpu::Vector3 localActorPos = localActor->GetPosition();

    unsigned int pedestrianCount = 0;
    const rw::math::vpu::Vector2 localActorPos2D(localActorPos.GetX(), localActorPos.GetZ());
    Sk8::ILivingEntity *pedestrians[kMaxLivingEntities];
    float pedestrianDistances[kMaxLivingEntities];
    livingWorldManager.GetPedestriansWithinRange(localActorPos2D, avoidanceRadius, kMaxLivingEntities, pedestrians, pedestrianDistances, pedestrianCount);

    for (unsigned int i = 0; i < pedestrianCount; ++i)
    {
        Sk8::ILivingEntity *pedestrian = pedestrians[i];
#line 127
        XCORE_ASSERT_MSG(pedestrian != NULL && pedestrian->GetCoreData() != NULL, "Pedestrian is pointing to uninitialized value. There might be a problem with the flow as livingworld was not deinitialized properly.");
        if (pedestrian != NULL && pedestrian->GetCoreData() != NULL)
        {
            ProxyObstacle proxySkaterObstacle;
            proxySkaterObstacle.SetPosition(pedestrian->GetPosition());
            proxySkaterObstacle.SetVelocity(pedestrian->GetVelocity());
            proxySkaterObstacle.SetWidth(pedestrian->GetWidth());
            proxySkaterObstacle.SetLength(pedestrian->GetLength());
            proxySkaterObstacle.SetHeading(pedestrian->GetTargetHeading());
            TestObstacle(localActor, &proxySkaterObstacle, pedestrianDistances[i]);
        }
    }
}

/**
    \brief Tests the vehicles within two and a half times the avoidance radius.
    \param localActor  The local AI skater.
*/
// 0x82821D68
#line 145
void ObstacleAvoider::AddVehicleObstacles(const Sk8::Actor *localActor)
{
    LivingWorld::Manager &livingWorldManager = TheSimulation::Get().GetLivingWorldManager();
    const float avoidanceRadius = TheGlobalAttributeCollection::Get().ai_skater_default->AvoidanceRadius() * 2.5f;
    const rw::math::vpu::Vector3 localActorPos = localActor->GetPosition();

    unsigned int vehicleCount = 0;
    const rw::math::vpu::Vector2 localActorPos2D(localActorPos.GetX(), localActorPos.GetZ());
    Sk8::ILivingEntity *vehicles[kMaxLivingEntities];
    float vehicleDistances[kMaxLivingEntities];
    livingWorldManager.GetVehiclesWithinRange(localActorPos2D, avoidanceRadius, kMaxLivingEntities, vehicles, vehicleDistances, vehicleCount);

    for (unsigned int i = 0; i < vehicleCount; ++i)
    {
        Sk8::ILivingEntity *vehicle = vehicles[i];
#line 165
        XCORE_ASSERT_MSG(vehicle != NULL && vehicle->GetCoreData() != NULL, "Vehicle is pointing to uninitialized value. There might be a problem with the flow as livingworld was not deinitialized properly.");
        if (vehicle != NULL && vehicle->GetCoreData() != NULL)
        {
            ProxyObstacle proxySkaterObstacle;
            proxySkaterObstacle.SetPosition(vehicle->GetPosition());
            proxySkaterObstacle.SetVelocity(vehicle->GetVelocity());
            proxySkaterObstacle.SetWidth(vehicle->GetWidth());
            proxySkaterObstacle.SetLength(vehicle->GetLength());
            proxySkaterObstacle.SetHeading(vehicle->GetTargetHeading());
            TestObstacle(localActor, &proxySkaterObstacle, vehicleDistances[i]);
        }
    }
}

/**
    \brief Whether an actor collides: an AI skater fading out does not.
    \param actor  The actor.
    \return       false for an AI skater fading out, true otherwise.
*/
// 0x827F9370
#line 182
bool IsCollisionEnabledForActor(const Sk8::Actor *actor)
{
    const AIController *aiController = actor->GetAIController();
    if (aiController != NULL)
    {
        return aiController->GetPathController()->IsCollisionEnabled();
    }
    return true;
}

/**
    \brief Tests the other skaters within the avoidance radius, and the body of any that is
           wiping out (it slides on separately from the board).
    \param localActor  The local AI skater.
*/
// 0x828220C8
#line 199
void ObstacleAvoider::AddSkaterObstacles(const Sk8::Actor *localActor)
{
    const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const rw::math::vpu::Vector3 localActorPos = localActor->GetPosition();
    const float avoidanceRadius = TheGlobalAttributeCollection::Get().ai_skater_default->AvoidanceRadius();

    for (unsigned int i = 0; i < skaterManager.GetCount(); ++i)
    {
        const Sk8::Actor *skater = skaterManager.GetActor(i);
        if (localActor->GetPlayerID() != skater->GetPlayerID() && IsCollisionEnabledForActor(skater))
        {
            const ProxyObstacle proxyActorObstacle(skater);
            const float distance = rw::math::vpu::Magnitude(localActorPos - proxyActorObstacle.GetPosition());
            if (distance < avoidanceRadius)
            {
                TestObstacle(localActor, &proxyActorObstacle, distance);
            }

            if (skater->GetPhysOut()->GetState()->GetIsWipingOut())
            {
                // The wiping out body, tracked at the hips.
                ProxyObstacle proxySkaterObstacle;
                proxySkaterObstacle.SetPosition(skater->GetPhysOut()->GetSkeleton()->GetSkeletonHipsPos());
                const float bodyDistance = rw::math::vpu::Magnitude(localActorPos - proxySkaterObstacle.GetPosition());
                if (bodyDistance < avoidanceRadius)
                {
                    proxySkaterObstacle.SetVelocity(skater->GetPhysOut()->GetSkeleton()->GetSkeletonHipsVel());
                    proxySkaterObstacle.SetHeading(skater->GetPhysOut()->GetSkeleton()->GetSkeletonHipsLook());
                    proxySkaterObstacle.SetWidth(1.5f);
                    proxySkaterObstacle.SetLength(1.5f);
                    TestObstacle(localActor, &proxySkaterObstacle, bodyDistance);
                }
            }
        }
    }
}

/**
    \brief Collects the obstacles of every kind.
    \param localActor  The local AI skater.
*/
// 0x8282A030
#line 248
void ObstacleAvoider::FindObstacles(const Sk8::Actor *localActor)
{
    AddSkaterObstacles(localActor);
    AddPedestrianObstacles(localActor);
    AddVehicleObstacles(localActor);
    AddTestObstacles(localActor);
}

/**
    \brief When going around, moves the destination node sideways to the chosen width ratio, and
           no further along the path than the first obstacle on it or the avoidance node.
    \param destinationNode  The node the skater steers for; updated.
    \param avoidanceNode    The furthest node the avoidance may steer for.
    \return                 true if the destination node was changed.
*/
// 0x828175A0
#line 258
bool ObstacleAvoider::AdjustDesiredDestinationNode(Sk8::AIPath::InterpolatedNode *destinationNode, const Sk8::AIPath::InterpolatedNode &avoidanceNode)
{
    if (mAvoidDecision == eAvoidDecisionGoAround)
    {
        const Sk8::AIPath::InterpolatedNode &firstObstacleNode = mObstacles[mFirstPathWidthObstacleIndex].GetApproximatedPathNode();
        if (firstObstacleNode.OccursAfter(*destinationNode))
        {
            destinationNode->SetWide(mWidthRatioUsed);
        }
        else if (firstObstacleNode.OccursAfter(avoidanceNode))
        {
            destinationNode->SetWide(firstObstacleNode, mWidthRatioUsed);
        }
        else
        {
            destinationNode->SetWide(avoidanceNode, mWidthRatioUsed);
        }
        return true;
    }
    return false;
}

/**
    \brief Whether the skater is braking hard to pass behind the obstacles (not for a trick).
*/
// 0x827F93A8
#line 284
bool ObstacleAvoider::IsBrakingHardToAvoid() const
{
    if (mAvoidDecision == eAvoidDecisionGoBehind && !mImminentTrickLaunch && mMaxSpeedToPassBehindOfAllObstacles < 1.0f)
    {
        return true;
    }
    return false;
}

/**
    \brief Limits the desired speed to the decision: at least the speed that passes ahead of all
           obstacles, or at most the speed that passes behind them (unless a trick is about to
           launch).
    \param desiredSpeedIn   The speed the skater wants.
    \param desiredSpeedOut  The speed to use.
    \return                 true if the speed was changed.
*/
// 0x827F93F0
#line 297
bool ObstacleAvoider::AdjustDesiredSpeed(float desiredSpeedIn, float &desiredSpeedOut)
{
    switch (mAvoidDecision)
    {
        case eAvoidDecisionNoAvoid:
        case eAvoidDecisionGoAround:
            break;

        case eAvoidDecisionGoAhead:
            if (desiredSpeedIn < mMinSpeedToPassInfrontOfAllObstacles)
            {
                desiredSpeedOut = mMinSpeedToPassInfrontOfAllObstacles;
                return true;
            }
            break;

        case eAvoidDecisionGoBehind:
            if (desiredSpeedIn > mMaxSpeedToPassBehindOfAllObstacles && !mImminentTrickLaunch)
            {
                desiredSpeedOut = mMaxSpeedToPassBehindOfAllObstacles;
                return true;
            }
            break;

        default:
#line 351
            XCORE_ASSERT_MSG(false, "AdjustDesiredSpeed - Unexpected avoid decision %d", mAvoidDecision);
            break;
    }

    desiredSpeedOut = desiredSpeedIn;
    return false;
}

/**
    \brief Works out the lowest speed that passes ahead of all approaching obstacles and the
           highest that passes behind them, and whether either is possible.
*/
// 0x82817730
#line 359
void ObstacleAvoider::CalculateSpeedAdjust()
{
    mPassAheadPossible = true;
    mPassBehindPossible = true;

    for (unsigned int i = 0; i < mObstacleCount; ++i)
    {
        const Obstacle &obstacle = mObstacles[i];
        if (obstacle.IsApproaching())
        {
            if (obstacle.MinPassAheadSpeedSet())
            {
                mMinSpeedToPassInfrontOfAllObstacles = rw::math::fpu::Max(mMinSpeedToPassInfrontOfAllObstacles, obstacle.MinPassAheadSpeed());
            }
            else
            {
                mPassAheadPossible = false;
                if (obstacle.MustBeAvoidedNow())
                {
                    mMinSpeedToPassInfrontOfAllObstacles = rw::math::fpu::MAX_FLOAT;
                }
            }

            if (obstacle.MaxPassBehindSpeedSet())
            {
                mMaxSpeedToPassBehindOfAllObstacles = rw::math::fpu::Min(mMaxSpeedToPassBehindOfAllObstacles, obstacle.MaxPassBehindSpeed());
            }
            else
            {
                mPassBehindPossible = false;
                if (obstacle.MustBeAvoidedNow())
                {
                    mMaxSpeedToPassBehindOfAllObstacles = 0.0f;
                }
            }
        }
    }

    // Passing ahead may not take more than the allowed extra speed.
    if (TheGlobalAttributeCollection::Get().ai_skater_default->AvoidanceMaxExtraSpeed() + mDesiredSpeed < mMinSpeedToPassInfrontOfAllObstacles)
    {
        mMinSpeedToPassInfrontOfAllObstacles = rw::math::fpu::MAX_FLOAT;
        mPassAheadPossible = false;
    }
}

/**
    \brief Works out the free stretches of the path width left by the obstacles on the path, and
           which of those obstacles comes first along it.
*/
// 0x82807598
#line 412
void ObstacleAvoider::CalculateSafePosition()
{
    mNavigableWidthRatios.InitWithNoObstacles();
    mFirstPathWidthObstacleIndex = 0;

    for (unsigned int i = 0; i < mObstacleCount; ++i)
    {
        const Obstacle &obstacle = mObstacles[i];
        if (obstacle.OverlapsPath())
        {
            mNavigableWidthRatios.AddObstacle(obstacle.GetMinPassableWidthRatio(), obstacle.GetMaxPassableWidthRatio());
            if (mObstacles[mFirstPathWidthObstacleIndex].GetApproximatedPathNode().OccursAfter(obstacle.GetApproximatedPathNode()))
            {
                mFirstPathWidthObstacleIndex = i;
            }
        }
    }

    mPassAroundPossible = mNavigableWidthRatios.GetNumActiveTuples() > 0;
}

/**
    \brief Picks the width ratio to go around at: on the path, the middle of the free stretch
           nearest the skater's current width ratio; off it, the middle of the free stretch
           nearest the skater at the first obstacle.
    \param localActor  The local AI skater.
    \return            The width ratio.
*/
// 0x828076C0
#line 436
float ObstacleAvoider::PickOptimumAvoidanceWidth(const Sk8::Actor *localActor)
{
    const unsigned int numActiveTuples = mNavigableWidthRatios.GetNumActiveTuples();
#line 440
    XCORE_ASSERT(numActiveTuples > 0);
    XCORE_ASSERT(mObstacleCount > 0);
    XCORE_ASSERT(localActor != 0);

    const AIController *localAiController = localActor->GetAIController();
    XCORE_ASSERT(localAiController != 0);
    const PathController *localPathController = localAiController->GetPathController();
    XCORE_ASSERT(localPathController != 0);

    const float currentWidthRatio = localPathController->GetPathWidthRatio();
    float optimumWidthRatio = 0.0f;

    // Ratios beyond +-2 mean the skater is off the path.
    if (rw::math::fpu::Abs(currentWidthRatio) < 2.0f)
    {
        float minWidthDifference = rw::math::fpu::MAX_FLOAT;
        for (unsigned int i = 0; i < numActiveTuples; ++i)
        {
            const WidthTuple &widthTuple = mNavigableWidthRatios.GetWidthTuple(i);
            float widthDifference;
            if (currentWidthRatio < widthTuple.GetMin())
            {
                widthDifference = widthTuple.GetMin() - currentWidthRatio;
            }
            else if (currentWidthRatio > widthTuple.GetMax())
            {
                widthDifference = currentWidthRatio - widthTuple.GetMax();
            }
            else
            {
                widthDifference = 0.0f;
            }
#line 463
            XCORE_ASSERT(widthDifference >= 0.0f);

            if (widthDifference < minWidthDifference)
            {
                minWidthDifference = widthDifference;
                optimumWidthRatio = widthTuple.GetMiddle();
            }
        }
    }
    else
    {
        const Sk8::AIPath::Node *firstObstacleNode = mObstacles[mFirstPathWidthObstacleIndex].GetApproximatedPathNode().GetNode();
        const rw::math::vpu::Vector3 &localActorPosition = localActor->GetPosition();
        float minDistanceSquared = rw::math::fpu::MAX_FLOAT;
        for (unsigned int i = 0; i < numActiveTuples; ++i)
        {
            const float widthRatio = mNavigableWidthRatios.GetWidthTuple(i).GetMiddle();
            const rw::math::vpu::Vector3 midPos = firstObstacleNode->GetWidePos(widthRatio);
            const float distanceSquared = rw::math::vpu::MagnitudeSquared(localActorPosition - midPos);
            if (distanceSquared < minDistanceSquared)
            {
                optimumWidthRatio = widthRatio;
                minDistanceSquared = distanceSquared;
            }
        }
    }

    return optimumWidthRatio;
}

/**
    \brief Decides how to avoid the obstacles: around them if the path leaves room, else ahead of
           them if a fast enough speed is possible, else behind them.
    \param localActor  The local AI skater.
*/
// 0x82807A18
#line 502
void ObstacleAvoider::PickAvoidanceStrategy(const Sk8::Actor *localActor)
{
    if (mObstacleCount > 0)
    {
        EAvoidDecision avoidDecision;
        if (mPassAroundPossible)
        {
            mWidthRatioUsed = PickOptimumAvoidanceWidth(localActor);
            avoidDecision = eAvoidDecisionGoAround;
        }
        else
        {
            avoidDecision = eAvoidDecisionGoAhead;
            if (!mPassAheadPossible)
            {
                avoidDecision = eAvoidDecisionGoBehind;
            }
        }
        mAvoidDecision = avoidDecision;
    }
}

/**
    \brief Tells the audio when the skater brakes hard or turns well off its line to avoid.
    \param aiOut  The AI output.
*/
// 0x827F9500
#line 527
void ObstacleAvoider::OutputAvoidanceDecision(AIOut *aiOut) const
{
    switch (mAvoidDecision)
    {
        case eAvoidDecisionNoAvoid:
        case eAvoidDecisionGoAhead:
            break;

        case eAvoidDecisionGoBehind:
            if (mMaxSpeedToPassBehindOfAllObstacles < mDesiredSpeed * 0.5f)
            {
                aiOut->GetAudio()->SetIsAvoidingByBraking(true);
            }
            break;

        case eAvoidDecisionGoAround:
            if (rw::math::fpu::Abs(mWidthRatioUsed) > 0.15f)
            {
                aiOut->GetAudio()->SetIsAvoidingByTurning(true);
            }
            break;

        default:
#line 556
            XCORE_ASSERT_MSG(false, "Unexpected avoid decision %d", mAvoidDecision);
            break;
    }
}

/**
    \brief Finds the obstacles and decides how to avoid them.
    \param localActor           The local AI skater.
    \param desiredSpeed         The speed the skater wants.
    \param imminentTrickLaunch  Whether a trick is about to launch (the skater then keeps its speed).
*/
// 0x8282A0A8
#line 561
void ObstacleAvoider::Update(const Sk8::Actor *localActor, float desiredSpeed, bool imminentTrickLaunch)
{
    PROFILE_FUNCTION();

    Reset();
    mDesiredSpeed = desiredSpeed;
    mImminentTrickLaunch = imminentTrickLaunch;

    FindObstacles(localActor);
    CalculateSpeedAdjust();
    CalculateSafePosition();
    PickAvoidanceStrategy(localActor);
}

/**
    \brief Tests the debug test obstacles within the avoidance radius.
    \param localActor  The local AI skater.
*/
// 0x82822548
#line 579
void ObstacleAvoider::AddTestObstacles(const Sk8::Actor *localActor)
{
    const TestObstacleManager testObstacleManager = TheAISkaterManager::Get().GetTestObstacleManager();
    const rw::math::vpu::Vector3 localActorPos = localActor->GetPosition();
    const float avoidanceRadius = TheGlobalAttributeCollection::Get().ai_skater_default->AvoidanceRadius();

    const unsigned int testObstacleCount = testObstacleManager.GetObstacleCount();
    for (unsigned int i = 0; i < testObstacleCount; ++i)
    {
        const Sk8::AI::TestObstacle &testObstacle = testObstacleManager.GetObstacle(i);
        const rw::math::vpu::Vector3 position = testObstacle.GetPosition();
        const float distance = rw::math::vpu::Magnitude(localActorPos - position);
        if (distance < avoidanceRadius)
        {
            const float diameter = testObstacle.GetRadius() * 2.0f;
            ProxyObstacle proxyObstacle;
            proxyObstacle.SetPosition(position);
            proxyObstacle.SetVelocity(testObstacle.GetVelocity());
            proxyObstacle.SetHeading(testObstacle.GetVelocity());
            proxyObstacle.SetWidth(diameter);
            proxyObstacle.SetLength(diameter);
            TestObstacle(localActor, &proxyObstacle, distance);
        }
    }
}

/**
    \brief With AI_Skater kbDrawCandidateObstacles and the AI path debug info on, draws a
           candidate obstacle of the selected debug skater (or of every skater): its width
           (red) and length (green), velocity and heading.
    \param localActor  The local AI skater.
    \param obstacle    The candidate.
*/
// 0x828178B8
#line 608
void ObstacleAvoider::DrawCandidateObstacle(const Sk8::Actor *localActor, const ProxyObstacle *obstacle)
{
    const Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();
    const bool isSelectedDebugActor = localActor->GetPlayerID() == pathManager.GetSelectedDebugPlayerID();
    if (kbDrawCandidateObstacles && pathManager.IsDebugInfoEnabled() && (pathManager.ShowDebugInfoForAllActors() || isSelectedDebugActor))
    {
        // Spheres drawn just inside the obstacle's extent.
        Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
        debugOverlay.DrawSphere(obstacle->GetPosition(), obstacle->GetWidth() * 0.5f - 0.01f, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
        debugOverlay.DrawSphere(obstacle->GetPosition(), obstacle->GetLength() * 0.5f - 0.01f, xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);
        debugOverlay.DrawArrow(obstacle->GetPosition(), obstacle->GetPosition() + obstacle->GetVelocity() * 1.0f, xcore::tRGBA::kBlack, xcore::tRGBA::kRed, 1);
        debugOverlay.DrawArrow(obstacle->GetPosition(), obstacle->GetPosition() + obstacle->GetHeading() * 2.0f, xcore::tRGBA::kBlack, xcore::tRGBA::kGreen, 1);
    }
}

/**
    \brief Draws the obstacles.
    \param debugOverlay  The overlay to draw into.
    \param actor         The local AI skater.
*/
// 0x82807DA8
#line 632
void ObstacleAvoider::Draw(Sk8::Debug::DebugOverlay &debugOverlay, const Sk8::Actor *actor) const
{
    for (unsigned int i = 0; i < mObstacleCount; ++i)
    {
        mObstacles[i].Draw(debugOverlay, actor);
    }
}

/**
    \brief Prints the decision (with its speed or width ratio), the free stretches of the path
           width and one line per obstacle.
    \param debugOverlay  The overlay to draw into.
    \param textX         Screen x of the lines.
    \param textY         Screen y of the first line; moved down past the last.
*/
// 0x82807E18
#line 641
void ObstacleAvoider::DrawDebugText(Sk8::Debug::DebugOverlay &debugOverlay, int textX, int &textY) const
{
    char avoidInfoString[64];
    avoidInfoString[0] = '\0';

    switch (mAvoidDecision)
    {
        case eAvoidDecisionNoAvoid:
            break;

        case eAvoidDecisionGoAhead:
            if (mMinSpeedToPassInfrontOfAllObstacles == rw::math::fpu::MAX_FLOAT)
            {
                rw::core::stdc::Snprintf(avoidInfoString, sizeof(avoidInfoString), "%s", "Inf");
            }
            else
            {
                rw::core::stdc::Snprintf(avoidInfoString, sizeof(avoidInfoString), "%2.2f", mMinSpeedToPassInfrontOfAllObstacles);
            }
            break;

        case eAvoidDecisionGoBehind:
            if (mMaxSpeedToPassBehindOfAllObstacles == rw::math::fpu::MAX_FLOAT)
            {
                rw::core::stdc::Snprintf(avoidInfoString, sizeof(avoidInfoString), "%s", "Inf");
            }
            else
            {
                rw::core::stdc::Snprintf(avoidInfoString, sizeof(avoidInfoString), "%2.2f", mMaxSpeedToPassBehindOfAllObstacles);
            }
            break;

        case eAvoidDecisionGoAround:
            rw::core::stdc::Snprintf(avoidInfoString, sizeof(avoidInfoString), "%1.3f", mWidthRatioUsed);
            break;

        default:
#line 686
            XCORE_ASSERT_MSG(false, "DrawDebugText - Unexpected avoid decision %d", mAvoidDecision);
            break;
    }

    const char *AVOID_DECISION_STRINGS[eAvoidDecisionMax] = { "No Avoid", "Go Ahead", "Go Behind", "Go Around" };
    const char *decisionName = (mAvoidDecision < eAvoidDecisionMax) ? AVOID_DECISION_STRINGS[mAvoidDecision] : "Invalid";
    debugOverlay.PrintTextLine(textX, textY, "Avoid - '%s' (%s))", decisionName, avoidInfoString);

    const unsigned int numActiveTuples = mNavigableWidthRatios.GetNumActiveTuples();
    char widthString[128];
    widthString[0] = '\0';
    char *outWidthString = widthString;
    unsigned int outWidthStringLength = sizeof(widthString);
    for (unsigned int i = 0; i < numActiveTuples; ++i)
    {
        const WidthTuple &widthTuple = mNavigableWidthRatios.GetWidthTuple(i);
        Sk8::StringUtils::SequentialStringOutput(outWidthString, outWidthStringLength, "(%2.2f..%2.2f) ", widthTuple.GetMin(), widthTuple.GetMax());
    }
    debugOverlay.PrintTextLine(textX, textY, "%u Safe Widths %s", numActiveTuples, widthString);

    for (unsigned int i = 0; i < mObstacleCount; ++i)
    {
        mObstacles[i].DrawDebugText(debugOverlay, textX, textY);
    }
}

} // namespace AI
} // namespace Sk8
