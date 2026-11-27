// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementServiceImpl: the Plasma achievement service "achi" (owner achievements, achievement and group
/// definitions, award histories; set, unset, sync and evaluate), and the readers of its results.

#include "fesl/date.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/internal/achievementservice.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/util.h"



#include <stdio.h>
#include <string.h>

namespace Fesl {

/// Service name of the achievement service's transactions.
const char *ACHIEVEMENT_SERVICE_NAME = "achi";

/// Source types of an AchievementSourceInfo: none, the game client, an admin (customer service), a game summary.
const char *ACHIEVEMENT_SOURCE_NULL = "NULL";
const char *ACHIEVEMENT_SOURCE_GAME = "gclient";
const char *ACHIEVEMENT_SOURCE_ADMIN = "csr";
const char *ACHIEVEMENT_SOURCE_GAME_SUMMARY = "gsum";







/// The transactions of the achievement service; AchievementServiceImpl::Init names them.
TransactionKind ACHIEVEMENT_TXN_GET_OWNER_ACHIEVEMENTS;
TransactionKind ACHIEVEMENT_TXN_GET_OWNER_ACHIEVEMENTS_BY_GROUP;
TransactionKind ACHIEVEMENT_TXN_GET_ACHIEVEMENT_DEFINITIONS;

TransactionKind ACHIEVEMENT_TXN_GET_ACHIEVEMENT_DEFINITIONS_BY_GROUP;

TransactionKind ACHIEVEMENT_TXN_GET_ACHIEVEMENT_GROUP_DEFINITIONS;
TransactionKind ACHIEVEMENT_TXN_GET_ACHIEVEMENT_HISTORIES;
TransactionKind ACHIEVEMENT_TXN_GET_ACHIEVEMENT_HISTORIES_BY_GROUP;

TransactionKind ACHIEVEMENT_TXN_SET_ACHIEVEMENTS;
TransactionKind ACHIEVEMENT_TXN_UNSET_ACHIEVEMENTS;
TransactionKind ACHIEVEMENT_TXN_SYNC_ACHIEVEMENTS;

TransactionKind ACHIEVEMENT_TXN_EVAL_ACHIEVEMENTS;
TransactionKind ACHIEVEMENT_TXN_EVAL_ACHIEVEMENTS_BY_GROUPS;
TransactionKind ACHIEVEMENT_TXN_ACHIEVEMENTS_STATUS_CHANGE;

/// The achievement service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gFeslAchievementServiceTxnKinds[14] =
{
    &ACHIEVEMENT_TXN_GET_OWNER_ACHIEVEMENTS,
    &ACHIEVEMENT_TXN_GET_OWNER_ACHIEVEMENTS_BY_GROUP,
    &ACHIEVEMENT_TXN_GET_ACHIEVEMENT_DEFINITIONS,
    &ACHIEVEMENT_TXN_GET_ACHIEVEMENT_DEFINITIONS_BY_GROUP,
    &ACHIEVEMENT_TXN_GET_ACHIEVEMENT_GROUP_DEFINITIONS,
    &ACHIEVEMENT_TXN_GET_ACHIEVEMENT_HISTORIES,
    &ACHIEVEMENT_TXN_GET_ACHIEVEMENT_HISTORIES_BY_GROUP,
    &ACHIEVEMENT_TXN_SET_ACHIEVEMENTS,
    &ACHIEVEMENT_TXN_UNSET_ACHIEVEMENTS,
    &ACHIEVEMENT_TXN_SYNC_ACHIEVEMENTS,
    &ACHIEVEMENT_TXN_EVAL_ACHIEVEMENTS,
    &ACHIEVEMENT_TXN_EVAL_ACHIEVEMENTS_BY_GROUPS,
    &ACHIEVEMENT_TXN_ACHIEVEMENTS_STATUS_CHANGE,
    NULL
};



/// Implementation of the Plasma achievement service: starts the achievement transactions (definitions and
/// group definitions, owner achievements and histories, set, unset, sync and evaluate) on a Transaction.
class AchievementServiceImpl : private AchievementService, private ServiceImpl
{
    friend Service *CreateAchievementService(ServiceHubImpl *shi);
    static bool mInitialized;



