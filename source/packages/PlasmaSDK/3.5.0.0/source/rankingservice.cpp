// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::RankingServiceImpl: the Fesl ranking service ("rank": stat updates, stats and ranked stats of owners, top N
/// ranks, stat period date ranges) and the readers of its responses (RankingGet*Result).

#include "fesl/feslstats.h"
#include "fesl/rankingservice.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/theaterservice.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

// The service's name in its transaction kinds.
const char *RANKING_SERVICE_NAME = "rank";

// The service's transactions; RankingServiceImpl::Init names them.








TransactionKind RANKING_TXN_UPDATE_STATS;
TransactionKind RANKING_TXN_GET_STATS;
TransactionKind RANKING_TXN_GET_RANKED_STATS;
TransactionKind RANKING_TXN_GET_STATS_FOR_OWNERS;
TransactionKind RANKING_TXN_GET_RANKED_STATS_FOR_OWNERS;
TransactionKind RANKING_TXN_GET_TOP_N;
TransactionKind RANKING_TXN_GET_TOP_N_AND_ME;
TransactionKind RANKING_TXN_GET_TOP_N_AND_STATS;
TransactionKind RANKING_TXN_GET_DATE_RANGE;
TransactionKind RANKING_TXN_EXCEPTION;

const TransactionKind *gFeslRankingServiceTxnKinds[11] = { &RANKING_TXN_UPDATE_STATS, &RANKING_TXN_GET_STATS, &RANKING_TXN_GET_STATS_FOR_OWNERS,
    &RANKING_TXN_GET_RANKED_STATS, &RANKING_TXN_GET_RANKED_STATS_FOR_OWNERS, &RANKING_TXN_GET_TOP_N, &RANKING_TXN_GET_TOP_N_AND_ME, &RANKING_TXN_GET_TOP_N_AND_STATS, &RANKING_TXN_GET_DATE_RANGE, &RANKING_TXN_EXCEPTION };  // NULL-terminated
