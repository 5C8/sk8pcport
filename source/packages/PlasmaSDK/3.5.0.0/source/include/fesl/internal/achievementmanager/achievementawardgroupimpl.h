// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementAwardGroupImpl, the achievement manager's implementation of a group of achievement awards.

#ifndef FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDGROUPIMPL_H
#define FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDGROUPIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "achievementawardlistimpl.h"

namespace Fesl {

class Transaction;

/// An award group (an achievement group the title defines): its id and the awards it holds, with the
/// operations that look up their history and evaluate them as one batch.
class AchievementAwardGroupImpl : public AchievementAwardGroup
{
    char mAwardGroupId[32];
    AchievementAwardListImpl mAwards;

public:
    AchievementAwardGroupImpl();

    virtual ~AchievementAwardGroupImpl();

    // 0x832F2160
    virtual const char *GetId() const
    {
        return mAwardGroupId;
    }

    virtual int GetAwardCount() const;

    virtual AchievementAwardList *GetAwardList();

    virtual bool GetAttributeValue(const char *key, char *value, unsigned int valueSize) const;

    virtual void Evaluate();

    virtual void LookUpHistory(FeslDateRange *dateRange);

    virtual void DropHistoryList();

    // 0x832F3D38
    void SetGroupId(const char *id)
    {
        Utilities::StringCopy(mAwardGroupId, sizeof(mAwardGroupId), id);
    }

private:
    void LookUpHistoryCallback(Transaction *res, void *userData);
};

} // namespace Fesl

#endif // FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDGROUPIMPL_H
