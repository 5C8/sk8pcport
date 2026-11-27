// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Test obstacles for the AI avoidance code: moving circles spawned along an AI path that the
/// test AI skaters must avoid.

#ifndef AI_SKATER_AVOIDANCE_TESTOBSTACLEMANAGER_H
#define AI_SKATER_AVOIDANCE_TESTOBSTACLEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace AIPath {

class AIPathID;
class Node;

} // namespace AIPath

namespace AI {

/// One test obstacle (80 bytes): a circle of radius mRadius that moves at mVelocity, accelerated by
/// mAcceleration, once per 1/60 s frame, and is steered back toward mOrbitCenter when it gets farther
/// from it than mMaxOrbitRadius.
class TestObstacle
{
    rw::math::vpu::Vector3 mPosition;
    rw::math::vpu::Vector3 mVelocity;
    rw::math::vpu::Vector3 mAcceleration;
    rw::math::vpu::Vector3 mOrbitCenter;
    float mRadius;
    float mMaxOrbitRadius;

public:
    TestObstacle();

    ~TestObstacle();

    /// Places the obstacle at an AI path node.
    void Set(const Sk8::AIPath::Node *node);

    /// Moves the obstacle by one 1/60 s frame.
    void Update();

    const rw::math::vpu::Vector3 &GetPosition() const   // 0x827F5468
    {
        return mPosition;
    }

    const rw::math::vpu::Vector3 &GetVelocity() const   // 0x827F5470
    {
        return mVelocity;
    }

    float GetRadius() const   // 0x827F5480
    {
        return mRadius;
    }
};

/// The test obstacles of the AI skater manager (2564 bytes): up to MAX_TEST_OBSTACLES obstacles,
/// spawned at the nodes of one AI path, which the AI skaters of a test scenario have to avoid. The
/// obstacles in use are the first mObstacleCount entries of mObstacles.
///
class TestObstacleManager
{
    static const unsigned int MAX_TEST_OBSTACLES = 32;
    TestObstacle mObstacles[32];
    unsigned int mObstacleCount;

public:
    TestObstacleManager();

    ~TestObstacleManager();

    /// Moves every spawned obstacle.
    void Update();

    /// Replaces the obstacles with new ones at nodes of the AI path id (from its third node on, through
    /// the path manager).
    void SpawnTestObstacles(const Sk8::AIPath::AIPathID &id);

    /// Removes every obstacle.
    void UnspawnTestObstacles();

    unsigned int GetObstacleCount() const   // 0x827F5490
    {
        return mObstacleCount;
    }

    const TestObstacle &GetObstacle(unsigned int i) const   // 0x827F54A0
    {
        XCORE_ASSERT((i < mObstacleCount) && (i < MAX_TEST_OBSTACLES));
        return mObstacles[i];
    }

private:
    void AddTestObstacleAtNode(const Sk8::AIPath::Node *node);
};

float randomFloat(float maxValue);

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_AVOIDANCE_TESTOBSTACLEMANAGER_H