/// The ranking service: every call writes its request (owners, stat keys, period, rank range and order) into the transaction.
class RankingServiceImpl : private RankingService, private ServiceImpl
{
    static bool mInitialized;
    friend Service *CreateRankingService(ServiceHubImpl *shi);
    RankingServiceImpl(ServiceHubImpl *shi);
    void Init();
    void InitTxn(Transaction *ft, const char *txnType);
    virtual void UpdateStats(Transaction *ft, OwnerStatUpdateSet *updates, unsigned int numUpdates);
    void EncodeOwners(Transaction *ft, const Owner owners[], unsigned int numOwners);
    void EncodeStatKeys(Transaction *ft, const char *keys[], unsigned int numKeys);
    void EncodeRankedStatKeys(Transaction *ft, const RankedStatKey keys[], unsigned int numKeys);
    void EncodeGetStatRequest(Transaction *ft, const Owner *owner, const char *keys[], unsigned int numKeys, StatPeriodType periodType, int periodPast);
    virtual void GetStats(Transaction *ft, Owner *owner, const char *keys[], unsigned int numKeys, StatPeriodType periodType, int periodPast);
    virtual void GetStatsForOwners(Transaction *ft, Owner owners[], unsigned int numOwners, const char *keys[], unsigned int numKeys, StatPeriodType periodType);
    virtual void GetRankedStats(Transaction *ft, const Owner *owner, const RankedStatKey keys[], unsigned int numKeys, StatPeriodType periodType, int periodPast);
    virtual void GetRankedStats(Transaction *ft, const Owner *owner, const char *keys[], unsigned int numKeys, StatPeriodType periodType, int periodPast);
    virtual void GetRankedStatsForOwners(Transaction *ft, const Owner owners[], unsigned int numOwners, const RankedStatKey keys[], unsigned int numKeys, StatPeriodType periodType);
    virtual void GetRankedStatsForOwners(Transaction *ft, const Owner owners[], unsigned int numOwners, const char *keys[], unsigned int numKeys, StatPeriodType periodType);
    void EncodeGetTopNRequest(Transaction *ft, const char *key, int ownerType, int minRank, int maxRank, StatPeriodType periodType, int periodPast, StatRankOrder rankOrder);
    virtual void GetTopN(Transaction *ft, const char *key, int ownerType, int minRank, int maxRank, StatPeriodType periodType, int periodPast, StatRankOrder rankOrder);
    virtual void GetTopNAndMe(Transaction *ft, const char *key, int minRank, int maxRank, StatPeriodType periodType, int periodPast, StatRankOrder rankOrder);
    virtual void GetTopNAndStats(Transaction *ft, const char *key, int ownerType, int minRank, int maxRank, StatPeriodType periodType, int periodPast, const char *keys[], unsigned int numKeys, StatRankOrder rankOrder);
    virtual void GetDateRange(Transaction *ft, const char *key, StatPeriodType periodType);
    virtual Transactor *GetTransactor();
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft);
};
bool RankingServiceImpl::mInitialized;  // whether the transaction kinds are initialized (Init, once for all instances)
// 0x8326BD80
RankingServiceImpl::RankingServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
{
    Init();
}
// 0x8326BDF0
void RankingServiceImpl::Init()
{
    if (!mInitialized)
    {
        RANKING_TXN_UPDATE_STATS.Init(RANKING_SERVICE_NAME, "UpdateStats");
        RANKING_TXN_GET_STATS.Init(RANKING_SERVICE_NAME, "GetStats");
        RANKING_TXN_GET_STATS_FOR_OWNERS.Init(RANKING_SERVICE_NAME, "GetStatsForOwners");
        RANKING_TXN_GET_RANKED_STATS.Init(RANKING_SERVICE_NAME, "GetRankedStats");
        RANKING_TXN_GET_RANKED_STATS_FOR_OWNERS.Init(RANKING_SERVICE_NAME, "GetRankedStatsForOwners");
        RANKING_TXN_GET_TOP_N.Init(RANKING_SERVICE_NAME, "GetTopN");
        RANKING_TXN_GET_TOP_N_AND_ME.Init(RANKING_SERVICE_NAME, "GetTopNAndMe");
        RANKING_TXN_GET_TOP_N_AND_STATS.Init(RANKING_SERVICE_NAME, "GetTopNAndStats");
        RANKING_TXN_GET_DATE_RANGE.Init(RANKING_SERVICE_NAME, "GetDateRange");
        RANKING_TXN_EXCEPTION.Init(RANKING_SERVICE_NAME, "TransactionException");
        mInitialized = true;
    }
}
/// Starts a request of the service: the transaction's kind and its TXN name.
// 0x8326C1C0
void RankingServiceImpl::InitTxn(Transaction *ft, const char *txnType)
{
    ft->Clear();
    ft->SetKind('rank');
    ft->AddString("TXN", txnType);
}
// 0x8326BF78
void RankingServiceImpl::UpdateStats(Transaction *ft, OwnerStatUpdateSet *updates, unsigned int numUpdates)
{
    InitTxn(ft, RANKING_TXN_UPDATE_STATS.GetTransactionName());
    for (unsigned int i = 0; i < numUpdates; ++i)
    {
        char name[64];
        Owner owner = *updates[i].GetOwner();

        // u.N.o / u.N.ot: the owner (none: the user).
        if (owner.GetId() != 0)
        {
            sprintf(name, "u.%d.o", i);
            ft->AddInt64(name, owner.GetId());
            sprintf(name, "u.%d.ot", i);
            ft->AddInt(name, owner.GetType());
        }

        // u.N.*: the owner's stat updates.
        char statPrefix[64];
        sprintf(statPrefix, "u.%d.", i);


        FeslStatsImpl::EncodeSingleStatUpdates(ft, statPrefix, updates[i].GetSingleStatUpdates(), updates[i].GetSingleStatUpdateCount());
    }
    ft->AddInt("u.[]", numUpdates);
}
// 0x8326C8F8
void RankingServiceImpl::EncodeOwners(Transaction *ft, const Owner owners[], unsigned int numOwners)
{
    ft->AddInt("owners.[]", numOwners);
    if (owners != NULL)
    {
        for (unsigned int i = 0; i < numOwners; ++i)
        {

            char field[32];
            sprintf(field, "owners.%d.ownerId", i);
            ft->AddInt64(field, owners[i].GetId());
            sprintf(field, "owners.%d.ownerType", i);
            ft->AddInt(field, owners[i].GetType());
        }
    }
}
// 0x8326C350
void RankingServiceImpl::EncodeStatKeys(Transaction *ft, const char *keys[], unsigned int numKeys)
{
    for (unsigned int i = 0; i < numKeys; ++i)
    {

        char name[32];
        sprintf(name, "keys.%d", i);
        ft->AddString(name, keys[i]);
    }
    ft->AddInt("keys.[]", numKeys);
}
// 0x8326C668
void RankingServiceImpl::EncodeRankedStatKeys(Transaction *ft, const RankedStatKey keys[], unsigned int numKeys)
{
    // The ranked stat keys as keys.N, their rank orders as rankOrders.N, and both counts.

    for (unsigned int i = 0; i < numKeys; ++i)
    {


        char name[32];
        sprintf(name, "keys.%d", i);
        ft->AddString(name, keys[i].GetKey());


        sprintf(name, "rankOrders.%d", i);
        ft->AddInt(name, keys[i].GetRankOrder());
    }
    ft->AddInt("keys.[]", numKeys);
    ft->AddInt("rankOrders.[]", numKeys);
}
/// The request of GetStats and of the stat key form of GetRankedStats: owner (none: the user), period, keys.
// 0x8326C290
void RankingServiceImpl::EncodeGetStatRequest(Transaction *ft, const Owner *owner, const char *keys[], unsigned int numKeys, StatPeriodType periodType, int periodPast)
{
    if (owner != NULL)
    {
        ft->AddInt64("owner", owner->GetId());
        ft->AddInt("ownerType", owner->GetType());
    }
    ft->AddInt("periodId", FeslStatsImpl::GetServerPeriodTypeValue(periodType));
    ft->AddInt("periodPast", periodPast);
    EncodeStatKeys(ft, keys, numKeys);
}
/// Requests the stats of the keys of an owner (NULL: the user) for a period.
// 0x8326C218
void RankingServiceImpl::GetStats(Transaction *ft, Owner *owner, const char *keys[], unsigned int numKeys, StatPeriodType periodType, int periodPast)
{
    InitTxn(ft, RANKING_TXN_GET_STATS.GetTransactionName());
    EncodeGetStatRequest(ft, owner, keys, numKeys, periodType, periodPast);
}

