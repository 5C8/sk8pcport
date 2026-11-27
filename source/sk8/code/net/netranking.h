// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The ranking (stats) transactions of the online layer: user profiles, skill and ranking summaries, overall,
/// skill, challenge, SKATE and Own The Spot stats for given users or the top N, achievement stats, stat updates.

#ifndef NET_NETRANKING_H
#define NET_NETRANKING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netchallenge.h"
#include "nettransactions.h"
#include "fesl/feslstats.h"
#include "EASTL/fixed_string.h"
#include "rw/core/stdc/string.h"

#include <sys/stat.h>
#include "net/netprogression.h"
namespace Sk8 {
namespace Net {

class ITransaction;

/// Results of a stats query: up to 100 ranked players (user, platform data, rank, points, games, best event).
class StatsBase
{
public:
    struct StatsResult
    {
        __int64 userId;
        PlatformData platformData;
        char userName[32];
        int rank;
        float overallPoints;
        float numGames;
        ChallengeType indexOfBestEvent;
        float bestScore;
        unsigned __int64 challengeKey;

        // 0x82C32FB8
        StatsResult()
        : userId(-1)
        {
            platformData.isValid = false;
            platformData.userId = -1;
            overallPoints = 0.0f;
            numGames = 0.0f;
            rank = -1;
            bestScore = 0.0f;
            indexOfBestEvent = Challenge_None;
            challengeKey = 0xFFFFFFFFFFFFFFFFULL;
            userName[0] = '\0';
        }
    };

protected:
    int mNumResults;
    StatsBase::StatsResult mResults[100];

public:
    // The loop in the binary is mResults' 100 StatsResult constructors, inlined.
    // 0x82C33008
    StatsBase()
    : mNumResults(0)
    {
    }

    // 0x82C1C348
    virtual ~StatsBase()
    {
    }

    virtual void PrintResults();

    virtual int FindResultIndexByUserId(StatsBase::StatsResult results[], int numbeerOfResults, __int64 userId);

    // 0x82C1C360
    int GetNumberOfPlayers() const
    {
        return mNumResults;
    }

    // 0x82C1C370
    const StatsBase::StatsResult &GetPlayerStatsByIndex(int index) const
    {
        return mResults[index];
    }
};

/// Base of the ranking transactions: runs them on the ranking service's transactor.
class Transaction_RankingBase : public TransactionBase
{
protected:
    virtual Fesl::Transactor *GetTransactor();
};

/// Gets the stats an achievement check needs for one user (streak, wins, sessions, uploads, skill).
class Transaction_GetAchievementStats : public Transaction_RankingBase
{
    typedef Ptr<Transaction_GetAchievementStats> Ptr;
    typedef CastPtr<Transaction_GetAchievementStats> CastPtr;
public:
    struct Result
    {
        int streak;
        int wins;
        int sessions;
        int videoUploads;
        int photoUploads;
        float skill;
    };

private:
    __int64 mUserId;
    Transaction_GetAchievementStats::Result mResult;

public:
    static Transaction_GetAchievementStats *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 14)
            return NULL;
        return static_cast<Transaction_GetAchievementStats *>(trans);
    }

    // 0x82C4CFC8
    virtual unsigned int GetType() const
    {
        return 14;
    }

    // The TransactionBase constructor (reference count, error and ids) is inlined before this body.
    // 0x82C4CF18
    Transaction_GetAchievementStats(__int64 userId)
    : mUserId(userId)
    {
        rw::core::stdc::MemClear(&mResult, sizeof(mResult));
    }

    // 0x82C1C9F0
    const Transaction_GetAchievementStats::Result &GetResult() const
    {
        return mResult;
    }

protected:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);
};

/// The challenge type of a challenge stats query.
class Transaction_GetChallengeStatsBase
{
protected:
    ChallengeType mChallengeType;

public:
    // 0x82CBC590
    Transaction_GetChallengeStatsBase(ChallengeType challengeType)
    : mChallengeType(challengeType)
    {
    }

    // 0x82C1C6F8
    ChallengeType GetChallengeType() const
    {
        return mChallengeType;
    }
};

