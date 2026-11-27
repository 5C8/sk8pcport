// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl stats: the stat types the ranking, blob and game summary services share (stat updates, stat
/// values, ranked stats, top-N ranking rows, query criteria) and their enums.
/// The inline members sit on the lines the binary's line records give them, hence the blank stretches.

#ifndef FESL_FESLSTATS_H
#define FESL_FESLSTATS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "namevaluepair.h"
#include "owner.h"

#include <stddef.h>

namespace Fesl {

class SingleStatUpdate;
class Transaction;

/// Comparison operators of search and filter criteria.
enum CompareOp
{
    COMPARE_EQUAL = 0,
    COMPARE_NOT_EQUAL = 1,
    COMPARE_LESS_THAN = 2,
    COMPARE_LESS_THAN_OR_EQUAL = 3,
    COMPARE_GREATER_THAN = 4,
    COMPARE_GREATER_THAN_OR_EQUAL = 5,
};

/// Fesl stats: stat periods (flags), rank order and update operations.
enum StatPeriodType
{
    STAT_PERIOD_INDEFINITE = 1,
    STAT_PERIOD_DAILY = 2,
    STAT_PERIOD_WEEKLY = 4,
    STAT_PERIOD_BIWEEKLY = 8,
    STAT_PERIOD_MONTHLY = 16,
    STAT_PERIOD_QUARTERLY = 32,
    STAT_PERIOD_YEARLY = 64,
};

enum StatRankOrder
{
    STAT_RANK_DESCENDING = 0,
    STAT_RANK_ASCENDING = 1,
};

enum StatUpdate
{
    STAT_UPDATE_SET = 0,
    STAT_UPDATE_HIGH_VALUE = 1,
    STAT_UPDATE_LOW_VALUE = 2,
    STAT_UPDATE_INCREMENT = 3,
    STAT_UPDATE_DECREMENT = 4,
    STAT_UPDATE_CLEAR = 5,
    STAT_UPDATE_BITWISE_OR = 6,
};

/// One criterion of a stats query: a name/value pair and the comparison operator applied to it.
class QueryElement
{
    NameValuePair<const char *> *p;
    CompareOp oper;





















public:
    QueryElement(NameValuePair<const char *> *nameValuePair, CompareOp oper)  // 0x82CCD7D8
    {

        if (nameValuePair != NULL) p = nameValuePair;
        this->oper = oper;
    }
    void SetNameValuePair(NameValuePair<const char *> *nameValuePair)  // 0x82CBD650
    {
        if (nameValuePair != NULL) p = nameValuePair;
    }

    void SetCompareOperator(CompareOp oper)  // 0x82CBD668
    {
        this->oper = oper;
    }

    const NameValuePair<const char *> *GetNameValuePair() const  // 0x8325BAA0
    {
        return p;
    }

    const CompareOp GetCompareOperator() const  // 0x8325BAD0
    {
        return oper;
    }

    QueryElement();
};

/// One stat update: the stat key, the value (or text), the update operation and the stat periods
/// (StatPeriodType flags) it applies to.
class SingleStatUpdate
{
    StatUpdate mUpdateType;
    int mStatPeriodTypeFlags;
    char *mKey;
    float mValue;
    const char *mText;













































public:
    // 0x82CBD678
    SingleStatUpdate()
        : mValue(0.0f), mUpdateType(STAT_UPDATE_SET), mKey(NULL), mText(NULL),
          mStatPeriodTypeFlags(STAT_PERIOD_INDEFINITE) {}





    void SetUpdateType(StatUpdate type) { mUpdateType = type; }  // 0x82CBD6B0




    StatUpdate GetUpdateType() const { return mUpdateType; }  // 0x83261828

    void SetStatPeriodTypeFlags(int);









    int GetStatPeriodTypeFlags() const { return mStatPeriodTypeFlags; }  // 0x83261858





    void SetKey(char *key) { mKey = key; }  // 0x82CBD6C0




    const char *GetKey() const { return mKey; }  // 0x83261888










    void SetValue(float val) { mValue = val; }  // 0x82CBD6D0




    float GetValue() const { return mValue; }  // 0x832618B8

    void SetText(const char *);








    const char *GetText() const { return mText; }  // 0x832618E8
};

/// The stat updates of one owner (user or club): the owner and its array of SingleStatUpdate.
class OwnerStatUpdateSet
{
    Owner mOwner;
    unsigned int mStatUpdateCount;
    SingleStatUpdate *mStatUpdates;














public:
    // 0x82CBD6E0
    OwnerStatUpdateSet() : mStatUpdateCount(0),
        mStatUpdates(NULL) {}





