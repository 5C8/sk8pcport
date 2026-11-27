// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::DemoMissionBackEnd: the demo event mission back end (crowd intensity, time left and the
/// one-row event leaderboard).

#include "be_demomission.h"

#include "be/be_players.h"

namespace Sk8 {
namespace BE {

#line 8
// 0x83895610
DemoMissionBackEnd::DemoMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_Demo)
{
    mCrowdIntensity = 0;
    mCrowdIntensityGoal = 0;
    mTimeLeft = 0;
    mForfeitTimeLeft = 0;

    mNumLeaderboardColumns = 3;
    mLeaderboardColumns[0] = eLeaderboardColumn_Position;
    mLeaderboardColumns[1] = eLeaderboardColumn_Name;
    mLeaderboardColumns[2] = eLeaderboardColumn_Score;
}
// 0x838956B0
DemoMissionBackEnd::~DemoMissionBackEnd()
{
}

// 0x838956E8
void DemoMissionBackEnd::SetTimeLeft(int timeLeft)
{
    mTimeLeft = timeLeft;
}

// 0x83895700
int DemoMissionBackEnd::GetTimeLeft() const
{
    return mTimeLeft;
}

// 0x83895710
void DemoMissionBackEnd::SetForfeitTimeLeft(int timeLeft)
{
    mForfeitTimeLeft = timeLeft;
}

// 0x83895728
int DemoMissionBackEnd::GetForfeitTimeLeft() const
{
    return mForfeitTimeLeft;
}
// 0x83895738
const char *DemoMissionBackEnd::GetLeaderboardCellText(int row, int column)
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    // A demo is skated alone: one row, the local player in first place with the crowd intensity.
    if (row != 0)
    {
        return "";
    }

    switch (mLeaderboardColumns[column])
    {
    case eLeaderboardColumn_Name:
        {
            rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%s", playerBackEnd->GetPlayerName(0));
            break;
        }
    case eLeaderboardColumn_Score:
        {
            rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%d", mCrowdIntensity);
            break;
        }
    case eLeaderboardColumn_Position:
        {
            rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%d.", 1);
            break;
        }
    }

    return mScratchBuffer;
}

// 0x83895840
eSk8HUDLeaderboardBottomScreen DemoMissionBackEnd::GetLeaderboardBottomState()
{
    if (mCrowdIntensity >= mCrowdIntensityGoal)
    {
        // Goal reached: show the cash won.
        return eSk8HUDLeaderboardBottomState_Cash;
    }
    else
    {

        return eSk8HUDLeaderboardBottomState_Message;
    }
}
// 0x83895870
eSk8HUDLeaderboardOptions DemoMissionBackEnd::GetLeaderboardOptions()
{
    if (mCrowdIntensity >= mCrowdIntensityGoal)
    {

        return eSk8HUDLeaderboardOptions_ContinueRetry;
    }
    else
    {

        return eSk8HUDLeaderboardOptions_RetryQuit;
    }
}
// 0x838958A0
const char *DemoMissionBackEnd::GetLeaderboardMessage()
{
    return "ID_DEMO_MISSION_FAILED";
}

} // namespace BE
} // namespace Sk8
