// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::BestTrickMissionBackEnd: the best trick mission back end (overall standings over the
/// rounds, time left, called trick).

#include "be_besttrickmission.h"

#include "be_missionmanager.h"
#include "netattributes.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "Localizer/localizer.hpp"

enum
{
    // Localizer label hashes of the leaderboard subtitles (labels not found in the binary); the
    // challenge title is their last argument.
    kBestTrickLocIdRoundSubTitle = 0xF7310132,   ///< Round leaderboard: round number, title.
    kBestTrickLocIdOverallSubTitle = 0xE6329AB7, ///< Overall standings after a round: title.
    kBestTrickLocIdFinalSubTitle = 0x59A9D81E    ///< Final (or online) standings: title.
};

namespace Sk8 {
namespace BE {

#line 10
// 0x83893D60
BestTrickMissionBackEnd::BestTrickMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_BestTrick)
{
    ResetInternal();
    mNumLeaderboardColumns = 4;
    mLeaderboardColumns[0] = eLeaderboardColumn_Position;
    mLeaderboardColumns[1] = eLeaderboardColumn_Name;
    mLeaderboardColumns[2] = eLeaderboardColumn_Score;
    mLeaderboardColumns[3] = eLeaderboardColumn_Points;
}

// 0x83893DE8
void BestTrickMissionBackEnd::ResetInternal()
{
    for (int i = 0; i < Net::MAX_GAME_PLAYERS; i++)
    {
        mOverallPoints[i] = 0;
        mOverallRank[i] = 0;
        mOverallScore[i] = 0;
        mPlayerRankMap[i] = 0;
    }
    mLeaderboardType = eLeaderboardType_Round;
    mCurrentRound = 0;
    mMaxRounds = 0;
    mTimeLeft = 0;
    mForfeitTimeLeft = 0;
    ResetCalledTrick();
}

// 0x83893ED8
BestTrickMissionBackEnd::~BestTrickMissionBackEnd()
{
}

// 0x83893F10
void BestTrickMissionBackEnd::GrabDataFromDatabase()
{
    // Nothing to read: the challenge scripts set the data.
}

// 0x83893F18
const char *BestTrickMissionBackEnd::GetLeaderboardSubTitle()
{
    // Offline the challenge's title, online where it is; packed strings start with a format
    // byte, so the text follows it.
    char title[32];
    const GameBackEnd *gameBackEnd = static_cast<const GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));
    if (!gameBackEnd->GetIsNetworkGame())
    {
        unsigned int loc_id2 = EA::Localizer::LocalizerManager::StringHash(GetTitle());
        EA::Localizer::LocalizerManager::FormatString(title, loc_id2);
    }
    else
    {
        unsigned int loc_id2 = EA::Localizer::LocalizerManager::StringHash(GetLocation());
        EA::Localizer::LocalizerManager::FormatString(title, loc_id2);
    }


    if (mLeaderboardType == eLeaderboardType_Round)
    {
        unsigned int loc_id = kBestTrickLocIdRoundSubTitle;
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id, mCurrentRound, title + 1);
    }
    else if (mLeaderboardType == eLeaderboardType_Overall)
    {
        unsigned int loc_id = kBestTrickLocIdOverallSubTitle;
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id, title + 1);
    }
    else if (mLeaderboardType == eLeaderboardType_Final || mLeaderboardType == eLeaderboardType_Online)
    {
        unsigned int loc_id = kBestTrickLocIdFinalSubTitle;
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id, title + 1);
    }

    return mScratchBuffer;
}

// 0x83894078
const char *BestTrickMissionBackEnd::GetLeaderboardCellText(int row, int column)
{
    if (mLeaderboardType == eLeaderboardType_Round)
    {
        return BaseMissionBackEnd::GetLeaderboardCellText(row, column);
    }
    else
    {
        // The overall standings list the players by overall rank.
        int index = GetPlayerIndexByOverallRank(row + 1);

        const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

        switch (mLeaderboardColumns[column])
        {
        case eLeaderboardColumn_Position:
        {
            rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%d.", row + 1);
            break;
        }
        case eLeaderboardColumn_Points:
        {
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, GetOverallPoints(index), false);
            break;
        }
        case eLeaderboardColumn_Name:
        {
            rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%s", playerBackEnd->GetPlayerLongName(index));
            break;
        }
        case eLeaderboardColumn_Score:
        {
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, GetOverallScore(index), false);
            break;
        }
        case eLeaderboardColumn_ProgressionPoints:
        {
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerProgressionPoints(index), false);
            break;
        }
        default:
            break;
        }

        return mScratchBuffer;
    }
}
// 0x83894218
bool BestTrickMissionBackEnd::GetLeaderboardDoRefreshOnButtonPress()
{
    // After the first round the round leaderboard is followed by the overall standings.
    return mLeaderboardType == eLeaderboardType_Round && mCurrentRound > 1;
}

