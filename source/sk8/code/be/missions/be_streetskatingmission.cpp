// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::StreetSkatingMissionBackEnd: the X Games street skating mission back end (overall and round
/// scores and ranks of the players, timed rounds, and the leaderboard and standings texts).

#include "be_streetskatingmission.h"

#include "be/be_players.h"
#include "Localizer/localizer.hpp"

enum
{
    // Columns of the leaderboard and of the X Games standings.
    kStreetSkatingColumnPosition = 0,
    kStreetSkatingColumnName = 1,
    kStreetSkatingColumnScore = 2,

    // Slots of the X Games standings (the local player's results).
    kStreetSkatingSlotRoundScore = 0,
    kStreetSkatingSlotOverallScore = 1,
    kStreetSkatingSlotRank = 2,

    kStreetSkatingScoreDecimals = 2  ///< Scores are shown with two decimals.
};

namespace Sk8 {
namespace BE {

#line 9
// 0x83896AE0
StreetSkatingMissionBackEnd::StreetSkatingMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_StreetSkating)
{
    mNumLeaderboardColumns = 3;
    mLeaderboardColumns[0] = eLeaderboardColumn_Position;
    mLeaderboardColumns[1] = eLeaderboardColumn_Name;
    mLeaderboardColumns[2] = eLeaderboardColumn_Score;

    ResetInternal();
}

// 0x83896B58
StreetSkatingMissionBackEnd::~StreetSkatingMissionBackEnd()
{
}

// 0x83896B90
void StreetSkatingMissionBackEnd::GrabDataFromDatabase()
{

}
/// Clears every player's scores and ranks, the rounds and the forfeit time.
// 0x83896B98
void StreetSkatingMissionBackEnd::ResetInternal()
{
    for (int i = 0; i < Net::MAX_GAME_PLAYERS; i++)
    {
        mOverallRank[i] = 0;
        mOverallScore[i] = 0.0f;
        mRoundScore[i] = 0.0f;
        mPlayerOverallRankMap[i] = 0;
    }
    mLeaderboardType = eLeaderboardType_Round;

    mMaxRounds = 0;
    mMaxTimedRounds = 0;
    mCurrentRound = 0;
    mForfeitTimeLeft = 0;
}
/// Sets a player's overall rank (1-based) and maps the rank back to the player.
// 0x83896C78
void StreetSkatingMissionBackEnd::SetOverallRank(int index, int rank)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    XCORE_ASSERT(rank >= 1 && rank <= Net::MAX_GAME_PLAYERS);
    mOverallRank[index] = rank;
    mPlayerOverallRankMap[rank - 1] = index;
}

// 0x83896D40
int StreetSkatingMissionBackEnd::GetOverallRank(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallRank[index];
}

// 0x83896DB0
void StreetSkatingMissionBackEnd::SetOverallScore(int index, float score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mOverallScore[index] = score;
}

// 0x83896E28
float StreetSkatingMissionBackEnd::GetOverallScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallScore[index];
}

// 0x83896E98
void StreetSkatingMissionBackEnd::SetRoundScore(int index, float score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mRoundScore[index] = score;
}

// 0x83896F10
float StreetSkatingMissionBackEnd::GetRoundScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mRoundScore[index];
}

// 0x83896F80
void StreetSkatingMissionBackEnd::SetMaxTimedRounds(int maxRounds)
{
    mMaxTimedRounds = maxRounds;
}

// 0x83896F98
int StreetSkatingMissionBackEnd::GetMaxTimedRounds() const
{
    return mMaxTimedRounds;
}

// 0x83896FA8
void StreetSkatingMissionBackEnd::SetForfeitTimeLeft(int timeLeft)
{
    mForfeitTimeLeft = timeLeft;
}

// 0x83896FC0
int StreetSkatingMissionBackEnd::GetForfeitTimeLeft() const
{
    return mForfeitTimeLeft;
}

// 0x83896FD0
int StreetSkatingMissionBackEnd::GetPlayerIndexByOverallRank(int rank) const
{
    XCORE_ASSERT(rank >= 1 && rank <= Net::MAX_GAME_PLAYERS);
    return mPlayerOverallRankMap[rank - 1];
}