/// Stats of the top N ranked users (ranks minRank..maxRank), then their platform data.
class Transaction_StatsForTopNUsersBase : public Transaction_RankingBase, public StatsBase
{
public:
    enum ChainOfTransactions
    {
        CT_GET_TOPN_STATS = 0,
        CT_GET_USER_PLATFORMDATA = 1,
        CT_END = 2,
    };

protected:
    RankingStatsPeriodType mPeriodType;
    Transaction_StatsForTopNUsersBase::ChainOfTransactions mCurrentTransaction;
    bool mGetTopNOnly;
    int mMinRank;
    int mMaxRank;

public:
    // 0x82C4CA28
    Transaction_StatsForTopNUsersBase(int minRank, int maxRank)
    {
        mCurrentTransaction = CT_GET_TOPN_STATS;
        mMinRank = minRank;
        mMaxRank = maxRank;
        mGetTopNOnly = false;
        mPeriodType = RSPT_PERIOD_INDEFINITE;
    }

    // 0x82C3DF78
    virtual ~Transaction_StatsForTopNUsersBase()
    {
    }

protected:
    virtual Fesl::Transactor *GetTransactor();

    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);

    virtual bool IsEndOfTransactionChain();

    virtual void FillTransactionToGetTopNStats(Fesl::Transaction *) = 0;

    virtual void FillTransactionToGetPlatformData(Fesl::Transaction *ft);

    virtual void GetResultsForTopNStats(Fesl::Transaction *) = 0;

    virtual void GetResultsForPlatformData(Fesl::Transaction *result);
};

/// Challenge stats of the top N users.
class Transaction_GetChallengeStatsForTopNUsers : public Transaction_GetChallengeStatsBase, public Transaction_StatsForTopNUsersBase
{
    typedef Ptr<Transaction_GetChallengeStatsForTopNUsers> Ptr;
    typedef CastPtr<Transaction_GetChallengeStatsForTopNUsers> CastPtr;

public:
    static Transaction_GetChallengeStatsForTopNUsers *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 9)
            return NULL;
        return static_cast<Transaction_GetChallengeStatsForTopNUsers *>(trans);
    }

    // 0x82CE2960
    virtual unsigned int GetType() const
    {
        return 9;
    }

    Transaction_GetChallengeStatsForTopNUsers(int minRank, int maxRank, ChallengeType challengeType);

protected:
    virtual void FillTransactionToGetTopNStats(Fesl::Transaction *ft);

    virtual void GetResultsForTopNStats(Fesl::Transaction *result);
};

/// Stats of given users (up to 100 owners): ranked stats, then other stats.
class Transaction_StatsForUsersBase : public Transaction_RankingBase, public StatsBase
{
public:
    enum ChainOfTransactions
    {
        CT_GET_RANKED_STATS = 0,
        CT_GET_OTHER_STATS = 1,
        CT_END = 2,
    };

protected:
    Fesl::Owner mOwners[100];
    int mNumOwners;
    RankingStatsPeriodType mPeriodType;
    Transaction_StatsForUsersBase::ChainOfTransactions mCurrentTransaction;
    bool mGetRankedStatsOnly;

public:
    // The binary's loop is mOwners' 100 Fesl::Owner constructors, inlined.
    // 0x82C5F408
    Transaction_StatsForUsersBase(bool getRankedStatsOnly)
    {
        mNumOwners = 0;
        mCurrentTransaction = CT_GET_RANKED_STATS;
        mGetRankedStatsOnly = getRankedStatsOnly;
        mPeriodType = RSPT_PERIOD_INDEFINITE;
    }

    // 0x82C4C880
    virtual ~Transaction_StatsForUsersBase()
    {
    }

protected:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);

    virtual bool IsEndOfTransactionChain();

    virtual void FillTransactionToGetRankedStats(Fesl::Transaction *) = 0;

    virtual void FillTransactionToGetOtherStats(Fesl::Transaction *) = 0;

    virtual void GetResultsForRankedStats(Fesl::Transaction *) = 0;

    virtual void GetResultsForOtherStats(Fesl::Transaction *) = 0;

    void SetUserIds(const __int64 *userIds, int count);
};