    /**
      \brief Creates the achievement service of a service hub and names its transactions (once for all instances).
      \param shi  The service hub.
    */
    // 0x83255E48
    AchievementServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x83255EB8
    void Init() const
    {
        if (!mInitialized)
        {

            ACHIEVEMENT_TXN_GET_OWNER_ACHIEVEMENTS.Init(ACHIEVEMENT_SERVICE_NAME, "GetOwnerAchievements");
            ACHIEVEMENT_TXN_GET_OWNER_ACHIEVEMENTS_BY_GROUP.Init(ACHIEVEMENT_SERVICE_NAME, "GetOwnerAchievementsByGroup");
            ACHIEVEMENT_TXN_GET_ACHIEVEMENT_DEFINITIONS.Init(ACHIEVEMENT_SERVICE_NAME, "GetAchievementDefinitions");

            ACHIEVEMENT_TXN_GET_ACHIEVEMENT_DEFINITIONS_BY_GROUP.Init(ACHIEVEMENT_SERVICE_NAME, "GetAchievementDefinitionsByGroup");

            ACHIEVEMENT_TXN_GET_ACHIEVEMENT_GROUP_DEFINITIONS.Init(ACHIEVEMENT_SERVICE_NAME, "GetAchievementGroupDefinitions");
            ACHIEVEMENT_TXN_GET_ACHIEVEMENT_HISTORIES.Init(ACHIEVEMENT_SERVICE_NAME, "GetAchievementHistories");
            ACHIEVEMENT_TXN_GET_ACHIEVEMENT_HISTORIES_BY_GROUP.Init(ACHIEVEMENT_SERVICE_NAME, "GetAchievementHistoriesByGroup");

            ACHIEVEMENT_TXN_SET_ACHIEVEMENTS.Init(ACHIEVEMENT_SERVICE_NAME, "SetAchievements");
            ACHIEVEMENT_TXN_UNSET_ACHIEVEMENTS.Init(ACHIEVEMENT_SERVICE_NAME, "UnsetAchievements");
            // The server's name of the sync transaction is spelled "Synch".
            ACHIEVEMENT_TXN_SYNC_ACHIEVEMENTS.Init(ACHIEVEMENT_SERVICE_NAME, "SynchAchievements");
            ACHIEVEMENT_TXN_EVAL_ACHIEVEMENTS.Init(ACHIEVEMENT_SERVICE_NAME, "EvalAchievements");
            ACHIEVEMENT_TXN_EVAL_ACHIEVEMENTS_BY_GROUPS.Init(ACHIEVEMENT_SERVICE_NAME, "EvalAchievementsByGroup");
            ACHIEVEMENT_TXN_ACHIEVEMENTS_STATUS_CHANGE.Init(ACHIEVEMENT_SERVICE_NAME, "AchievementStatusChange");
            mInitialized = true;
        }
    }
    // 0x83256140
    void InitTxn(Transaction *ft, const char *txnType) const
    {
        ft->Clear();
        ft->SetKind('achi');
        ft->AddString("TXN", txnType);
    }
    // 0x83256198
    void AddStringArray(Transaction *ft, const char *strings[], unsigned int numStrings, const char *name)
    {
        char arrayLen[64];
        sprintf(arrayLen, "%s.[]", name);

        ft->AddInt(arrayLen, numStrings);

        for (unsigned int i = 0; i < numStrings; ++i)
        {
            char str[64];

            sprintf(str, "%s.%d", name, i);

            ft->AddString(str, strings[i]);
        }
    }
    // 0x83256278
    void AddOwnerArray(Transaction *ft, const Owner *owners, unsigned int numOwners, const char *idName, const char *typeName)
    {
        char arrayLen[64];
        sprintf(arrayLen, "%s.[]", idName);

        ft->AddInt(arrayLen, numOwners);

        for (unsigned int i = 0; i < numOwners; ++i)
        {
            char ownerId[64];
            sprintf(ownerId, "%s.%d", idName, i);
            ft->AddInt64(ownerId, owners[i].GetId());
        }

        if (numOwners > 0) ft->AddInt(typeName, owners[0].GetType());
    }
    // 0x832566B0
    void AddDateRange(Transaction *ft, const FeslDateRange *dateRange, const char *startStr, const char *endStr)
    {
        ft->AddDate(startStr, dateRange->GetStartDate());
        ft->AddDate(endStr, dateRange->GetEndDate());
    }

