// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The online leaderboards: the entries fetched for a challenge and the filter/type being viewed.

#ifndef FE_ONLINE_COMMON_LEADERBOARDMANAGER_H
#define FE_ONLINE_COMMON_LEADERBOARDMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netforwards.h"
#include "EASTL/sort.h"
#include "EASTL/string.h"
#include "EASTL/vector.h"
#include "fe/fe_thumbnail.h"
#include "xcore/impl/memory.h"

#include <string.h>
#include "fe/online/common/messenger_enums.h"
namespace Sk8 {
namespace FE {

/// One leaderboard row: the user, their platform data, rank and the display strings (rank, name, score,
/// comment, PPG).
struct sLeaderboardEntry
{
    __int64 mUserId;
    Sk8::Net::PlatformData mPlatformData;
    int mRank;
    eastl::basic_string<char,eastl::allocator> mRankString;
    eastl::basic_string<char,eastl::allocator> mSkaterName;
    eastl::basic_string<char,eastl::allocator> mScoreString;
    eastl::basic_string<char,eastl::allocator> mComment;
    eastl::basic_string<char,eastl::allocator> mPPG;

    // 0x82C4AB10
    sLeaderboardEntry(__int64 userId, Sk8::Net::PlatformData platformData, int rank, eastl::basic_string<char,eastl::allocator> rankString, eastl::basic_string<char,eastl::allocator> name, eastl::basic_string<char,eastl::allocator> score, eastl::basic_string<char,eastl::allocator> comment, eastl::basic_string<char,eastl::allocator> ppg)
        : mUserId(userId), mPlatformData(platformData), mRank(rank), mRankString(rankString), mSkaterName(name), mScoreString(score), mComment(comment), mPPG(ppg) {}

    sLeaderboardEntry(__int64 userId, int rank, eastl::basic_string<char,eastl::allocator> rankString, eastl::basic_string<char,eastl::allocator> name, eastl::basic_string<char,eastl::allocator> score, eastl::basic_string<char,eastl::allocator> comment, eastl::basic_string<char,eastl::allocator> ppg);

    sLeaderboardEntry();
};

/// Sort predicate: leaderboard entries by ascending rank.
struct SortLeaderBoardEntryByRank
{
    // 0x82C1ABD0
    bool operator()(const sLeaderboardEntry &b1, const sLeaderboardEntry &b2) const
    {
        return b1.mRank < b2.mRank;
    }
};

/// The leaderboard the Sidekick menus show: the fetched entries, the filter and type being viewed, the
/// local user's stats and the Own the Spot challenge (online key or offline list) it is for.

class LeaderboardManager
{
    eastl::vector<sLeaderboardEntry,eastl::allocator> mData;
    bool mIsReady;
    bool mIsFirstTime;
    eLeaderboardFilter mMode;
    eLeaderboardType mType;
    sLeaderboardEntry mLocalUser;
    unsigned __int64 mOTSChallengeKey;
    eastl::vector<unsigned __int64,eastl::allocator> mOfflineOTSChallengeKeys;
    int mOfflineOTSIndex;
    bool mOTSFromCareer;

public:
    LeaderboardManager();

    ~LeaderboardManager();

    const sLeaderboardEntry GetEntry(unsigned int index);

    void AddEntry(sLeaderboardEntry entry);

    void Reset();

    // 0x82C6EDC0
    void Clear()
    {
        mData.clear();
    }

    const bool GetIsReady() const
    {
        return mIsReady;
    }

    void SetIsReady(bool flag)
    {
        mIsReady = flag;
    }

    const bool GetIsFirstTime() const
    {
        return mIsFirstTime;
    }

    void SetIsFirstTime(bool flag)
    {
        mIsFirstTime = flag;
    }

    const eLeaderboardFilter GetMode() const
    {
        return mMode;
    }

    void SetMode(eLeaderboardFilter mode)
    {
        mMode = mode;
    }

    const eLeaderboardType GetType() const
    {
        return mType;
    }

    void SetType(eLeaderboardType type)
    {
        mType = type;
    }

    // 0x83834F08
    const sLeaderboardEntry GetLocalUserStats()
    {
        return mLocalUser;
    }

    // 0x82C5DEA8
    void SetLocalUserStats(sLeaderboardEntry data)
    {
        mLocalUser = data;
    }

    // 0x82C325D8
    const int GetNumEntries() const
    {
        return mData.size();
    }

    const bool IsLocalUserInList(int startIndex, int numRowsToCheck) const;

    void SetNextFilter();

    void SetNextType();

    void SetPreviousType();

    const int GetMyScoreStartingIndex() const;

    // 0x82C1AC58
    void SetChallengeKey(unsigned __int64 challengeKey)
    {
        mOTSChallengeKey = challengeKey;
    }

    void GetSpotName(eastl::basic_string<char,eastl::allocator> &locationString);

    void SetNextOfflineOwntheSpot();

    void SetPreviousOfflineOwntheSpot();

    unsigned __int64 GetCurrentOwnTheSpot();

    unsigned __int64 GetNextOfflineOwntheSpot();

    unsigned __int64 GetPreviousOfflineOwntheSpot();

    void SetOTSFromCareer(bool flag)
    {
        mOTSFromCareer = flag;
    }

    bool GetOTSFromCareer()
    {
        return mOTSFromCareer;
    }

    void Print();

    void AddTestData();

    // 0x82C8A0E8: Sk8::FE::LeaderboardManager::Sort<Sk8::FE::SortLeaderBoardEntryByRank>
    template <class Compare>
    void Sort(const Compare &fn)
    {
        eastl::quick_sort(mData.begin(), mData.end(), fn);
    }

private:
    eLeaderboardType GetNextTrickType();

    eLeaderboardType GetNextRaceType();

    eLeaderboardType GetPreviousTrickType();

    eLeaderboardType GetPreviousRaceType();

    void GenerateOfflineOwnTheSpots();
};

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_COMMON_LEADERBOARDMANAGER_H
