// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Challenge status: the skaters taking part in a challenge (times, laps, way points, scores,
/// rankings), the race way points and the challenge attribute types.

#ifndef CHALLENGE_CHALLENGESTATUS_H
#define CHALLENGE_CHALLENGESTATUS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "racegates.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "sk8extern/challenge/camerapaninfo.h"
#include "util/random.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/colour.h"

namespace Sk8 {
namespace Challenge {

/// Challenge types (the challenges attribute class's type field; the online back end keeps the
/// type of the current event).
enum eChallengeTypes
{
    eChallengeTypes_Tutorial = 0,
    eChallengeTypes_PointContest = 1,
    eChallengeTypes_Demo = 2,
    eChallengeTypes_Risk = 3,
    eChallengeTypes_SKATE = 4,
    eChallengeTypes_SKATE_Multi = 5,
    eChallengeTypes_Photo = 6,
    eChallengeTypes_Film = 7,
    eChallengeTypes_BestTrick = 8,
    eChallengeTypes_OwnTheSpot = 9,
    eChallengeTypes_Slalom = 10,
    eChallengeTypes_Slide = 11,
    eChallengeTypes_Lap = 12,
    eChallengeTypes_Gate = 13,
    eChallengeTypes_Favour = 14,
    eChallengeTypes_Jam = 15,
    eChallengeTypes_Crash = 16,
    eChallengeTypes_Security = 17,
    eChallengeTypes_Point2PointRace = 18,
    eChallengeTypes_DeathRace = 19,
    eChallengeTypes_SpotRace = 20,
    eChallengeTypes_LastManStanding = 21,
    eChallengeTypes_OnlineFreeSkate = 22,
    eChallengeTypes_Follow = 23,
    eChallengeTypes_TrainStation = 24,
    eChallengeTypes_SkateShop = 25,
    eChallengeTypes_MegaRamp = 26,
    eChallengeTypes_StreetSkating = 27,
    eChallengeTypes_Pro = 28,
    eChallengeTypes_Teleporter = 29,
    eChallengeTypes_Goto = 30,
    eChallengeTypes_Count = 31,
    eChallengeTypes_Unknown = 32,
};

} // namespace Challenge
} // namespace Sk8

