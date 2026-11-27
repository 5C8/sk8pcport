// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AI::ObstacleAvoider: how an AI skater gets past the pedestrians, vehicles and skaters ahead.

#ifndef AI_SKATER_AVOIDANCE_OBSTACLEAVOIDER_H
#define AI_SKATER_AVOIDANCE_OBSTACLEAVOIDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "navigablewidthratios.h"
#include "obstacle.h"
#include "ai/perception.h"

namespace Sk8 {
namespace AI {

struct AIOut;

} // namespace AI

namespace AIPath {

class InterpolatedNode;

} // namespace AIPath

class Actor;
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace AI {

/// Collects the obstacles near an AI skater's path (up to MAX_OBSTACLE_COUNT), works out the
/// free stretches of the path width and the speeds that pass in front of or behind all of them,
/// and decides whether to go ahead, go behind or go around (adjusting the destination node and
/// the desired speed accordingly).
class ObstacleAvoider
{
    static const unsigned int MAX_OBSTACLE_COUNT = 16;
    NavigableWidthRatios mNavigableWidthRatios;
    Obstacle mObstacles[16];
    unsigned int mObstacleCount;
    unsigned int mFirstPathWidthObstacleIndex;
    float mDesiredSpeed;
    float mMinSpeedToPassInfrontOfAllObstacles;
    float mMaxSpeedToPassBehindOfAllObstacles;
    float mWidthRatioUsed;
    EAvoidDecision mAvoidDecision;
    bool mPassAheadPossible;
    bool mPassBehindPossible;
    bool mPassAroundPossible;
    bool mImminentTrickLaunch;

public:
    ObstacleAvoider();

    ~ObstacleAvoider();

    void Update(const Sk8::Actor *localActor, float desiredSpeed, bool imminentTrickLaunch);

    void OutputAvoidanceDecision(AIOut *aiOut) const;

    bool AdjustDesiredDestinationNode(Sk8::AIPath::InterpolatedNode *destinationNode, const Sk8::AIPath::InterpolatedNode &avoidanceNode);

    bool IsBrakingHardToAvoid() const;

    bool AdjustDesiredSpeed(float desiredSpeedIn, float &desiredSpeedOut);

    void Draw(Sk8::Debug::DebugOverlay &debugOverlay, const Sk8::Actor *actor) const;

    void DrawDebugText(Sk8::Debug::DebugOverlay &debugOverlay, int textX, int &textY) const;

    unsigned int GetObstacleCount() const;

    const Obstacle &GetObstacle(unsigned int index) const;

    // 0x827ED5C0
    EAvoidDecision GetAvoidDecision() const
    {
        return mAvoidDecision;
    }

private:
    void Reset();

    void AddObstacle(const Sk8::Actor *localActor, const ProxyObstacle *obstacle, float distance, float angleFromForward);

    void TestObstacle(const Sk8::Actor *localActor, const ProxyObstacle *obstacle, float distance);

    void AddPedestrianObstacles(const Sk8::Actor *localActor);

    void AddVehicleObstacles(const Sk8::Actor *localActor);

    void AddSkaterObstacles(const Sk8::Actor *localActor);

    void FindObstacles(const Sk8::Actor *localActor);

    void CalculateSafePosition();

    void CalculateSpeedAdjust();

    float PickOptimumAvoidanceWidth(const Sk8::Actor *localActor);

    void PickAvoidanceStrategy(const Sk8::Actor *localActor);

    void DrawCandidateObstacle(const Sk8::Actor *localActor, const ProxyObstacle *obstacle);

    void AddTestObstacles(const Sk8::Actor *localActor);
};

bool IsCollisionEnabledForActor(const Sk8::Actor *actor);

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_AVOIDANCE_OBSTACLEAVOIDER_H