/// Requests the stats of the keys of several owners for a period (the current one: periodPast is not sent).
// 0x8326C418
void RankingServiceImpl::GetStatsForOwners(Transaction *ft, Owner owners[], unsigned int numOwners, const char *keys[], unsigned int numKeys, StatPeriodType periodType)
{
    InitTxn(ft, RANKING_TXN_GET_STATS_FOR_OWNERS.GetTransactionName());
    // As EncodeOwners.
    ft->AddInt("owners.[]", numOwners);
    if (owners != NULL)
    {
        for (unsigned int i = 0; i < numOwners; ++i)
        {

            char field[32];
            sprintf(field, "owners.%d.ownerId", i);
            ft->AddInt64(field, owners[i].GetId());
            sprintf(field, "owners.%d.ownerType", i);
            ft->AddInt(field, owners[i].GetType());
        }
    }
    ft->AddInt("periodId", FeslStatsImpl::GetServerPeriodTypeValue(periodType));
    EncodeStatKeys(ft, keys, numKeys);
}
/// Requests the ranked stats of the keys (with their rank orders) of an owner (NULL: the user) for a period.
// 0x8326C588
void RankingServiceImpl::GetRankedStats(Transaction *ft, const Owner *owner, const RankedStatKey keys[], unsigned int numKeys, StatPeriodType periodType, int periodPast)
{
    InitTxn(ft, RANKING_TXN_GET_RANKED_STATS.GetTransactionName());

    if (owner != NULL)
    {
        ft->AddInt64("owner", owner->GetId());
        ft->AddInt("ownerType", owner->GetType());
    }
    ft->AddInt("periodId", FeslStatsImpl::GetServerPeriodTypeValue(periodType));
    ft->AddInt("periodPast", periodPast);
    EncodeRankedStatKeys(ft, keys, numKeys);
}