// Included after eChallengeTypes: through the former global PDB type header each of these includes be/be_online.h,
// which includes this header (skipped then) and needs eChallengeTypes. command/commanddata.h
// declares PLAYER_COUNT.
#include "audio/music/musictasks.h"
#include "be/be_common.h"
#include "command/commanddata.h"
#include "entity/SkaterManager.h"

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {

class Actor;
namespace Challenge {

class cChallengeStatus;
class cChallengeTimerManager;

/// Challenge types of the progression (best trick, death race, film, photo, S.K.A.T.E. ...).
enum ChallengeType
{
    CT_BESTTRICK = 0,
    CT_DEATHRACE = 1,
    CT_DEMO = 2,
    CT_FILM = 3,
    CT_FOLLOWLEADER = 4,
    CT_JAM = 5,
    CT_PHOTO = 6,
    CT_POINTCONTEST = 7,
    CT_POINTTOPOINT = 8,
    CT_SECURITY = 9,
    CT_PROCHALLENGE = 10,
    CT_OWNSPOT = 11,
    CT_TUTORIAL = 12,
    CT_SKATE = 13,
    CT_STREETSKATING = 14,
    CT_COUNT = 15,
    CT_WILDCARD = 16,
    CT_MAX = 17,
};

/// Career progression paths (hero, anti-hero ...).
enum ProgressionPath
{
    PP_AMBIENT = 0,
    PP_HERO = 1,
    PP_ANTIHERO = 2,
    PP_TEST = 3,
    PP_FREEPLAY = 4,
    PP_COUNT = 5,
    PP_WILDCARD = 6,
    PP_WILDCARD_AMBIENT_ONLY = 7,
};

/// Career progression ranks (amateur, pro ...).
enum ProgressionRank
{
    PR_UNKNOWN = 0,
    PR_AMATEUR = 1,
    PR_PRO = 2,
    PR_NONE = 3,
    PR_PATHEND = 4,
    PR_COUNT = 5,
    PR_WILDCARD = 6,
};

/// One skater's state in the current challenge: race, lap and penalty times, way points hit and
/// missed, laps, score, ranking and how the skater left the challenge (DNF, DQF, disconnected).
class SkaterInfo
{
    // cChallengeStatus sets the slot, name and race estimates directly (the PDB keeps no friends).
    friend class cChallengeStatus;

    bool mValidSkater;
    int mPlayerIndex;
    float mRaceTime;
    float mLapTime;
    float mLapStartTime;
    float mPenaltyTime;
    float mLastWayPointTime;
    float mSplitTime;
    float mEstimatedTimeToFinish;
    float mLastLapTime;
    float mPctComplete;
    int mLapsCompleted;
    int mWayPointsHitThisLap;
    int mWayPointMissedThisLap;
    int mWayPointMissed;
    int mLastWayPoint;
    int mNextWayPoint;
    int mHighestScore;
    int mCurrentScore;
    bool mIsInChallenge;
    bool mKnockedOut;
    bool mOnTurn;
    bool mDisconnected;
    bool mDNF;
    bool mDQF;
    bool mFinished;
    int mRanking;
    char mNameBuf[256];
    bool mCloseToPlayer;
    float mDistanceToNWP;
    static cChallengeStatus *status;

public:
    // 0x829BEB50 (the stores of InitData, inlined)
    SkaterInfo()
    {
        InitData();
    }

    // 0x828BD758
    ~SkaterInfo()
    {
    }

    // 0x829B2148
    int GetPlayerIndex() const
    {
        return mPlayerIndex;
    }

    // 0x829B2158
    bool GetIsInChallenge() const
    {
        return mIsInChallenge;
    }

    // 0x829B2168
    bool GetIsValid() const
    {
        return mValidSkater;
    }

    bool GetIsOnTurn() const;

    // 0x829B2178
    bool GetIsDisconnected() const
    {
        return mDisconnected;
    }

    // 0x829B2188
    bool GetIsDNF() const
    {
        return mDNF;
    }

    // 0x829B2198
    bool GetIsDQF() const
    {
        return mDQF;
    }

    // 0x829B21A8
    bool GetIsFinished() const
    {
        return mFinished;
    }

    // 0x829B21B8
    int GetScore() const
    {
        return mCurrentScore;
    }

    // 0x828BD760
    int GetRanking() const
    {
        return mRanking;
    }

    // 0x828BD770
    int GetLapsCompleted() const
    {
        return mLapsCompleted;
    }

    // 0x828BD780
    int GetWayPointMissed() const
    {
        return mWayPointMissed;
    }

    // 0x829B21C8
    float GetPenaltyTime() const
    {
        return mPenaltyTime;
    }

    // 0x829B21D8
    float GetChallengeTime() const
    {
        return mPenaltyTime + mRaceTime;
    }

    // 0x829B21F0
    float GetRawChallengeTime() const
    {
        return mRaceTime;
    }

    // 0x828BD790
    float GetLapTime() const
    {
        return mLapTime;
    }

    // 0x838EA318
    float GetLastLapTime() const
    {
        return mLastLapTime;
    }

    // 0x829B2200
    float GetLapStartTime() const
    {
        return mLapStartTime;
    }

    // 0x827EEE60
    float GetEstimatedTimeToFinish() const
    {
        return mEstimatedTimeToFinish;
    }

    // 0x828BD7A0
    float GetSplitTime() const
    {
        return mSplitTime;
    }

    // 0x828BD7B0
    int GetLastWayPoint() const
    {
        return mLastWayPoint;
    }

    // 0x829B2210
    int GetNextWayPoint() const
    {
        return mNextWayPoint;
    }

    const char *GetName();

    void StartChallenge();

    void StopChallenge();

    void StartLap();

    // 0x829B2220
    void HitWayPoint(int index, float time)
    {
        mLastWayPointTime = time;
        mLastWayPoint = index;
    }

    void SetIsInChallenge(bool);

    void SetIsValid(bool);

    void SetIsOnTurn(bool);

    // 0x829B2230
    void SetIsDisconnected(bool disconnected)
    {
        mDisconnected = disconnected;
    }

    // 0x829B2240
    void SetIsDNF(bool dnf)
    {
        mDNF = dnf;
    }

    // 0x82F9A318
    void SetIsDQF(bool dqf)
    {
        mDQF = dqf;
    }

    // 0x829B2250
    void SetIsFinished(bool finished)
    {
        mFinished = finished;
    }

    // 0x829B2260
    void SetRanking(int ranking)
    {
        mRanking = ranking;
    }

    void AddScore(int);

    // 0x829B2270
    void SetScore(int score)
    {
        mCurrentScore = score;
    }

    // 0x82F9A328
    void SetLapsCompleted(int lap)
    {
        mLapsCompleted = lap;
    }

    // 0x829B2280
    void SetWayPointMissed(int num)
    {
        mWayPointMissed = num;
    }

    void SetLastWayPoint(int);

    // 0x82F9A338
    void SetNextWayPoint(int idx)
    {
        mNextWayPoint = idx;
    }

    void SetLastWayPointTime(float);

    // 0x829B2290
    void SetRawChallengeTime(float time)
    {
        mRaceTime = time;
    }

    // 0x829B22A0
    void SetPenaltyTime(float time)
    {
        mPenaltyTime = time;
    }

    // 0x829B22B0
    void SetLapTime(float time)
    {
        mLapTime = time;
    }

    // 0x829B22C0
    void SetLastLapTime(float time)
    {
        mLastLapTime = time;
    }

    // 0x829B22D0
    void SetLapStartTime(float time)
    {
        mLapStartTime = time;
    }

    // 0x829B22E0
    void SetSplitTime(float time)
    {
        mSplitTime = time;
    }

    /**
      \brief Resets the skater to an empty, invalid slot (no player, no name) in the challenge,
             with no progress.
    */
    // 0x829B92B0 (ResetChallengeProgress inlined)
    void InitData()
    {
        mValidSkater = false;
        mPlayerIndex = -1;
        mIsInChallenge = true;
        mOnTurn = false;
        mDisconnected = false;
        mRanking = 0;
        mNameBuf[0] = '\0';
        ResetChallengeProgress();
    }

    /**
      \brief Clears the skater's progress (times, laps, way points, scores, finish state) and keeps
             the slot (player, name, ranking, connection).
    */
    // 0x829B22F0
    void ResetChallengeProgress()
    {
        mRaceTime = 0.0f;
        mLapTime = 0.0f;
        mLapStartTime = 0.0f;
        mPenaltyTime = 0.0f;
        mPctComplete = 0.0f;
        mLastWayPointTime = 0.0f;
        mSplitTime = 0.0f;
        mEstimatedTimeToFinish = 0.0f;
        mLastLapTime = 0.0f;
        mDistanceToNWP = 0.0f;
        mLapsCompleted = 0;
        mWayPointsHitThisLap = 0;
        mLastWayPoint = 0;
        mNextWayPoint = 0;
        mWayPointMissedThisLap = 0;
        mWayPointMissed = 0;
        mHighestScore = 0;
        mCurrentScore = 0;
        mKnockedOut = false;
        mDNF = false;
        mDQF = false;
        mFinished = false;
        mCloseToPlayer = false;
    }
};

/// Sort predicates for player indices (the rankings): by race time and by score of the skaters in
/// the simulation's challenge status.
struct SortByRaceTime
{
    bool operator()(const int idx1, const int idx2) const;
};

struct SortByScore
{
    bool operator()(const int idx1, const int idx2) const;
};

/// A race way point: the trigger volume that marks it, its type (check point, start or finish
/// line), its state for the race and its distance from the start along the course.
class WayPoint
{
public:
    /// What the way point marks on the course.
    enum eWayPointType
    {
        kWayPointType_Invalid = 0,
        kWayPointType_CheckPoint = 1,
        kWayPointType_StartLine = 2,
        kWayPointType_FinishLine = 3,
        kWayPointType_StartAndFinishLine = 4,
        kWayPointType_Count = 5,
    };

    /// The way point's state in the race (first or second target, active, inactive).
    enum eWayPointState
    {
        kWayPointState_Invalid = 0,
        kWayPointState_FirstTarget = 1,
        kWayPointState_SecondTarget = 2,
        kWayPointState_Active = 3,
        kWayPointState_Inactive = 4,
        kWayPointState_Count = 5,
    };

private:
    unsigned __int64 mTriggerID;
    WayPoint::eWayPointType mWayPointType;
    WayPoint::eWayPointState mState;
    float mDistToStart;

public:
    // 0x829BEC08 (the stores of InitData, inlined)
    WayPoint()
    {
        InitData();
    }

    // 0x829B9368
    void InitData()
    {
        mTriggerID = 0;
        mWayPointType = kWayPointType_Invalid;
        mState = kWayPointState_Invalid;
        mDistToStart = 0.0f;
    }

    // 0x829B2378
    void ResetState()
    {
        mState = kWayPointState_Invalid;
    }

    // The assert reports line 211 of the original header (#line).
    // 0x829B2388
#line 209
    void SetTriggerID(unsigned __int64 id)
    {
        XCORE_ASSERT(id != NULL);
        mTriggerID = id;
    }

    // 0x829B2400
    unsigned __int64 GetTriggerID() const
    {
        return mTriggerID;
    }

    // 0x829B2410
    void SetType(WayPoint::eWayPointType pointType)
    {
        mWayPointType = pointType;
    }

    // 0x829B2420
    WayPoint::eWayPointType GetType() const
    {
        return mWayPointType;
    }

    // 0x829B2430
    void SetState(WayPoint::eWayPointState state)
    {
        mState = state;
    }

    // 0x829B2440
    WayPoint::eWayPointState GetState() const
    {
        return mState;
    }

    // 0x829B2450
    void SetDistToStart(float dist)
    {
        mDistToStart = dist;
    }

    // 0x829B2460
    float GetDistToStart() const
    {
        return mDistToStart;
    }
};

/// The running challenge's status: its skaters (up to PLAYER_COUNT) and their rankings, laps and
/// way points (up to 40), the visible race gates, the master and expiring timers and rounds.
/// Watches the skater manager for created skaters.
class cChallengeStatus : private Sk8::ISkaterObserver
{
    // SkaterInfo::StartChallenge/StopChallenge read mIsRaceChallenge (the PDB keeps no friends).
    friend class SkaterInfo;

public:
    /// Free skating or in a challenge.
    enum SkateMode
    {
        kPlayMode_Invalid = 0,
        kPlayMode_FreeSkating = 1,
        kPlayMode_Challenging = 2,
    };

private:
    bool mTurnBased;
    int mNumSkater;
    SkaterInfo mSkaterInfo[7];
    int mSkaterRanks[7];
    bool mRankingDF;
    float mRaceLength;
    float mLapLength;
    int mNumLaps;
    int mMasterTimerID;
    int mExpiringTimerID;
    cChallengeStatus::SkateMode mPlayMode;
    int mNumWayPoints;
    WayPoint mWayPoint[40];
    int mLocalPlayerID;
    bool mInitialized;
    bool mIsRaceChallenge;
    int mCurrentRound;
    tRaceGateInfo mVisibleGates[5];
    unsigned int mNumVisibleGates;
    float mPassingMonitorTimer;
    float mLastGateTimeBonus;
    cChallengeTimerManager *mTimeManager;
    Sk8::BE::CommonBackEnd::GameInfo *mGameInfo;
    Sk8::Random mRandom;

public:
    cChallengeStatus();

    // 0x829B2470
    virtual ~cChallengeStatus()
    {
    }

    void Init();

    void DeInit();

    unsigned __int64 GetChallengeKey() const;

    ChallengeRuntime::cActivity *GetChallengeActivity() const;

    void SetupChallenge();

    void ResetProgress();

    void PurgeChallenge();

    bool GetIsTurnBased() const;

    void SetIsTurnBased(bool);

    void AddTriggerVolume(const pegasus::tTriggerInstance *instance);

    void RemoveTriggerVolume(const pegasus::tTriggerInstance *instance);

    void UpdateTriggerVolume(const pegasus::tTriggerInstance *instance, bool isAdding);

    void AddSkater(int playerIndex);

    // 0x828BD7C0
    int GetNumSkaters() const
    {
        return mNumSkater;
    }

    void ClearSkaters();

    // The asserts below report lines 256, 257, 260 and 262 of the original header, where these
    // members were one-liners (#line); the const GetSkaterInfo came first there.
    // 0x829B2488
#line 254
    const SkaterInfo &GetSkaterInfo(int playerIndex) const
    {
        XCORE_ASSERT(playerIndex>-1 && playerIndex<PLAYER_COUNT);
        return mSkaterInfo[playerIndex];
    }

    // 0x827EEE80
#line 255
    SkaterInfo &GetSkaterInfo(int playerIndex)
    {
        XCORE_ASSERT(playerIndex>-1 && playerIndex<PLAYER_COUNT);
        return mSkaterInfo[playerIndex];
    }

    void SetSkaterScore(int playerIndex, int score);

    // 0x829B2510
#line 258
    SkaterInfo &GetSkaterInfoByRank(int rank)
    {
        XCORE_ASSERT(rank>-1 && rank < PLAYER_COUNT);
        return mSkaterInfo[mSkaterRanks[rank]];
    }

    void CalculateRankings();

    // 0x82F9A348
#line 260
    int GetPlayerIDByRank(int rank)
    {
        XCORE_ASSERT(rank>-1 && rank < mNumSkater);
        return mSkaterRanks[rank];
    }

    // 0x82F9A3D8
    void SetRankingDF(bool dirty)
    {
        mRankingDF = dirty;
    }

    bool GetRankingDF() const;

    bool GetIsLocalPlayerWon() const;

    float GetRaceLength() const;

    float GetLapLength() const;

    // 0x83836548
    int GetNumLaps() const
    {
        return mNumLaps;
    }

    // 0x83836558
    int GetNumWayPoints() const
    {
        return mNumWayPoints;
    }

    int GetTotalNumWayPoints() const;

    int GetMaxAllowedGateMissing() const;

    bool GetIsGatesMissingDisabled() const;

    // 0x838364E8
    int GetCurrentRound() const
    {
        return mCurrentRound;
    }

    // 0x82F9A3E8
    void SetCurrentRound(int round)
    {
        mCurrentRound = round;
    }

    int GetNumRounds() const;

    void ChallengeStart();

    void ChallengeStop();

    void GameplayStart();

    void GameplayStop();

    void SetLocalPlayerID(int);

    // 0x827EEF08
    int GetLocalPlayerID() const
    {
        return mLocalPlayerID;
    }

    bool GetInitialized() const;

    void Update(float dT);

    float GetChallengeTime() const;

    float GetExpiringTime() const;

    // 0x82F9A3F8
    void SetExpiringTimer(int timer)
    {
        mExpiringTimerID = timer;
    }

    // 0x82F9A408
    void SetLastGateTimeBonus(float timeBonus)
    {
        mLastGateTimeBonus = timeBonus;
    }

    float GetLastGateTimeBonus();

    void ClearWayPoints();

    void AddWayPoint(unsigned __int64 triggerID, WayPoint::eWayPointType waypointType, float distToStart);

    unsigned __int64 GetWayPointTriggerID(int);

    void PlayerHitWayPoint(int playerID, int wayPointIdx, float time);

    void PlayerHitWayPoint(int playerID, int wayPointIdx);

    void PlayerMissedWayPoints(int playerID, int count);

    bool GetAllHumanFinished();

    void FinalizeResult();

    void PushPlayerDataToBE();

    int GetRandomNumber(int intMaxNumber);

    int GetRandomNumberRange(int intMinNumber, int intMaxNumber);

private:
    void ResetData();

    void DetermineRaceLength();

    float DistBetweenTR(unsigned __int64 triggerA, unsigned __int64 triggerB);

    rw::math::vpu::Vector3 GetPostionFromTR(unsigned __int64 triggerID);

    float GetRotationFromTR(unsigned __int64 triggerID);

    void DebugDrawWayPoint(unsigned __int64 triggerID, xcore::tRGBA color, const char *label) const;

    void ActorObserver(const Sk8::Actor *actor);

    void SetRaceBehavior(Sk8::Actor *actor);

    void ClearAllAIBehavior();

public:
    void ForceSkaterStop(Sk8::Actor *actor, bool onoff);

    void ForceSkaterStop(int playerIndex, bool onoff);

    void ForceAIControlPlayer(Sk8::Actor *actor, bool onoff);

    void SkaterLeaveOnlineGame(int playerIndex);

    void SkaterJoinOnlineGame(int playerIndex);

    void PlayerDisconnectOnlineGame();

private:
    void updatePassingMonitor(float dT);

    virtual void OnSkaterCreated(const Sk8::Actor *actor);

    // 0x829C0680
    virtual void OnSkaterDestroyed(const Sk8::Actor *actor)
    {
    }

    // 0x829C0688
    virtual void OnLocalSkaterChanged(const Sk8::Actor *actor)
    {
    }

public:
    unsigned int GetNumActiveRaceGates() const;

    const tRaceGateInfo &GetRaceGate(unsigned int index) const;
};

/// Challenge attribute enumerations: field types of the challenges attribute class
/// (Attrib::Gen::challenges) and of the challenge runtime (boundaries, asset loading, flow, kinds,
/// modes, timers, transitions, challenge types, pros, indicators, music playlists).
enum eBoundaryType
{
    eWorldPainter = 0,
    eVolumeTrigger = 1,
};

enum eChallengeAssetLoadType
{
    eChallengeAssetLoadType_WaitForChallengeAcceptToContinueLoad = 0,
    eChallengeAssetLoadType_UninterruptedLoad = 1,
};

enum eChallengeEntityOnStartType
{
    eChallengeEntityOnStartType_Remove = 0,
    eChallengeEntityOnStartType_Keep = 1,
    eChallengeEntityOnStartType_AlternateLocation = 2,
};

enum eChallengeFlow
{
    eChallengeFlow_Exit = 0,
    eChallengeFlow_Restart = 1,
    eChallengeFlow_Win = 2,
    eChallengeFlow_Lose = 3,
    eChallengeFlow_Kill = 4,
    eChallengeFlow_Count = 5,
};

enum eChallengeKind
{
    eChallengeInfo_None = 0,
    eChallengeInfo_Trick = 1,
    eChallengeInfo_Race = 2,
    eChallengeInfo_Trick_Race = 3,
};

enum eChallengeMode
{
    eChallengeInfo_SinglePlayer = 0,
    eChallengeInfo_Online = 1,
    eChallengeInfo_SinglePlayer_Online = 2,
};

enum eChallengeTimerType
{
    NORMAL = 0,
    HUD_COUNTDOWN = 1,
    HUD_COUNTUP = 2,
    CHALLENGE_TIMER_TYPE_COUNT = 3,
};

enum eChallengeTransitionType
{
    eChallengeTransitionType_Normal = 0,
    eChallengeTransitionType_ToNIS = 1,
    eChallengeTransitionType_ToGameplay = 2,
    eChallengeTransitionType_ToGameplayLoadScreen = 3,
    eChallengeTransitionType_ToChallengeAssetLoad = 4,
    eChallengeTransitionType_ToFESignup = 5,
    eChallengeTransitionType__Count = 6,
};

enum eFilmChallengeType
{
    eFilmChallengeType_NoLine = 0,
    eFilmChallengeType_Regular = 1,
    eFilmChallengeType_CompleteLine = 2,
    eFilmChallengeType_Count = 3,
};

enum eGlobalChallengeFilterMode
{
    eGlobalChallengeFilterMode_All = 0,
    eGlobalChallengeFilterMode_PassedPrereq = 1,
    eGlobalChallengeFilterMode_Count = 2,
};

enum eGlobalType
{
    eGlobalType_None = 0,
    eGlobalType_Location = 1,
    eGlobalType_Full = 2,
    eGlobalType_SignUp = 3,
    eGlobalType_ProgressionLaunch = 4,
    eGlobalType_LocationToSignUp = 5,
};

enum ePhotoChallengePhotoType
{
    ePhotoChallengePhotoType_Default = 0,
    ePhotoChallengePhotoType_Coverage = 1,
    ePhotoChallengePhotoType_HiddenCoverage = 2,
    ePhotoChallengePhotoType_Count = 3,
};

enum ePointOfInterestType
{
    ePointOfInterestType_Invalid = 0,
    ePointOfInterestType_Character = 1,
    ePointOfInterestType_SignUp = 2,
};

enum eProChallengePros
{
    eProChallengePro_Ladd = 0,
    eProChallengePro_Rodriquez = 1,
    eProChallengePro_Duffy = 2,
    eProChallengePro_Cole = 3,
    eProChallengePro_Dill = 4,
    eProChallengePro_Caroll = 5,
    eProChallengePro_Gonzales = 6,
    eProChallengePro_Way = 7,
    eProChallengePro_Haslam = 8,
    eProChallengePro_Chalmers = 9,
    eProChallengePro_Gallant = 10,
    eProChallengePro_Mackay = 11,
    eProChallengePro_Smith = 12,
    eProChallengePro_Kennedy = 13,
    eProChallengePro_Hsu = 14,
    eProChallengePro_Dyrdek = 15,
    eProChallengePro_Boykin = 16,
    eProChallengePro_Rattray = 17,
    eProChallengePro_Boulala = 18,
    eProChallengePro_Busenitz = 19,
    eProChallengePros_Count = 20,
};

enum eProChallengeType
{
    eProChallengeType_Goal01_BeatABD = 0,
    eProChallengeType_Goal02_GrindDist = 1,
    eProChallengeType_Goal03_JumpGap = 2,
    eProChallengeType_Goal04_TrickInSpot = 3,
    eProChallengeType_Goal05_BeatABDSecurity = 4,
    eProChallengeType_Goal06_LineTimerSpots = 5,
    eProChallengeType_Goal07_TrickPattern = 6,
    eProChallengeType_Goal08_LineTimerXSpots = 7,
    eProChallengeType_Count = 8,
};

enum eSk8ChallengeIndicators
{
    eSk8ChallengeIndicators_None = 0,
    eSk8ChallengeIndicators_Signup_Thrasher = 1,
    eSk8ChallengeIndicators_Signup_SBM = 2,
    eSk8ChallengeIndicators_Signup_Tutorial = 3,
    eSk8ChallengeIndicators_Obstacle = 4,
    eSk8ChallengeIndicators_RaceNextGate = 5,
    eSk8ChallengeIndicators_RaceGates = 6,
    eSk8ChallengeIndicators_RaceFinish = 7,
    eSk8ChallengeIndicators_SpotNextGates = 8,
    eSk8ChallengeIndicators_SpotGates = 9,
    eSk8ChallengeIndicators_SpotFinish = 10,
    eSk8ChallengeIndicators_ChallengeBoundary = 11,
    eSk8ChallengeIndicators_FollowMeTarget = 12,
    eSk8ChallengeIndicators_Teleporter = 13,
    eSk8ChallengeIndicators_PinchPoint = 14,
    eSk8ChallengeIndicators_Max = 15,
    eSk8ChallengeIndicators_Unknown = 16,
};

enum eSk8ChallengeMusicPlaylist
{
    eSk8ChallengeMusicPlaylist_CommunityCenter = 0,
    eSk8ChallengeMusicPlaylist_DannyWay = 1,
    eSk8ChallengeMusicPlaylist_DIY_Bowl = 2,
    eSk8ChallengeMusicPlaylist_HalfPipe = 3,
    eSk8ChallengeMusicPlaylist_Library = 4,
    eSk8ChallengeMusicPlaylist_Matrix = 5,
    eSk8ChallengeMusicPlaylist_Pool = 6,
    eSk8ChallengeMusicPlaylist_Regs = 7,
    eSk8ChallengeMusicPlaylist_SnakeRun = 8,
    eSk8ChallengeMusicPlaylist_Warehouse = 9,
    eSk8ChallengeMusicPlaylist_XGames = 10,
    eSk8ChallengeMusicPlaylist_Max = 11,
};

enum eSk8GlobalChallengeTypes
{
    eSk8GlobalChallengeTypes_Goto = 0,
    eSk8GlobalChallengeTypes_Teleporter = 1,
    eSk8GlobalChallengeTypes_TrainStation = 2,
    eSk8GlobalChallengeTypes_SkateShop = 3,
    eSk8GlobalChallengeTypes_OwnTheSpot = 4,
    eSk8GlobalChallengeTypes_Unknown = 5,
    eSk8GlobalChallengeTypes_Count = 6,
};

enum eSkateChallengeType
{
    eSkateChallengeType_Trick = 0,
    eSkateChallengeType_TrickSequence = 1,
    eSkateChallengeType_TrickType = 2,
    eSkateChallengeType_TrickTypeSequence = 3,
    eSkateChallengeType_Count = 4,
};

/// Challenge attribute structures: field types of the challenges attribute class (camera pans,
/// competitors, speech, trick sequences, film objectives, locations, models, round paths, trigger,
/// unlockable and way point instance IDs, visual editor data) and the per-type challenge templates.
struct sChallengeTemplates
{
    eChallengeTypes mType;
    const char *mNoPathIcon;
    const char *mHeroIcon;
    const char *mAntiHeroIcon;
    const char *mTitle;
    const char *mDescription;
    eChallengeMode mMode;
    eChallengeKind mKind;
};

/// The template of each challenge type, indexed by eChallengeTypes (defined in sk8challengesystem.cpp).
extern sChallengeTemplates gChallengeTemplate[];

struct tCompetitorInfo
{
    const char *ProfileName;
    int intRootCategory;
};

struct tContextSpeechInfo
{
    Sk8::Audio::eSk8Characters speakingCharacter;
    short speechID;
    Sk8::Audio::eSk8Spch_CharID context;
};

struct tTrickSequenceInfo
{
    const char *TrickName1;
    const char *TrickName2;
    const char *TrickName3;
    const char *TrickName4;
    int intTrickNum;
    int intIsType1;
    int intIsType2;
    int intIsType3;
    int intIsType4;
};

struct tFilmMeasurementObjective
{
    int intMeasurementNum;
    Sk8::Score::ETrickMetricType metricType;
    tTrickSequenceInfo trickSequenceInfo;
};

struct tFollowMeSpeechInfo
{
    Sk8::Audio::eSk8Characters speakingCharacter;
    short speechID;
    Sk8::Audio::eSk8Spch_Follow_ID followee;
};

struct tSpeechInfo
{
    Sk8::Audio::eSk8Characters character;
    short speechID;
};

struct tFollowTheLeaderWarningInfo
{
    int minDistance;
    int maxDistance;
    tFollowMeSpeechInfo warningSpeechInfo;
    tSpeechInfo recoverySpeechInfo;
    int timeBeforeWarningPlayed;
    int repeatTime;
};

struct tLocationID
{
    const char *LocationName;
};

struct tModelInfo
{
    const char *ModelName;
};

struct tOwnSpotSpeechInfo
{
    Sk8::Audio::eSk8Characters speakingCharacter;
    short speechID;
    Sk8::Audio::eSk8Spch_Own_Spots spotOwned;
};

/// A point of interest of a challenge (a character or a sign-up spot) and where it is.
struct tPointOfInterest
{
    ePointOfInterestType Type;
    rw::math::vpu::Matrix44Affine Transform;

    tPointOfInterest(ePointOfInterestType, const rw::math::vpu::Matrix44Affine &);

    tPointOfInterest();
};

struct tReplayFrameList
{
    int Count;
    int Frames[10];
};

struct tRoundPaths
{
    const char *PathSubset[50];
    int intFilterDisabled;
    int intAllowDynamic;
};

struct tTrickTypeBonus
{
    const char *TrickTypeName;
    int intPointMultiplier;
};

struct tTriggerVolumeInstanceID
{
    const char *VolumeName;
    unsigned __int64 VolumeID;
};

struct tUnlockableInstanceID
{
    const char *Name;
    unsigned __int64 ID;
};

struct tVisualEditorData
{
    bool isTrigger;
    tLocationID locationData;
    tTriggerVolumeInstanceID triggerData;
    eSk8ChallengeIndicators Indicator;
};

struct tWaypointInstanceID
{
    const char *WaypointName;
    unsigned __int64 WaypointID;
};

const char *TrickTypeToString(Sk8::Score::ETrickType trickType);

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_CHALLENGESTATUS_H
