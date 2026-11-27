// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementService: the achievement service interface, and the result items and result readers of
/// its requests.

#ifndef FESL_INTERNAL_ACHIEVEMENTSERVICE_H
#define FESL_INTERNAL_ACHIEVEMENTSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attributemapimpl.h"
#include "fesl/achievementtypes.h"
#include "fesl/owner.h"
#include "theaterservice.h"

namespace Fesl {

class AttributeMap;
class FeslDateRange;
class ServiceHubImpl;
class Transaction;
class TransactionKind;

/// Where an achievement change comes from: a source type string (32 characters) and a source id.
struct AchievementSourceInfo
{
    char sourceType[32];
    __int64 sourceId;

    AchievementSourceInfo(const char *type, __int64 id);

    AchievementSourceInfo();
};

/// Interface of the achievement service (AchievementServiceImpl): each request is sent as a transaction
/// to read owners' achievements, achievement and group definitions and award histories, or to set,
/// unset, sync or evaluate achievements.
class AchievementService : public Service
{
public:
    virtual ~AchievementService();

    virtual void GetOwnerAchievements(Transaction *ft, const Owner *owners, unsigned int numOwners, const char **achievementNames, unsigned int numNames, int chunkSize) = 0;

    virtual void GetOwnerAchievementsByGroup(Transaction *ft, const Owner *owners, unsigned int numOwners, const char **groupNames, unsigned int numNames, int chunkSize) = 0;

    virtual void GetAchievementDefinitions(Transaction *ft, const char **achievementNames, unsigned int numNames, int chunkSize) = 0;

    virtual void GetAchievementDefinitionsByGroup(Transaction *ft, const char **groupNames, unsigned int numNames, int chunkSize) = 0;

    virtual void GetAchievementGroupDefinitions(Transaction *ft, const char **groupNames, unsigned int numNames, int chunkSize) = 0;

    virtual void GetAchievementHistories(Transaction *ft, const Owner *owner, const char **achievementNames, unsigned int numNames, FeslDateRange *dateRange, int chunkSize) = 0;

    virtual void GetAchievementHistoriesByGroup(Transaction *ft, const Owner *owner, const char **groupNames, unsigned int numNames, FeslDateRange *dateRange, int chunkSize) = 0;

    virtual void SetAchievements(Transaction *ft, const Owner *owner, const char **grantNames, unsigned int numNames, const AchievementSourceInfo *sourceInfo) = 0;

    virtual void UnsetAchievements(Transaction *ft, const Owner *owner, const char **removeNames, unsigned int numNames, const AchievementSourceInfo *sourceInfo) = 0;

    virtual void SyncAchievements(Transaction *ft, const Owner *owner, const char **syncNames, unsigned int numNames) = 0;

    virtual void EvalAchievements(Transaction *ft, const Owner *owner, const char **achievementNames, unsigned int numNames) = 0;

    virtual void EvalAchievementsByGroup(Transaction *ft, const Owner *owner, const char **groupNames, unsigned int numNames) = 0;
};

/// An achievement whose status changed: its name, the history event type and the time it was last awarded.
class AchievementStatusChangeResultItem
{
    friend class AchievementStatusChangeResult;

    char mAchievementName[32];
    HistoryEventType mType;
    FeslDateTime mMostRecentTimeAwarded;

public:
    AchievementStatusChangeResultItem();

    // 0x832F4278
    const char *GetAchievementName() const
    {
        return mAchievementName;
    }

    // 0x832F42A8
    HistoryEventType GetEventHistoryType() const
    {
        return mType;
    }

    // 0x832F42D8
    const FeslDateTime *GetMostRecentTimeAwarded() const
    {
        return &mMostRecentTimeAwarded;
    }
};

/// Reads the field validation errors of an achievement response transaction one at a time
/// (GetNextFieldValidationError, from the error at mIndex; Reset starts over).
class AchievementValidationErrorResponse
{
    Transaction *mTransaction;
    int mIndex;

public:
    // 0x832F1FE8
    AchievementValidationErrorResponse(Transaction *ft)
    {
        mIndex = 0;
        mTransaction = ft;
    }

    void Reset();

    bool GetNextFieldValidationError(char *achievementName, unsigned int size, int &errorCode);
};

/// One achievement definition of a GetAchievementDefinitions(ByGroup) response: group, position in the
/// group, name and the definition's attributes.
class GetAchievementDefinitionsItem
{
    friend class AchievementGetAchievementDefinitionsResult;

protected:
    char mGroupName[32];
    int mOrdinalPosition;
    char mAchievementName[32];
    TransactionAttributeMap mAttributeMap;

public:
    GetAchievementDefinitionsItem();

    // 0x832F3B68
    const char *GetAchievementName() const
    {
        return mAchievementName;
    }

    // 0x832F3B98
    const char *GetAchievementGroupName() const
    {
        return mGroupName;
    }

    // 0x832F3BC8
    const AttributeMap *GetAchievementDefinitionAttributeMap() const
    {
        return &mAttributeMap;
    }

