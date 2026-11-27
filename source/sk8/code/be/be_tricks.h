// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Tricks back end: trick, sequence and line state and per-trick stats for the front end.

#ifndef BE_BE_TRICKS_H
#define BE_BE_TRICKS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"
#include "be_online.h"

namespace Sk8 {
namespace BE {

/// Back-end module that keeps the skater's trick state for the front end: the current trick and
/// sequence (tTricksInfo), line timer and momentum scores, per-trick attempt/success/wipeout counts
/// and locks, challenge stats, the medical bill after a wipeout and the "jacked" overlay.
class TricksBackEnd : public IBackEndModule
{
public:
    /// Fields of tTricksInfo that can be marked dirty (mDirtyFlags).
    enum eBETrickInfo
    {
        eBETrickInfo_None = 0,
        eBETrickInfo_TrickIndex = 1,
        eBETrickInfo_TrickLanded = 2,
        eBETrickInfo_Score = 3,
        eBETrickInfo_LineTimeLeft = 4,
        eBETrickInfo_LineTimerPaused = 5,
        eBETrickInfo_TrickStance = 6,
        eBETrickInfo_BoardRollCount = 7,
        eBETrickInfo_Skater180Count = 8,
        eBETrickInfo_SkaterFlipCount = 9,
        eBETrickInfo_SequenceID = 10,
        eBETrickInfo_Count = 11,
    };

    /// The current trick, sequence and line, as the front end shows them.
    struct tTricksInfo
    {
        unsigned int mDirtyFlags;
        int mTrickIndex;
        eTrickCompletionStatus mTrickLanded;
        unsigned int mScore;
        float mLineSeconds;
        unsigned short mTrickCount;
        bool mLineTimerPaused;
        eTrickStance mTrickStance;
        bool mbFakie;
        unsigned int mBoardRolls;
        int mSkater180s;
        int mSkaterFlips;
        unsigned int mSequenceID;
        unsigned int mTotalTricksCount;
        float mAirDistance;
        float mAirHeight;
        float mAirStep;
        float mGrindDistance;
        bool mbAerialTrick;
        bool mbTrickStarted;

        // 0x838E5A90
        tTricksInfo()
        {
            Default();
        }

        // 0x838E5AC0
        void Default()
        {
            mDirtyFlags = 0;
            mTrickIndex = -1;
            mTrickLanded = eTrickCompletionStatus_None;
            mScore = 0;
            mLineSeconds = 0.0f;
            mTrickCount = 0;
            mLineTimerPaused = false;
            mTrickStance = eTrickStance_Regular;
            mbFakie = false;
            mBoardRolls = 0;
            mSkater180s = 0;
            mSkaterFlips = 0;
            mSequenceID = 0;
            mTotalTricksCount = 0;
            mAirDistance = 0.0f;
            mAirHeight = 0.0f;
            mAirStep = 0.0f;
            mGrindDistance = 0.0f;
            mbAerialTrick = false;
            mbTrickStarted = false;
        }
    };

    /// Attempt, success and wipeout counts of one trick (or of the challenge), and whether it is locked.
    struct tTrickStatInfo
    {
        unsigned int mAttemptCount;
        unsigned int mSuccessCount;
        unsigned int mWipeoutCount;
        bool mLocked;

        // 0x838E5BE0
        tTrickStatInfo()
        {
            Default();
        }

        // 0x82C1CFB8
        void Default()
        {
            mAttemptCount = 0;
            mSuccessCount = 0;
            mWipeoutCount = 0;
            mLocked = true;
        }
    };

    /// Bones broken in the last wipeout and the state of the medical bill screen.
    struct tMedicalBillInfo
    {
        int mNumBonesBroken;
        bool mIsWipeoutOver;
        bool mHasShownBill;
        bool mShouldShowBill;

        // 0x838E5C10
        tMedicalBillInfo()
        {
            Default();
        }

        // 0x838E5C40
        void Default()
        {
            mNumBonesBroken = 0;
            mIsWipeoutOver = false;
            mHasShownBill = false;
            mShouldShowBill = false;
        }
    };

    /// Whether the skater is "jacked" and the overlay may show.
    struct tJackedInfo
    {
        bool mIsJacked;
        bool mCanShowJackedOverlay;

