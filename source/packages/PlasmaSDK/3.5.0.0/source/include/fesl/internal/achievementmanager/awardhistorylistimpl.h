// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AwardHistoryListImpl, the history list of an achievement award, and the predicate its Sort passes to
/// plasma_eastl::insertion_sort.

#ifndef FESL_INTERNAL_ACHIEVEMENTMANAGER_AWARDHISTORYLISTIMPL_H
#define FESL_INTERNAL_ACHIEVEMENTMANAGER_AWARDHISTORYLISTIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/achievementmanager/achievementlevel.h"
#include "eastl/list.h"
#include "fesl/achievementmanager/achievementlist.h"

namespace Fesl {

/// The award history of an achievement award (16 bytes, held by value in AchievementAwardImpl): the
/// AwardHistoryEvents in insertion order. Sort orders them with a caller's compare function, which it parks in
/// mCompareFunc for the duration of the sort (AwardHistoryDefaultCompare otherwise).
class AwardHistoryListImpl : public AwardHistoryList
{
    plasma_eastl::list<AwardHistoryEvent,plasma_eastl::allocator> mList;
    static int (*mCompareFunc)(const AwardHistoryEvent *, const AwardHistoryEvent *);

    friend bool AwardHistoryListReturnTrueIfLessThan(AwardHistoryEvent lhs, AwardHistoryEvent rhs);

public:
    virtual ~AwardHistoryListImpl();

    // 0x832F1B50
    virtual int GetCount() const
    {
        return mList.size();
    }

    virtual const AwardHistoryEvent *GetByIndex(int index) const;

    virtual void Sort(int (*compareFunc)(const AwardHistoryEvent *, const AwardHistoryEvent *));

    // 0x832F1E30
    void Insert(AwardHistoryEvent &element)
    {
        mList.push_back(element);
    }

    // 0x832F1A20
    void Clear()
    {
        mList.clear();
    }
};

/**
  \brief The less-than predicate AwardHistoryListImpl::Sort sorts with: compares two events with the current
         compare function.
  \param lhs  The first event (a copy, as the sort passes it).
  \param rhs  The second event.
  \return     true when the compare function orders lhs before rhs (returns a negative value).
*/
// 0x832F2F98
inline bool AwardHistoryListReturnTrueIfLessThan(AwardHistoryEvent lhs, AwardHistoryEvent rhs)
{
    return AwardHistoryListImpl::mCompareFunc(&lhs, &rhs) < 0;
}

} // namespace Fesl

#endif // FESL_INTERNAL_ACHIEVEMENTMANAGER_AWARDHISTORYLISTIMPL_H
