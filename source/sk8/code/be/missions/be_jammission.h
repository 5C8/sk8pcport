// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The jam mission back end: rounds of a jam with overall ranks, scores, points and status per
/// player, the round timers and the called trick.

#ifndef BE_MISSIONS_BE_JAMMISSION_H
#define BE_MISSIONS_BE_JAMMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Mission back end of a jam: keeps each of the six players' overall rank, score, points and status
/// (advanced to the next round or dropped), the time left and the forfeit time left, and the trick
/// called for the round with its cash, and fills the leaderboard and race HUD from them.
class JamMissionBackEnd : public BaseMissionBackEnd
{
public:
    /// Whether a player advanced to the next round of the jam or was dropped.
    enum eJamStatus
    {
        eJamStatus_Advanced = 0,
        eJamStatus_Dropped = 1,
    };

private:
    int mOverallRank[6];
    int mOverallScore[6];
    int mOverallPoints[6];
    JamMissionBackEnd::eJamStatus mOverallStatus[6];
    int mPlayerRankMap[6];
    int mTimeLeft;
    int mForfeitTimeLeft;
    int mCalledTrickIndex;
    Sk8::Challenge::tTrickSequenceInfo mCalledTrick;
    int mCalledTrickCash;

public:
    JamMissionBackEnd();

    virtual ~JamMissionBackEnd();

    virtual void GrabDataFromDatabase();

    virtual const char *GetLeaderboardCellText(int row, int column);

    virtual bool GetLeaderboardDoRefreshOnButtonPress();

    virtual void OnLeaderboardRefresh();

    virtual int GetLeaderboardPlayerIndex(int row) const;

    virtual void SetLeaderboardType(eLeaderboardType leaderboardType);

    // 0x838EA468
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

    void SetOverallStatus(int index, JamMissionBackEnd::eJamStatus status);

    JamMissionBackEnd::eJamStatus GetOverallStatus(int index) const;

    void SetOverallScore(int index, int score);

    int GetOverallScore(int index) const;

    void SetTimeLeft(int timeLeft);

    int GetTimeLeft() const;

    void SetForfeitTimeLeft(int timeLeft);

    int GetForfeitTimeLeft() const;

    void SetCalledTrickIndex(int intIndex);

    int GetCalledTrickIndex() const;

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

#endif // BE_MISSIONS_BE_JAMMISSION_H
