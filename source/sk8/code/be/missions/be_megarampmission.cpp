// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::MegaRampMissionBackEnd: the X Games Mega Ramp mission back end (gap, pipe and total scores,
/// round and overall ranks and names of the players, and the leaderboard and standings texts).

#include "be_megarampmission.h"

#include "be/be_profile.h"
#include "Localizer/localizer.hpp"

enum
{
    // Columns of the leaderboard and of the X Games standings.
    kMegaRampColumnPosition = 0,
    kMegaRampColumnName = 1,
    kMegaRampColumnScore = 2,

    // Slots of the X Games standings (the local player's results).
    kMegaRampSlotCurrentScore = 0,
    kMegaRampSlotBestScore = 1,
    kMegaRampSlotRank = 2,

    kMegaRampScoreDecimals = 2  ///< Scores are shown with two decimals.
};

namespace Sk8 {
namespace BE {

#line 8
// 0x83895AD0
MegaRampMissionBackEnd::MegaRampMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_MegaRamp)
{
    mNumLeaderboardColumns = 3;
    mLeaderboardColumns[0] = eLeaderboardColumn_Position;
    mLeaderboardColumns[1] = eLeaderboardColumn_Name;


    mLeaderboardColumns[2] = eLeaderboardColumn_Score;

    ResetInternal();
}

// 0x83895B48
MegaRampMissionBackEnd::~MegaRampMissionBackEnd()
{
}

// 0x83895B80
void MegaRampMissionBackEnd::GrabDataFromDatabase()
{
}

/// Clears every player's scores and ranks and gives the players placeholder names.
// 0x83895B88
void MegaRampMissionBackEnd::ResetInternal()
{
    for (int i = 0; i < Net::MAX_GAME_PLAYERS; i++)
    {
        mGapScore[i] = 0.0f;
        mPipeScore[i] = 0.0f;
        mTotalScore[i] = 0.0f;
        mRoundRank[i] = 0;

        mOverallBestGapScore[i] = 0.0f;
        mOverallBestPipeScore[i] = 0.0f;
        mOverallBestTotalScore[i] = 0.0f;
        mOverallRank[i] = 0;
        mOverallRankMap[i] = 0;

        rw::core::stdc::Snprintf(mPlayers[i].mName, sizeof(mPlayers[i].mName), "%s %d", "Player", i);
        rw::core::stdc::Snprintf(mPlayers[i].mLongName, sizeof(mPlayers[i].mLongName), "%s %d", "Player Long", i);
    }
    mMegaRampLeaderboardType = eMegarampLeaderboardType_Round;
}



// 0x83895D48
void MegaRampMissionBackEnd::SetGapScore(int index, float score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mGapScore[index] = score;
}

// 0x83895DC0
float MegaRampMissionBackEnd::GetGapScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mGapScore[index];
}

// 0x83895E30
void MegaRampMissionBackEnd::SetPipeScore(int index, float score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mPipeScore[index] = score;
}

// 0x83895EA8
float MegaRampMissionBackEnd::GetPipeScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mPipeScore[index];
}

// 0x83895F18
void MegaRampMissionBackEnd::SetTotalScore(int index, float score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mTotalScore[index] = score;
}

// 0x83895F90
float MegaRampMissionBackEnd::GetTotalScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mTotalScore[index];
}

// 0x83896000
void MegaRampMissionBackEnd::SetRoundRank(int index, int score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mRoundRank[index] = score;
}

// 0x83896078
int MegaRampMissionBackEnd::GetRoundRank(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mRoundRank[index];
}

// 0x838960E8
void MegaRampMissionBackEnd::SetOverallBestGapScore(int index, float score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mOverallBestGapScore[index] = score;
}

// 0x83896160
float MegaRampMissionBackEnd::GetOverallBestGapScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallBestGapScore[index];
}

// 0x838961D0
void MegaRampMissionBackEnd::SetOverallBestPipeScore(int index, float score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mOverallBestPipeScore[index] = score;
}

// 0x83896248
float MegaRampMissionBackEnd::GetOverallBestPipeScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallBestPipeScore[index];
}

// 0x838962B8
void MegaRampMissionBackEnd::SetOverallBestTotalScore(int index, float score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mOverallBestTotalScore[index] = score;
}

// 0x83896330
float MegaRampMissionBackEnd::GetOverallBestTotalScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallBestTotalScore[index];
}