/// Challenge stats of given users.
class Transaction_GetChallengeStatsForUsers : public Transaction_GetChallengeStatsBase, public Transaction_StatsForUsersBase
{
    typedef Ptr<Transaction_GetChallengeStatsForUsers> Ptr;
    typedef CastPtr<Transaction_GetChallengeStatsForUsers> CastPtr;

public:
    static Transaction_GetChallengeStatsForUsers *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 8)
            return NULL;
        return static_cast<Transaction_GetChallengeStatsForUsers *>(trans);
    }

    // 0x82CE69D0
    virtual unsigned int GetType() const
    {
        return 8;
    }

    Transaction_GetChallengeStatsForUsers(ChallengeType challengeType, const __int64 *userIds, int numberOfOwners, bool getRankedStatsOnly);

protected:
    virtual void FillTransactionToGetRankedStats(Fesl::Transaction *ft);

    // 0x82C5F560
    virtual void FillTransactionToGetOtherStats(Fesl::Transaction *ft)
    {
    }

    virtual void GetResultsForRankedStats(Fesl::Transaction *result);

    // 0x82C5F568
    virtual void GetResultsForOtherStats(Fesl::Transaction *result)
    {
    }
};

/// The challenge (spot) key of an Own The Spot stats query.
class Transaction_GetOTSStatsBase
{
protected:
    unsigned __int64 mChallengeKey;

public:
    // 0x82C1C8A8
    Transaction_GetOTSStatsBase(unsigned __int64 challengeKey)
    : mChallengeKey(challengeKey)
    {
    }

    unsigned __int64 GetChallengeKey() const;
};

/// Own The Spot stats of the top N users for one spot.
class Transaction_GetOTSStatsForTopNUsers : public Transaction_GetOTSStatsBase, public Transaction_StatsForTopNUsersBase
{
    typedef Ptr<Transaction_GetOTSStatsForTopNUsers> Ptr;
    typedef CastPtr<Transaction_GetOTSStatsForTopNUsers> CastPtr;

public:
    static Transaction_GetOTSStatsForTopNUsers *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 13)
            return NULL;
        return static_cast<Transaction_GetOTSStatsForTopNUsers *>(trans);
    }

    // 0x82C4CE28
    virtual unsigned int GetType() const
    {
        return 13;
    }

    // 0x82C4CDC8
    Transaction_GetOTSStatsForTopNUsers(int minRank, int maxRank, unsigned __int64 challengeKey)
    : Transaction_GetOTSStatsBase(challengeKey),
      Transaction_StatsForTopNUsersBase(minRank, maxRank)
    {
    }

protected:
    virtual void FillTransactionToGetTopNStats(Fesl::Transaction *ft);

    virtual void GetResultsForTopNStats(Fesl::Transaction *result);
};

/// Own The Spot stats of given users for one spot.
class Transaction_GetOTSStatsForUsers : public Transaction_GetOTSStatsBase, public Transaction_StatsForUsersBase
{
    typedef Ptr<Transaction_GetOTSStatsForUsers> Ptr;
    typedef CastPtr<Transaction_GetOTSStatsForUsers> CastPtr;

public:
    static Transaction_GetOTSStatsForUsers *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 12)
            return NULL;
        return static_cast<Transaction_GetOTSStatsForUsers *>(trans);
    }

    // 0x82C5F6D8
    virtual unsigned int GetType() const
    {
        return 12;
    }

    // 0x82C5F660
    Transaction_GetOTSStatsForUsers(unsigned __int64 challengeKey, const __int64 *userIds, int numberOfOwners, bool getRankedStatsOnly)
    : Transaction_GetOTSStatsBase(challengeKey),
      Transaction_StatsForUsersBase(getRankedStatsOnly)
    {
        SetUserIds(userIds, numberOfOwners);
    }

