// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::StreetSkatingMissionBackEnd: back end (rounds, ranks, scores, X Games standings) of the street skating competitions.

#ifndef BE_MISSIONS_BE_STREETSKATINGMISSION_H
#define BE_MISSIONS_BE_STREETSKATINGMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Back end of the street skating competitions: each skater's overall rank and score and round score, the rank to
/// player map, the number of timed rounds and the forfeit time; it overrides the leaderboard, race HUD and X Games
/// standings texts.
class StreetSkatingMissionBackEnd : public BaseMissionBackEnd
{
    int mOverallRank[6];
    float mOverallScore[6];
    float mRoundScore[6];
    int mPlayerOverallRankMap[6];
    int mMaxTimedRounds;
    int mForfeitTimeLeft;

public:
    StreetSkatingMissionBackEnd();

    virtual ~StreetSkatingMissionBackEnd();

    virtual void GrabDataFromDatabase();

    virtual const char *GetLeaderboardCellText(int row, int column);

    virtual eSk8HUDLeaderboardOptions GetLeaderboardOptions();

    // 0x838EA5A0
    virtual bool GetLeaderboardDoRefreshOnButtonPress()
    {
        return mLeaderboardType == eLeaderboardType_Round;
    }

    virtual void OnLeaderboardRefresh();

    virtual const char *GetRaceHUDPlayerValue(int playerIndex);

    virtual const char *GetXGamesStandingsCellText(int row, int column);

    virtual const char *GetXGamesStandingsSlotTitle(int slot);

    virtual const char *GetXGamesStandingsSlotValue(int slot);

    void SetOverallRank(int index, int rank);

    int GetOverallRank(int index) const;

    void SetOverallScore(int index, float score);

    float GetOverallScore(int index) const;

    void SetRoundScore(int index, float score);

    float GetRoundScore(int index) const;

    void SetMaxTimedRounds(int maxRounds);

    int GetMaxTimedRounds() const;

    void SetForfeitTimeLeft(int timeLeft);

    int GetForfeitTimeLeft() const;

    int GetPlayerIndexByOverallRank(int rank) const;

protected:
    virtual void ResetInternal();
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_STREETSKATINGMISSION_H