/// Requests the ranked stats of the keys (default rank orders) of an owner (NULL: the user) for a period.
// 0x8326C7E8
void RankingServiceImpl::GetRankedStats(Transaction *ft, const Owner *owner, const char *keys[], unsigned int numKeys, StatPeriodType periodType, int periodPast)
{
    InitTxn(ft, RANKING_TXN_GET_RANKED_STATS.GetTransactionName());
    EncodeGetStatRequest(ft, owner, keys, numKeys, periodType, periodPast);
}

// 0x8326C860
void RankingServiceImpl::GetRankedStatsForOwners(Transaction *ft, const Owner owners[], unsigned int numOwners, const RankedStatKey keys[], unsigned int numKeys, StatPeriodType periodType)
{
    InitTxn(ft, RANKING_TXN_GET_RANKED_STATS_FOR_OWNERS.GetTransactionName());
    EncodeOwners(ft, owners, numOwners);
    ft->AddInt("periodId", FeslStatsImpl::GetServerPeriodTypeValue(periodType));
    EncodeRankedStatKeys(ft, keys, numKeys);
}


/// Requests the ranked stats of the keys (default rank orders) of several owners for a period.
// 0x8326CA10
void RankingServiceImpl::GetRankedStatsForOwners(Transaction *ft, const Owner owners[], unsigned int numOwners, const char *keys[], unsigned int numKeys, StatPeriodType periodType)
{
    InitTxn(ft, RANKING_TXN_GET_RANKED_STATS_FOR_OWNERS.GetTransactionName());
    EncodeOwners(ft, owners, numOwners);
    ft->AddInt("periodId", FeslStatsImpl::GetServerPeriodTypeValue(periodType));
    EncodeStatKeys(ft, keys, numKeys);
}

/// The request of the GetTopN calls: the key, owner type, rank range, period and rank order.
// 0x8326CB30
void RankingServiceImpl::EncodeGetTopNRequest(Transaction *ft, const char *key, int ownerType, int minRank, int maxRank, StatPeriodType periodType, int periodPast, StatRankOrder rankOrder)
{
    ft->AddString("key", key);
    ft->AddInt("ownerType", ownerType);
    ft->AddInt("minRank", minRank);
    ft->AddInt("maxRank", maxRank);
    ft->AddInt("periodId", FeslStatsImpl::GetServerPeriodTypeValue(periodType));
    ft->AddInt("periodPast", periodPast);
    ft->AddInt("rankOrder", rankOrder);
}


/// Requests the ranks minRank..maxRank of the key among the owners of the type.
// 0x8326CAA8
void RankingServiceImpl::GetTopN(Transaction *ft, const char *key, int ownerType, int minRank, int maxRank, StatPeriodType periodType, int periodPast, StatRankOrder rankOrder)
{
    InitTxn(ft, RANKING_TXN_GET_TOP_N.GetTransactionName());
    EncodeGetTopNRequest(ft, key, ownerType, minRank, maxRank, periodType, periodPast, rankOrder);
}

/// As GetTopN for users (owner type 1), with the user's own rank included.
// 0x8326CC00
void RankingServiceImpl::GetTopNAndMe(Transaction *ft, const char *key, int minRank, int maxRank, StatPeriodType periodType, int periodPast, StatRankOrder rankOrder)
{
    InitTxn(ft, RANKING_TXN_GET_TOP_N_AND_ME.GetTransactionName());
    EncodeGetTopNRequest(ft, key, 1, minRank, maxRank, periodType, periodPast, rankOrder);
    ft->AddBool("includeUser", true);
}