protected:
    virtual void FillTransactionToGetRankedStats(Fesl::Transaction *ft);

    // 0x82C5F6E8
    virtual void FillTransactionToGetOtherStats(Fesl::Transaction *ft)
    {
    }

    virtual void GetResultsForRankedStats(Fesl::Transaction *result);

    // 0x82C5F6F0
    virtual void GetResultsForOtherStats(Fesl::Transaction *result)
    {
    }
};

/// Overall stats of the top N users.
class Transaction_GetOverallStatsForTopNUsers : public Transaction_StatsForTopNUsersBase
{
    typedef Ptr<Transaction_GetOverallStatsForTopNUsers> Ptr;
    typedef CastPtr<Transaction_GetOverallStatsForTopNUsers> CastPtr;

public:
    static Transaction_GetOverallStatsForTopNUsers *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 5)
            return NULL;
        return static_cast<Transaction_GetOverallStatsForTopNUsers *>(trans);
    }

    // 0x82C4CB50
    virtual unsigned int GetType() const
    {
        return 5;
    }

    // 0x82C4CAF0
    Transaction_GetOverallStatsForTopNUsers(int minRank, int maxRank)
    : Transaction_StatsForTopNUsersBase(minRank, maxRank)
    {
    }

protected:
    virtual void FillTransactionToGetTopNStats(Fesl::Transaction *ft);

    virtual void GetResultsForTopNStats(Fesl::Transaction *result);
};

/// Overall stats of given users.
class Transaction_GetOverallStatsForUsers : public Transaction_StatsForUsersBase
{
    typedef Ptr<Transaction_GetOverallStatsForUsers> Ptr;
    typedef CastPtr<Transaction_GetOverallStatsForUsers> CastPtr;

public:
    static Transaction_GetOverallStatsForUsers *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 4)
            return NULL;
        return static_cast<Transaction_GetOverallStatsForUsers *>(trans);
    }

    // 0x82CE66E8
    virtual unsigned int GetType() const
    {
        return 4;
    }

    Transaction_GetOverallStatsForUsers(const __int64 *userIds, int numberOfOwners, bool getRankedStatsOnly);

protected:
    virtual void FillTransactionToGetRankedStats(Fesl::Transaction *ft);

    virtual void FillTransactionToGetOtherStats(Fesl::Transaction *ft);

    virtual void GetResultsForRankedStats(Fesl::Transaction *result);

    virtual void GetResultsForOtherStats(Fesl::Transaction *result);
};

/// S.K.A.T.E. challenge stats of the top N users.
class Transaction_GetSKATEStatsForTopNUsers : public Transaction_GetChallengeStatsForTopNUsers
{
    typedef Net::Ptr<Transaction_GetSKATEStatsForTopNUsers> Ptr;
    typedef Net::CastPtr<Transaction_GetSKATEStatsForTopNUsers> CastPtr;

public:
    static Transaction_GetSKATEStatsForTopNUsers *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 11)
            return NULL;
        return static_cast<Transaction_GetSKATEStatsForTopNUsers *>(trans);
    }

    // 0x82C4CCA0
    virtual unsigned int GetType() const
    {
        return 11;
    }

    // 0x82C4CC40
    Transaction_GetSKATEStatsForTopNUsers(int minRank, int maxRank)
    : Transaction_GetChallengeStatsForTopNUsers(minRank, maxRank, Challenge_SKATE)
    {
    }
};

/// S.K.A.T.E. challenge stats of given users.
class Transaction_GetSKATEStatsForUsers : public Transaction_GetChallengeStatsForUsers
{
    typedef Net::Ptr<Transaction_GetSKATEStatsForUsers> Ptr;
    typedef Net::CastPtr<Transaction_GetSKATEStatsForUsers> CastPtr;

public:
    static Transaction_GetSKATEStatsForUsers *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 10)
            return NULL;
        return static_cast<Transaction_GetSKATEStatsForUsers *>(trans);
    }

    // 0x82C5F570
    virtual unsigned int GetType() const
    {
        return 10;
    }

    // 0x82C5F4F0
    Transaction_GetSKATEStatsForUsers(const __int64 *userIds, int numberOfOwners, bool getRankedStatsOnly)
    : Transaction_GetChallengeStatsForUsers(Challenge_SKATE, userIds, numberOfOwners, getRankedStatsOnly)
    {
    }
};

