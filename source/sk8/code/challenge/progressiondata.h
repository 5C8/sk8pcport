// (c) Electronic Arts. All Rights Reserved.

/// \file
/// One career challenge as imported from the progression data, before the progression manager
/// links it to its attribute record.

#ifndef CHALLENGE_PROGRESSIONDATA_H
#define CHALLENGE_PROGRESSIONDATA_H

#if defined _MSC_VER
    #pragma once
#endif

/// A career challenge as imported from the progression data: name, prerequisite challenges, pool
/// membership, the action strings run when it opens and when it is completed, its path and rank,
/// hero/anti-hero point requirements and rewards, cash rewards, type and attribute key.
struct cImportedChallengeWrapper
{
    static const int NUM_ACTIONS = 7;
    char mName[32];
    char mPrereqChallenge[32];
    char mOrPrereqChallenge[32];
    char mAndPrereqChallenge[32];
    char mPool[32];
    char mExcludesPool[32];
    char mOnOpenAction[32];
    char mCompletionAction[512];
    char mActions[NUM_ACTIONS][32];
    int mPath;
    int mRank;
    int mRequiredHeroPoints;
    int mRequiredAntiHeroPoints;
    int mRewardHeroPoints;
    int mRewardAntiHeroPoints;
    int mWinCash;
    int mBoardCash;
    int mProBoardCash;
    int mShoeCash;
    int mTruckCash;
    int mWheelCash;
    int mType;
    unsigned __int64 mKey;

    // 0x829E7CB8
    bool IsProChallenge()
    {
        // Pro challenge pools are the ones whose name starts with 'x'.
        return mPool[0] == 'x';
    }
};

#endif // CHALLENGE_PROGRESSIONDATA_H
