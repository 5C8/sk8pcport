// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementAwardGroupListImpl, the achievement manager's list of award groups, and the predicate
/// its Sort passes to plasma_eastl::insertion_sort.

#ifndef FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDGROUPLISTIMPL_H
#define FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDGROUPLISTIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "achievementawardgroupimpl.h"

namespace Fesl {

/// The award groups the achievement manager knows, held by value in insertion order. Sort orders them with
/// a caller's compare function, which it parks in mCompareFunc for the duration of the sort.
class AchievementAwardGroupListImpl : public AchievementAwardGroupList
{
    plasma_eastl::list<AchievementAwardGroupImpl,plasma_eastl::allocator> mList;
    static int (*mCompareFunc)(const AchievementAwardGroup *, const AchievementAwardGroup *);

    friend bool AchievementAwardGroupReturnTrueIfLessThan(AchievementAwardGroupImpl lhs, AchievementAwardGroupImpl rhs);

public:
    virtual ~AchievementAwardGroupListImpl();

    // 0x832F2BA0
    virtual int GetCount() const
    {
        return mList.size();
    }

    virtual AchievementAwardGroup *GetById(const char *id);

    virtual AchievementAwardGroup *GetByIndex(int index);

    virtual void Sort(int (*compareFunc)(const AchievementAwardGroup *, const AchievementAwardGroup *));

    // 0x832F3D70
    void Insert(AchievementAwardGroupImpl &element)
    {
        mList.push_back(element);
    }

    // 0x832F3DA8
    void Clear()
    {
        mList.clear();
    }
};

/**
  \brief The less-than predicate AchievementAwardGroupListImpl::Sort sorts with: compares two award groups
         with the current compare function.
  \param lhs  The first group (a copy, as the sort passes it).
  \param rhs  The second group.
  \return     true when the compare function orders lhs before rhs (returns a negative value).
*/
// 0x832F2C50
inline bool AchievementAwardGroupReturnTrueIfLessThan(AchievementAwardGroupImpl lhs, AchievementAwardGroupImpl rhs)
{
    return AchievementAwardGroupListImpl::mCompareFunc(&lhs, &rhs) < 0;
}

} // namespace Fesl

#endif // FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTAWARDGROUPLISTIMPL_H
