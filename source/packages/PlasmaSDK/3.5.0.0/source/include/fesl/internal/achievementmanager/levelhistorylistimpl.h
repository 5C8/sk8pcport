// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::LevelHistoryListImpl, the history list of an achievement level sequence, and the predicate its Sort passes
/// to plasma_eastl::insertion_sort.

#ifndef FESL_INTERNAL_ACHIEVEMENTMANAGER_LEVELHISTORYLISTIMPL_H
#define FESL_INTERNAL_ACHIEVEMENTMANAGER_LEVELHISTORYLISTIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/achievementmanager/achievementlevel.h"
#include "eastl/list.h"
#include "fesl/achievementmanager/achievementlist.h"

namespace Fesl {

/// The level history of an achievement level sequence (16 bytes, held by value in AchievementLevelSequenceImpl):
/// the LevelHistoryEvents in insertion order. Sort orders them with a caller's compare function, which it parks
/// in mCompareFunc for the duration of the sort (LevelHistoryDefaultCompare otherwise).
class LevelHistoryListImpl : public LevelHistoryList
{
    plasma_eastl::list<LevelHistoryEvent,plasma_eastl::allocator> mList;
    static int (*mCompareFunc)(const LevelHistoryEvent *, const LevelHistoryEvent *);

    friend bool LevelHistoryListReturnTrueIfLessThan(LevelHistoryEvent lhs, LevelHistoryEvent rhs);

public:
    virtual ~LevelHistoryListImpl();

    // 0x832F27B0
    virtual int GetCount() const
    {
        return mList.size();
    }

    virtual const LevelHistoryEvent *GetByIndex(int index) const;

    virtual void Sort(int (*compareFunc)(const LevelHistoryEvent *, const LevelHistoryEvent *));

    // 0x832F2928
    void Insert(LevelHistoryEvent &element)
    {
        mList.push_back(element);
    }

    // 0x832F2680
    void Clear()
    {
        mList.clear();
    }
};

/**
  \brief The less-than predicate LevelHistoryListImpl::Sort sorts with: compares two events with the current
         compare function.
  \param lhs  The first event (a copy, as the sort passes it).
  \param rhs  The second event.
  \return     true when the compare function orders lhs before rhs (returns a negative value).
*/
// 0x832F3070
inline bool LevelHistoryListReturnTrueIfLessThan(LevelHistoryEvent lhs, LevelHistoryEvent rhs)
{
    return LevelHistoryListImpl::mCompareFunc(&lhs, &rhs) < 0;
}

} // namespace Fesl

#endif // FESL_INTERNAL_ACHIEVEMENTMANAGER_LEVELHISTORYLISTIMPL_H
