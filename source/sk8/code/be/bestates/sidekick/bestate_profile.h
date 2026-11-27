// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Profile: back-end state of a player's online profile screen.

#ifndef BE_BESTATES_SIDEKICK_BESTATE_PROFILE_H
#define BE_BESTATES_SIDEKICK_BESTATE_PROFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "net/netranking.h"

namespace Sk8 {

/// Back-end state of a player's online profile: ranked trick and race event counts, points and
/// wins, the trick and race progression levels, the overall and per-event ranks, and the best
/// event, filled from the user profile and ranking summary transactions.
class BackEndState_Profile : public BackEndState
{
    float mNumRankedTrick;
    float mNumRankedRace;
    float mTrickPoints;
    float mRacePoints;
    float mTrickWins;
    float mRaceWins;
    int mIndexOfBestEvent;
    char mProfileName[33];
    Net::ProgressionLevel mRaceLevel;
    Net::ProgressionLevel mTrickLevel;
    int mRankOverall;
    int mRankTrickOverall;
    int mRankRaceOverall;
    int mEventRankings[10];
    bool mIsInitialized;
    bool mIsProgressionInitialized;
    bool mIsFromGuide;

public:
    BackEndState_Profile();

    virtual ~BackEndState_Profile();

    virtual void OnEnter();

    void InitData(Net::Transaction_GetUserProfile::UserProfile userProfile);

    void Reset();

    // 0x83834A20
    float GetNumRankedTrick()
    {
        return mNumRankedTrick;
    }

    // 0x83834A30
    float GetNumRankedRace()
    {
        return mNumRankedRace;
    }

    // 0x83834A40
    float GetNumTotal()
    {
        return (float)(mNumRankedRace + mNumRankedTrick);
    }

    // 0x838349F0
    float GetNumTrickPoints()
    {
        return mTrickPoints;
    }

    // 0x838349E0
    float GetNumRacePoints()
    {
        return mRacePoints;
    }

    // 0x83834A00
    float GetNumTotalPoints()
    {
        return (float)(mTrickPoints + mRacePoints);
    }

    // 0x83834A60
    float GetNumTrickWins()
    {
        return mTrickWins;
    }

    // 0x83834A70
    float GetNumRaceWins()
    {
        return mRaceWins;
    }

    // 0x82C242A8
    char *GetProfileName()
    {
        return mProfileName;
    }

    const char *GetBestEventString();

    void SetProfileName(const char *name);

    void SetRanks(Net::Transaction_GetUserRankingSummary::UserRankingSummary &sum);

    // 0x83834A80
    int GetOverallRank()
    {
        return mRankOverall;
    }

    // 0x83834A90
    int GetTrickRank()
    {
        return mRankTrickOverall;
    }

    // 0x83834AC0
    int GetRaceRank()
    {
        return mRankRaceOverall;
    }

    // 0x83834AA0
    int GetEventRank(int eventIdx)
    {
        return mEventRankings[eventIdx];
    }

    // 0x838349D0
    bool IsInitialized()
    {
        return mIsInitialized;
    }

    void SetProgressionLevel(Net::ProgressionType type, Net::ProgressionLevel level);

    // 0x83834AD0
    bool GetIsProgressionInitialized()
    {
        return mIsProgressionInitialized;
    }

    // 0x83834AE0
    Net::ProgressionLevel GetRaceProgressionLevel()
    {
        return mRaceLevel;
    }

    // 0x83834AF0
    Net::ProgressionLevel GetTrickProgressionLevel()
    {
        return mTrickLevel;
    }

    // 0x82C242B8
    void SetIsFromGuide(bool flag)
    {
        mIsFromGuide = flag;
    }

    // 0x83834B00
    bool GetIsFromGuide()
    {
        return mIsFromGuide;
    }
};

} // namespace Sk8

#endif // BE_BESTATES_SIDEKICK_BESTATE_PROFILE_H