/// Race and trick skill of given users.
class Transaction_GetSkillForOwners : public Transaction_RankingBase
{
    typedef Ptr<Transaction_GetSkillForOwners> Ptr;
    typedef CastPtr<Transaction_GetSkillForOwners> CastPtr;
public:
    struct SkillStats
    {
        __int64 userId;
        float skillRace;
        float skillTrick;

        // 0x82CBC548
        SkillStats()
        {
            skillRace = 0.0f;
            userId = -1;
            skillTrick = 0.0f;
        }
    };

private:
    Fesl::Owner mOwners[100];
    int mNumOwners;
    RankingStatsPeriodType mPeriodType;
    Transaction_GetSkillForOwners::SkillStats mResults[100];
    int mNumResults;

public:
    static Transaction_GetSkillForOwners *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 1)
            return NULL;
        return static_cast<Transaction_GetSkillForOwners *>(trans);
    }

    // 0x82CE2580
    virtual unsigned int GetType() const
    {
        return 1;
    }

    Transaction_GetSkillForOwners(const __int64 *userIds, int numberOfOwners, RankingStatsPeriodType periodType);

    // 0x82C1C4B8
    int GetNumberOfPlayers() const
    {
        return mNumResults;
    }

    // 0x82C1C4C8
    const Transaction_GetSkillForOwners::SkillStats &GetSkillStatsByIndex(int index) const
    {
        return mResults[index];
    }

protected:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);
};

/// The skill (race or trick) of a skill stats query and its challenge types.
class Transaction_GetSkillOverallStatsBase
{
protected:
    ChallengeSkillType mSkillType;
    ChallengeType mChallengeTypes[10];
    int mNumChallenges;

public:
    // Collects the challenge types of the skill (race or trick).
    // 0x82CCD5A8
    Transaction_GetSkillOverallStatsBase(ChallengeSkillType skillType)
    {
        mSkillType = skillType;
        mNumChallenges = 0;
        for (int type = Challenge_SKATE; type < Challenge_Count; ++type)
        {
            if (GetChallengeSkillType(static_cast<ChallengeType>(type)) == mSkillType)
            {
                mChallengeTypes[mNumChallenges] = static_cast<ChallengeType>(type);
                ++mNumChallenges;
            }
        }
    }

    // 0x82C1C618
    ChallengeSkillType GetSkillType() const
    {
        return mSkillType;
    }
};

/// Overall skill stats of the top N users.
class Transaction_GetSkillOverallStatsForTopNUsers : public Transaction_GetSkillOverallStatsBase, public Transaction_StatsForTopNUsersBase
{
    typedef Ptr<Transaction_GetSkillOverallStatsForTopNUsers> Ptr;
    typedef CastPtr<Transaction_GetSkillOverallStatsForTopNUsers> CastPtr;

public:
    static Transaction_GetSkillOverallStatsForTopNUsers *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 7)
            return NULL;
        return static_cast<Transaction_GetSkillOverallStatsForTopNUsers *>(trans);
    }

    // 0x82CE27D0
    virtual unsigned int GetType() const
    {
        return 7;
    }

    Transaction_GetSkillOverallStatsForTopNUsers(int minRank, int maxRank, ChallengeSkillType skillType);

protected:
    virtual void FillTransactionToGetTopNStats(Fesl::Transaction *ft);

    virtual void GetResultsForTopNStats(Fesl::Transaction *result);
};

/// Overall skill stats of given users.
class Transaction_GetSkillOverallStatsForUsers : public Transaction_GetSkillOverallStatsBase, public Transaction_StatsForUsersBase
{
    typedef Ptr<Transaction_GetSkillOverallStatsForUsers> Ptr;
    typedef CastPtr<Transaction_GetSkillOverallStatsForUsers> CastPtr;

public:
    static Transaction_GetSkillOverallStatsForUsers *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 6)
            return NULL;
        return static_cast<Transaction_GetSkillOverallStatsForUsers *>(trans);
    }

    // 0x82CE6868
    virtual unsigned int GetType() const
    {
        return 6;
    }

    Transaction_GetSkillOverallStatsForUsers(const __int64 *userIds, int numberOfOwners, ChallengeSkillType skillType, bool getRankedStatsOnly);

