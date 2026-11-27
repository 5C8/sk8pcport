// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::JamMissionBackEnd: the jam mission back end (overall rank, points, score and status of each
/// player over the rounds, the called trick, and the jam leaderboard and race HUD texts).

#include "be_jammission.h"

#include "netattributes.h"
#include "be/be_players.h"
#include "challenge/online/challengeonlinemanager.h"
#include "Localizer/localizer.hpp"

namespace Sk8 {
namespace BE {

#line 8
// 0x83894A00
JamMissionBackEnd::JamMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_Jam)
{
    mNumLeaderboardColumns = 4;
    mLeaderboardColumns[0] = eLeaderboardColumn_Position;
    mLeaderboardColumns[1] = eLeaderboardColumn_Name;
    mLeaderboardColumns[2] = eLeaderboardColumn_Score;
    mLeaderboardColumns[3] = eLeaderboardColumn_Points;

    ResetInternal();
}

// 0x83894A88
JamMissionBackEnd::~JamMissionBackEnd()
{
}

// 0x83894AC0
void JamMissionBackEnd::GrabDataFromDatabase()
{
}

/// Clears the per-player overall standings and the round state.
// 0x83894AC8
void JamMissionBackEnd::ResetInternal()
{
    for (int i = 0; i < Net::MAX_GAME_PLAYERS; i++)
    {
        mOverallStatus[i] = eJamStatus_Advanced;
        mOverallRank[i] = 0;
        mOverallPoints[i] = 0;
        mOverallScore[i] = 0;
        mPlayerRankMap[i] = 0;
    }
    mLeaderboardType = eLeaderboardType_Round;

    mTimeLeft = 0;
    mForfeitTimeLeft = 0;
    mCalledTrickIndex = -1;
}

// 0x83894BA0
const char *JamMissionBackEnd::GetLeaderboardCellText(int row, int column)
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    if (mLeaderboardType == eLeaderboardType_Round || mLeaderboardType == eLeaderboardType_Online)
    {
        return BaseMissionBackEnd::GetLeaderboardCellText(row, column);
    }
    else
    {
        int index = GetPlayerIndexByOverallRank(row + 1); // the overall and final boards go by overall rank

        switch (mLeaderboardColumns[column])
        {
            case eLeaderboardColumn_Position:
            {
                rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%d.", row + 1);
                break;
            }
            case eLeaderboardColumn_Name:
            {
                rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%s", playerBackEnd->GetPlayerLongName(index));
                break;
            }
            case eLeaderboardColumn_Points:
            {
                EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, GetOverallPoints(index), false);
                break;
            }
            case eLeaderboardColumn_Score:
            {
                EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerScore(index), false);
                break;
            }

            default:
                break;
        }
    }

    return mScratchBuffer;
}
// 0x83894D20
void JamMissionBackEnd::SetLeaderboardType(eLeaderboardType leaderboardType)
{
    mLeaderboardType = leaderboardType;
    if (leaderboardType == eLeaderboardType_Round) // round board: score and points
    {
        mNumLeaderboardColumns = 4;
        mLeaderboardColumns[2] = eLeaderboardColumn_Score;
        mLeaderboardColumns[3] = eLeaderboardColumn_Points;
    }
    else if (leaderboardType == eLeaderboardType_Final || leaderboardType == eLeaderboardType_Overall)
    {
        mNumLeaderboardColumns = 3;
        if (GetMaxRounds() > 1) // overall/final: points, or the score of a one-round jam
        {
            mLeaderboardColumns[2] = eLeaderboardColumn_Points;
        }
        else
        {
            mLeaderboardColumns[2] = eLeaderboardColumn_Score;
        }
    }
    else if (leaderboardType == eLeaderboardType_Online)
    {
        mNumLeaderboardColumns = 3;
        mLeaderboardColumns[2] = eLeaderboardColumn_Score;

        if (Net::GetAttributeValueBool(Net::Attribute_IsRanked))
        {
            mLeaderboardColumns[mNumLeaderboardColumns++] = eLeaderboardColumn_ProgressionPoints;
        }
    }
}
// 0x83894E40
bool JamMissionBackEnd::GetLeaderboardDoRefreshOnButtonPress()
{
    // After the first round a button press flips the round board to the overall standings.
    return mLeaderboardType == eLeaderboardType_Round && mCurrentRound > 1;
}