        // 0x838E5C78
        tJackedInfo()
        {
            Default();
        }

        // 0x838E5CA8
        void Default()
        {
            mIsJacked = false;
            mCanShowJackedOverlay = false;
        }
    };

    static const unsigned int TRICKNAME_MAX;
private:
    bool mIsJacked;
    TricksBackEnd::tJackedInfo mJackedInfo;
    TricksBackEnd::tTricksInfo mTrickInfo;
    TricksBackEnd::tTrickStatInfo mChallengeInfo;
    eastl::map<unsigned int,TricksBackEnd::tTrickStatInfo *,eastl::less<unsigned int>,eastl::allocator> mTrickStatsMap;
    TricksBackEnd::tMedicalBillInfo mMedicalBillInfo;
    float mMultiplier;
    unsigned int mSequenceScore;
    unsigned int mPreMultipliedSequenceScore;
    bool mSequenceSketchy;
    float mLineTimerFirstThresholdScore;
    float mLineTimerSecondThresholdScore;
    float mLineTimerThirdThresholdScore;
    int mLineTimerMaxPoints;
    int mLineTimerPoints;
    int mMomentumScore;
    int mMomentumMaxPoints;
    int mLandedTrickIndex;
    bool mbWipedOut;
    unsigned int mCompletedTrickScore;
    unsigned int mCurrentLineScore;
    float mCurrentPowerSlideLength;
    float mCurrentDropHeight;
    float mCurrentAirTime;
    float mCurrentManualLength;
    float mCurrentSequenceTime;
    float mCurrentLineTime;
    float mCurrentChaseTime;
    unsigned short mCurrentTrickCount;
    bool mbPersonalBestsRecorded;
    bool mbSequenceOn;
    bool mbLineScoreOn;
    bool mbAirOn;
    int mNumCurrentTricks;
    int mNumCurrentLineTricks;
    bool mbInChase;
    bool mbConvertedTrick;
    int mMaxTrickBookTricks;
    int mMaxTrickBookFlipTricks;

public:
    // 0x838E5A00 (the members' constructors run Default; mTrickStatsMap gets the "EASTL map" allocator)
    TricksBackEnd() : IBackEndModule(BE_MODULE_TRICKS)
    {
    }

    // 0x838E5D10
    virtual ~TricksBackEnd()
    {
    }

    virtual void Init();

    virtual void Purge();

    void Update(unsigned int dT);

    void Reset();

    void SetSequenceScoreMultiplier(float scoremultiplier);

    float GetSequenceScoreMultiplier();

    void SetSequenceScore(unsigned int seqscore, bool bForce);

    unsigned int GetSequenceScore();

    void SetMomentumScore(int momoscore);

    int GetMomentumScore();

    void SetSequenceSketchy(bool bSketchy);

    bool GetSequenceSketchy();

    void SetAirDistance(float airdistance);

    float GetAirDistance();

    float GetMaxAirDistance();

    void SetAirHeight(float airheight);

    float GetAirHeight();

    float GetMaxAirHeight();

    void SetGrindDistance(float grindlength);

    float GetGrindDistance();

    float GetMaxGrindDistance();

    void SetAirStepHeight(float airheight);

    float GetAirStepHeight();

    float GetMaxAirStepHeight();

    void EnableAerialTrick(bool bEnable);

    bool IsInAerialTrick();

    void SetTrickStarted(bool bStarted);

    bool IsTrickStarted();

    void SetCurrentTrick(int trickIndex);

    int GetCurrentTrick();

    void SetTrickLanded(eTrickCompletionStatus wipeout);

    eTrickCompletionStatus GetTrickLanded();

    int GetTrickLandedIndex();

    void SetLineScore(const unsigned int linescore);

    unsigned int GetLineScore();

    float GetCurrentLineTime() const;

    float GetCurrentSequenceTime() const;

    bool IsInChase() const;

    float GetCurrentChaseTime() const;

    void IncrementScore(unsigned int scoreInc);

    unsigned int GetScore();

    void SetLineTimePoints(int points);

    int GetLineTimePoints();

    void SetLineTimeLeft(float secondsLeft);

    float GetLineTimeLeft();

    void SetPowerSlideLength(float powerslidelen);

    float GetPowerSlideLength();

    void SetDrop(float drop);

    float GetDrop();

