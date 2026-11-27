// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementLevelSequenceListImpl, the achievement manager's list of level sequences,
/// Fesl::SequenceErrorMapImpl, the per-sequence error codes of a batch operation, and the predicate the
/// sequence list's Sort passes to plasma_eastl::insertion_sort.

#ifndef FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTLEVELLISTIMPL_H
#define FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTLEVELLISTIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "achievementlevelimpl.h"
#include "eastl/fixed_map.h"
#include "fesl/achievementmanager/achievementmanagerlistener.h"

namespace Fesl {

/// The level sequences the achievement manager knows (of every owner), held by value in insertion order.
/// Sort orders them with a caller's compare function, which it parks in mCompareFunc for the duration of
/// the sort.
class AchievementLevelSequenceListImpl : public AchievementLevelSequenceList
{
    plasma_eastl::list<AchievementLevelSequenceImpl,plasma_eastl::allocator> mList;
    static int (*mCompareFunc)(const AchievementLevelSequence *, const AchievementLevelSequence *);

    friend bool AchievementLevelSequenceReturnTrueIfLessThan(AchievementLevelSequenceImpl lhs, AchievementLevelSequenceImpl rhs);

public:
    virtual ~AchievementLevelSequenceListImpl();

    // 0x832F2D20
    virtual int GetCount() const
    {
        return mList.size();
    }

    virtual AchievementLevelSequence *GetById(const char *id, __int64 userId);

    virtual AchievementLevelSequence *GetById(const char *id);

    virtual AchievementLevelSequence *GetByIndex(int index);

    virtual void Sort(int (*compareFunc)(const AchievementLevelSequence *, const AchievementLevelSequence *));

    // 0x832F3EC8
    void Insert(AchievementLevelSequenceImpl &element)
    {
        mList.push_back(element);
    }

    // 0x832F3500
    void Clear()
    {
        mList.clear();
    }
};

/// The error code of each level sequence of a batch promotion or demotion (up to 50 sequences without
/// overflow), keyed by the sequence.
class SequenceErrorMapImpl : public SequenceErrorMap
{
    plasma_eastl::fixed_map<AchievementLevelSequenceImpl *,int,50,1,plasma_eastl::less<AchievementLevelSequenceImpl *> > mMap;

public:
    // 0x832F4308
    virtual ~SequenceErrorMapImpl()
    {
    }

    virtual int GetErrorCode(AchievementLevelSequence *sequence) const;

    // 0x832F43D0
    virtual int GetCount() const
    {
        return mMap.size();
    }

    void AddSequenceErrorPair(AchievementLevelSequenceImpl *, int);
};

/**
  \brief The less-than predicate AchievementLevelSequenceListImpl::Sort sorts with: compares two level
         sequences with the current compare function.
  \param lhs  The first sequence (a copy, as the sort passes it).
  \param rhs  The second sequence.
  \return     true when the compare function orders lhs before rhs (returns a negative value).
*/
// 0x832F2DD0
inline bool AchievementLevelSequenceReturnTrueIfLessThan(AchievementLevelSequenceImpl lhs, AchievementLevelSequenceImpl rhs)
{
    return AchievementLevelSequenceListImpl::mCompareFunc(&lhs, &rhs) < 0;
}

} // namespace Fesl

#endif // FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTLEVELLISTIMPL_H
