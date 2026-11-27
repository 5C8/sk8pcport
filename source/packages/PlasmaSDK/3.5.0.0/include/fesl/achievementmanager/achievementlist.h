// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The achievement history events (award and level) of the achievement manager's lists, and the default
/// compare functions the lists sort awards, award groups, level sequences and history events with.

#ifndef FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTLIST_H
#define FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTLIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/achievementtypes.h"
#include "fesl/date.h"
#include "fesl/owner.h"

namespace Fesl {

class AchievementAward;
class AchievementAwardGroup;
class AchievementLevelSequence;
class GetAchievementHistoriesItem;

/// One entry of an award history: the owner, when the award was granted, updated, removed or expired
/// (and when it expires), the kind of event and the award's group and id.
class AwardHistoryEvent
{
    Owner mOwner;
    FeslDateTime mDateTime;
    FeslDateTime mExpiredDateTime;
    HistoryEventType mType;
    char mGroupId[32];
    char mAwardId[32];

public:
    AwardHistoryEvent(GetAchievementHistoriesItem *item);

    const Owner *GetOwner() const;

    const char *GetAwardId() const;

    // 0x832F2F68
    const FeslDateTime *GetEventDateAndTime() const
    {
        return &mDateTime;
    }

    const char *GetGroupId() const;

    HistoryEventType GetEventHistoryType() const;

    const FeslDateTime *GetExpireDateAndTime() const;
};

/// One entry of a level history: the owner, the time and kind of the event, and the level sequence id
/// and level name.
class LevelHistoryEvent
{
    Owner mOwner;
    FeslDateTime mDateTime;
    HistoryEventType mType;
    char mSequenceId[32];
    char mName[32];

public:
    LevelHistoryEvent(GetAchievementHistoriesItem *item);

    const Owner *GetOwner() const;

    // 0x832F3040
    const FeslDateTime *GetEventDateAndTime() const
    {
        return &mDateTime;
    }

    const char *GetSequenceId() const;

    HistoryEventType GetEventHistoryType() const;

    int GetLevel() const;
};

int AchievementAwardDefaultCompare(const AchievementAward *lh, const AchievementAward *rh);

int AchievementAwardGroupDefaultCompare(const AchievementAwardGroup *lhs, const AchievementAwardGroup *rhs);

int AchievementLevelSequenceDefaultCompare(const AchievementLevelSequence *lhs, const AchievementLevelSequence *rhs);

int AwardHistoryDefaultCompare(const AwardHistoryEvent *lhs, const AwardHistoryEvent *rhs);

int LevelHistoryDefaultCompare(const LevelHistoryEvent *lhs, const LevelHistoryEvent *rhs);

/// The level sequences (by id or index, sortable). plasma50: moved here from the generator's achievementmanager
/// unit header (its destructor is in source/achievementmanager/achievementlist.cpp).
class AchievementLevelSequenceList
{
public:
    virtual ~AchievementLevelSequenceList();

    virtual int GetCount() const = 0;

    virtual AchievementLevelSequence *GetById(const char *) = 0;

    virtual AchievementLevelSequence *GetByIndex(int) = 0;

    virtual void Sort(int (*)(const AchievementLevelSequence *, const AchievementLevelSequence *)) = 0;
};

} // namespace Fesl

namespace Fesl {

class AchievementAward;
class AwardHistoryEvent;
class LevelHistoryEvent;

/// The award groups (by id or index, sortable).
class AchievementAwardGroupList
{
public:
    virtual ~AchievementAwardGroupList();

    virtual int GetCount() const = 0;

    virtual AchievementAwardGroup *GetById(const char *) = 0;

    virtual AchievementAwardGroup *GetByIndex(int) = 0;

    virtual void Sort(int (*)(const AchievementAwardGroup *, const AchievementAwardGroup *)) = 0;
};

/// The awards of a group (by id or index, sortable).
class AchievementAwardList
{
public:
    virtual ~AchievementAwardList();

    virtual int GetCount() const = 0;

    virtual AchievementAward *GetById(const char *) = 0;

    virtual AchievementAward *GetByIndex(int) = 0;

    virtual void Sort(int (*)(const AchievementAward *, const AchievementAward *)) = 0;
};

/// The award history events (by index, sortable).
class AwardHistoryList
{
public:
    virtual ~AwardHistoryList();

    virtual int GetCount() const = 0;

    virtual const AwardHistoryEvent *GetByIndex(int) const = 0;

    virtual void Sort(int (*)(const AwardHistoryEvent *, const AwardHistoryEvent *)) = 0;
};

/// The level history events of a sequence (by index, sortable).
class LevelHistoryList
{
public:
    virtual ~LevelHistoryList();

    virtual int GetCount() const = 0;

    virtual const LevelHistoryEvent *GetByIndex(int) const = 0;

    virtual void Sort(int (*)(const LevelHistoryEvent *, const LevelHistoryEvent *)) = 0;
};

} // namespace Fesl

#endif // FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTLIST_H