    // 0x83256870
    void AddSingleOwnerAndStringArray(Transaction *ft, const Owner *owner, const char *names[], unsigned int numNames, const AchievementSourceInfo *sourceInfo)
    {
        if (owner != NULL)
        {
            ft->AddInt("ownerType", owner->GetType());
            ft->AddInt64("ownerId", owner->GetId());
        }

        AddStringArray(ft, names, numNames, "names");

        if (sourceInfo != NULL)
        {
            ft->AddString("sourceType", sourceInfo->sourceType);
            ft->AddInt64("sourceId", sourceInfo->sourceId);
        }

    }

    // 0x832560A0
    virtual void GetOwnerAchievements(Transaction *ft, const Owner *owners, unsigned int numOwners, const char *achievementNames[], unsigned int numNames, int chunkSize)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_GET_OWNER_ACHIEVEMENTS.GetTransactionName());

        AddOwnerArray(ft, owners, numOwners, "ownerIds", "ownerType");
        AddStringArray(ft, achievementNames, numNames, "names");
        ft->AddChunkSize(chunkSize);

    }

    // 0x832563B8
    virtual void GetOwnerAchievementsByGroup(Transaction *ft, const Owner *owners, unsigned int numOwners, const char *groupNames[], unsigned int numNames, int chunkSize)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_GET_OWNER_ACHIEVEMENTS_BY_GROUP.GetTransactionName());

        AddOwnerArray(ft, owners, numOwners, "ownerIds", "ownerType");
        AddStringArray(ft, groupNames, numNames, "names");
        ft->AddChunkSize(chunkSize);
    }
    // 0x83256458
    virtual void GetAchievementDefinitions(Transaction *ft, const char *achievementNames[], unsigned int numNames, int chunkSize)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_GET_ACHIEVEMENT_DEFINITIONS.GetTransactionName());

        AddStringArray(ft, achievementNames, numNames, "names");
        ft->AddChunkSize(chunkSize);
    }

    // 0x832564D0
    virtual void GetAchievementDefinitionsByGroup(Transaction *ft, const char *groupNames[], unsigned int numNames, int chunkSize)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_GET_ACHIEVEMENT_DEFINITIONS_BY_GROUP.GetTransactionName());

        AddStringArray(ft, groupNames, numNames, "names");
        ft->AddChunkSize(chunkSize);
    }

    // 0x83256548
    virtual void GetAchievementGroupDefinitions(Transaction *ft, const char *groupNames[], unsigned int numNames, int chunkSize)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_GET_ACHIEVEMENT_GROUP_DEFINITIONS.GetTransactionName());

        AddStringArray(ft, groupNames, numNames, "names");
        ft->AddChunkSize(chunkSize);
    }

    // 0x832565C0
    virtual void GetAchievementHistories(Transaction *ft, const Owner *owner, const char *achievementNames[], unsigned int numNames, FeslDateRange *dateRange, int chunkSize)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_GET_ACHIEVEMENT_HISTORIES.GetTransactionName());

        if (owner != NULL)
        {
            ft->AddInt("ownerType", owner->GetType());
            ft->AddInt64("ownerId", owner->GetId());
        }

        AddStringArray(ft, achievementNames, numNames, "names");
        if (dateRange != NULL) AddDateRange(ft, dateRange, "startdate", "enddate");
        ft->AddChunkSize(chunkSize);


    }

    // 0x83256710
    virtual void GetAchievementHistoriesByGroup(Transaction *ft, const Owner *owner, const char *groupNames[], unsigned int numNames, FeslDateRange *dateRange, int chunkSize)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_GET_ACHIEVEMENT_HISTORIES_BY_GROUP.GetTransactionName());

        if (owner != NULL)
        {
            ft->AddInt("ownerType", owner->GetType());
            ft->AddInt64("ownerId", owner->GetId());
        }

        AddStringArray(ft, groupNames, numNames, "names");
        if (dateRange != NULL) AddDateRange(ft, dateRange, "startdate", "enddate");
        ft->AddChunkSize(chunkSize);
    }

    // 0x83256800
    virtual void SetAchievements(Transaction *ft, const Owner *owner, const char *grantNames[], unsigned int numNames, const AchievementSourceInfo *sourceInfo)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_SET_ACHIEVEMENTS.GetTransactionName());
        AddSingleOwnerAndStringArray(ft, owner, grantNames, numNames, sourceInfo);
    }

    // 0x83256940
    virtual void UnsetAchievements(Transaction *ft, const Owner *owner, const char *removeNames[], unsigned int numNames, const AchievementSourceInfo *sourceInfo)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_UNSET_ACHIEVEMENTS.GetTransactionName());
        AddSingleOwnerAndStringArray(ft, owner, removeNames, numNames, sourceInfo);
    }
    // 0x832569B0
    virtual void SyncAchievements(Transaction *ft, const Owner *owner, const char *syncNames[], unsigned int numNames)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_SYNC_ACHIEVEMENTS.GetTransactionName());
        AddSingleOwnerAndStringArray(ft, owner, syncNames, numNames, NULL);

    }
    // 0x83256A18
    virtual void EvalAchievements(Transaction *ft, const Owner *owner, const char *achievementNames[], unsigned int numNames)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_EVAL_ACHIEVEMENTS.GetTransactionName());
        AddSingleOwnerAndStringArray(ft, owner, achievementNames, numNames, NULL);
    }
    // 0x83256A80
    virtual void EvalAchievementsByGroup(Transaction *ft, const Owner *owner, const char *groupNames[], unsigned int numNames)
    {
        InitTxn(ft, ACHIEVEMENT_TXN_EVAL_ACHIEVEMENTS_BY_GROUPS.GetTransactionName());
        AddSingleOwnerAndStringArray(ft, owner, groupNames, numNames, NULL);
    }
    // 0x83256AE8
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }
    // 0x83256B30
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind **ftkpp = gFeslAchievementServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }
};

