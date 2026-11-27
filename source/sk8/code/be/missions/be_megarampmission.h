// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::MegaRampMissionBackEnd: back end (scores and leaderboard text for the HUD) of the Mega Ramp mission.

#ifndef BE_MISSIONS_BE_MEGARAMPMISSION_H
#define BE_MISSIONS_BE_MEGARAMPMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Back end of the Mega Ramp mission (1192 bytes). For each of the six players it keeps the gap, pipe and total score and
/// the rank of the round, the overall best scores and the overall rank (mOverallRankMap orders the players), and the
/// player names (MegaRampPlayer). GrabDataFromDatabase fills them; the leaderboard and X Games standings functions turn
/// them into the texts the HUD shows.
class MegaRampMissionBackEnd : public BaseMissionBackEnd
{
public:
    /// Which results the leaderboard shows: the round, the final or the overall ones.
    enum eMegaRampLeaderboardType
    {
        eMegarampLeaderboardType_Round = 0,
        eMegarampLeaderboardType_Final = 1,
        eMegarampLeaderboardType_Overall = 2,
    };

private:
    float mGapScore[6];
    float mPipeScore[6];
    float mTotalScore[6];
    int mRoundRank[6];
    float mOverallBestGapScore[6];
    float mOverallBestPipeScore[6];
    float mOverallBestTotalScore[6];
    int mOverallRank[6];
    int mOverallRankMap[6];
    MegaRampPlayer mPlayers[6];
    MegaRampMissionBackEnd::eMegaRampLeaderboardType mMegaRampLeaderboardType;

public:
    MegaRampMissionBackEnd();

    virtual ~MegaRampMissionBackEnd();

    virtual void GrabDataFromDatabase();

    virtual const char *GetLeaderboardCellText(int row, int column);

    virtual eSk8HUDLeaderboardOptions GetLeaderboardOptions();

    virtual const char *GetXGamesStandingsCellText(int row, int column);

    virtual const char *GetXGamesStandingsSlotTitle(int slot);

    virtual const char *GetXGamesStandingsSlotValue(int slot);

    void SetGapScore(int index, float score);

    float GetGapScore(int index) const;

    void SetPipeScore(int index, float score);

    float GetPipeScore(int index) const;

    void SetTotalScore(int index, float score);

    float GetTotalScore(int index) const;

    void SetRoundRank(int index, int score);

    int GetRoundRank(int index) const;

    void SetOverallBestGapScore(int index, float score);

    float GetOverallBestGapScore(int index) const;

    void SetOverallBestPipeScore(int index, float score);

    float GetOverallBestPipeScore(int index) const;

    void SetOverallBestTotalScore(int index, float score);

    float GetOverallBestTotalScore(int index) const;

    void SetOverallRank(int index, int score);

    int GetOverallRank(int index) const;

    void SetLeaderboardType(MegaRampMissionBackEnd::eMegaRampLeaderboardType);

    MegaRampMissionBackEnd::eMegaRampLeaderboardType GetLeaderboardType();

    const char *GetPlayerName(int index);

    void SetPlayerName(int index, const char *name);

    const char *GetPlayerLongName(int index);

    void SetPlayerLongName(int index, const char *name);

protected:
    virtual void ResetInternal();

    int GetPlayerIndexByOverallRank(int rank) const;
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_MEGARAMPMISSION_H
