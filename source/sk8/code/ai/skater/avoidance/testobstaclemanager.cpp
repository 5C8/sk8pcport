// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TestObstacleManager: debug obstacles that orbit around AI path nodes, for the AI avoidance tests.

#include "testobstaclemanager.h"

#include "ai/aipaths/aipath.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/aipaths/aipathnode.h"
#include "physics/phystypes.h"
#include "rw/math/random.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"

namespace Sk8 {
namespace AI {

// randomFloat draws from this many steps.
enum { kRandomFloatSteps = 100000 };

// 0x827F9718
#line 26
TestObstacle::TestObstacle()
: mPosition(rw::math::vpu::GetVector3_Zero())
, mVelocity(rw::math::vpu::GetVector3_Zero())
, mAcceleration(rw::math::vpu::GetVector3_Zero())
, mOrbitCenter(rw::math::vpu::GetVector3_Zero())
, mRadius(0.0f)
, mMaxOrbitRadius(0.0f)
{
}

// 0x827F9760
#line 32
TestObstacle::~TestObstacle()
{
}

/**
  \brief A random value in [0, maxValue).
  \param maxValue  The upper bound.
  \return          The value.
*/
// 0x827F9768
#line 37
float randomFloat(float maxValue)
{
    return static_cast<float>(rw::math::Random() % kRandomFloatSteps) * 0.00001f * maxValue;
}

/**
  \brief Places the obstacle at a node with a random horizontal velocity (up to 10 units a second), orbit radius
         (3 to 5) and size.
  \param node  The node.
*/
// 0x82808110
#line 46
void TestObstacle::Set(const Sk8::AIPath::Node *node)
{
    mPosition = node->GetPos();

    mVelocity.SetX(randomFloat(2.0f) - 1.0f);
    mVelocity.SetY(0.0f);
    mVelocity.SetZ(randomFloat(2.0f) - 1.0f);
    mVelocity = mVelocity * (randomFloat(9.0f) + 1.0f);

    mAcceleration = rw::math::vpu::GetVector3_Zero();
    mOrbitCenter = mPosition;
    mRadius = randomFloat(0.5f) + 0.3f;
    mMaxOrbitRadius = randomFloat(2.0f) + 3.0f;
}

/**
  \brief Moves the obstacle by one frame; beyond its orbit radius it is pulled back toward the orbit center (and
         slowed down when still moving away from it).
*/
// 0x827F9808
#line 62
void TestObstacle::Update()
{
    mVelocity = mAcceleration * kUpdateTime + mVelocity;
    mPosition = mVelocity * kUpdateTime + mPosition;

    const rw::math::vpu::Vector3 toOrbitCenter = mOrbitCenter - mPosition;
    const float distanceSquared = rw::math::vpu::MagnitudeSquared(toOrbitCenter);

    if (distanceSquared > mMaxOrbitRadius * mMaxOrbitRadius)
    {
        if (rw::math::vpu::Dot(mVelocity, toOrbitCenter) < 0.0f)
        {
            mVelocity = mVelocity * 0.1f;
        }

        mAcceleration = rw::math::vpu::Normalize(toOrbitCenter) * 3.0f;
    }
}

// 0x827F99F8
TestObstacleManager::TestObstacleManager()
: mObstacleCount(0)
#line 91
{
}

// 0x827F9A68
#line 95
TestObstacleManager::~TestObstacleManager()
{
}

/**
  \brief Moves every spawned obstacle.
*/
// 0x827F9A70
#line 101
void TestObstacleManager::Update()
{
    for (unsigned int i = 0; i < mObstacleCount; ++i)
    {
        mObstacles[i].Update();
    }
}

/**
  \brief Spawns one more obstacle at a node (none once MAX_TEST_OBSTACLES are spawned).
  \param node  The node.
*/
// 0x828082E0
#line 110
void TestObstacleManager::AddTestObstacleAtNode(const Sk8::AIPath::Node *node)
{
    if (mObstacleCount < MAX_TEST_OBSTACLES)
    {
        mObstacles[mObstacleCount].Set(node);
        ++mObstacleCount;
    }
}

/**
  \brief Replaces the obstacles with new ones at every second node of an AI path, from its third node on.
  \param id  The path.
*/
// 0x828227F0
#line 121
void TestObstacleManager::SpawnTestObstacles(const Sk8::AIPath::AIPathID &id)
{
    mObstacleCount = 0;

    const Sk8::AIPath::Path *path = Sk8::AIPath::ThePathManager::Get().GetAIPath(id);
    if (path != NULL)
    {
        for (int nodeIndex = 2; nodeIndex < path->GetNodeCount(); nodeIndex += 2)
        {
            AddTestObstacleAtNode(path->GetNode(nodeIndex));
        }
    }
}

/**
  \brief Removes every obstacle.
*/
// 0x827F9AD0
#line 140
void TestObstacleManager::UnspawnTestObstacles()
{
    mObstacleCount = 0;
}

} // namespace AI
} // namespace Sk8