// 0x838963A0
void MegaRampMissionBackEnd::SetOverallRank(int index, int score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    XCORE_ASSERT(score >= 1 && index <= Net::MAX_GAME_PLAYERS);
    mOverallRank[index] = score; // the second assert tests index where it means score: binary bug, kept
    mOverallRankMap[score - 1] = index;
}

// 0x83896468
int MegaRampMissionBackEnd::GetOverallRank(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallRank[index];
}
// 0x838964D8
int MegaRampMissionBackEnd::GetPlayerIndexByOverallRank(int rank) const
{
    XCORE_ASSERT(rank >= 1 && rank <= Net::MAX_GAME_PLAYERS);
    return mOverallRankMap[rank - 1];
}

// 0x83896548
const char *MegaRampMissionBackEnd::GetXGamesStandingsCellText(int row, int column)
{
    int index = GetPlayerIndexByOverallRank(row + 1);
    switch (column)
    {
        case kMegaRampColumnPosition:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, row + 1, false);
            break;
        case kMegaRampColumnName:
            return GetPlayerName(index);
            break;
        case kMegaRampColumnScore:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mOverallBestTotalScore[index], false, kMegaRampScoreDecimals);
            break;
    }
    return mScratchBuffer;
}
// 0x83896620
const char *MegaRampMissionBackEnd::GetPlayerName(int index)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    if (index == 0)
    {
        // Player 0 is the local player: show the profile name.
        ProfileBackEnd *profileBackEnd = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));
        return profileBackEnd->GetProfileName();
    }
    else
    {
        return mPlayers[index].mName;
    }
}
// 0x838966B8
const char *MegaRampMissionBackEnd::GetPlayerLongName(int index)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    if (index == 0)
    {
        // Player 0 is the local player: show the profile name.
        ProfileBackEnd *profileBackEnd = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));
        return profileBackEnd->GetProfileName();
    }
    else
    {
        return mPlayers[index].mLongName;
    }
}
// 0x83896750
void MegaRampMissionBackEnd::SetPlayerName(int index, const char *name)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    rw::core::stdc::Snprintf(mPlayers[index].mName, sizeof(mPlayers[index].mName), "%s", name);
}
// 0x838967D8
void MegaRampMissionBackEnd::SetPlayerLongName(int index, const char *name)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    rw::core::stdc::Snprintf(mPlayers[index].mLongName, sizeof(mPlayers[index].mLongName), "%s", name);
}

/// Title of an X Games standings slot (current score, best score, rank); "" for any other slot.
// 0x83896860
const char *MegaRampMissionBackEnd::GetXGamesStandingsSlotTitle(int slot)
{
    unsigned int hash = 0;
    switch (slot)
    {
        case kMegaRampSlotCurrentScore:
            hash = EA::Localizer::LocalizerManager::StringHash("ID_XGAMES_CURRENT_SCORE");
            break;
        case kMegaRampSlotBestScore:
            hash = EA::Localizer::LocalizerManager::StringHash("ID_XGAMES_BEST_SCORE");
            break;
        case kMegaRampSlotRank:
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
// 0x83896928
const char *MegaRampMissionBackEnd::GetXGamesStandingsSlotValue(int slot)
{
    switch (slot)
    {
        case kMegaRampSlotCurrentScore:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mTotalScore[0], false, kMegaRampScoreDecimals);
            break;
        case kMegaRampSlotBestScore:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mOverallBestTotalScore[0], false, kMegaRampScoreDecimals);
            break;
        case kMegaRampSlotRank:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mOverallRank[0], false);
            break;
        default:
            return "";
    }

    return mScratchBuffer;
}
// 0x838969F8
const char *MegaRampMissionBackEnd::GetLeaderboardCellText(int row, int column)
{
    int index = GetPlayerIndexByOverallRank(row + 1);
    switch (column)
    {
        case kMegaRampColumnPosition:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, row + 1, false);
            break;
        case kMegaRampColumnName:
            return GetPlayerLongName(index);
            break;
        case kMegaRampColumnScore:
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, mOverallBestTotalScore[index], false, kMegaRampScoreDecimals);
            break;
    }
    return mScratchBuffer;
}
// 0x83896AD0
eSk8HUDLeaderboardOptions MegaRampMissionBackEnd::GetLeaderboardOptions()
{
    return eSk8HUDLeaderboardOptions_ContinueRetry;
}

} // namespace BE
} // namespace Sk8