    // 0x832F3BF8
    int GetOrdinalPosition() const
    {
        return mOrdinalPosition;
    }
};

/// One achievement group definition of a GetAchievementGroupDefinitions response: name and attributes.
class GetAchievementGroupDefinitionsItem
{
    friend class AchievementGetAchievementGroupDefinitionsResult;

    char mGroupName[32];
    TransactionAttributeMap mAttributeMap;

public:
    GetAchievementGroupDefinitionsItem();

    // 0x832F3AA8
    const char *GetAchievementGroupName() const
    {
        return mGroupName;
    }

    // 0x832F3AD8
    const AttributeMap *GetAchievementGroupAttributeMap() const
    {
        return &mAttributeMap;
    }
};

/// One award history event of a GetAchievementHistories response: owner, achievement and group, event and
/// expiry times, event type and the source that granted it.
class GetAchievementHistoriesItem
{
    friend class AchievementGetAchievementHistoriesResult;

protected:
    Owner mOwner;
    char mAchievementName[32];
    char mGroupName[32];
    FeslDateTime mDateTime;
    FeslDateTime mExpireDateTime;
    HistoryEventType mType;
    AchievementSourceInfo mSourceInfo;

public:
    GetAchievementHistoriesItem();

    // 0x832F2E78
    const Owner *GetOwner() const
    {
        return &mOwner;
    }

    // 0x832F24E0
    const char *GetAchievementName() const
    {
        return mAchievementName;
    }

    // 0x832F2EA8
    const FeslDateTime *GetEventDateAndTime() const
    {
        return &mDateTime;
    }

    // 0x832F2ED8
    const FeslDateTime *GetExpireDateAndTime() const
    {
        return &mExpireDateTime;
    }

    // 0x832F2F08
    const char *GetAchievementGroupName() const
    {
        return mGroupName;
    }

    // 0x832F2F38
    HistoryEventType GetEventHistoryType() const
    {
        return mType;
    }

    const AchievementSourceInfo *GetSourceInfo() const;
};

/// One award history event of a GetAchievementHistoriesByGroup response.
class GetAchievementHistoriesByGroupItem : public GetAchievementHistoriesItem
{
    friend class AchievementGetAchievementHistoriesByGroupResult;

public:
    // 0x832F2510
    GetAchievementHistoriesByGroupItem()
    {
    }
};

/// One owned achievement of a GetOwnerAchievements response: name, owner, times awarded and the time it was
/// last awarded; also the result item of SetAchievements and UnsetAchievements.
class GetOwnerAchievementsItem
{
    friend class AchievementGetOwnerAchievementsResult;

protected:
    char mName[32];
    Owner mOwner;
    int mNumTimesAwarded;
    FeslDateTime mMostRecentTimeAwarded;

public:
    GetOwnerAchievementsItem();

    // 0x832F3CB0
    const char *GetAchievementName() const
    {
        return mName;
    }

    // 0x832F3F00
    const Owner *GetOwner() const
    {
        return &mOwner;
    }

    // 0x832F3CE0
    int GetNumTimesAwarded() const
    {
        return mNumTimesAwarded;
    }

    // 0x832F1F80
    const FeslDateTime *GetMostRecentTimeAwarded() const
    {
        return &mMostRecentTimeAwarded;
    }
};

/// One owned achievement of a GetOwnerAchievementsByGroup response, with its group.
class GetOwnerAchievementsByGroupItem : public GetOwnerAchievementsItem
{
    friend class AchievementGetOwnerAchievementsByGroupResult;

    char mGroupName[32];

public:
    GetOwnerAchievementsByGroupItem();

    // 0x832F3F30
    const char *GetAchievementGroupName() const
    {
        return mGroupName;
    }
};

/// One result item of a SetAchievements response.
class SetAchievementItem : public GetOwnerAchievementsItem
{
    friend class AchievementSetAchievementResult;

public:
    // 0x832F1FB0
    SetAchievementItem()
    {
    }
};

/// One result item of an UnsetAchievements response.
class UnsetAchievementItem : public GetOwnerAchievementsItem
{
    friend class AchievementUnsetAchievementResult;

public:
    // 0x832F4218
    UnsetAchievementItem()
    {
    }
};

/// Item of the by-group achievement definitions result (a GetAchievementDefinitionsItem).
class GetAchievementDefinitionsByGroupItem : public GetAchievementDefinitionsItem
{
    friend class AchievementGetAchievementDefinitionsByGroupResult;

public:
    GetAchievementDefinitionsByGroupItem();
};

/// Readers for the results of the achievement transactions (definitions, group definitions, histories and
/// owner achievements, each also by group, plus set, unset and status change): GetNextItem copies the next
/// item out of the transaction, Reset starts again, ThereAreMoreChunks tells whether another chunk can be
/// requested.
class AchievementGetAchievementDefinitionsByGroupResult
{
    Transaction *mTransaction;
    int mIndex;
    bool mNextChunk;

public:
    AchievementGetAchievementDefinitionsByGroupResult(Transaction *ft);

