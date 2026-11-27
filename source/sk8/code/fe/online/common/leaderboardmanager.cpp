// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::LeaderboardManager: the leaderboard rows the front end shows (filter, type, local user's row) and the
/// offline Own the Spot challenges it steps through.

#include "leaderboardmanager.h"

#include "challenge/challengestatus.h"
#include "fe/fe_audio.h"
#include "generated/attribsys/classes/challenges.h"
#include "net/NetUtil.h"
#include "scaffold/attrib/attribsysutils.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace FE {


// 0x8381DCA0
sLeaderboardEntry::sLeaderboardEntry()
{
    mUserId = Sk8::Net::GetLocalPeerID();
    mRank = 0;
    mRankString = "";
    mSkaterName = "";
    mScoreString = "";
    mComment = "";
    mPPG = "";
}





// 0x8381DDF0
LeaderboardManager::LeaderboardManager()
{
    Reset();
}





// 0x8381DE68
LeaderboardManager::~LeaderboardManager()
{
}
// 0x8381DEA8
void LeaderboardManager::Reset()
{
    mData.clear();
    mIsReady = false;
    mMode = eLBFILTER_TOP50;
    mType = eLBTYPE_OVERALL;
    mIsFirstTime = true;

    mLocalUser.mUserId = Sk8::Net::GetLocalPeerID();
    mLocalUser.mRank = 0;
    mLocalUser.mRankString = "-";
    mLocalUser.mSkaterName = "-";
    mLocalUser.mScoreString = "-";
    mLocalUser.mComment = "-";
    mLocalUser.mPPG = "-";

    mOfflineOTSIndex = 0;
    mOTSFromCareer = false;
    GenerateOfflineOwnTheSpots();
}