// 0x83894E88
void JamMissionBackEnd::OnLeaderboardRefresh()
{
    if (mCurrentRound < mMaxRounds)
        SetLeaderboardType(eLeaderboardType_Overall);
    else
        SetLeaderboardType(eLeaderboardType_Final);
}

// 0x83894F00
const char *JamMissionBackEnd::GetRaceHUDCurrentPlayerValue()
{
    int index = Sk8::Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
    EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerScore(index), false);
    return mScratchBuffer;
}

// 0x83894F60
int JamMissionBackEnd::GetLeaderboardPlayerIndex(int row) const
{
    if (mLeaderboardType == eLeaderboardType_Final || mLeaderboardType == eLeaderboardType_Overall)
    {
        return GetPlayerIndexByOverallRank(row + 1);
    }
    else
    {
        return BaseMissionBackEnd::GetLeaderboardPlayerIndex(row);
    }
}

// 0x83894FC8
const char *JamMissionBackEnd::GetRaceHUDPlayerValue(int playerIndex)
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerScore(playerIndex), false);

    return mScratchBuffer;
}
// 0x83895020
int JamMissionBackEnd::GetPlayerIndexByOverallRank(int rank) const
{
    XCORE_ASSERT(rank >= 1 && rank <= Net::MAX_GAME_PLAYERS);
    return mPlayerRankMap[rank - 1];
}

// 0x83895090
void JamMissionBackEnd::SetOverallRank(int index, int rank)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    XCORE_ASSERT(rank >= 1 && rank <= Net::MAX_GAME_PLAYERS);
    mOverallRank[index] = rank;
    mPlayerRankMap[rank - 1] = index;
}

// 0x83895158
int JamMissionBackEnd::GetOverallRank(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallRank[index];
}

// 0x838951C8
void JamMissionBackEnd::SetOverallPoints(int index, int points)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mOverallPoints[index] = points;
}

// 0x83895240
int JamMissionBackEnd::GetOverallPoints(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallPoints[index];
}

// 0x838952B0
void JamMissionBackEnd::SetOverallStatus(int index, JamMissionBackEnd::eJamStatus status)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mOverallStatus[index] = status;
}

// 0x83895328
JamMissionBackEnd::eJamStatus JamMissionBackEnd::GetOverallStatus(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallStatus[index];
}

// 0x83895398
void JamMissionBackEnd::SetOverallScore(int index, int score)
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    mOverallScore[index] = score;
}

// 0x83895410
int JamMissionBackEnd::GetOverallScore(int index) const
{
    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);
    return mOverallScore[index];
}

// 0x83895480
void JamMissionBackEnd::SetTimeLeft(int timeLeft)
{
    mTimeLeft = timeLeft;
}

// 0x83895498
int JamMissionBackEnd::GetTimeLeft() const
{
    return mTimeLeft;
}

// 0x838954A8
void JamMissionBackEnd::SetForfeitTimeLeft(int timeLeft)
{
    mForfeitTimeLeft = timeLeft;
}

// 0x838954C0
int JamMissionBackEnd::GetForfeitTimeLeft() const
{
    return mForfeitTimeLeft;
}

// 0x838954D0
void JamMissionBackEnd::SetCalledTrickIndex(int intIndex)
{
    mCalledTrickIndex = intIndex;
}

// 0x838954E8
int JamMissionBackEnd::GetCalledTrickIndex() const
{
    return mCalledTrickIndex;
}

// 0x838954F8
void JamMissionBackEnd::SetCalledTrick(Sk8::Challenge::tTrickSequenceInfo calledTrick)
{
    mCalledTrick = calledTrick;
}

// 0x83895568
Sk8::Challenge::tTrickSequenceInfo JamMissionBackEnd::GetCalledTrick() const
{
    return mCalledTrick;
}

// 0x838955C8
void JamMissionBackEnd::ResetCalledTrick()
{
    mCalledTrick.intTrickNum = 0;
    mCalledTrickCash = 0;
}

// 0x838955E8
void JamMissionBackEnd::SetCalledTrickCash(int intCash)
{
    mCalledTrickCash = intCash;
}

// 0x83895600
int JamMissionBackEnd::GetCalledTrickCash() const
{
    return mCalledTrickCash;
}

} // namespace BE
} // namespace Sk8