// 0x83897040
const char *StreetSkatingMissionBackEnd::GetXGamesStandingsCellText(int row, int column)
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    int index = GetPlayerIndexByOverallRank(row + 1);
    switch (column)
    {
        case kStreetSkatingColumnPosition:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, row + 1, false);
            break;
        case kStreetSkatingColumnName:
            return playerBackEnd->GetPlayerLongName(index);
            break;
        case kStreetSkatingColumnScore:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mOverallScore[index], false, kStreetSkatingScoreDecimals);
            break;
    }

    return mScratchBuffer;
}
// 0x83897120
const char *StreetSkatingMissionBackEnd::GetXGamesStandingsSlotTitle(int slot)
{
    unsigned int hash = 0;
    switch (slot)
    {
        case kStreetSkatingSlotRoundScore:
            hash = EA::Localizer::LocalizerManager::StringHash("ID_XGAMES_CURRENT_SCORE");
            break;
        case kStreetSkatingSlotOverallScore:
            hash = EA::Localizer::LocalizerManager::StringHash("ID_XGAMES_BEST_SCORE");
            break;
        case kStreetSkatingSlotRank:
            hash = EA::Localizer::LocalizerManager::StringHash("ID_LEADERBOARD_HEADER_RANK");
            break;
        default:
            return "";
    }

    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, hash);

    // The binary returns the text without its first character.
    return &mScratchBuffer[1];
}
/// Value of an X Games standings slot for the local player (player 0); "" for any other slot.
// 0x838971E8
const char *StreetSkatingMissionBackEnd::GetXGamesStandingsSlotValue(int slot)
{
    switch (slot)
    {
        case kStreetSkatingSlotRoundScore:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mRoundScore[0], false, kStreetSkatingScoreDecimals);
            break;
        case kStreetSkatingSlotOverallScore:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mOverallScore[0], false, kStreetSkatingScoreDecimals);
            break;
        case kStreetSkatingSlotRank:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mOverallRank[0], false);
            break;
        default:
            return "";
    }

    return mScratchBuffer;
}
// 0x838972B8
const char *StreetSkatingMissionBackEnd::GetLeaderboardCellText(int row, int column)
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));


    if (mLeaderboardType == eLeaderboardType_Round)
    {
        int index = playerBackEnd->GetPlayerIndexByRank(row + 1);
        switch (column)
        {
            case kStreetSkatingColumnPosition:
                EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, row + 1, false);
                break;
            case kStreetSkatingColumnName:
                return playerBackEnd->GetPlayerLongName(index);
                break;
            case kStreetSkatingColumnScore:
                EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mRoundScore[index], false, kStreetSkatingScoreDecimals);
                break;
        }
    }
    else
    {
        int index = GetPlayerIndexByOverallRank(row + 1);
        switch (column)
        {
            case kStreetSkatingColumnPosition:
                EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, row + 1, false);
                break;
            case kStreetSkatingColumnName:
                return playerBackEnd->GetPlayerLongName(index);
                break;
            case kStreetSkatingColumnScore:
                EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mOverallScore[index] / mCurrentRound, false, kStreetSkatingScoreDecimals);
                break;
        }
    }

    return mScratchBuffer;
}
// 0x83897470
void StreetSkatingMissionBackEnd::OnLeaderboardRefresh()
{
    if (mLeaderboardType == eLeaderboardType_Round)
    {
        // Final board once the last round is played, else the overall standings.
        mLeaderboardType = (eLeaderboardType)(eLeaderboardType_Overall + (mCurrentRound == mMaxRounds));
    }
}

// 0x838974B0
eSk8HUDLeaderboardOptions StreetSkatingMissionBackEnd::GetLeaderboardOptions()
{

    if (mLeaderboardType == eLeaderboardType_Final)
    {
        return eSk8HUDLeaderboardOptions_ContinueRetry;
    }
    return eSk8HUDLeaderboardOptions_Proceed;
}

// 0x838974D8
const char *StreetSkatingMissionBackEnd::GetRaceHUDPlayerValue(int playerIndex)
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerScore(playerIndex), false);

    return mScratchBuffer;
}

} // namespace BE
} // namespace Sk8