// 0x83894260
void BestTrickMissionBackEnd::OnLeaderboardRefresh()
{
    if (mCurrentRound < mMaxRounds)
        SetLeaderboardType(eLeaderboardType_Overall);
    else
    {
        if (MissionBackEndManager::IsOnlineMission())
            SetLeaderboardType(eLeaderboardType_Online);
        else
            SetLeaderboardType(eLeaderboardType_Final);
    }
}

// 0x83894308
void BestTrickMissionBackEnd::SetLeaderboardType(eLeaderboardType leaderboardType)
{
    mLeaderboardType = leaderboardType;
    if (leaderboardType == eLeaderboardType_Round)
    {
        mNumLeaderboardColumns = 4;
        mLeaderboardColumns[2] = eLeaderboardColumn_Score;
        mLeaderboardColumns[3] = eLeaderboardColumn_Points;
    }
    else if (leaderboardType == eLeaderboardType_Final || leaderboardType == eLeaderboardType_Overall)
    {
        mNumLeaderboardColumns = 3;
        mLeaderboardColumns[2] = eLeaderboardColumn_Points;
    }
    else if (leaderboardType == eLeaderboardType_Online)
    {
        mNumLeaderboardColumns = 3;
        mLeaderboardColumns[2] = eLeaderboardColumn_Points;

        // Ranked games also show the progression points won.
        if (Net::GetAttributeValueBool(Net::Attribute_IsRanked))
        {
            mLeaderboardColumns[mNumLeaderboardColumns++] = eLeaderboardColumn_ProgressionPoints;
        }
    }
}
// 0x83894408
int BestTrickMissionBackEnd::GetLeaderboardPlayerIndex(int row) const
{
    if (mLeaderboardType == eLeaderboardType_Online || mLeaderboardType == eLeaderboardType_Final || mLeaderboardType == eLeaderboardType_Overall)
    {
        return GetPlayerIndexByOverallRank(row + 1);
    }
    else
    {
        return BaseMissionBackEnd::GetLeaderboardPlayerIndex(row);
    }
}

// 0x83894480
const char *BestTrickMissionBackEnd::GetRaceHUDCurrentPlayerValue()
{
    EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, GetCurrentScore(), false);
    return mScratchBuffer;
}

// 0x838944C8
const char *BestTrickMissionBackEnd::GetRaceHUDPlayerValue(int playerIndex)
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerScore(playerIndex), false);

    return mScratchBuffer;
}
// 0x83894520
int BestTrickMissionBackEnd::GetPlayerIndexByOverallRank(int rank) const
{
    XCORE_ASSERT(rank >= 1 && rank <= Net::MAX_GAME_PLAYERS);
    return mPlayerRankMap[rank - 1];
}

// 0x83894590
void BestTrickMissionBackEnd::SetOverallRank(int index, int rank)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    XCORE_ASSERT(rank >= 1 && rank <= Net::MAX_GAME_PLAYERS);
    mOverallRank[index] = rank;
    mPlayerRankMap[rank - 1] = index;
}

// 0x83894658
int BestTrickMissionBackEnd::GetOverallRank(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallRank[index];
}

// 0x838946C8
void BestTrickMissionBackEnd::SetOverallPoints(int index, int points)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mOverallPoints[index] = points;
}

// 0x83894740
int BestTrickMissionBackEnd::GetOverallPoints(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallPoints[index];
}

// 0x838947B0
void BestTrickMissionBackEnd::SetOverallScore(int index, int score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mOverallScore[index] = score;
}

// 0x83894828
int BestTrickMissionBackEnd::GetOverallScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallScore[index];
}

// 0x83894898
void BestTrickMissionBackEnd::SetTimeLeft(int timeLeft)
{
    mTimeLeft = timeLeft;
}

// 0x838948B0
int BestTrickMissionBackEnd::GetTimeLeft() const
{
    return mTimeLeft;
}

// 0x838948C0
void BestTrickMissionBackEnd::SetForfeitTimeLeft(int timeLeft)
{
    mForfeitTimeLeft = timeLeft;
}

// 0x838948D8
int BestTrickMissionBackEnd::GetForfeitTimeLeft() const
{
    return mForfeitTimeLeft;
}

// 0x838948E8
void BestTrickMissionBackEnd::SetCalledTrick(Sk8::Challenge::tTrickSequenceInfo calledTrick)
{
    mCalledTrick = calledTrick;
}

// 0x83894958
Sk8::Challenge::tTrickSequenceInfo BestTrickMissionBackEnd::GetCalledTrick() const
{
    return mCalledTrick;
}

// 0x838949B8
void BestTrickMissionBackEnd::ResetCalledTrick()
{
    mCalledTrick.intTrickNum = 0;
    mCalledTrickCash = 0;
}

// 0x838949D8
void BestTrickMissionBackEnd::SetCalledTrickCash(int intCash)
{
    mCalledTrickCash = intCash;
}

// 0x838949F0
int BestTrickMissionBackEnd::GetCalledTrickCash() const
{
    return mCalledTrickCash;
}

} // namespace BE
} // namespace Sk8
