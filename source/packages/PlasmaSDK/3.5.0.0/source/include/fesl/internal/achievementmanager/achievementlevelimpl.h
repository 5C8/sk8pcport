// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementLevelSequenceImpl, the achievement manager's implementation of an achievement level
/// sequence.

#ifndef FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTLEVELIMPL_H
#define FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTLEVELIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/internal/util.h"
#include "levelhistorylistimpl.h"

namespace Fesl {

class Transaction;

/// One owner's achievement level sequence (a ladder of levels the title defines): the sequence group id,
/// the display names of the current and of a looked-up level, the owner, the current level and the
/// sequence's history list, with the operations that promote, demote and evaluate the owner in it.
class AchievementLevelSequenceImpl : public AchievementLevelSequence
{
    char mSequenceGroupId[32];
    char mCurrLevelDisplayName[32];
    char mIthLevelDisplayName[32];
    Owner mOwner;
    int mCurrentLevel;
    LevelHistoryListImpl mHistoryList;

public:
    AchievementLevelSequenceImpl();

    virtual ~AchievementLevelSequenceImpl();

    // 0x832F25C0
    virtual const char *GetId() const
    {
        return mSequenceGroupId;
    }

    virtual int GetLevelCount() const;

    virtual int GetCurrentLevel();

    // 0x832F25F0
    virtual const Owner *GetOwner() const
    {
        return &mOwner;
    }

    virtual bool GetCurrentLevelAttributeValue(const char *key, char *value, unsigned int valueSize);

    virtual bool GetLevelAttributeValueAtIndex(int index, const char *key, char *value, unsigned int valueSize) const;

    virtual bool GetSequenceAttributeValue(const char *key, char *value, unsigned int valueSize) const;

    virtual void Evaluate();

    virtual void Promote();

    virtual void Demote();

    virtual void LookUpHistory(FeslDateRange *dateRange);

    // 0x832F2620
    virtual LevelHistoryList *GetHistoryList()
    {
        return &mHistoryList;
    }

    // 0x832F2650
    virtual void DropHistoryList()
    {
        mHistoryList.Clear();
    }

    // 0x832F3E18
    void SetGroupId(const char *id)
    {
        Utilities::StringCopy(mSequenceGroupId, sizeof(mSequenceGroupId), id);
    }

    // 0x832F3E50
    void SetOwner(const Owner *owner)
    {
        if (owner != NULL)
            mOwner = *owner;
    }

    void SetCurrentLevel(int currLevel);

    bool IsLocalOwner() const;

private:
    void PromoteCallback(Transaction *res, void *userData);

    void DemoteCallback(Transaction *res, void *userData);

    void LookUpHistoryCallback(Transaction *res, void *userData);
};

} // namespace Fesl

#endif // FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTLEVELIMPL_H