bool AchievementServiceImpl::mInitialized;



/**
  \brief Creates the achievement service of a service hub.
  \param shi  The service hub.
  \return     The service, converted through AchievementService (ServiceImpl is a Service too).
*/
// 0x8321ABE0
Service *CreateAchievementService(ServiceHubImpl *shi)
{
    return static_cast<AchievementService *>(new AchievementServiceImpl(shi));
}

// 0x8321AC50
AchievementService::~AchievementService()
{
}
// 0x8321AC88
AchievementSourceInfo::AchievementSourceInfo(const char *type, __int64 id)
{
    Utilities::StringCopy(sourceType, sizeof(sourceType), type);
    sourceId = id;
}
// 0x8321ACD8
AchievementSourceInfo::AchievementSourceInfo()
{
    Utilities::StringCopy(sourceType, sizeof(sourceType), ACHIEVEMENT_SOURCE_NULL);
    sourceId = 0;
}
// 0x8321AD28
GetOwnerAchievementsItem::GetOwnerAchievementsItem()
{
    mName[0] = '\0';
    mNumTimesAwarded = 0;
}
// 0x8321AD88
AchievementGetOwnerAchievementsResult::AchievementGetOwnerAchievementsResult(Transaction *ft)
{
    mTransaction = ft;
    mIndex = 0;
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
}
// 0x8321ADF0
bool AchievementGetOwnerAchievementsResult::GetNextItem(GetOwnerAchievementsItem *item)
{
    char fname[64];


    sprintf(fname, "achievements.%d.ownerId", mIndex);
    __int64 id = mTransaction->GetInt64(fname, -1);
    if (id == -1)
        return false;

    item->mOwner.SetId(id);
    // The owners of achievements are users.
    item->mOwner.SetType(kOwnerTypeUser);

    sprintf(fname, "achievements.%d.count", mIndex);
    item->mNumTimesAwarded = mTransaction->GetInt(fname, 0);

    sprintf(fname, "achievements.%d.name", mIndex);
    mTransaction->GetString(fname, item->mName, sizeof(item->mName));

    char dateBuffer[32];
    dateBuffer[0] = '\0';

    sprintf(fname, "achievements.%d.date", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    item->mMostRecentTimeAwarded.SetDate(dateBuffer);

    ++mIndex;

    return true;

}
// 0x8321AF88
GetOwnerAchievementsByGroupItem::GetOwnerAchievementsByGroupItem()
{
    mGroupName[0] = '\0';
}
// 0x8321AFC8
AchievementGetOwnerAchievementsByGroupResult::AchievementGetOwnerAchievementsByGroupResult(Transaction *ft)
{
    mTransaction = ft;
    mIndex = 0;
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
}
// 0x8321B030
bool AchievementGetOwnerAchievementsByGroupResult::GetNextItem(GetOwnerAchievementsByGroupItem *item)
{
    char fname[64];


    sprintf(fname, "achievements.%d.ownerId", mIndex);
    __int64 id = mTransaction->GetInt64(fname, -1);
    if (id == -1)
        return false;

    item->mOwner.SetId(id);
    // The owners of achievements are users.
    item->mOwner.SetType(kOwnerTypeUser);

    sprintf(fname, "achievements.%d.count", mIndex);
    item->mNumTimesAwarded = mTransaction->GetInt(fname, 0);

    sprintf(fname, "achievements.%d.name", mIndex);
    mTransaction->GetString(fname, item->mName, sizeof(item->mName));

    sprintf(fname, "achievements.%d.groupName", mIndex);
    mTransaction->GetString(fname, item->mGroupName, sizeof(item->mGroupName));

    char dateBuffer[32];
    dateBuffer[0] = '\0';

    sprintf(fname, "achievements.%d.date", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    item->mMostRecentTimeAwarded.SetDate(dateBuffer);

    ++mIndex;

    return true;

}
// 0x8321B200
GetAchievementDefinitionsItem::GetAchievementDefinitionsItem()
{
    mGroupName[0] = '\0';
    mOrdinalPosition = -1;
    mAchievementName[0] = '\0';
}

// 0x8321B260
GetAchievementDefinitionsByGroupItem::GetAchievementDefinitionsByGroupItem()
{
    mGroupName[0] = '\0';
    mOrdinalPosition = -1;
    mAchievementName[0] = '\0';
}

// 0x8321B2B8
AchievementGetAchievementDefinitionsResult::AchievementGetAchievementDefinitionsResult(Transaction *ft)
{
    mTransaction = ft;
    mIndex = 0;
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
}
// 0x8321B320
AchievementGetAchievementDefinitionsByGroupResult::AchievementGetAchievementDefinitionsByGroupResult(Transaction *ft)
{
    mTransaction = ft;
    mIndex = 0;
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);

}
// 0x8321B388
bool AchievementGetAchievementDefinitionsResult::GetNextItem(GetAchievementDefinitionsItem *item)
{
    char fname[64];

    sprintf(fname, "achiDefs.%d.name", mIndex);
    bool exists = mTransaction->GetString(fname, item->mAchievementName, sizeof(item->mAchievementName));
    if (!exists)
        return false;

    sprintf(fname, "achiDefs.%d.groupName", mIndex);
    mTransaction->GetString(fname, item->mGroupName, sizeof(item->mGroupName));

    sprintf(fname, "achiDefs.%d.pos", mIndex);
    item->mOrdinalPosition = mTransaction->GetInt(fname, -1);


    sprintf(fname, "achiDefs.%d.attribs.{", mIndex);
    item->mAttributeMap.Set(mTransaction, fname, "}");

    ++mIndex;
    return true;
}
// 0x8321B4E8
bool AchievementGetAchievementDefinitionsByGroupResult::GetNextItem(GetAchievementDefinitionsByGroupItem *item)
{
    char fname[64];

    sprintf(fname, "achiDefs.%d.name", mIndex);
    bool exists = mTransaction->GetString(fname, item->mAchievementName, sizeof(item->mAchievementName));
    if (!exists)
        return false;

    sprintf(fname, "achiDefs.%d.groupName", mIndex);
    mTransaction->GetString(fname, item->mGroupName, sizeof(item->mGroupName));

    sprintf(fname, "achiDefs.%d.pos", mIndex);
    item->mOrdinalPosition = mTransaction->GetInt(fname, -1);


    sprintf(fname, "achiDefs.%d.attribs.{", mIndex);
    item->mAttributeMap.Set(mTransaction, fname, "}");

    ++mIndex;
    return true;
}
// 0x8321B648
GetAchievementGroupDefinitionsItem::GetAchievementGroupDefinitionsItem()
{
    mGroupName[0] = '\0';
}
// 0x8321B690
AchievementGetAchievementGroupDefinitionsResult::AchievementGetAchievementGroupDefinitionsResult(Transaction *ft)
{
    mTransaction = ft;
    mIndex = 0;
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
}

// 0x8321B6F8
bool AchievementGetAchievementGroupDefinitionsResult::GetNextItem(GetAchievementGroupDefinitionsItem *item)
{
    char fname[64];

    sprintf(fname, "achiGrpDefs.%d.name", mIndex);
    bool exists = mTransaction->GetString(fname, item->mGroupName, sizeof(item->mGroupName));
    if (!exists)
        return false;

    sprintf(fname, "achiGrpDefs.%d.attribs.{", mIndex);
    item->mAttributeMap.Set(mTransaction, fname, "}");

    ++mIndex;
    return true;
}

// 0x8321B7F0
AchievementSetAchievementResult::AchievementSetAchievementResult(Transaction *ft)
{
    mTransaction = ft;
    mIndex = 0;
}
// 0x8321B838
bool AchievementSetAchievementResult::GetNextItem(SetAchievementItem *item)
{
    char fname[64];


    sprintf(fname, "achievements.%d.ownerId", mIndex);
    __int64 id = mTransaction->GetInt64(fname, -1);
    if (id == -1)
        return false;

    item->mOwner.SetId(id);
    // The owners of achievements are users.
    item->mOwner.SetType(kOwnerTypeUser);

    sprintf(fname, "achievements.%d.count", mIndex);
    item->mNumTimesAwarded = mTransaction->GetInt(fname, 0);

    sprintf(fname, "achievements.%d.name", mIndex);
    mTransaction->GetString(fname, item->mName, sizeof(item->mName));

    char dateBuffer[32];
    dateBuffer[0] = '\0';

    sprintf(fname, "achievements.%d.date", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    item->mMostRecentTimeAwarded.SetDate(dateBuffer);

    ++mIndex;

    return true;
}
// 0x8321B9D0
AchievementUnsetAchievementResult::AchievementUnsetAchievementResult(Transaction *ft)
{
    mTransaction = ft;
    mIndex = 0;
}
// 0x8321BA18
bool AchievementUnsetAchievementResult::GetNextItem(UnsetAchievementItem *item)
{
    char fname[64];


    sprintf(fname, "achievements.%d.ownerId", mIndex);
    __int64 id = mTransaction->GetInt64(fname, -1);
    if (id == -1)
        return false;

    item->mOwner.SetId(id);
    // The owners of achievements are users.
    item->mOwner.SetType(kOwnerTypeUser);

    sprintf(fname, "achievements.%d.count", mIndex);
    item->mNumTimesAwarded = mTransaction->GetInt(fname, 0);

    sprintf(fname, "achievements.%d.name", mIndex);
    mTransaction->GetString(fname, item->mName, sizeof(item->mName));

    char dateBuffer[32];
    dateBuffer[0] = '\0';

    sprintf(fname, "achievements.%d.date", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    item->mMostRecentTimeAwarded.SetDate(dateBuffer);

    ++mIndex;

    return true;
}
// 0x8321BBB0
GetAchievementHistoriesItem::GetAchievementHistoriesItem()
{
    mAchievementName[0] = '\0';
    mGroupName[0] = '\0';
    mType = ACHIEVEMENT_HISTORY_EVENT_NULL;
}
// 0x8321BC30
AchievementGetAchievementHistoriesResult::AchievementGetAchievementHistoriesResult(Transaction *ft)
{
    mTransaction = ft;
    mIndex = 0;
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
}
// 0x8321BC98
bool AchievementGetAchievementHistoriesResult::GetNextItem(GetAchievementHistoriesItem *item)
{
    char fname[64];

    sprintf(fname, "histories.%d.name", mIndex);
    bool exists = mTransaction->GetString(fname, item->mAchievementName, sizeof(item->mAchievementName));
    if (!exists)
        return false;

    sprintf(fname, "histories.%d.groupName", mIndex);
    mTransaction->GetString(fname, item->mGroupName, sizeof(item->mGroupName));

    char dateBuffer[32];
    dateBuffer[0] = '\0';

    sprintf(fname, "histories.%d.date", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    item->mDateTime.SetDate(dateBuffer);

    sprintf(fname, "histories.%d.expireDate", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    item->mExpireDateTime.SetDate(dateBuffer);

    sprintf(fname, "histories.%d.sourceType", mIndex);
    mTransaction->GetString(fname, item->mSourceInfo.sourceType, sizeof(item->mSourceInfo.sourceType));

    sprintf(fname, "histories.%d.sourceId", mIndex);
    item->mSourceInfo.sourceId = mTransaction->GetInt64(fname, -1);

    sprintf(fname, "histories.%d.ownerType", mIndex);
    item->mOwner.SetType(mTransaction->GetInt(fname, 0));

    sprintf(fname, "histories.%d.ownerId", mIndex);
    item->mOwner.SetId(mTransaction->GetInt64(fname, -1));

    sprintf(fname, "histories.%d.typeId", mIndex);
    item->mType = (HistoryEventType)mTransaction->GetInt(fname, 0);

    ++mIndex;
    return true;

}
// 0x8321BF48
AchievementGetAchievementHistoriesByGroupResult::AchievementGetAchievementHistoriesByGroupResult(Transaction *ft)
{
    mTransaction = ft;
    mIndex = 0;
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
}
// 0x8321BFB0
bool AchievementGetAchievementHistoriesByGroupResult::GetNextItem(GetAchievementHistoriesByGroupItem *item)
{
    char fname[64];

    sprintf(fname, "histories.%d.name", mIndex);
    bool exists = mTransaction->GetString(fname, item->mAchievementName, sizeof(item->mAchievementName));
    if (!exists)
        return false;

    sprintf(fname, "histories.%d.groupName", mIndex);
    mTransaction->GetString(fname, item->mGroupName, sizeof(item->mGroupName));

    char dateBuffer[32];
    dateBuffer[0] = '\0';

    sprintf(fname, "histories.%d.date", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    item->mDateTime.SetDate(dateBuffer);

    sprintf(fname, "histories.%d.expireDate", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    item->mExpireDateTime.SetDate(dateBuffer);

    sprintf(fname, "histories.%d.sourceType", mIndex);
    mTransaction->GetString(fname, item->mSourceInfo.sourceType, sizeof(item->mSourceInfo.sourceType));

    sprintf(fname, "histories.%d.sourceId", mIndex);
    item->mSourceInfo.sourceId = mTransaction->GetInt64(fname, -1);

    sprintf(fname, "histories.%d.ownerType", mIndex);
    item->mOwner.SetType(mTransaction->GetInt(fname, 0));

    sprintf(fname, "histories.%d.ownerId", mIndex);
    item->mOwner.SetId(mTransaction->GetInt64(fname, -1));
    // Unlike GetAchievementHistoriesResult, typeId is not read: mType stays as it was.
    ++mIndex;
    return true;
}
// 0x8321C228
AchievementStatusChangeResultItem::AchievementStatusChangeResultItem()
{
    mAchievementName[0] = '\0';
    mType = ACHIEVEMENT_HISTORY_EVENT_NULL;
}
// 0x8321C278
AchievementStatusChangeResult::AchievementStatusChangeResult(Transaction *ft)
{
    mTransaction = ft;
    mIndex = 0;
}
// 0x8321C2C0
bool AchievementStatusChangeResult::GetNextItem(AchievementStatusChangeResultItem *item)
{
    char fname[64];

    sprintf(fname, "changes.%d.name", mIndex);
    bool exists = mTransaction->GetString(fname, item->mAchievementName, sizeof(item->mAchievementName));
    if (!exists)
        return false;

    sprintf(fname, "changes.%d.typeId", mIndex);
    item->mType = (HistoryEventType)mTransaction->GetInt(fname, 0);

    char dateBuffer[32];
    dateBuffer[0] = '\0';

    sprintf(fname, "changes.%d.date", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    item->mMostRecentTimeAwarded.SetDate(dateBuffer);

    ++mIndex;
    return true;
}
// 0x8321C410
bool AchievementValidationErrorResponse::GetNextFieldValidationError(char *achievementName, unsigned int size, int &errorCode)
{
    const int MAX_LOOKUP_NAME_LEN = 64;
    const int DEFAULT_VALUE = -1;


    char lookUpName[MAX_LOOKUP_NAME_LEN];

    sprintf(lookUpName, "exceptions.%d.name", mIndex);
    if (mTransaction->GetString(lookUpName, achievementName, size))
    {

        sprintf(lookUpName, "exceptions.%d.errorCode", mIndex);
        errorCode = mTransaction->GetInt(lookUpName, DEFAULT_VALUE);

        ++mIndex;
        return true;
    }

    // The last error was read: start over the next time.

    mIndex = 0;
    return false;

}

} // namespace Fesl
