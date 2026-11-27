// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::RankingService: player stats and rankings, and the readers of its responses.

#ifndef FESL_RANKINGSERVICE_H
#define FESL_RANKINGSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "date.h"
#include "feslstats.h"
#include "service.h"
namespace Fesl {

class GetTopNRankData;
class Owner;
class ServiceHubImpl;
class OwnerStatUpdateSet;
class RankedStatData;
class RankedStatKey;
class StatData;
class Transaction;

/// The ranking (stats) service: updates owners' stats, reads stats and ranked stats of one owner or a list
/// of owners, the top N ranks (with stats, or around the user) and the date range of a stat period.
class RankingService : public Service
{
public:




    virtual ~RankingService() {}  // 0x8326CFD0

    virtual void UpdateStats(Transaction *ft, OwnerStatUpdateSet *updates, unsigned int numUpdates) = 0;

    virtual void GetStats(Transaction *ft, Owner *owner, const char **keys, unsigned int numKeys, StatPeriodType periodType, int periodPast) = 0;

    virtual void GetStatsForOwners(Transaction *ft, Owner *owners, unsigned int numOwners, const char **keys, unsigned int numKeys, StatPeriodType periodType) = 0;

    virtual void GetRankedStats(Transaction *ft, const Owner *owner, const char **keys, unsigned int numKeys, StatPeriodType periodType, int periodPast) = 0;

    virtual void GetRankedStats(Transaction *ft, const Owner *owner, const RankedStatKey *keys, unsigned int numKeys, StatPeriodType periodType, int periodPast) = 0;

    virtual void GetRankedStatsForOwners(Transaction *ft, const Owner *owners, unsigned int numOwners, const char **keys, unsigned int numKeys, StatPeriodType periodType) = 0;

    virtual void GetRankedStatsForOwners(Transaction *ft, const Owner *owners, unsigned int numOwners, const RankedStatKey *keys, unsigned int numKeys, StatPeriodType periodType) = 0;

    virtual void GetTopN(Transaction *ft, const char *key, int ownerType, int minRank, int maxRank, StatPeriodType periodType, int periodPast, StatRankOrder rankOrder) = 0;

    virtual void GetTopNAndStats(Transaction *ft, const char *key, int ownerType, int minRank, int maxRank, StatPeriodType periodType, int periodPast, const char **keys, unsigned int numKeys, StatRankOrder rankOrder) = 0;

    virtual void GetTopNAndMe(Transaction *ft, const char *key, int minRank, int maxRank, StatPeriodType periodType, int periodPast, StatRankOrder rankOrder) = 0;

    virtual void GetDateRange(Transaction *ft, const char *key, StatPeriodType periodType) = 0;
};

/// Ranked stats of a response (stats.N.*), read by index, by key or one after the other.
class RankingGetRankedStatsResult
{
    const Transaction *mTransaction;
    unsigned int mStatCount;
    unsigned int mStatIndex;

    RankingGetRankedStatsResult(const RankingGetRankedStatsResult &);

    RankingGetRankedStatsResult &operator=(const RankingGetRankedStatsResult &);

public:
    RankingGetRankedStatsResult(const Transaction *ft);

    unsigned int GetCount() const;

    bool GetByIndex(unsigned int index, RankedStatData *stat) const;

    bool GetByKey(const char *statKey, RankedStatData *stat) const;

    void Reset();

    bool GetNextStat(RankedStatData *stat);
};

/// Stats of a response (stats.N.*), read by index, by key or one after the other.
class RankingGetStatsResult
{
protected:
    const Transaction *mTransaction;
    unsigned int mStatCount;
    unsigned int mStatIndex;

    RankingGetStatsResult(const RankingGetStatsResult &);

    RankingGetStatsResult &operator=(const RankingGetStatsResult &);

public:
    RankingGetStatsResult(const Transaction *ft);

    unsigned int GetCount() const;

    bool GetByIndex(unsigned int index, StatData *stat) const;

    bool GetByKey(const char *statKey, StatData *stat) const;

    void Reset();

    bool GetNextStat(StatData *stat);
};

/// Reads a GetStatsForOwners response: the owners and each owner's stats, by index, by key or one
/// after the other (Reset rewinds).
class RankingGetStatsForOwnersResult
{
    const Transaction *mTransaction;
    unsigned int mOwnerIndex;
    unsigned int mStatIndex;
    unsigned int mOwnerCount;
    unsigned int mStatCount;

    RankingGetStatsForOwnersResult(const RankingGetStatsForOwnersResult &);

    RankingGetStatsForOwnersResult &operator=(const RankingGetStatsForOwnersResult &);

public:
    RankingGetStatsForOwnersResult(const Transaction *ft);

    unsigned int GetOwnerCount() const;