// 0x8381DFA0
const sLeaderboardEntry LeaderboardManager::GetEntry(unsigned int index)
{
    XCORE_ASSERT_MSG(index < mData.size(), "LeaderboardManager::GetLeaderboardEntry index out of range");
    return mData[index];
}
// 0x8381E028
void LeaderboardManager::AddEntry(sLeaderboardEntry entry)
{
    mData.push_back(entry);
}
// 0x8381E060
const bool LeaderboardManager::IsLocalUserInList(int startIndex, int numRowsToCheck) const
{
    if (startIndex < 0)
    {
        startIndex = 0;
    }
    // Whether the local user's row is among numRowsToCheck rows from startIndex, clamped to the list.
    int endIndex = startIndex + numRowsToCheck;
    if (endIndex > static_cast<int>(mData.size()))
    {
        endIndex = mData.size();
    }
    for (int i = startIndex; i < endIndex; ++i)
    {
        if (mData[i].mUserId == mLocalUser.mUserId)
        {
            return true;
        }
    }
    return false;
}
// 0x8381E128
void LeaderboardManager::SetNextType()
{
    switch (mType)  // steps within the trick or the race leaderboards; the other types stay
    {
        // Unreachable: a break before the first case label; the binary keeps it.
        break;
    case eLBTYPE_OVERALL_TRICK:
    case eLBTYPE_EVENT0:
    case eLBTYPE_EVENT1:
    case eLBTYPE_EVENT2:
    case eLBTYPE_EVENT5:
        mType = GetNextTrickType();
        break;
    case eLBTYPE_OVERALL_RACE:
    case eLBTYPE_EVENT6:
    case eLBTYPE_EVENT7:
        mType = GetNextRaceType();
        break;
    default:
        break;
    }
}
// 0x8381E1D8
void LeaderboardManager::SetPreviousType()
{
    switch (mType)
    {
        // Unreachable: a break before the first case label; the binary keeps it.
        break;
    case eLBTYPE_OVERALL_TRICK:
    case eLBTYPE_EVENT0:
    case eLBTYPE_EVENT1:
    case eLBTYPE_EVENT2:
    case eLBTYPE_EVENT5:
        mType = GetPreviousTrickType();
        break;
    case eLBTYPE_OVERALL_RACE:
    case eLBTYPE_EVENT6:
    case eLBTYPE_EVENT7:
        mType = GetPreviousRaceType();
        break;
    default:
        break;
    }
}
// 0x8381E288
/// \brief The trick leaderboard after the current one (overall, events 0, 1, 2 and 5, around).
eLeaderboardType LeaderboardManager::GetNextTrickType()
{
    switch (mType)
    {
    case eLBTYPE_OVERALL_TRICK:
        return eLBTYPE_EVENT0;
    case eLBTYPE_EVENT0:
        return eLBTYPE_EVENT1;
    case eLBTYPE_EVENT1:
        return eLBTYPE_EVENT2;
    case eLBTYPE_EVENT2:
        return eLBTYPE_EVENT5;
    case eLBTYPE_EVENT5:
        return eLBTYPE_OVERALL_TRICK;
    default:
        return eLBTYPE_OVERALL_TRICK;
    }
}
// 0x8381E320
eLeaderboardType LeaderboardManager::GetNextRaceType()
{
    switch (mType)
    {
    case eLBTYPE_OVERALL_RACE:
        return eLBTYPE_EVENT6;
    case eLBTYPE_EVENT6:
        return eLBTYPE_EVENT7;
    case eLBTYPE_EVENT7:
        return eLBTYPE_OVERALL_RACE;
    default:
        return eLBTYPE_OVERALL_RACE;
    }
}
// 0x8381E378
eLeaderboardType LeaderboardManager::GetPreviousTrickType()
{
    switch (mType)
    {
    case eLBTYPE_OVERALL_TRICK:
        return eLBTYPE_EVENT5;
    case eLBTYPE_EVENT0:
        return eLBTYPE_OVERALL_TRICK;
    case eLBTYPE_EVENT1:
        return eLBTYPE_EVENT0;
    case eLBTYPE_EVENT2:
        return eLBTYPE_EVENT1;
    case eLBTYPE_EVENT5:
        return eLBTYPE_EVENT2;
    default:
        return eLBTYPE_OVERALL_TRICK;
    }
}
// 0x8381E410
eLeaderboardType LeaderboardManager::GetPreviousRaceType()
{
    switch (mType)
    {
    case eLBTYPE_OVERALL_RACE:
        return eLBTYPE_EVENT7;
    case eLBTYPE_EVENT6:
        return eLBTYPE_OVERALL_RACE;
    case eLBTYPE_EVENT7:
        return eLBTYPE_EVENT6;
    default:
        return eLBTYPE_OVERALL_RACE;
    }
}
// 0x8381E468
void LeaderboardManager::Print()
{
    XCORE_PRINT("FE", "[ Leaderboard ]: mode=%d, type=%d\n", mMode, mType);
    XCORE_PRINT("FE", "[ Leaderboard ]: %d entries\n", mData.size());
    for (unsigned int i = 0; i < mData.size(); ++i)
    {
        // The user ID is printed as an int (its low 32 bits).
        XCORE_PRINT("FE", "[ Leaderboard ]: entry %d: userID=%d, rank=%d,rankString=%s, name=%s, score=%s, comment=%s,ppg=%s \n", i, static_cast<int>(mData[i].mUserId), mData[i].mRank, mData[i].mRankString.c_str(), mData[i].mSkaterName.c_str(), mData[i].mScoreString.c_str(), mData[i].mComment.c_str(), mData[i].mPPG.c_str());
    }
}
// 0x8381E620
void LeaderboardManager::AddTestData()
{
















}
// 0x8381E628
void LeaderboardManager::GenerateOfflineOwnTheSpots()
{
    mOfflineOTSChallengeKeys.clear();

    eastl::vector<unsigned __int64> challengeKeys;
    AttribSysUtils::GetLeafCollections(0x8876E0B556740E36ull, challengeKeys);  // Attrib::Gen::challenges::ClassKey()
    unsigned __int64 *it, *end;
    for (it = challengeKeys.begin(), end = challengeKeys.end();
         it != end; ++it)
    {
        Attrib::Gen::challenges challenge(*it, 0);  // keep the offline Own the Spot challenges of a location
        if (challenge.ChallengeType() == Sk8::Challenge::eChallengeTypes_OwnTheSpot && !challenge.AvailableOnline() && challenge.Global() == Sk8::Challenge::eGlobalType_Location)
        {
            mOfflineOTSChallengeKeys.push_back(*it);
        }
    }
}
// 0x8381E738
void LeaderboardManager::SetNextFilter()
{
    XCORE_PRINT("FE", "Old filter is %d\n", mMode);
    int mode = mMode + 1;
    if (mode >= eLBFILTER_MAX)
    {
        mode = eLBFILTER_TOP50;
    }
    mMode = static_cast<eLeaderboardFilter>(mode);

    XCORE_PRINT("FE", "New filter is %d\n", mMode);
    GlobalFEPlaySound(FE_SOUND_SIDEKICK_PROFILE_STATS);
}
// 0x8381E810
const int LeaderboardManager::GetMyScoreStartingIndex() const
{
    XCORE_PRINT("FE", "Determining starting index to display for My Score Filter\n");


    int index = -1;
    for (unsigned int i = 0; i < mData.size(); ++i)
    {
        if (mData[i].mRank == mLocalUser.mRank)
        {
            index = i;
        }
    }





    index -= 6;  // start six rows above the local user


    if (index < 0)
        index = 0;

    return index;
}
// 0x8381E8E8
void LeaderboardManager::GetSpotName(eastl::basic_string<char,eastl::allocator> &locationString)
{
    Attrib::Gen::challenges challengeInfo(mOTSChallengeKey, 0);
    if (challengeInfo.Title() != NULL)
    {
        locationString = challengeInfo.Title();
    }
    else
    {
        eastl::basic_string<char,eastl::allocator> temp(challengeInfo.DebugName());
        locationString.sprintf("#DebugName:%s", temp.c_str());
    }
}
// 0x8381E9B0
void LeaderboardManager::SetNextOfflineOwntheSpot()
{
    ++mOfflineOTSIndex;
    if (mOfflineOTSIndex >= static_cast<int>(mOfflineOTSChallengeKeys.size()))
    {
        mOfflineOTSIndex = 0;
    }
    mOTSChallengeKey = mOfflineOTSChallengeKeys[mOfflineOTSIndex];
}
// 0x8381EA38
unsigned __int64 LeaderboardManager::GetNextOfflineOwntheSpot()
{
    int index = mOfflineOTSIndex + 1;
    if (index >= static_cast<int>(mOfflineOTSChallengeKeys.size()))
    {
        index = 0;
    }

    if (index < static_cast<int>(mOfflineOTSChallengeKeys.size()))
    {
        return mOfflineOTSChallengeKeys[index];
    }
    else
    {
        return static_cast<unsigned __int64>(-1);
    }
}
// 0x8381EAC0
unsigned __int64 LeaderboardManager::GetPreviousOfflineOwntheSpot()
{
    int index = mOfflineOTSIndex - 1;
    if (index < 0)
    {
        index = mOfflineOTSChallengeKeys.size() - 1;
    }

    if (index < static_cast<int>(mOfflineOTSChallengeKeys.size()))
    {
        return mOfflineOTSChallengeKeys[index];
    }
    else
    {
        return static_cast<unsigned __int64>(-1);
    }
}
// 0x8381EB48
void LeaderboardManager::SetPreviousOfflineOwntheSpot()
{
    --mOfflineOTSIndex;
    if (mOfflineOTSIndex < 0)
    {
        mOfflineOTSIndex = mOfflineOTSChallengeKeys.size() - 1;
    }
    mOTSChallengeKey = mOfflineOTSChallengeKeys[mOfflineOTSIndex];
}
// 0x8381EBC8
unsigned __int64 LeaderboardManager::GetCurrentOwnTheSpot()
{
    if (mOfflineOTSIndex < static_cast<int>(mOfflineOTSChallengeKeys.size()))
    {
        return mOfflineOTSChallengeKeys[mOfflineOTSIndex];
    }
    else
    {
        return static_cast<unsigned __int64>(-1);
    }

}

} // namespace FE
} // namespace Sk8
