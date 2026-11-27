// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The skate mission back end: trick, trick-type and sequence tracking for skate challenges.

#ifndef BE_MISSIONS_BE_SKATEMISSION_H
#define BE_MISSIONS_BE_SKATEMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"
#include "util/simpledatastructures.h"
#include "be_mission_constants.h"
namespace Sk8 {
namespace BE {

/// Modifiers of a tracked trick pattern: how many 180 airs were completed and whether stance switched.
class PatternModifiers
{
public:

    PatternModifiers() : mCompletedAir180Count(0), mSwitchedStance(false) {}
    ~PatternModifiers() {}

    int GetCompletedAir180Count() { return mCompletedAir180Count; }
    bool GetSwitchedStance();

    void SetCompletedAir180Count(int completedAir180Count) { mCompletedAir180Count = completedAir180Count; }
    void SetSwitchedStance(bool switchedStance) { mSwitchedStance = switchedStance; }

private:
    int mCompletedAir180Count;
    bool mSwitchedStance;
};

/// Back end of the skate missions: the tricks, trick types and sequences done ("already been done").
class SkateMissionBackEnd : public BaseMissionBackEnd
{
public:
    SkateMissionBackEnd();
    virtual ~SkateMissionBackEnd();

    void Init();
    void Purge();
    void ResetSkateTrackers();
    bool AddSkateTrick(int trickIndex, int playerID);
    bool AddSkateTrickType(Sk8::Score::ETrickType trickType);
    bool AddSkateSequence(int sequenceTrickCount, const Sk8::Quicklist<Sk8::Score::Scorable,4> &scorables);
    bool AddSkateSequenceType(int sequenceTrickCount, const Sk8::Quicklist<Sk8::Score::Scorable,4> &scorables);

    void PrepareForExactTrick();
    void PrepareForTrickType();

    // Leaderboard.
    virtual const char *GetLeaderboardCellText(int row, int column);
    virtual void OnLeaderboardRefresh();
    virtual bool GetLeaderboardDoRefreshOnButtonPress();
    virtual void SetLeaderboardType(eLeaderboardType leaderboardType);

    int GetNumPlayers();
    const char *GetPlayerName(int index);
    int GetPlayerScore(int index);
    int GetPlayerLeader();
    virtual void TrickPeformed(const char *pTrickHAL, bool bSwitchStach);

    // Scratch-pad pattern: the trick sequence being built.
    void SetScratchPadPatternItem(unsigned char index, unsigned char trickIndex);
    int GetScratchPadPatternItemTrickIndex(unsigned char index);
    void SetScratchPadPatternLength(unsigned char length) { mScratchPadPattern.SetLength(length); }

    unsigned char GetScratchPadPatternIndex() { return mScratchPadPatternIndex; }
    void SetScratchPadPatternIndex(unsigned char index) { XCORE_ASSERT(index < kMaxTricksPerSequence); mScratchPadPatternIndex = index; }
    bool GetScratchPadPatternItemStatus(unsigned char index);
    bool CompareScratchPadPatternItem(unsigned char index, unsigned char trickIndex, int spin180Count, bool startedSwitch);

    // Tracked patterns (index < kMaxTracked).
    Sk8::Score::TrickPattern GetTricksDone(int index);
    Sk8::Score::TrickPattern GetTrickSequencesDone(int index) { XCORE_ASSERT(index < kMaxTracked); return mAlreadyBeenDone[index]; }
    Sk8::Score::TrickPattern GetTrickTypeSequencesDone(int index);

    signed char GetAlreadyBeenDoneNum() { return mAlreadyBeenDoneNum; }
    signed char GetAlreadyBeenDoneIndex() { return mAlreadyBeenDoneIndex; }
    const char *GetCurrentTrickText();
    bool IsTrickMirrored();

    unsigned char GetLastTrickLanded() { return mLastTrickLandedTrickIndex; }
    int GetLastSpinCount() const { return mLastSpinCount; }

    // Already-been-done (ABD) patterns.
    int GetABDTrick(int ABDIndex);
    const char *GetABDTrickText(int sequence, int index);
    int GetABDTrickSpinCount(int ABDIndex);
    int GetNumTricksInABD(int sequence);


    const Sk8::Score::TrickPattern *GetABD() { return mAlreadyBeenDone; }

    PatternModifiers *GetPatternModifiers() { return mPatternModifiers; }
    PatternModifiers &GetScratchPadPatternModifiers() { return mScratchPadPatternModifiers; }

protected:
    virtual void GrabDataFromDatabase();

private:
    void IncrementAlreadyBeenDoneNum();

    Sk8::Score::TrickPattern mAlreadyBeenDone[3];
    PatternModifiers mPatternModifiers[3];
    signed char mAlreadyBeenDoneIndex;
    signed char mAlreadyBeenDoneNum;
    unsigned char mTrickTypesDone[12];
    Sk8::Score::TrickPattern mScratchPadPattern;
    PatternModifiers mScratchPadPatternModifiers;
    bool mScratchPadPatternItemStatus[3];
    signed char mScratchPadPatternIndex;
    unsigned char mLastTrickLandedTrickIndex;
    int mLastSpinCount;
    bool mLastSwitched;
    bool mbMirrorGesture;
    char mScratchBuffer[256];
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_SKATEMISSION_H
