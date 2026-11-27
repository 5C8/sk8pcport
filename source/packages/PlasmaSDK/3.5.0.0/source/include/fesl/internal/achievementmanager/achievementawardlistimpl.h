// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementAwardListImpl, the achievement manager's award list, Fesl::AwardErrorMapImpl, the
/// per-award error codes of a batch operation, and the predicate the award list's Sort passes to
/// plasma_eastl::insertion_sort.

#ifndef FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDLISTIMPL_H
#define FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDLISTIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "achievementawardimpl.h"
#include "eastl/fixed_map.h"
#include "fesl/achievementmanager/achievementmanagerlistener.h"

namespace Fesl {

class AchievementAward;

/// A list of achievement awards (an award group's awards, or an owner's awards), held by value in
/// insertion order. Sort orders them with a caller's compare function, which it parks in mCompareFunc for
/// the duration of the sort.
class AchievementAwardListImpl : public AchievementAwardList
{
    plasma_eastl::list<AchievementAwardImpl,plasma_eastl::allocator> mList;
    static int (*mCompareFunc)(const AchievementAward *, const AchievementAward *);

    friend bool AchievementAwardReturnTrueIfLessThan(AchievementAwardImpl lhs, AchievementAwardImpl rhs);

public:
    AchievementAwardListImpl();

    virtual ~AchievementAwardListImpl();

    // 0x832F29E0
    virtual int GetCount() const
    {
        return mList.size();
    }

    virtual AchievementAward *GetById(const char *id);

    virtual AchievementAward *GetByIndex(int index);

    virtual void Sort(int (*compareFunc)(const AchievementAward *, const AchievementAward *));

    // 0x832F2370
    void Insert(AchievementAwardImpl &element)
    {
        mList.push_back(element);
    }

    // 0x832F23A8
    void Clear()
    {
        mList.clear();
    }
};

/// The error code of each award of a batch grant or removal (up to 50 awards without overflow), keyed by
/// the award.
class AwardErrorMapImpl : public AwardErrorMap
{
    plasma_eastl::fixed_map<AchievementAwardImpl *,int,50,1,plasma_eastl::less<AchievementAwardImpl *> > mMap;

public:
    // 0x832F3F60
    virtual ~AwardErrorMapImpl()
    {
    }

    virtual int GetErrorCode(AchievementAward *award) const;

    // 0x832F4028
    virtual int GetCount() const
    {
        return mMap.size();
    }

    // 0x832F4060
    void AddAchievementErrorPair(AchievementAwardImpl *award, int err)
    {
        mMap[award] = err;
    }
};

/**
  \brief The less-than predicate AchievementAwardListImpl::Sort sorts with: compares two awards with the
         current compare function.
  \param lhs  The first award (a copy, as the sort passes it).
  \param rhs  The second award.
  \return     true when the compare function orders lhs before rhs (returns a negative value).
*/
// 0x832F2AD0
inline bool AchievementAwardReturnTrueIfLessThan(AchievementAwardImpl lhs, AchievementAwardImpl rhs)
{
    return AchievementAwardListImpl::mCompareFunc(&lhs, &rhs) < 0;
}

} // namespace Fesl

#endif // FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDLISTIMPL_H
