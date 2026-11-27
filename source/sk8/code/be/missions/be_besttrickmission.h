// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Back end of the best trick mission: overall rank, score and points per player, the called trick
/// and the time limits.

#ifndef BE_MISSIONS_BE_BESTTRICKMISSION_H
#define BE_MISSIONS_BE_BESTTRICKMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Back end (state and front end texts) of a best trick mission: overall rank, score and points per
/// player for the leaderboard and race HUD, the time left (and forfeit time), and the called trick
/// with its cash reward.
class BestTrickMissionBackEnd : public BaseMissionBackEnd
{
    int mOverallRank[6];
    int mOverallScore[6];
    int mOverallPoints[6];
    int mPlayerRankMap[6];
    int mTimeLeft;
    int mForfeitTimeLeft;
    Sk8::Challenge::tTrickSequenceInfo mCalledTrick;
    int mCalledTrickCash;

public:
    BestTrickMissionBackEnd();

    virtual ~BestTrickMissionBackEnd();

    virtual void GrabDataFromDatabase();

    virtual const char *GetLeaderboardSubTitle();

    virtual const char *GetLeaderboardCellText(int row, int column);

    virtual bool GetLeaderboardDoRefreshOnButtonPress();

    virtual void OnLeaderboardRefresh();

    virtual int GetLeaderboardPlayerIndex(int row) const;

    virtual void SetLeaderboardType(eLeaderboardType leaderboardType);

    // 0x838EA410
    virtual eRaceHUDStyle GetRaceHUDStyle()
    {
        return eRaceHUDStyle_Top3;
    }

    virtual const char *GetRaceHUDCurrentPlayerValue();

    virtual const char *GetRaceHUDPlayerValue(int playerIndex);

    void SetOverallRank(int index, int rank);

    int GetOverallRank(int index) const;

    void SetOverallPoints(int index, int points);

    int GetOverallPoints(int index) const;

    void SetOverallScore(int index, int score);

    int GetOverallScore(int index) const;

    void SetTimeLeft(int timeLeft);

    int GetTimeLeft() const;

    void SetForfeitTimeLeft(int timeLeft);

    int GetForfeitTimeLeft() const;

    void SetCalledTrick(Sk8::Challenge::tTrickSequenceInfo calledTrick);

    Sk8::Challenge::tTrickSequenceInfo GetCalledTrick() const;

    void ResetCalledTrick();

    void SetCalledTrickCash(int intCash);

    int GetCalledTrickCash() const;

protected:
    virtual void ResetInternal();

    int GetPlayerIndexByOverallRank(int rank) const;
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_BESTTRICKMISSION_H
