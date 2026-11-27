// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AI::PathController: drives an AI skater along a recorded AI path.

#ifndef AI_PATHCONTROLLER_H
#define AI_PATHCONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/skater/avoidance/obstacleavoider.h"
#include "ai/skater/pathfollowing/influence.h"

namespace Sk8 {
namespace AI {

struct AIOut;

} // namespace AI

namespace AIPath {

class IFilter;
struct PathQueryResult;

} // namespace AIPath

class Actor;
namespace Challenge {

class cChallengeStatus;

} // namespace Challenge

namespace Debug {

class DebugOverlay;

} // namespace Debug

class Intents;
namespace Physics {

struct AIPhysicsInput;

} // namespace Physics

namespace AI {

/// Drives an AI skater along a recorded path: picks and joins a path, follows its nodes
/// (look-ahead, landing and trick nodes), performs or swaps the recorded tricks, steers around
/// obstacles, rubber-bands the speed, and handles wipeouts, getting stuck and respawning.
class PathController
{
    ObstacleAvoider mObstacleAvoider;
    PathFollowing::Influence mInfluence;
    Sk8::AIPath::AIPathID mPathID;
    const Sk8::AIPath::Path *mPath;
    const Sk8::AIPath::IFilter *mFilter;
    int mTrickPatternNextTrickIndex;
    Sk8::AIPath::InterpolatedNode mApproximatedNode;
    Sk8::AIPath::InterpolatedNode mPredictedNode;
    Sk8::AIPath::Node mLookAheadNodeSoon;
    Sk8::AIPath::InterpolatedNode mLookAheadNodeFar;
    Sk8::AIPath::Node mLookAheadNodeSpeed;
    Sk8::AIPath::Node mLandingNode;
    rw::math::vpu::Matrix44Affine mCachedDeckTransformForPhysics;
    rw::math::vpu::Vector3 mPositionLastFrame;
    rw::math::vpu::Vector3 mVelocity;
    rw::math::vpu::Vector3 mEffectiveBoardDirection;
    float mCurrentSpeed;
    int mCurrentNodeIndex;
    int mLastFramePredictedNodeIndex;
    float mDeviationFromPathInRadians;
    float mDistanceFromPath;
    Sk8::Score::ETrickType mCurrentTrickType;
    float mManualTrickValue;
    Sk8::Score::EScorableID mGrabScorableID;
    float mDesiredPlayerYawForTrick;
    int mLastTrickIndexStarted;
    int mImpendingTrickNodeIndex;
    int mImpendingTrickNodeFrameCount;
    float mImpendingTrickDesiredAnticipation;
    float mImpendingTrickDesiredAnticipationAngle;
    Sk8::Score::EScorableID mLastTrickScorableID;
    float mBoardAdjustAngle;
    float mBoardAdjustMagnitude;
    float mPathWidthRatio;
    float mRubberBandSpeedScalar;
    int mMostRecentAirSpin180Count;
    int mRespawnNodeIndex;
    float mMaxWipeoutDurationInSeconds;
    unsigned int mStuckResetCount;
    unsigned int mNumFramesStuck;
    unsigned int mNumFramesStuckBeforeStart;
    unsigned int mNumFramesNotStuck;
    unsigned int mNumFramesLeftUntilSettled;
    unsigned int mNumFramesInWipeout;
    EGestureType mGestureType;
    bool mHasJoinedPath;
    bool mHasEverBeenJoinedToThisPath;
    bool mLocalWorldIsLoaded;
    bool mImpendingTrickNode;
    bool mImpendingTrickWillRequireLaunching;
    bool mIsWipingOut;
    bool mIsFadingOut;
    bool mPushIntentUsedThisFrame;
    bool mPlayerIsFlipped;
    bool mIsAirborne;
    bool mIsScoringInAirState;
    bool mHasLandingNodeBeenFound;
    bool mIsBoardAdjustRequired;
    bool mIsWithinPathWidth;
    bool mIsSteeringToAvoid;
    bool mHasBeenExternallyReset;
    bool mRequiresHoldPattern;
    bool mRespawnNodeFound;
    bool mIsPhysicsFixupAllowedYet;
    bool mExternalWipeoutRequest;
    bool mEnableFollowMeRubberBanding;
    bool mHasCachedDeckTransformForPhysics;
    int mCurrentPathFrame;
    float mAccumulatedDistanceError;
    float mAccumulatedAngleError;
    int mAccumulatedErrorFrameCount;

public:
    PathController();

    virtual ~PathController();

    void ExternalReset();

    void ExternalWipeoutRequest();

    void ClearExternalWipeoutRequest();

    bool HasExternalWipeoutRequest() const;

    void GenerateActionGraphIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents, AIOut *aiOut);

    void SwitchOffFollowMeRubberBanding();

    // 0x827EDF38
    const Sk8::AIPath::AIPathID &GetPathID() const
    {
        return mPathID;
    }

    // 0x827EDF48
    const Sk8::AIPath::Path *GetPath() const
    {
        return mPath;
    }

