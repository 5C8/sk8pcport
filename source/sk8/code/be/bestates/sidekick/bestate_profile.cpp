// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Profile: data-only back end state holding a player's online profile.

#include "bestate_profile.h"

#include "be/bestates/sidekick/bestate_sidekick.h"

namespace Sk8 {












/// Creates an empty profile (no levels, not initialised).
// 0x838CF928
BackEndState_Profile::BackEndState_Profile() : mRaceLevel(Net::PL_Unknown), mTrickLevel(Net::PL_Unknown), mIsInitialized(false), mIsProgressionInitialized(false), mIsFromGuide(false)
{
    Reset();
}

// 0x838CF9A8
BackEndState_Profile::~BackEndState_Profile()
{
}

// 0x838CF9E0
void BackEndState_Profile::InitData(Net::Transaction_GetUserProfile::UserProfile userProfile)
{
    mNumRankedTrick = userProfile.numRankedTrick;
    mNumRankedRace = userProfile.numRankedRace;
    mTrickPoints = userProfile.trickPoints;
    mRacePoints = userProfile.racePoints;
    mTrickWins = userProfile.trickWins;
    mRaceWins = userProfile.raceWins;
    mIndexOfBestEvent = userProfile.indexOfBestEvent;
    mIsInitialized = true;
}

/// Clears the profile: levels unknown, counts zero, no name, every rank -1.
// 0x838CFA60
void BackEndState_Profile::Reset()
{
    mIsInitialized = false;
    mIsProgressionInitialized = false;
    mRaceLevel = Net::PL_Unknown;
    mTrickLevel = Net::PL_Unknown;
    mNumRankedTrick = 0.0f;
    mNumRankedRace = 0.0f;
    mTrickPoints = 0.0f;
    mRacePoints = 0.0f;
    mTrickWins = 0.0f;
    mRaceWins = 0.0f;
    mIndexOfBestEvent = 0;
    mProfileName[0] = '\0';


    mRankOverall = -1;
    mRankTrickOverall = -1;
    mRankRaceOverall = -1;
    for (int i = 0; i < 10; ++i)
    {
        mEventRankings[i] = -1;
    }
}
/// Sets the gamertag shown on the profile (at most 32 characters).
// 0x838CFB90
void BackEndState_Profile::SetProfileName(const char *name)
{
    strncpy(mProfileName, name, 32);
    mProfileName[32] = '\0';
}
/// \return  Localizer label of the best event, ID_COMMON_NONE when there is none.
// 0x838CFBD8
const char *BackEndState_Profile::GetBestEventString()
{
    if (mIndexOfBestEvent != -1)
    {

        return GetOnlineChallengeName((Net::ChallengeType)mIndexOfBestEvent);
    }
    else
    {
        return "ID_COMMON_NONE";
    }
}
/// Never used: this state only stores data and is never pushed.
// 0x838CFC28
void BackEndState_Profile::OnEnter()
{
    XCORE_ASSERT_MSG(false, "This bestate is not supposed to go onto the stack! Data storage class only!");
}
/// Copies the overall, trick, race and per-event ranks of a ranking summary transaction result.
// 0x838CFC78
void BackEndState_Profile::SetRanks(Net::Transaction_GetUserRankingSummary::UserRankingSummary &sum)
{
    mRankOverall = sum.rankOverall;
    mRankTrickOverall = sum.rankTrickOverall;
    mRankRaceOverall = sum.rankRaceOverall;
    for (int i = 0; i < 10; ++i)
    {
        mEventRankings[i] = sum.eventRankings[i];
    }
}
// 0x838CFD08
void BackEndState_Profile::SetProgressionLevel(Net::ProgressionType type, Net::ProgressionLevel level)
{
    mIsProgressionInitialized = true;
    switch (type)
    {
    case Net::PT_Race:
        mRaceLevel = level;
        break;

    case Net::PT_Trick:
        mTrickLevel = level;
        break;

    default:
        XCORE_ASSERT_MSG(false, "Invalid progression type\n");
    }
}

} // namespace Sk8
