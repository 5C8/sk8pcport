// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementAward: an achievement award of the Fesl achievement manager.

#ifndef FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARD_H
#define FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARD_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class AwardHistoryList;
class FeslDateRange;
class FeslDateTime;
class Owner;

/// Interface of one achievement award of the Fesl achievement manager: its ids, owner, grant count and state, its grant
/// history, and the operations that grant, remove and evaluate it.
class AchievementAward
{
public:
    virtual ~AchievementAward();

    virtual const char *GetAwardId() const = 0;

    virtual const char *GetGroupId() const = 0;

    virtual bool GetAttributeValue(const char *, char *, unsigned int) const = 0;

    virtual const Owner *GetOwner() const = 0;

    virtual bool IsOfflineAward() const = 0;

    virtual int GetGrantCount() = 0;

    virtual bool IsGranted() = 0;

    virtual const FeslDateTime *GetLastGrantTime() = 0;

    virtual void LookUpHistory(FeslDateRange *) = 0;

    virtual AwardHistoryList *GetHistoryList() = 0;

    virtual void DropHistoryList() = 0;

    virtual void Grant() = 0;

    virtual void Remove() = 0;

    virtual void Evaluate() = 0;
};

} // namespace Fesl

namespace Fesl {

class AchievementAwardList;
class FeslDateRange;

/// A group of achievement awards: its id, the awards, attribute lookup, evaluation and award history.
class AchievementAwardGroup
{
public:
    virtual ~AchievementAwardGroup();

    virtual const char *GetId() const = 0;

    virtual int GetAwardCount() const = 0;

    virtual AchievementAwardList *GetAwardList() = 0;

    virtual bool GetAttributeValue(const char *, char *, unsigned int) const = 0;

    virtual void Evaluate() = 0;

    virtual void LookUpHistory(FeslDateRange *) = 0;

    virtual void DropHistoryList() = 0;
};

} // namespace Fesl

#endif // FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARD_H