    unsigned int GetStatCount() const;

    bool GetOwnerByIndex(unsigned int ownerIndex, Owner *owner) const;

    bool GetStatByIndex(unsigned int ownerIndex, unsigned int statIndex, StatData *stat) const;

    bool GetStatByKey(unsigned int ownerIndex, const char *key, StatData *stat) const;






























































































































































































































































































































    // 0x8326D190
    void Reset()
    {
        mOwnerIndex = 0;
        mStatIndex = 0;
    }

    bool GetNextOwner(Owner *owner);

    bool GetNextStat(StatData *stat);
};

/// Reads a GetRankedStatsForOwners response: the owners and each owner's ranked stats, by index,
/// by key or one after the other (Reset rewinds).
class RankingGetRankedStatsForOwnersResult
{
    const Transaction *mTransaction;
    unsigned int mOwnerIndex;
    unsigned int mStatIndex;
    unsigned int mOwnerCount;
    unsigned int mStatCount;

    RankingGetRankedStatsForOwnersResult(const RankingGetRankedStatsForOwnersResult &);

    RankingGetRankedStatsForOwnersResult &operator=(const RankingGetRankedStatsForOwnersResult &);

public:
    RankingGetRankedStatsForOwnersResult(const Transaction *ft);

    unsigned int GetOwnerCount() const;

    unsigned int GetStatCount() const;

    bool GetOwnerByIndex(unsigned int ownerIndex, Owner *owner) const;

    bool GetStatByIndex(unsigned int ownerIndex, unsigned int statIndex, RankedStatData *stat) const;

    bool GetStatByKey(unsigned int ownerIndex, const char *statKey, RankedStatData *stat) const;




























































    // 0x8326D1C8
    void Reset()
    {
        mOwnerIndex = 0;
        mStatIndex = 0;
    }

    bool GetNextOwner(Owner *owner);

    bool GetNextStat(RankedStatData *stat);
};

/// Reads a GetTopN response: the ranks, by index or one after the other (Reset rewinds).
class RankingGetTopNResult
{
    const Transaction *mTransaction;
    unsigned int mRankCount;
    unsigned int mIndex;

    RankingGetTopNResult(const RankingGetTopNResult &);

    RankingGetTopNResult &operator=(const RankingGetTopNResult &);

public:
    RankingGetTopNResult(const Transaction *ft);





































    // 0x8326D200
    void Reset()
    {
        mIndex = 0;
    }

    bool GetNextRank(GetTopNRankData *rank);

    unsigned int GetCount() const;

    bool GetByIndex(unsigned int index, GetTopNRankData *rank) const;
};

/// Reads a GetTopNAndStats response: the ranks and the stats of each ranked owner, by index, by key
/// or one after the other (Reset rewinds).
class RankingGetTopNAndStatsResult
{
    const Transaction *mTransaction;
    unsigned int mRankCount;
    unsigned int mStatCount;
    unsigned int mRankIndex;
    unsigned int mStatIndex;

    RankingGetTopNAndStatsResult(const RankingGetTopNAndStatsResult &);

    RankingGetTopNAndStatsResult &operator=(const RankingGetTopNAndStatsResult &);

public:
    RankingGetTopNAndStatsResult(const Transaction *ft);








































    // 0x8326D230
    void Reset()
    {
        mRankIndex = 0;
        mStatIndex = 0;
    }

    bool GetNextRank(GetTopNRankData *rank);

    bool GetNextStat(StatData *stat);

    unsigned int GetRankCount() const;

    unsigned int GetStatCount() const;

    bool GetRankByIndex(unsigned int rankIndex, GetTopNRankData *rank) const;

    bool GetStatByIndex(unsigned int rankIndex, unsigned int statIndex, StatData *stat) const;

    bool GetStatByKey(unsigned int rankIndex, const char *key, StatData *stat) const;
};

/// Start and end date of the stat period of a GetDateRange response (startDate and endDate, each optional).
class RankingGetDateRangeResult
{
    FeslDateTime mStartDate;
    FeslDateTime mEndDate;
    bool mStartDateValid;
    bool mEndDateValid;

    RankingGetDateRangeResult(const RankingGetDateRangeResult &);

    RankingGetDateRangeResult &operator=(const RankingGetDateRangeResult &);

public:
    RankingGetDateRangeResult(const Transaction *ft);

    bool GetStartDate(FeslDateTime &timestamp);

    bool GetEndDate(FeslDateTime &timestamp);
};

Service *CreateRankingService(ServiceHubImpl *shi);

void DecodeGetTopNRankData(const Transaction *ft, const char *prefix, GetTopNRankData *rank);

} // namespace Fesl

#endif // FESL_RANKINGSERVICE_H