protected:
    virtual void FillTransactionToGetRankedStats(Fesl::Transaction *ft);

    virtual void FillTransactionToGetOtherStats(Fesl::Transaction *ft);

    virtual void GetResultsForRankedStats(Fesl::Transaction *result);

    virtual void GetResultsForOtherStats(Fesl::Transaction *result);
};

/// Ranking profile of one user (ranked trick/race counts, points, wins, best event).
class Transaction_GetUserProfile : public Transaction_RankingBase
{
    typedef Ptr<Transaction_GetUserProfile> Ptr;
    typedef CastPtr<Transaction_GetUserProfile> CastPtr;
public:
    struct UserProfile
    {
        __int64 userId;
        float numRankedTrick;
        float numRankedRace;
        float trickPoints;
        float racePoints;
        float trickWins;
        float raceWins;
        ChallengeType indexOfBestEvent;

        // 0x82CBC508
        UserProfile()
        {
            numRankedTrick = 0.0f;
            userId = -1;
            numRankedRace = 0.0f;
            indexOfBestEvent = Challenge_None;
            trickPoints = 0.0f;
            racePoints = 0.0f;
            trickWins = 0.0f;
            raceWins = 0.0f;
        }
    };

    Transaction_GetUserProfile::UserProfile mResult;
private:
    Fesl::Owner mOwner;
    RankingStatsPeriodType mPeriodType;

public:
    static Transaction_GetUserProfile *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 2)
            return NULL;
        return static_cast<Transaction_GetUserProfile *>(trans);
    }

    // 0x82CE2340
    virtual unsigned int GetType() const
    {
        return 2;
    }

    Transaction_GetUserProfile(__int64);

    virtual void PrintResults();

protected:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);
};

/// Ranking summary of one user (overall, trick, race and per-event ranks).
class Transaction_GetUserRankingSummary : public Transaction_RankingBase
{
    typedef Ptr<Transaction_GetUserRankingSummary> Ptr;
    typedef CastPtr<Transaction_GetUserRankingSummary> CastPtr;
public:
    struct UserRankingSummary
    {
        __int64 userId;
        int rankOverall;
        int rankTrickOverall;
        int rankRaceOverall;
        int eventRankings[10];

        // 0x82CBC570
        UserRankingSummary()
        {
            userId = -1;
            rankOverall = -1;
            rankTrickOverall = -1;
            rankRaceOverall = -1;
        }
    };

    Transaction_GetUserRankingSummary::UserRankingSummary mResult;
private:
    Fesl::Owner mOwner;
    char mKeys[64][64];
    const char *pKeys[64];
    RankingStatsPeriodType mPeriodType;

public:
    static Transaction_GetUserRankingSummary *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 3)
            return NULL;
        return static_cast<Transaction_GetUserRankingSummary *>(trans);
    }

    // 0x82CE26B0
    virtual unsigned int GetType() const
    {
        return 3;
    }

    Transaction_GetUserRankingSummary(__int64);

    virtual void PrintResults();

protected:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);
};

/// Sets or updates one stat of the local user.
class Transaction_SetStat : public Transaction_RankingBase
{
    typedef Ptr<Transaction_SetStat> Ptr;
    typedef CastPtr<Transaction_SetStat> CastPtr;
    eastl::fixed_string<char,128,1,eastl::allocator> mStat;
    float mValue;
    Fesl::StatUpdate mUpdateType;

public:
    static Transaction_SetStat *Cast(ITransaction *);

    // 0x82C6EED8
    virtual unsigned int GetType() const
    {
        return 15;
    }

    // 0x82C6EE10
    Transaction_SetStat(const char *stat, float value, Fesl::StatUpdate updateType)
    : mStat(stat),
      mValue(value),
      mUpdateType(updateType)
    {
    }

protected:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);
};

} // namespace Net
} // namespace Sk8

#endif // NET_NETRANKING_H