    void Reset();

    bool ThereAreMoreChunks() const;

    bool GetNextItem(GetAchievementDefinitionsByGroupItem *item);
};

class AchievementGetAchievementDefinitionsResult
{
    Transaction *mTransaction;
    int mIndex;
    bool mNextChunk;

public:
    AchievementGetAchievementDefinitionsResult(Transaction *ft);

    void Reset();

    bool ThereAreMoreChunks() const;

    bool GetNextItem(GetAchievementDefinitionsItem *item);
};

class AchievementGetAchievementGroupDefinitionsResult
{
    Transaction *mTransaction;
    int mIndex;
    bool mNextChunk;

public:
    AchievementGetAchievementGroupDefinitionsResult(Transaction *ft);

    void Reset();

    bool ThereAreMoreChunks() const;

    bool GetNextItem(GetAchievementGroupDefinitionsItem *item);
};

class AchievementGetAchievementHistoriesByGroupResult
{
    Transaction *mTransaction;
    int mIndex;
    bool mNextChunk;

public:
    AchievementGetAchievementHistoriesByGroupResult(Transaction *ft);

    void Reset();

    bool ThereAreMoreChunks() const;

    bool GetNextItem(GetAchievementHistoriesByGroupItem *item);
};

class AchievementGetAchievementHistoriesResult
{
    Transaction *mTransaction;
    int mIndex;
    bool mNextChunk;

public:
    AchievementGetAchievementHistoriesResult(Transaction *ft);

    void Reset();

    bool ThereAreMoreChunks() const;

    bool GetNextItem(GetAchievementHistoriesItem *item);
};

class AchievementGetOwnerAchievementsByGroupResult
{
    Transaction *mTransaction;
    int mIndex;
    bool mNextChunk;

public:
    AchievementGetOwnerAchievementsByGroupResult(Transaction *ft);

    void Reset();

    bool ThereAreMoreChunks() const;

    bool GetNextItem(GetOwnerAchievementsByGroupItem *item);
};

class AchievementGetOwnerAchievementsResult
{
    Transaction *mTransaction;
    int mIndex;
    bool mNextChunk;

public:
    AchievementGetOwnerAchievementsResult(Transaction *ft);

    void Reset();

    bool ThereAreMoreChunks() const;

    bool GetNextItem(GetOwnerAchievementsItem *item);
};

class AchievementSetAchievementResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    AchievementSetAchievementResult(Transaction *ft);

    void Reset();

    bool GetNextItem(SetAchievementItem *item);
};

class AchievementStatusChangeResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    AchievementStatusChangeResult(Transaction *ft);

    void Reset();

    bool GetNextItem(AchievementStatusChangeResultItem *item);
};

class AchievementUnsetAchievementResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    AchievementUnsetAchievementResult(Transaction *ft);

    void Reset();

    bool GetNextItem(UnsetAchievementItem *item);
};

Service *CreateAchievementService(ServiceHubImpl *shi);

// The source types of AchievementSourceInfo (defined in achievementservice.cpp).
extern const char *ACHIEVEMENT_SOURCE_GAME;
extern const char *ACHIEVEMENT_SOURCE_GAME_SUMMARY;

// The kinds of the achievement transactions (defined in achievementservice.cpp).
extern TransactionKind ACHIEVEMENT_TXN_GET_OWNER_ACHIEVEMENTS;
extern TransactionKind ACHIEVEMENT_TXN_GET_OWNER_ACHIEVEMENTS_BY_GROUP;
extern TransactionKind ACHIEVEMENT_TXN_GET_ACHIEVEMENT_DEFINITIONS;
extern TransactionKind ACHIEVEMENT_TXN_GET_ACHIEVEMENT_DEFINITIONS_BY_GROUP;
extern TransactionKind ACHIEVEMENT_TXN_GET_ACHIEVEMENT_GROUP_DEFINITIONS;
extern TransactionKind ACHIEVEMENT_TXN_GET_ACHIEVEMENT_HISTORIES;
extern TransactionKind ACHIEVEMENT_TXN_GET_ACHIEVEMENT_HISTORIES_BY_GROUP;
extern TransactionKind ACHIEVEMENT_TXN_SET_ACHIEVEMENTS;
extern TransactionKind ACHIEVEMENT_TXN_UNSET_ACHIEVEMENTS;
extern TransactionKind ACHIEVEMENT_TXN_SYNC_ACHIEVEMENTS;
extern TransactionKind ACHIEVEMENT_TXN_EVAL_ACHIEVEMENTS;
extern TransactionKind ACHIEVEMENT_TXN_EVAL_ACHIEVEMENTS_BY_GROUPS;
extern TransactionKind ACHIEVEMENT_TXN_ACHIEVEMENTS_STATUS_CHANGE;

} // namespace Fesl

#endif // FESL_INTERNAL_ACHIEVEMENTSERVICE_H