    // 0x827EDF58
    bool IsActorJoinedToPath() const
    {
        return mHasJoinedPath;
    }

    // 0x827EDF68
    bool IsFadingOut() const
    {
        return mIsFadingOut;
    }

    // 0x827EDF78
    bool IsCollisionEnabled() const
    {
        // A skater fading out (being removed or respawned) does not collide.
        return !mIsFadingOut;
    }

    // 0x827EDF90
    const rw::math::vpu::Vector3 &GetActorVelocity() const
    {
        return mVelocity;
    }

    // 0x827EDFA0
    int GetCurrentNodeIndex() const
    {
        return mCurrentNodeIndex;
    }

    // 0x827EDFB0
    float GetPathWidthRatio() const
    {
        return mPathWidthRatio;
    }

    // 0x827EDFC0
    PathFollowing::Influence &GetInfluence()
    {
        return mInfluence;
    }

    // 0x827EDFD0
    void SetLocalWorldIsLoaded(const bool loaded)
    {
        const bool wasLoaded = mLocalWorldIsLoaded;
        mLocalWorldIsLoaded = loaded;

        // The cached deck transform is only valid while the skater's surroundings are loaded.
        if (wasLoaded && !loaded)
        {
            mHasCachedDeckTransformForPhysics = false;
        }
    }

    static bool CanSubstituteTricks(int trickIndexA, int trickIndexB);

    void TriggerGesture(EGestureType gestureType, bool guaranteed);

    void Draw(const Sk8::Actor *actor) const;

private:
    bool CanSkateCurrently() const;

    void PreUpdate(const Sk8::Actor *actor);

    void Update(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents, AIOut *aiOut);

    void PostUpdate(const Sk8::Actor *actor);

    void CalculateRubberBandingForRace(const Sk8::Actor *actor, Sk8::Challenge::cChallengeStatus &challengeStatus);

    void CalculateRubberBandingForFollow(const Sk8::Actor *aIActor, const Sk8::Actor *playerActor);

    void UpdateRubberBanding(const Sk8::Actor *actor);

    void FullReset();

    void MinimalReset();

    void ChangePath(const Sk8::AIPath::AIPathID &pathID, int newIndex);

    bool AdjustDesiredSpeed(float desiredSpeedIn, float &desiredSpeedOut);

    bool NextTrickWillBeNollieType(const Sk8::AIPath::Node *trickNode);

    void CheckForImpendingTrick();

    void SetManualIntent(Sk8::Score::EScorableID trickScorable);

    void SetTrickIntent(Sk8::Intents *actionGraphIntents, Sk8::Score::EScorableID trickScorable, int nodeIndex);

    Sk8::Score::EScorableID GetSuitableTrick(Sk8::Score::ETrickType trickType, Sk8::Score::EScorableID trickScorable);

    float GetSuitableYawForTrick(float originalYaw);

    const Sk8::AIPath::Node *GetTrickNodeCrossed(int &outTrickNodeIndex) const;

    void SetPerFrameGrabIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents);

    void SetPerFrameAerialTrickIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents);

    void GeneratePerFrameTrickIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents);

    Sk8::Score::EScorableID RandomTrickSwap(const Sk8::AIPath::Node *trickNode, int trickNodeIndex);

    Sk8::Score::EScorableID TrickPatternTrickSwap(const Sk8::AIPath::Node *trickNode, int trickNodeIndex);

    Sk8::Score::EScorableID GetRecordedAerialScorable(Sk8::Score::EScorableID trickScorable, int trickNodeIndex);

    bool StartGrindTrick(Sk8::Intents *actionGraphIntents, const Sk8::AIPath::Node *trickNode, int trickNodeIndex);

    bool StartSlideTrick(Sk8::Intents *actionGraphIntents, const Sk8::AIPath::Node *trickNode, int trickNodeIndex);

    bool StartManualTrick(Sk8::Intents *actionGraphIntents, const Sk8::AIPath::Node *trickNode, int trickNodeIndex);

    bool StartGrabTrick(Sk8::Intents *actionGraphIntents, const Sk8::AIPath::Node *trickNode, int trickNodeIndex);

    bool StartAerialTrick(Sk8::Intents *actionGraphIntents, const Sk8::AIPath::Node *trickNode, int trickNodeIndex);

    bool StartWipeout(Sk8::Intents *actionGraphIntents);

    void GenerateTrickIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents);

    void UpdateAirborneStatus(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents);

    void CalculatePathDeviation(Sk8::Actor *actor);

    void CalculateRequiredBoardAdjustForLanding();

    void GenerateGestureIntents(Sk8::Intents *actionGraphIntents, AIOut *aiOut);

    void GenerateTurnIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents);

    void GenerateTurnIntentsAir(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents);

    void GenerateTurnIntentsGround(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents);

    void GeneratePushIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents, float desiredSpeed, float gradient);

    void GenerateBrakeIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents, float desiredSpeed, float gradient);

    void GenerateSpeedIntents(Sk8::Actor *actor, Sk8::Intents *actionGraphIntents);

    void UpdateVelocity(const Sk8::Actor *actor);

    unsigned int PickBestPath(const Sk8::Actor *actor, const Sk8::AIPath::PathQueryResult *pathQueryResults, unsigned int resultCount);

    unsigned int CalculatePathScore(const Sk8::Actor *actor, const Sk8::AIPath::Path *path, int nodeIndex, float ambitionLevel);

    void CalculatePathAmbitionLevels(Sk8::AIPath::PathQueryResult *queryResults, int numQueryResults);

    void CheckForBranch(const Sk8::Actor *actor);

    void FindNewPath(const Sk8::Actor *actor, const rw::math::vpu::Vector3 &pos);

    void AttemptToUnstickSkater(const Sk8::Actor *actor);

    void AdvanceAndBranch(const Sk8::Actor *actor);

    void UpdateNodes(const Sk8::Actor *actor);

    void CalculatePathWidthRatio(const Sk8::Actor *actor);

    void AddTrajectory(Sk8::Physics::AIPhysicsInput &outAiPhysicsInput);

    void BlendToPath(Sk8::Actor *actor);

    void GeneratePhysicsInput(Sk8::Actor *actor, const Sk8::AIPath::InterpolatedNode &node, Sk8::Physics::AIPhysicsInput &aiPhysicsInput);

    void AttemptToJoinPath(const Sk8::Actor *actor);

    void JoinPath(const Sk8::AIPath::InterpolatedNode &node);

    void LeavePath();

    void UpdateApproximatedNode(const Sk8::Actor *actor);

    void UpdatePredictedNode(const Sk8::Actor *actor);

    void TeleportToNode(Sk8::Actor *actor, int nodeIndex);

    rw::math::vpu::Matrix44Affine GetSpawnLocation(Sk8::Actor *actor);

    void TeleportToSpawnLocator(Sk8::Actor *actor);

    void SetLookAheadNode(Sk8::AIPath::Node *node, int nodeIndex, float nodeRatio, float frameAdvanceCount);

    void SetLookAheadNode(Sk8::AIPath::InterpolatedNode *node, int nodeIndex, float nodeRatio, float frameAdvanceCount);

    bool ShouldRespawnOnPath(const Sk8::Actor *actor) const;

    void UpdateWipingOut(Sk8::Actor *actor);

    void UpdateSettling(Sk8::Actor *actor);

    int FindRespawnNode();

    void WipeoutBegin(Sk8::Actor *actor);

    void WipeoutEnd(Sk8::Actor *actor);

    void HandleWipeouts(Sk8::Actor *actor);

    rw::math::vpu::Matrix44Affine GetCachedDeckTransformForPhysics(const Sk8::Actor *actor);

    void FullDebugDraw(Sk8::Debug::DebugOverlay &debugOverlay, const Sk8::Actor *actor) const;

    void DrawTextItems(Sk8::Debug::DebugOverlay &debugOverlay, const Sk8::Actor *actor) const;

    void DrawPathItems(Sk8::Debug::DebugOverlay &debugOverlay, const Sk8::Actor *actor) const;
};

rw::math::vpu::Vector3 GetPushDirection(const Sk8::Actor *actor);

bool IsNollieType(Sk8::Score::EScorableID scorableID);

bool DoTrickTypesRoughlyMatch(Sk8::Score::ETrickType trickTypeA, Sk8::Score::ETrickType trickTypeB);

bool IsDoubleGrab(Sk8::Score::EScorableID grabScorableID);

bool IsFSGrab(Sk8::Score::EScorableID grabScorableID);

bool IsRightGrab(Sk8::Score::EScorableID grabScorableID);

bool DoesGrabRequireDismount(Sk8::Score::EScorableID grabScorableID);

bool IsMultiFlipTrickSequence(Sk8::Score::EScorableID trickScorable1, Sk8::Score::EScorableID trickScorable2);

bool IsMultiFlipTrick(Sk8::Score::EScorableID trickScorable);

float MinimumAngleBetweenVectors(const rw::math::vpu::Vector3 &vectorA, const rw::math::vpu::Vector3 &vectorB, const rw::math::vpu::Vector3 &axis);

rw::math::vpu::Vector3 RemoveComponentFromVector(const rw::math::vpu::Vector3 &inVec, const rw::math::vpu::Vector3 &componentVec);

float NormalizeYawDifference(float yawDifference);

float CalculateGradient(const rw::math::vpu::Vector3 &futurePosition, const rw::math::vpu::Vector3 &currentPosition);

float GetClosestObstacleDistanceSquared(const rw::math::vpu::Matrix44Affine &spawnMatrix, Sk8::Actor *thisActor);

bool IsInSkateChallenge();

bool IsChallengeAiInTutorialChallenge(const Sk8::Actor *actor);

bool IsInFollowChallenge();

bool IsInRaceChallenge();

float GetMaxWipeoutDurationInSeconds();

const char *AIClientTypeToString(AIClientType aiClientType);

} // namespace AI
} // namespace Sk8

#endif // AI_PATHCONTROLLER_H