    void SetAirTime(float);

    float GetAirTime();

    void SetTricksInSequence(unsigned short trickCount);

    unsigned short GetTricksInSequence();

    void SetNewCurrentSequenceID();

    unsigned int GetCurrentSequenceID();

    void SetManualLength(float manualLen);

    float GetManualLength();

    void SetLineTimerPauseState(bool isPaused);

    bool GetLineTimerPauseState();

    void SetCurrentStance(eTrickStance stance);

    eTrickStance GetCurrentStance();

    void SetIsFakie(bool bFakie);

    bool GetIsFakie();

    void SetBoardRollCount(unsigned int rolls);

    unsigned int GetBoardRollCount();

    void SetSkater180Count(int num180s);

    int GetSkater180Count();

    void SetSkaterFlipCount(int flips);

    int GetSkaterFlipCount();

    void SetNumBonesBroken(int numBonesBroken);

    int GetNumBonesBroken();

    void SetIsWipeoutOver(bool mIsOver);

    bool GetIsWipeoutOver();

    void SetWipedOut(bool bWipedOut);

    bool GetWipedOut();

    void SetReadyToScore(bool bScore);

    bool GetHasShownMedicalBill();

    void SetHasShownMedicalBill(bool shown);

    bool GetShouldShowMedicalBill();

    void SetShouldShowMedicalBill(bool flag);

    void SetCompletedTrickScore(unsigned int);

    unsigned int GetCompletedTrickScore();

    void EnableAir(bool bEnable);

    unsigned int GetPlayerTotalTrickCount();

    void NewSequenceStarted();

    bool IsSequenceScoreStarted();

    void ClearSequenceScoreStarted();

    void SetConvertedTrick(bool bConverted);

    bool IsConvertedTrick();

    void NewSequenceEnded();

    void NewSequenceJustEnded();

    bool IsSequenceScoreEnded();

    void ClearSequenceScoreEnded();

    unsigned int GetTrickAttemptCount(const char *trickName);

    unsigned int GetTrickSuccessCount(const char *trickName);

    unsigned int GetTrickWipeoutCount(const char *trickName);

    void LoadTrickAttemptCount(const char *trickName, unsigned int count);

    void LoadTrickSuccessCount(const char *trickName, unsigned int count);

    void LoadTrickWipeoutCount(const char *trickName, unsigned int count);

    bool GetTrickLocked(const char *trickName);

    bool UnlockTricks(Sk8::Score::ETrickType category, Sk8::Score::ETrickDifficulty difficulty);

    void PerformAllTricks(Sk8::Score::ETrickType category, Sk8::Score::ETrickDifficulty difficulty);

    bool GetDifficultyLocked(Sk8::Score::ETrickType category, Sk8::Score::ETrickDifficulty difficulty);

    // 0x82C1CFA8
    unsigned int GetChallengeAttemptCount() const
    {
        return mChallengeInfo.mAttemptCount;
    }

    unsigned int GetChallengeSuccessCount() const;

    unsigned int GetChallengeWipeoutCount() const;

    // 0x82C33180 (tTrickStatInfo::Default inlined: the same stores as 0x82C1CFB8)
    void ClearChallengeStats()
    {
        mChallengeInfo.Default();
    }

    float GetLineTimerFirstThreshold();

    float GetLineTimerSecondThreshold();

    float GetLineTimerThirdThreshold();

    int GetLineTimerMaxPoints();

    int GetLineTimerPoints();

    int GetMomentumMaxPoints();

    int GetFEBrokenBonesCount();

    bool GetIsJacked();

    void SetIsJacked(bool jacked);

    bool GetCanShowJackedOverlay();

    void SetCanShowJackedOverlay(bool shown);

    void ClearData();

    void AirFinished();

    // 0x838E79F0
    int GetMaxTrickBookTricks()
    {
        return mMaxTrickBookTricks;
    }

    // 0x838E7A00
    int GetMaxTrickBookFlipTricks()
    {
        return mMaxTrickBookFlipTricks;
    }

    void UpdateMedicalBill();

    void UpdateJackedOverlay();

private:
    void RecordPersonalBests();

    unsigned int GetHash(const char *label);

    void InitTrickStatsMap();

    void PurgeTrickStatsMap();
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_TRICKS_H