    const Owner *GetOwner() const { return &mOwner; }  // 0x8326C130




    void SetOwner(const Owner *owner) { if (owner != NULL) mOwner = *owner; }  // 0x82CBD700






    void SetSingleStatUpdates(SingleStatUpdate *stats) { mStatUpdates = stats; }  // 0x82CBD728




    const SingleStatUpdate *GetSingleStatUpdates() const { return mStatUpdates; }  // 0x8326C160





    void SetSingleStatUpdateCount(unsigned int singleStatUpdateCount) { mStatUpdateCount = singleStatUpdateCount; }  // 0x82CBD738




    unsigned int GetSingleStatUpdateCount() const { return mStatUpdateCount; }  // 0x8326C190
};

/// A stat value: its key, value and text.
class StatData
{
    char mKey[64];
    float mValue;
    char mText[255];











public:
    StatData() : mValue(0.0f) { mKey[0] = '\0'; mText[0] = '\0'; }  // 0x82CCD7F8




    // 0x82CBD748
    void Clear()
    {
        mValue = 0.0f;
        mKey[0] = '\0';
        mText[0] = '\0';
    }

    void SetKey(const char *key);







    const char *GetKey() const { return mKey; }  // 0x82CBD770





    void SetValue(float val) { mValue = val; }  // 0x8326D0F8




    float GetValue() const { return mValue; }  // 0x82CBD778

    void SetText(const char *text);








    const char *GetText() const { return mText; }  // 0x82CBD788
};

/// A stat value together with the owner's rank in that stat.
class RankedStatData : public StatData
{
    int mRank;














public:
    // 0x82CCD820
    RankedStatData()
        : mRank(0) {}



    // 0x8326D128
    void Clear()
    {
        StatData::Clear();
        mRank = 0;
    }





    void SetRank(int rank) { mRank = rank; }  // 0x8326D160










    int GetRank() const { return mRank; }  // 0x82CBD798
};

/// One row of a "top N" ranking result: the owner's id and name, the stat value, its rank and text.
class GetTopNRankData
{
    float mValue;
    int mRank;
    __int64 mOwnerId;
    char mOwnerName[64];
    char mText[255];





public:
    // 0x82CCD848
    GetTopNRankData()
    {

        mValue = 0.0f;
        mText[0] = '\0'; mRank = 0; mOwnerId = 0; mOwnerName[0] = '\0';
    }


    // 0x82CBD7A8
    void Clear()
    {

        mValue = 0.0f;
        mText[0] = '\0';

        mRank = 0;
        mOwnerId = 0; mOwnerName[0] = '\0';
    }



    __int64 GetOwnerId() const { return mOwnerId; }  // 0x82CBD7D8




    void SetOwnerId(__int64 ownerId) { mOwnerId = ownerId; }  // 0x8326D068




    const char *GetOwnerName() const { return mOwnerName; }  // 0x82CBD7E8

    void SetOwnerName(const char *name);








    void SetValue(float val) { mValue = val; }  // 0x8326D098




    float GetValue() const { return mValue; }  // 0x82CBD7F8

    void SetText(const char *text);








    const char *GetText() const { return mText; }  // 0x82CBD808





    void SetRank(int rank) { mRank = rank; }  // 0x8326D0C8










    int GetRank() const { return mRank; }  // 0x82CBD818
};

/// A stat key and the order (descending, ascending) in which owners are ranked by it.
class RankedStatKey
{
    char mKey[64];
    StatRankOrder mRankOrder;

public:
    RankedStatKey(const char *, StatRankOrder);

    RankedStatKey();

    void Initialize(const char *, StatRankOrder);

























    StatRankOrder GetRankOrder() const { return mRankOrder; }  // 0x8326C788




    const char *GetKey() const { return mKey; }  // 0x8326C7B8
};


/// Helpers of the stats code: StatPeriodType to and from the server's period values, and the encoding
/// of stat updates into a transaction.
namespace FeslStatsImpl {

int GetServerPeriodTypeValue(Fesl::StatPeriodType periodType);

Fesl::StatPeriodType GetStatPeriodType(int serverPeriodType);

void EncodeSingleStatUpdates(Fesl::Transaction *ft, const char *prefix, const Fesl::SingleStatUpdate *stats, unsigned int statCount);

} // namespace FeslStatsImpl

} // namespace Fesl

#endif // FESL_FESLSTATS_H
