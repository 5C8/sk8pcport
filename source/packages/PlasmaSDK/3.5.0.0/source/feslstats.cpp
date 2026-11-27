// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl stats data (top-N rank rows, stat values, ranked stat keys) and FeslStatsImpl: stat period types to and
/// from the server's period values, and stat updates encoded into a transaction.

#include "fesl/feslstats.h"
#include "fesl/debug.h"
#include "fesl/transaction.h"
#include "fesl/internal/util.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {



void GetTopNRankData::SetOwnerName(const char *name)  // 0x8322D7C8
{
    Utilities::StringCopy(mOwnerName, 32, name);    // 32, not sizeof(mOwnerName) (64), as the binary passes
}

void GetTopNRankData::SetText(const char *text)  // 0x8322D800
{
    Utilities::StringCopy(mText, sizeof(mText), text);
}

void StatData::SetKey(const char *key)  // 0x8322D838
{
    Utilities::StringCopy(mKey, sizeof(mKey), key);
}

void StatData::SetText(const char *text)  // 0x8322D870
{
    Utilities::StringCopy(mText, sizeof(mText), text);
}


RankedStatKey::RankedStatKey() : mRankOrder(STAT_RANK_DESCENDING)  // 0x8322D8A8
{
    mKey[0] = '\0';
}

RankedStatKey::RankedStatKey(const char *key, StatRankOrder rankOrder)  // 0x8322D8F0
{
    Initialize(key, rankOrder);
}


void RankedStatKey::Initialize(const char *key, StatRankOrder rankOrder)  // 0x8322D938
{
    mRankOrder = rankOrder;
    Utilities::StringCopy(mKey, sizeof(mKey), key);
}

namespace FeslStatsImpl {
















// 0x8322D980
int GetServerPeriodTypeValue(Fesl::StatPeriodType periodType)
{
    switch (periodType)
    {
    case STAT_PERIOD_INDEFINITE:
        return 0;
    case STAT_PERIOD_DAILY:
        return 1;
    case STAT_PERIOD_WEEKLY:
        return 2;
    case STAT_PERIOD_BIWEEKLY:
        return 3;
    case STAT_PERIOD_MONTHLY:
        return 4;
    case STAT_PERIOD_QUARTERLY:
        return 5;
    case STAT_PERIOD_YEARLY:
        return 6;
    default:
        FESL_ASSERT(false && "Unknown StatPeriodType enum encountered; using INDEFINITE");
        return 0;
    }
}

// 0x8322DB80
Fesl::StatPeriodType GetStatPeriodType(int serverPeriodType)
{
    switch (serverPeriodType)
    {
    case 0:
        return STAT_PERIOD_INDEFINITE;
    case 1:
        return STAT_PERIOD_DAILY;
    case 2:
        return STAT_PERIOD_WEEKLY;
    case 3:
        return STAT_PERIOD_BIWEEKLY;
    case 4:
        return STAT_PERIOD_MONTHLY;
    case 5:
        return STAT_PERIOD_QUARTERLY;
    case 6:
        return STAT_PERIOD_YEARLY;
    default:
        FESL_ASSERT(false && "Unknown serverPeriodType value encountered; using INDEFINITE");
        return STAT_PERIOD_INDEFINITE;
    }
}

// 0x8322DE60
static void EncodeStatPeriodFlags(Fesl::Transaction *ft, const char *attribName, int statPeriodFlags)
{
    char periodTypes[32] = "";
    char *stringEnd = periodTypes;

    // The period types set in statPeriodFlags, as server values (0..6) separated by commas: "0,2,6".
    bool firstPeriod = true;
    for (int serverPeriod = 0; serverPeriod < 7; ++serverPeriod)
    {
        if (GetStatPeriodType(serverPeriod) & statPeriodFlags)
        {
            if (firstPeriod)
            {
                // The first value goes in without a leading comma.
                firstPeriod = false;
                stringEnd += sprintf(periodTypes, "%d", serverPeriod);
            }
            else
            {
                stringEnd += sprintf(stringEnd, ",%d", serverPeriod);
            }
        }
    }

    // Empty when no flag is set.
    ft->AddString(attribName, periodTypes);
}

// 0x8322DC90
void EncodeSingleStatUpdates(Fesl::Transaction *ft, const char *prefix, const Fesl::SingleStatUpdate *stats, unsigned int statCount)
{
    char attribName[64];

    // <prefix>s.[] = statCount, then per update i <prefix>s.i.ut/k/v/t/pt.
    sprintf(attribName, "%ss.[]", prefix);
    ft->AddInt(attribName, statCount);

    // One entry per update.
    for (unsigned int i = 0; i < statCount; ++i)
    {
        // Update type.
        sprintf(attribName, "%ss.%d.ut", prefix, i);
        ft->AddInt(attribName, stats[i].GetUpdateType());

        // Key.
        sprintf(attribName, "%ss.%d.k", prefix, i);
        ft->AddString(attribName, stats[i].GetKey());

        // Value.
        sprintf(attribName, "%ss.%d.v", prefix, i);
        ft->AddFloat(attribName, stats[i].GetValue());

        // Text.
        sprintf(attribName, "%ss.%d.t", prefix, i);
        ft->AddString(attribName, stats[i].GetText());

        // Period types.
        sprintf(attribName, "%ss.%d.pt", prefix, i);
        EncodeStatPeriodFlags(ft, attribName, stats[i].GetStatPeriodTypeFlags());
    }
}

} // namespace FeslStatsImpl
} // namespace Fesl
