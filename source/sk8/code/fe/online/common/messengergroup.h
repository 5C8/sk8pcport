// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MessengerGroup, one group of buddies in the online messenger (skaters, observers, friends, ...).

#ifndef FE_ONLINE_COMMON_MESSENGERGROUP_H
#define FE_ONLINE_COMMON_MESSENGERGROUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "messenger_enums.h"

namespace Sk8 {
namespace FE {

/// A messenger group: its buddies (at most mMaxEntries) and whether the list shows it expanded.
class MessengerGroup
{
    eMessengerGroups mGroup;
    unsigned int mMaxEntries;
    bool mExpandState;
    eastl::vector<sBuddyInfo,eastl::allocator> mData;

public:
    MessengerGroup();
    ~MessengerGroup();

    void Init(eMessengerGroups group, unsigned int maxEntries, bool expandState);

    void AddBuddy(const sBuddyInfo &myBuddy);
    void RemoveBuddy(unsigned int index);
    unsigned int FindBuddy(__int64 peerID);
    unsigned int FindBuddy(const char *buddyName) const;

    sBuddyInfo &GetBuddy(unsigned int index);
    const sBuddyInfo &GetBuddy(unsigned int index) const;
    sBuddyInfo *GetBuddyPointer(unsigned int index);

    unsigned int GetNumEntries() const;
    bool IsExpanded() const;
    void Expand();
    void Collapse();

    bool IsBuddyInGroup(__int64 userId);
    bool IsBuddyInGroup(const char *buddyName) const;

    void Clear();
    void ToggleExpandCollapse();

    template <typename Compare>
    void Sort(const Compare &fn);
};

// The inline members below sit on the lines of the original header: GetBuddy and GetBuddyPointer
// pass __LINE__ (102 and 109) to their asserts.




/// Number of buddies in the group.
inline unsigned int MessengerGroup::GetNumEntries() const
{
    return mData.size();
}

/// Whether the messenger list shows the group expanded.
inline bool MessengerGroup::IsExpanded() const
{
    return mExpandState;
}

/// Shows the group expanded.
inline void MessengerGroup::Expand()
{
    mExpandState = true;
}

/// Shows the group collapsed.
inline void MessengerGroup::Collapse()
{
    mExpandState = false;
}

// 0x83843F88: Sort<SortBuddyByName>
template <typename Compare>
inline void MessengerGroup::Sort(const Compare &fn)
{
    eastl::sort(mData.begin(), mData.end(), fn);
}

/**
 \brief The buddy at an index of the group (asserts that the index is in range).
 \param index  Index of the buddy.
 \return       The buddy.
 The assert message gives the index, the group's size and the group.
*/


inline sBuddyInfo &MessengerGroup::GetBuddy(unsigned int index)
{
    XCORE_ASSERT_MSG(index < mData.size(), "Trying to access a buddy at index %d when we only have %d in group %d\n", index, mData.size(), mGroup);
    return mData[index];
}

/// Pointer to the buddy at an index of the group (asserts that the index is in range).
inline sBuddyInfo *MessengerGroup::GetBuddyPointer(unsigned int index)
{
    XCORE_ASSERT_MSG(index < mData.size(), "Trying to access a buddy at index %d when we only have %d in group %d\n", index, mData.size(), mGroup);
    return &mData[index];
}

/// Removes all buddies.
inline void MessengerGroup::Clear()
{
    mData.clear();
}

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_COMMON_MESSENGERGROUP_H
