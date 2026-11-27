// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The achievement manager's lists (awards, award groups, level sequences, award and level histories):
/// lookup by id and index, sorting with a compare function, the default compare functions, the history
/// events built from the service's history items, and the per-award and per-sequence error maps.

#include "eastl/sort.h"
#include "fesl/internal/achievementmanager/achievementmanagerimpl.h"

#include <string.h>

namespace Fesl {

int (*AchievementAwardListImpl::mCompareFunc)(const AchievementAward *, const AchievementAward *) = AchievementAwardDefaultCompare;
int (*AchievementAwardGroupListImpl::mCompareFunc)(const AchievementAwardGroup *, const AchievementAwardGroup *) = AchievementAwardGroupDefaultCompare;
int (*AchievementLevelSequenceListImpl::mCompareFunc)(const AchievementLevelSequence *, const AchievementLevelSequence *) = AchievementLevelSequenceDefaultCompare;
int (*AwardHistoryListImpl::mCompareFunc)(const AwardHistoryEvent *, const AwardHistoryEvent *) = AwardHistoryDefaultCompare;
int (*LevelHistoryListImpl::mCompareFunc)(const LevelHistoryEvent *, const LevelHistoryEvent *) = LevelHistoryDefaultCompare;

/// Destroys the award list interface.
// 0x832E8088
AchievementAwardList::~AchievementAwardList()
{
}

/// Creates an empty award list.
// 0x832E80B8
AchievementAwardListImpl::AchievementAwardListImpl()
{
}

/// Destroys the award list and its awards.
// 0x832E8128
AchievementAwardListImpl::~AchievementAwardListImpl()
{
}

/// Finds an award by its id.
/// \param id  The award id.
/// \return    The first award with that id, or NULL (also for a NULL or empty id).
// 0x832E8170
AchievementAward *AchievementAwardListImpl::GetById(const char *id)
{
    if (id == NULL || *id == 0)
        return NULL;

    plasma_eastl::list<AchievementAwardImpl,plasma_eastl::allocator>::iterator iter;
    iter = mList.begin();

    while (iter != mList.end())
    {
        if (strcmp(id, iter->GetAwardId()) == 0)
        {
            return &*iter;
        }

        iter++;
    }
    return NULL;
}

/// Returns the award at a position of the list.
/// \param index  The position.
/// \return       The award, or NULL for a position outside the list.
// 0x832E82A0
AchievementAward *AchievementAwardListImpl::GetByIndex(int index)
{
    if (index < 0 || index >= mList.size()) return NULL;

    plasma_eastl::list<AchievementAwardImpl,plasma_eastl::allocator>::iterator iter;
    iter = mList.begin();

    for (int i = 0; i < index; i++)
    {
        iter++;
    }

    return &*iter;
}

/**
  \brief The default order of awards: granted awards first, granted awards by last grant time (earliest
         first), the others by award id (case-insensitive).
  \param lh  The first award.
  \param rh  The second award.
  \return    A negative value when lh comes first, 0 for equal awards, a positive value otherwise.
*/
// 0x832E8398
int AchievementAwardDefaultCompare(const AchievementAward *lh, const AchievementAward *rh)
{
    // GetLastGrantTime is not const.
    AchievementAward *lhs = const_cast<AchievementAward *>(lh);
    AchievementAward *rhs = const_cast<AchievementAward *>(rh);

    if (lhs->IsGranted() && !rhs->IsGranted()) return -1;
    if (!lhs->IsGranted() && rhs->IsGranted()) return 1;

    // Both granted, or neither.
    if (lhs->IsGranted() && rhs->IsGranted())
    {
        if (*lhs->GetLastGrantTime() < *rhs->GetLastGrantTime()) return -1;
        if (*lhs->GetLastGrantTime() == *rhs->GetLastGrantTime()) return 0;
        return 1;
    }

    return stricmp(lhs->GetAwardId(), rhs->GetAwardId());
}

/// Sorts the awards.
/// \param compareFunc  The compare function (as strcmp: negative when the first award comes first), or
///                     NULL for AchievementAwardDefaultCompare.
// 0x832E85B8
void AchievementAwardListImpl::Sort(int (*compareFunc)(const AchievementAward *, const AchievementAward *))
{
    if (compareFunc != NULL) mCompareFunc = compareFunc;

    // The predicate reads the compare function from mCompareFunc, which goes back to the default afterwards.
    plasma_eastl::insertion_sort(mList.begin(), mList.end(), AchievementAwardReturnTrueIfLessThan);

    mCompareFunc = AchievementAwardDefaultCompare;
}

/// Returns the error code of an award of the batch operation.
/// \param award  The award.
/// \return       The award's error code, or 0 for an award the map does not have.
// 0x832E8680
int AwardErrorMapImpl::GetErrorCode(AchievementAward *award) const
{
    plasma_eastl::fixed_map<AchievementAwardImpl *,int,50,1,plasma_eastl::less<AchievementAwardImpl *> >::const_iterator iter;
    iter = mMap.find(static_cast<AchievementAwardImpl *>(award));
    if (iter == mMap.end())
    {
        return 0;
    }

    return iter->second;
}

/// Destroys the award group list interface.
// 0x832E8750
AchievementAwardGroupList::~AchievementAwardGroupList()
{
}

/// Destroys the award group list and its groups.
// 0x832E8780
AchievementAwardGroupListImpl::~AchievementAwardGroupListImpl()
{
}

/// Finds an award group by its id.
/// \param id  The group id.
/// \return    The first group with that id, or NULL (also for a NULL or empty id).
// 0x832E87C8
AchievementAwardGroup *AchievementAwardGroupListImpl::GetById(const char *id)
{
    if (id == NULL || *id == 0)
        return NULL;

    plasma_eastl::list<AchievementAwardGroupImpl,plasma_eastl::allocator>::iterator iter;
    iter = mList.begin();

    while (iter != mList.end())
    {
        if (strcmp(id, iter->GetId()) == 0)
        {
            return &*iter;
        }

        iter++;
    }
    return NULL;
}

/// Returns the award group at a position of the list.
/// \param index  The position.
/// \return       The group, or NULL for a position outside the list.
// 0x832E88F8
AchievementAwardGroup *AchievementAwardGroupListImpl::GetByIndex(int index)
{
    if (index < 0 || index >= mList.size()) return NULL;

    plasma_eastl::list<AchievementAwardGroupImpl,plasma_eastl::allocator>::iterator iter;
    iter = mList.begin();

    for (int i = 0; i < index; i++)
    {
        iter++;
    }

    return &*iter;
}

/// The default order of award groups: by group id (case-insensitive).
// 0x832E89F0
int AchievementAwardGroupDefaultCompare(const AchievementAwardGroup *lhs, const AchievementAwardGroup *rhs)
{
    return stricmp(lhs->GetId(), rhs->GetId());
}

/// Sorts the award groups.
/// \param compareFunc  The compare function, or NULL for AchievementAwardGroupDefaultCompare.
// 0x832E8A60
void AchievementAwardGroupListImpl::Sort(int (*compareFunc)(const AchievementAwardGroup *, const AchievementAwardGroup *))
{
    if (compareFunc != NULL) mCompareFunc = compareFunc;

    // The predicate reads the compare function from mCompareFunc, which goes back to the default afterwards.
    plasma_eastl::insertion_sort(mList.begin(), mList.end(), AchievementAwardGroupReturnTrueIfLessThan);

    mCompareFunc = AchievementAwardGroupDefaultCompare;
}

/// Destroys the level sequence list interface.
// 0x832E8B28
AchievementLevelSequenceList::~AchievementLevelSequenceList()
{
}

/// Destroys the level sequence list and its sequences.
// 0x832E8B58
AchievementLevelSequenceListImpl::~AchievementLevelSequenceListImpl()
{
}

/// Finds a level sequence by its id.
/// \param id  The sequence (group) id.
/// \return    The first sequence with that id, or NULL (also for a NULL or empty id).
// 0x832E8BA0
AchievementLevelSequence *AchievementLevelSequenceListImpl::GetById(const char *id)
{
    if (id == NULL || *id == 0)
        return NULL;

    plasma_eastl::list<AchievementLevelSequenceImpl,plasma_eastl::allocator>::iterator iter;
    iter = mList.begin();

    while (iter != mList.end())
    {
        if (strcmp(id, iter->GetId()) == 0)
        {
            return &*iter;
        }

        iter++;
    }
    return NULL;
}

/// Finds an owner's level sequence by its id.
/// \param id      The sequence (group) id.
/// \param userId  The owner's user id.
/// \return        The first sequence with that id and owner, or NULL (also for a NULL or empty id).
// 0x832E8CD0
AchievementLevelSequence *AchievementLevelSequenceListImpl::GetById(const char *id, __int64 userId)
{
    if (id == NULL || *id == 0)
        return NULL;

    plasma_eastl::list<AchievementLevelSequenceImpl,plasma_eastl::allocator>::iterator iter;
    iter = mList.begin();

    while (iter != mList.end())
    {
        if (iter->GetOwner()->GetId() == userId && strcmp(id, iter->GetId()) == 0)
        {


            return &*iter;
        }

        iter++;
    }
    return NULL;
}

/// Returns the level sequence at a position of the list.
/// \param index  The position.
/// \return       The sequence, or NULL for a position outside the list.
// 0x832E8E30
AchievementLevelSequence *AchievementLevelSequenceListImpl::GetByIndex(int index)
{
    if (index < 0 || index >= mList.size()) return NULL;

    plasma_eastl::list<AchievementLevelSequenceImpl,plasma_eastl::allocator>::iterator iter;
    iter = mList.begin();

    for (int i = 0; i < index; i++)
    {
        iter++;
    }

    return &*iter;
}

/// The default order of level sequences: by sequence id (case-insensitive).
// 0x832E8F28
int AchievementLevelSequenceDefaultCompare(const AchievementLevelSequence *lhs, const AchievementLevelSequence *rhs)
{
    return stricmp(lhs->GetId(), rhs->GetId());
}

/// Sorts the level sequences.
/// \param compareFunc  The compare function, or NULL for AchievementLevelSequenceDefaultCompare.
// 0x832E8F98
void AchievementLevelSequenceListImpl::Sort(int (*compareFunc)(const AchievementLevelSequence *, const AchievementLevelSequence *))
{
    if (compareFunc != NULL) mCompareFunc = compareFunc;

    // The predicate reads the compare function from mCompareFunc, which goes back to the default afterwards.
    plasma_eastl::insertion_sort(mList.begin(), mList.end(), AchievementLevelSequenceReturnTrueIfLessThan);

    mCompareFunc = AchievementLevelSequenceDefaultCompare;
}

/// Returns the error code of a level sequence of the batch promotion or demotion.
/// \param sequence  The sequence.
/// \return          The sequence's error code, or 0 for a sequence the map does not have.
// 0x832E9060
int SequenceErrorMapImpl::GetErrorCode(AchievementLevelSequence *sequence) const
{
    plasma_eastl::fixed_map<AchievementLevelSequenceImpl *,int,50,1,plasma_eastl::less<AchievementLevelSequenceImpl *> >::const_iterator iter;
    iter = mMap.find(static_cast<AchievementLevelSequenceImpl *>(sequence));
    if (iter == mMap.end())
    {
        return 0;
    }

    return iter->second;
}

/// Destroys the award history list interface.
// 0x832E9130
AwardHistoryList::~AwardHistoryList()
{
}

/// Destroys the award history list and its events.
// 0x832E9160
AwardHistoryListImpl::~AwardHistoryListImpl()
{
}

/// Makes an award history event from an item of the service's award history.
/// \param item  The history item.
// 0x832E91A8
AwardHistoryEvent::AwardHistoryEvent(GetAchievementHistoriesItem *item)
{
    mOwner = *item->GetOwner();
    Utilities::StringCopy(mAwardId, sizeof(mAwardId), item->GetAchievementName());
    mDateTime = *item->GetEventDateAndTime();
    Utilities::StringCopy(mGroupId, sizeof(mGroupId), item->GetAchievementGroupName());
    mType = item->GetEventHistoryType();
    mExpiredDateTime = *item->GetExpireDateAndTime();
}

/// Returns the award history event at a position of the list.
/// \param index  The position.
/// \return       The event, or NULL for a position outside the list.
// 0x832E92B8
const AwardHistoryEvent *AwardHistoryListImpl::GetByIndex(int index) const
{
    if (index < 0 || index >= mList.size()) return NULL;

    plasma_eastl::list<AwardHistoryEvent,plasma_eastl::allocator>::const_iterator iter;
    iter = mList.begin();

    for (int i = 0; i < index; i++)
    {
        iter++;
    }

    return &*iter;
}

/// The default order of award history events: by event time (earliest first).
// 0x832E93B0
int AwardHistoryDefaultCompare(const AwardHistoryEvent *lhs, const AwardHistoryEvent *rhs)
{
    if (*lhs->GetEventDateAndTime() < *rhs->GetEventDateAndTime()) return -1;
    if (*lhs->GetEventDateAndTime() == *rhs->GetEventDateAndTime()) return 0;
    return 1;
}

/// Sorts the award history events.
/// \param compareFunc  The compare function, or NULL for AwardHistoryDefaultCompare.
// 0x832E9448
void AwardHistoryListImpl::Sort(int (*compareFunc)(const AwardHistoryEvent *, const AwardHistoryEvent *))
{
    if (compareFunc != NULL) mCompareFunc = compareFunc;

    // The predicate reads the compare function from mCompareFunc, which goes back to the default afterwards.
    plasma_eastl::insertion_sort(mList.begin(), mList.end(), AwardHistoryListReturnTrueIfLessThan);

    mCompareFunc = AwardHistoryDefaultCompare;
}

/// Destroys the level history list interface.
// 0x832E9510
LevelHistoryList::~LevelHistoryList()
{
}

/// Destroys the level history list and its events.
// 0x832E9540
LevelHistoryListImpl::~LevelHistoryListImpl()
{
}

/// Makes a level history event from an item of the service's history.
/// \param item  The history item (the sequence's group name and the level's award name).
// 0x832E9588
LevelHistoryEvent::LevelHistoryEvent(GetAchievementHistoriesItem *item)
{
    mOwner = *item->GetOwner();
    mDateTime = *item->GetEventDateAndTime();
    mType = item->GetEventHistoryType();
    Utilities::StringCopy(mSequenceId, sizeof(mSequenceId), item->GetAchievementGroupName());
    Utilities::StringCopy(mName, sizeof(mName), item->GetAchievementName());
}

/// Returns the level of the event: the sequence position of the level's award.
/// \return The level, or 0 for an award without a definition.
// 0x832E9670
int LevelHistoryEvent::GetLevel() const
{
    const LocalUserAchievementData *def = GetAM()->GetAchievementDefinition(mName, mSequenceId);
    if (def != NULL)
    {
        return def->GetSequencePosition();
    }

    return 0;
}

/// Returns the level history event at a position of the list.
/// \param index  The position.
/// \return       The event, or NULL for a position outside the list.
// 0x832E96D8
const LevelHistoryEvent *LevelHistoryListImpl::GetByIndex(int index) const
{
    if (index < 0 || index >= mList.size()) return NULL;

    plasma_eastl::list<LevelHistoryEvent,plasma_eastl::allocator>::const_iterator iter;
    iter = mList.begin();

    for (int i = 0; i < index; i++)
    {
        iter++;
    }

    return &*iter;
}

/// The default order of level history events: by event time (earliest first).
// 0x832E97D0
int LevelHistoryDefaultCompare(const LevelHistoryEvent *lhs, const LevelHistoryEvent *rhs)
{
    if (*lhs->GetEventDateAndTime() < *rhs->GetEventDateAndTime()) return -1;
    if (*lhs->GetEventDateAndTime() == *rhs->GetEventDateAndTime()) return 0;
    return 1;
}

/// Sorts the level history events.
/// \param compareFunc  The compare function, or NULL for LevelHistoryDefaultCompare.
// 0x832E9868
void LevelHistoryListImpl::Sort(int (*compareFunc)(const LevelHistoryEvent *, const LevelHistoryEvent *))
{
    if (compareFunc != NULL) mCompareFunc = compareFunc;

    // The predicate reads the compare function from mCompareFunc, which goes back to the default afterwards.
    plasma_eastl::insertion_sort(mList.begin(), mList.end(), LevelHistoryListReturnTrueIfLessThan);

    mCompareFunc = LevelHistoryDefaultCompare;
}

} // namespace Fesl
