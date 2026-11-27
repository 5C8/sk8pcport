// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementAwardImpl, the achievement manager's implementation of an achievement award, and
/// IsConnectedtoEA, which tells whether the awards can talk to the EA servers.

#ifndef FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDIMPL_H
#define FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "awardhistorylistimpl.h"
#include "fesl/achievementmanager/achievementaward.h"
#include "fesl/connection.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/util.h"

namespace Fesl {

class AwardHistoryEvent;
class LocalUserAchievementData;
class Transaction;

/**
  \brief Tells whether the Plasma connection is up (ready or connected), so that the achievement
         operations can go to the EA servers instead of working offline.
  \return true when there is a connection and its status is CONNECTION_READY or CONNECTION_CONNECTED.
*/
// 0x832F1D30
inline bool IsConnectedtoEA()
{
    if (HubSingle::ConnInstance() != NULL &&
        (HubSingle::ConnInstance()->GetStatus() == CONNECTION_READY || HubSingle::ConnInstance()->GetStatus() == CONNECTION_CONNECTED))
    {
        return true;
    }

    return false;
}

/// One achievement award of an owner (the local user or another player): the award and group ids, the
/// owner's grant count and last grant time, and the award's history list. The local user's grant count
/// and dates come from the achievement definitions the achievement manager keeps (SyncGrantCount).
class AchievementAwardImpl : public AchievementAward
{
    char mAwardGroupId[32];
    char mAchievementId[32];
    int mGrantCount;
    Owner mOwner;
    FeslDateTime mLastGrantTime;
    AwardHistoryListImpl mHistoryEvents;

    // A finished Xbox 360 write of a connected single grant goes on to the service with GrantCallback.
    friend class Xb360AchievementGrantRequestManager;

public:
    AchievementAwardImpl();

    virtual ~AchievementAwardImpl();

    // 0x832F1890
    virtual const char *GetAwardId() const
    {
        return mAchievementId;
    }

    // 0x832F18C0
    virtual const char *GetGroupId() const
    {
        return mAwardGroupId;
    }

    virtual bool GetAttributeValue(const char *key, char *value, unsigned int valueSize) const;

    // 0x832F18F0
    virtual const Owner *GetOwner() const
    {
        return &mOwner;
    }

    virtual bool IsOfflineAward() const;

    // 0x832F1920
    virtual int GetGrantCount()
    {
        SyncGrantCount();
        return mGrantCount;
    }

    // 0x832F1958
    virtual bool IsGranted()
    {
        SyncGrantCount();
        return mGrantCount > 0;
    }

    virtual const FeslDateTime *GetLastGrantTime();

    virtual void LookUpHistory(FeslDateRange *dateRange);

    // 0x832F19C0
    virtual AwardHistoryList *GetHistoryList()
    {
        return &mHistoryEvents;
    }

    // 0x832F19F0
    virtual void DropHistoryList()
    {
        mHistoryEvents.Clear();
    }

    virtual void Grant();

    virtual void Remove();

    virtual void Evaluate();

    // 0x832F2258
    void SetGroupId(const char *id)
    {
        Utilities::StringCopy(mAwardGroupId, sizeof(mAwardGroupId), id);
    }

    // 0x832F2290
    void SetAwardId(const char *id)
    {
        Utilities::StringCopy(mAchievementId, sizeof(mAchievementId), id);
    }

    // 0x832F22C8
    void SetGrantCount(int count)
    {
        mGrantCount = count;
    }

    void SyncGrantCount();

    // 0x832F22F8
    void SetOwner(const Owner *owner)
    {
        if (owner != NULL)
            mOwner = *owner;
    }

    // 0x832F1F40
    void SetLastGrantTime(const FeslDateTime *date)
    {
        if (date != NULL)
            mLastGrantTime = *date;
    }

    bool IsLocalOwner() const;

    // 0x832F24A8
    void InsertHistoryEvent(AwardHistoryEvent &event)
    {
        mHistoryEvents.Insert(event);
    }

    int GrantOfflineAchievement(LocalUserAchievementData &def);

private:
    void LookUpHistoryCallback(Transaction *res, void *userData);

    void GrantCallback(Transaction *res, void *userData);

    void RemoveCallback(Transaction *res, void *userData);
};

} // namespace Fesl

#endif // FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDIMPL_H
