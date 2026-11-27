// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AI::ProxyObstacle and Sk8::AI::Obstacle: the actors an AI skater has to avoid.

#ifndef AI_SKATER_AVOIDANCE_OBSTACLE_H
#define AI_SKATER_AVOIDANCE_OBSTACLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/aipaths/interpolatednode.h"

namespace Sk8 {
namespace AI {

class PathController;

} // namespace AI

class Actor;
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace AI {

// ProxyObstacle comes first, as in the original header (PDB lines: its inline members are on
// lines 57-107, Obstacle's on 178-223); Obstacle::Set takes one.

/// The obstacle-relevant state of one actor (pedestrian, vehicle, skater or debug test obstacle):
/// position, velocity, heading, footprint and, for an AI skater, its path controller.
class ProxyObstacle
{
    rw::math::vpu::Vector3 mPosition;
    rw::math::vpu::Vector3 mVelocity;
    rw::math::vpu::Vector3 mHeading;
    float mWidth;
    float mLength;
    const PathController *mPathController;

public:
    ProxyObstacle(const Sk8::Actor *actor);

    ProxyObstacle();

    ~ProxyObstacle();

    // 0x827ED3D8
    const rw::math::vpu::Vector3 &GetPosition() const
    {
        return mPosition;
    }

    // 0x827ED3E0
    const rw::math::vpu::Vector3 &GetVelocity() const
    {
        return mVelocity;
    }

    // 0x827ED3F0
    const rw::math::vpu::Vector3 &GetHeading() const
    {
        return mHeading;
    }

    // 0x827FE970
    void SetPosition(const rw::math::vpu::Vector3 &position)
    {
        mPosition = position;
    }

    // 0x827FE980
    void SetVelocity(const rw::math::vpu::Vector3 &velocity)
    {
        mVelocity = velocity;
    }

    // 0x827FE998
    void SetHeading(const rw::math::vpu::Vector3 &heading)
    {
        mHeading = heading;
    }

    // 0x827ED400
    float GetWidth() const
    {
        return mWidth;
    }

    // 0x827ED410
    float GetLength() const
    {
        return mLength;
    }

    // 0x827ED420
    void SetWidth(float width)
    {
        mWidth = width;
    }

    // 0x827ED430
    void SetLength(float length)
    {
        mLength = length;
    }

    // 0x827ED440
    const PathController *GetPathController() const
    {
        return mPathController;
    }
};

/// A ProxyObstacle as seen from the local AI skater: its nearest node on the skater's path,
/// distance and angle, whether it approaches (head-on) or must be avoided now, the speeds that
/// pass ahead of or behind it, and the stretch of the path width it blocks.
class Obstacle
{
    Sk8::AIPath::InterpolatedNode mNearestPathNode;
    rw::math::vpu::Vector3 mPosition;
    rw::math::vpu::Vector3 mVelocity;
    rw::math::vpu::Vector3 mHeading;
    float mWidth;
    float mLength;
    float mDistance;
    float mAngleFromForward;
    float mMinPassAheadSpeed;
    float mMaxPassBehindSpeed;
    float mMinPassableWidthRatio;
    float mMaxPassableWidthRatio;
    float mApproachSpeed;
    float mTimeToCollision;
    bool mBothActorsOnSamePath;
    bool mLocalActorJoinedToPath;
    bool mObstacleActorJoinedToPath;
    bool mIsApproaching;
    bool mMustBeAvoidedNow;
    bool mMinPassAheadSpeedSet;
    bool mMaxPassBehindSpeedSet;
    bool mOverlapsPath;
    bool mIsApproachingHeadOn;

public:
    Obstacle();

    ~Obstacle();

    float GetRelativeWidthRadius() const;

    float GetRelativeLengthRadius() const;

    void Set(const Sk8::Actor *localActor, const ProxyObstacle *obstacle, float distance, float angleFromForward);

    void Draw(Sk8::Debug::DebugOverlay &debugOverlay, const Sk8::Actor *localActor) const;

    void DrawDebugText(Sk8::Debug::DebugOverlay &debugOverlay, int textX, int &textY) const;

    // 0x827ED450
    bool IsApproaching() const
    {
        return mIsApproaching;
    }

    // 0x827ED460
    bool MustBeAvoidedNow() const
    {
        return mMustBeAvoidedNow;
    }

    // 0x827ED470
    bool MinPassAheadSpeedSet() const
    {
        return mMinPassAheadSpeedSet;
    }

    // 0x827ED480
    float MinPassAheadSpeed() const
    {
        return mMinPassAheadSpeed;
    }

    // 0x827ED490
    bool MaxPassBehindSpeedSet() const
    {
        return mMaxPassBehindSpeedSet;
    }

    // 0x827ED4A0
    float MaxPassBehindSpeed() const
    {
        return mMaxPassBehindSpeed;
    }

    // 0x827ED4B0
    const Sk8::AIPath::InterpolatedNode &GetApproximatedPathNode() const
    {
        return mNearestPathNode;
    }

    // 0x827ED4B8
    float GetMinPassableWidthRatio() const
    {
        return mMinPassableWidthRatio;
    }

    // 0x827ED4C8
    float GetMaxPassableWidthRatio() const
    {
        return mMaxPassableWidthRatio;
    }

    // 0x827ED4D8
    bool OverlapsPath() const
    {
        return mOverlapsPath;
    }

private:
    void CalculatePathObstruction(const Sk8::AIPath::Path *aiPath);

    void FindOnPath(const PathController *localPathController);

    void TestPathSharing(const PathController *localPathController, const PathController *obstaclePathController);

    void TestIfApproaching(const Sk8::Actor *localActor, const PathController *localPathController);

    void CalculateMinMaxAvoidanceSpeeds(const Sk8::Actor *localActor, const PathController *localPathController);
};

rw::math::vpu::Vector3 ProjectPointOntoLine(const rw::math::vpu::Vector3 &point, const rw::math::vpu::Vector3 &lineStart, const rw::math::vpu::Vector3 &lineVector);

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_AVOIDANCE_OBSTACLE_H