/// As GetTopN, with stats of the keys for each rank.
// 0x8326CC98
void RankingServiceImpl::GetTopNAndStats(Transaction *ft, const char *key, int ownerType, int minRank, int maxRank, StatPeriodType periodType, int periodPast, const char *keys[], unsigned int numKeys, StatRankOrder rankOrder)
{
    InitTxn(ft, RANKING_TXN_GET_TOP_N_AND_STATS.GetTransactionName());
    EncodeGetTopNRequest(ft, key, ownerType, minRank, maxRank, periodType, periodPast, rankOrder);
    EncodeStatKeys(ft, keys, numKeys);
}
/// Requests the start and end date of the key's stat period.
// 0x8326CD30
void RankingServiceImpl::GetDateRange(Transaction *ft, const char *key, StatPeriodType periodType)
{
    InitTxn(ft, RANKING_TXN_GET_DATE_RANGE.GetTransactionName());
    ft->AddString("key", key);
    ft->AddInt("periodId", FeslStatsImpl::GetServerPeriodTypeValue(periodType));
}
/// The transactor of the service: the hub's Fesl connection transactor.
// 0x8326CDA8
Transactor *RankingServiceImpl::GetTransactor()
{
    return GetServiceHubImpl()->GetFeslConnTransactor();
}
/// The transaction kind of ft by its TXN name, or NULL.
// 0x8326CDF0
const TransactionKind *RankingServiceImpl::GetTransactionKind(const Transaction *ft)
{
    char txnName[32];

    if (!ft->GetString("TXN", txnName, sizeof(txnName)))
    {
        return NULL;
    }
    for (const TransactionKind *const *ftkpp = gFeslRankingServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
    {
        const char *curName = (*ftkpp)->GetTransactionName();
        if (strcmp(curName, txnName) == 0)
        {
            return *ftkpp;
        }
    }
    return NULL;
}

/**
  \brief Creates the ranking service of a service hub.
  \param shi  The service hub the service belongs to.
  \return     The new service (NULL when out of memory).
*/



// 0x83235048
Service *CreateRankingService(ServiceHubImpl *shi)
{
    return static_cast<RankingService *>(new RankingServiceImpl(shi));
}

/// Reads the stat at prefix (prefix + key, value, text) into stat; false when it has no key.
// 0x83235388
static bool DecodeStatData(const Transaction *ft, const char *prefix, StatData *stat)
{
    char attribName[64];
    char statKey[64];
    char statText[255];


    sprintf(attribName, "%skey", prefix);
    if (!ft->GetString(attribName, statKey, sizeof(statKey)))
    {
        return false;
    }
    stat->SetKey(statKey);

    // The value (0 when missing) and the text.
    sprintf(attribName, "%svalue", prefix);
    stat->SetValue(ft->GetFloat(attribName, 0.0f));


    sprintf(attribName, "%stext", prefix);
    ft->GetString(attribName, statText, sizeof(statText));
    stat->SetText(statText);

    return true;
}
// 0x832357E0
static bool DecodeRankedStatData(const Transaction *ft, const char *prefix, RankedStatData *stat)
{
    if (!DecodeStatData(ft, prefix, stat))
        return false;

    char attribName[64];
    sprintf(attribName, "%srank", prefix);
    stat->SetRank(ft->GetInt(attribName, 0));

    return true;
}
// 0x832350B8
void DecodeGetTopNRankData(const Transaction *ft, const char *prefix, GetTopNRankData *rank)
{
    // The rank at prefix: value, text, rank, owner id and name.
    char attribName[64];
    char statText[255];

    sprintf(attribName, "%svalue", prefix);
    rank->SetValue(ft->GetFloat(attribName, 0.0f));


    sprintf(attribName, "%stext", prefix);
    ft->GetString(attribName, statText, sizeof(statText));
    rank->SetText(statText);


    sprintf(attribName, "%srank", prefix);
    rank->SetRank(ft->GetInt(attribName, 0));


    sprintf(attribName, "%sowner", prefix);
    rank->SetOwnerId(ft->GetInt64(attribName, 0));


    char ownerName[64];
    sprintf(attribName, "%sname", prefix);
    ft->GetString(attribName, ownerName, sizeof(ownerName));
    rank->SetOwnerName(ownerName);
}

/**
  \brief The index of the stat (prefix N.key, case-insensitive) with the key among statCount stats, or -1.
*/
// 0x83235570
static int FindStatKeyIndex(const Transaction *ft, const char *prefix, const char *key, unsigned int statCount)
{
    char attribName[64];
    char statKeyBuffer[64];


    for (unsigned int i = 0; i < statCount; ++i)
    {
        sprintf(attribName, "%s%d.key", prefix, i);

        if (ft->GetString(attribName, statKeyBuffer, sizeof(statKeyBuffer)) && stricmp(key, statKeyBuffer) == 0)
        {
            return i;
        }
    }

    return -1;
}



/// Reads a GetStats response (stats.N.*).
// 0x83235208
RankingGetStatsResult::RankingGetStatsResult(const Transaction *ft) : mTransaction(ft), mStatIndex(0)
{
    mStatCount = mTransaction->GetInt("stats.[]", 0);
}
// 0x83235270
bool RankingGetStatsResult::GetNextStat(StatData *stat)
{
    return GetByIndex(mStatIndex++, stat);
}
// 0x832352D8
bool RankingGetStatsResult::GetByIndex(unsigned int index, StatData *stat) const
{
    char statPrefix[64];
    stat->Clear();

    if (index >= mStatCount)
        return false;

    sprintf(statPrefix, "stats.%d.", index);
    return DecodeStatData(mTransaction, statPrefix, stat);
}
// 0x832354A0
bool RankingGetStatsResult::GetByKey(const char *statKey, StatData *stat) const
{
    char statPrefix[64];
    stat->Clear();

    int index = FindStatKeyIndex(mTransaction, "stats.", statKey, mStatCount);
    if (index < 0)
        return false;

    sprintf(statPrefix, "stats.%d.", index);
    return DecodeStatData(mTransaction, statPrefix, stat);
}


/// Reads a GetRankedStats response (stats.N.*, with their ranks).
// 0x83235660
RankingGetRankedStatsResult::RankingGetRankedStatsResult(const Transaction *ft) : mTransaction(ft), mStatIndex(0)
{
    mStatCount = mTransaction->GetInt("stats.[]", 0);
}

// 0x832356C8
bool RankingGetRankedStatsResult::GetNextStat(RankedStatData *stat)
{
    return GetByIndex(mStatIndex++, stat);
}
// 0x83235730
bool RankingGetRankedStatsResult::GetByIndex(unsigned int index, RankedStatData *stat) const
{
    char statPrefix[64];
    stat->Clear();

    if (index >= mStatCount)
        return false;

    sprintf(statPrefix, "stats.%d.", index);
    return DecodeRankedStatData(mTransaction, statPrefix, stat);
}
// 0x832358A0
bool RankingGetRankedStatsResult::GetByKey(const char *statKey, RankedStatData *stat) const
{
    char statPrefix[64];
    stat->Clear();

    int index = FindStatKeyIndex(mTransaction, "stats.", statKey, mStatCount);
    if (index < 0)
        return false;

    sprintf(statPrefix, "stats.%d.", index);
    return DecodeRankedStatData(mTransaction, statPrefix, stat);
}



/// Reads a GetStatsForOwners response (stats.N.owner*, stats.N.stats.M.*); every owner has the same stats.
// 0x83235970
RankingGetStatsForOwnersResult::RankingGetStatsForOwnersResult(const Transaction *ft) : mTransaction(ft), mOwnerCount(0), mStatCount(0)
{
    Reset();

    // The stat count of the first owner.
    mOwnerCount = ft->GetInt("stats.[]", 0);
    mStatCount = ft->GetInt("stats.0.stats.[]", 0);
}
// 0x83235A08
bool RankingGetStatsForOwnersResult::GetOwnerByIndex(unsigned int ownerIndex, Owner *owner) const
{
    char attribName[64];

    if (ownerIndex >= mOwnerCount)
        return false;

    sprintf(attribName, "stats.%d.ownerType", ownerIndex);
    owner->SetType(mTransaction->GetInt(attribName, 0));

    sprintf(attribName, "stats.%d.ownerId", ownerIndex);
    owner->SetId(mTransaction->GetInt64(attribName, 0));

    return true;
}
// 0x83235AF8
bool RankingGetStatsForOwnersResult::GetStatByIndex(unsigned int ownerIndex, unsigned int statIndex, StatData *stat) const
{
    char statPrefix[64];
    stat->Clear();

    if (statIndex >= mStatCount || ownerIndex >= mOwnerCount)
        return false;

    sprintf(statPrefix, "stats.%d.stats.%d.", ownerIndex, statIndex);
    return DecodeStatData(mTransaction, statPrefix, stat);
}
// 0x83235BC8
bool RankingGetStatsForOwnersResult::GetStatByKey(unsigned int ownerIndex, const char *key, StatData *stat) const
{
    char statPrefix[64];
    stat->Clear();

    if (ownerIndex >= mOwnerCount)
        return false;

    sprintf(statPrefix, "stats.%d.stats.", ownerIndex);
    int statIndex = FindStatKeyIndex(mTransaction, statPrefix, key, mStatCount);
    if (statIndex < 0)
        return false;

    sprintf(statPrefix, "stats.%d.stats.%d.", ownerIndex, statIndex);
    return DecodeStatData(mTransaction, statPrefix, stat);
}


/// The next owner (its stats start again from the first).
// 0x83235CC8
bool RankingGetStatsForOwnersResult::GetNextOwner(Owner *owner)
{
    mStatIndex = 0;
    return GetOwnerByIndex(mOwnerIndex++, owner);
}


/// The next stat of the owner GetNextOwner returned last.
// 0x83235D40
bool RankingGetStatsForOwnersResult::GetNextStat(StatData *stat)
{

    return GetStatByIndex(mOwnerIndex - 1, mStatIndex++, stat);
}



/// Reads a GetRankedStatsForOwners response (rankedStats.N.owner*, rankedStats.N.rankedStats.M.*).
// 0x83235DB8
RankingGetRankedStatsForOwnersResult::RankingGetRankedStatsForOwnersResult(const Transaction *ft) : mTransaction(ft), mOwnerCount(0), mStatCount(0)
{
    Reset();

    // The stat count of the first owner.
    mOwnerCount = ft->GetInt("rankedStats.[]", 0);
    mStatCount = ft->GetInt("rankedStats.0.rankedStats.[]", 0);
}
// 0x83235E50
bool RankingGetRankedStatsForOwnersResult::GetOwnerByIndex(unsigned int ownerIndex, Owner *owner) const
{
    char attribName[64];

    if (ownerIndex >= mOwnerCount)
        return false;

    sprintf(attribName, "rankedStats.%d.ownerType", ownerIndex);
    owner->SetType(mTransaction->GetInt(attribName, 0));

    sprintf(attribName, "rankedStats.%d.ownerId", ownerIndex);
    owner->SetId(mTransaction->GetInt64(attribName, 0));

    return true;
}
// 0x83235F40
bool RankingGetRankedStatsForOwnersResult::GetStatByIndex(unsigned int ownerIndex, unsigned int statIndex, RankedStatData *stat) const
{
    char statPrefix[64];
    stat->Clear();

    if (statIndex >= mStatCount || ownerIndex >= mOwnerCount)
        return false;

    sprintf(statPrefix, "rankedStats.%d.rankedStats.%d.", ownerIndex, statIndex);
    return DecodeRankedStatData(mTransaction, statPrefix, stat);
}
// 0x83236010
bool RankingGetRankedStatsForOwnersResult::GetStatByKey(unsigned int ownerIndex, const char *statKey, RankedStatData *stat) const
{
    char statPrefix[64];
    stat->Clear();

    if (ownerIndex >= mOwnerCount)
        return false;

    sprintf(statPrefix, "rankedStats.%d.rankedStats.", ownerIndex);
    int statIndex = FindStatKeyIndex(mTransaction, statPrefix, statKey, mStatCount);
    if (statIndex < 0)
        return false;

    sprintf(statPrefix, "rankedStats.%d.rankedStats.%d.", ownerIndex, statIndex);
    return DecodeRankedStatData(mTransaction, statPrefix, stat);
}


/// The next owner (its stats start again from the first).
// 0x83236110
bool RankingGetRankedStatsForOwnersResult::GetNextOwner(Owner *owner)
{
    mStatIndex = 0;
    return GetOwnerByIndex(mOwnerIndex++, owner);
}


/// The next stat of the owner GetNextOwner returned last.
// 0x83236188
bool RankingGetRankedStatsForOwnersResult::GetNextStat(RankedStatData *stat)
{

    return GetStatByIndex(mOwnerIndex - 1, mStatIndex++, stat);
}


/// Reads a GetTopN or GetTopNAndMe response (stats.N.*).
// 0x83236200
RankingGetTopNResult::RankingGetTopNResult(const Transaction *ft) : mTransaction(ft)
{
    Reset();
    mRankCount = ft->GetInt("stats.[]", 0);
}

// 0x83236260
bool RankingGetTopNResult::GetByIndex(unsigned int index, GetTopNRankData *rank) const
{
    char rankPrefix[64];
    rank->Clear();

    if (index >= mRankCount)
        return false;

    sprintf(rankPrefix, "stats.%d.", index);
    DecodeGetTopNRankData(mTransaction, rankPrefix, rank);
    return true;
}
// 0x83236318
bool RankingGetTopNResult::GetNextRank(GetTopNRankData *rank)
{
    return GetByIndex(mIndex++, rank);
}


/// Reads a GetTopNAndStats response (stats.N.*, stats.N.addStats.M.*); every rank has the same stats.
// 0x83236380
RankingGetTopNAndStatsResult::RankingGetTopNAndStatsResult(const Transaction *ft) : mTransaction(ft)
{
    Reset();
    mRankCount = ft->GetInt("stats.[]", 0);
    mStatCount = ft->GetInt("stats.0.addStats.[]", 0);
}
// 0x83236400
bool RankingGetTopNAndStatsResult::GetRankByIndex(unsigned int rankIndex, GetTopNRankData *rank) const
{
    char rankPrefix[64];
    rank->Clear();

    if (rankIndex >= mRankCount)
        return false;

    sprintf(rankPrefix, "stats.%d.", rankIndex);
    DecodeGetTopNRankData(mTransaction, rankPrefix, rank);
    return true;
}
// 0x832364B8
bool RankingGetTopNAndStatsResult::GetStatByIndex(unsigned int rankIndex, unsigned int statIndex, StatData *stat) const
{
    char statPrefix[64];
    stat->Clear();

    if (rankIndex >= mRankCount || statIndex >= mStatCount)
        return false;

    sprintf(statPrefix, "stats.%d.addStats.%d.", rankIndex, statIndex);
    return DecodeStatData(mTransaction, statPrefix, stat);
}
// 0x83236588
bool RankingGetTopNAndStatsResult::GetStatByKey(unsigned int rankIndex, const char *key, StatData *stat) const
{
    char statPrefix[64];
    sprintf(statPrefix, "stats.%d.addStats.", rankIndex);
    int statIndex = FindStatKeyIndex(mTransaction, statPrefix, key, mStatCount);
    if (statIndex < 0)
        return false;

    sprintf(statPrefix, "stats.%d.addStats.%d.", rankIndex, statIndex);
    return DecodeStatData(mTransaction, statPrefix, stat);
}
// 0x83236668
bool RankingGetTopNAndStatsResult::GetNextRank(GetTopNRankData *rank)
{
    mStatIndex = 0;
    return GetRankByIndex(mRankIndex++, rank);
}
// 0x832366E0
bool RankingGetTopNAndStatsResult::GetNextStat(StatData *stat)
{
    // Of the rank GetNextRank returned last.
    return GetStatByIndex(mRankIndex - 1, mStatIndex++, stat);
}

/// Reads a GetDateRange response: startDate and endDate (each valid only when it parses).
// 0x83236758
RankingGetDateRangeResult::RankingGetDateRangeResult(const Transaction *ft) : mStartDate(), mEndDate()
{
    // The dates as text (YYYY-MM-DD hh:mm:ss and some).
    char dateTimeBuffer[25];

    ft->GetString("startDate", dateTimeBuffer, sizeof(dateTimeBuffer));
    mStartDateValid = mStartDate.SetDate(dateTimeBuffer) == 0;


    ft->GetString("endDate", dateTimeBuffer, sizeof(dateTimeBuffer));
    mEndDateValid = mEndDate.SetDate(dateTimeBuffer) == 0;
}
// 0x83236868
bool RankingGetDateRangeResult::GetStartDate(FeslDateTime &timestamp)
{
    if (!mStartDateValid)
        return false;

    timestamp = mStartDate;
    return true;
}
// 0x832368C0
bool RankingGetDateRangeResult::GetEndDate(FeslDateTime &timestamp)
{
    if (!mEndDateValid)
        return false;

    timestamp = mEndDate;
    return true;
}

} // namespace Fesl
