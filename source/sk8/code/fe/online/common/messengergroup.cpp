// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MessengerGroup: one group of the messenger's buddy list (skaters, friends, messages ...), its buddies
/// and its expanded/collapsed state.

#include "messengergroup.h"

#include "xcore/impl/assert.h"

namespace Sk8 {
namespace FE {












// 0x83818388
MessengerGroup::MessengerGroup() : mGroup(eNO_GROUP), mMaxEntries(0), mExpandState(false)
{
}





// 0x838183F0
MessengerGroup::~MessengerGroup()
{
}




// 0x83818420
/// \brief Sets the group (once), the most buddies it holds and whether it starts expanded.
void MessengerGroup::Init(eMessengerGroups group, unsigned int maxEntries, bool expandState)
{
    XCORE_ASSERT_MSG(mGroup == eNO_GROUP, "Group %d already set\n", mGroup);
    XCORE_ASSERT_MSG(mMaxEntries == 0, "Max entries already set\n");

    mGroup = group;
    mMaxEntries = maxEntries;
    mExpandState = expandState;
    mData.reserve(mMaxEntries);
}




// 0x83818500
/// \brief Adds a buddy of this group unless one of the same name is in it already.
void MessengerGroup::AddBuddy(const sBuddyInfo &myBuddy)
{
    XCORE_ASSERT_MSG(mGroup > eNO_GROUP && mGroup < eMESSENGER_MAX_GROUP, "Invalid group %d\n", mGroup);
    XCORE_ASSERT_MSG(myBuddy.group == mGroup, "Buddy is being added to the wrong group's list!\n");

    XCORE_ASSERT_MSG(!IsBuddyInGroup(myBuddy.name.c_str()), "Duplicate buddy being added to group %d!\n", mGroup);
    if (IsBuddyInGroup(myBuddy.name.c_str()))
        return;

    mData.push_back(myBuddy);
    XCORE_ASSERT_MSG(mData.size() <= mMaxEntries, "Max Entries for group %d exceeded\n", mGroup);
}
// 0x83818688
void MessengerGroup::RemoveBuddy(unsigned int index)
{
    XCORE_ASSERT(index < mData.size());
    sBuddyInfo *it = mData.begin();
    eastl::advance(it, index);
    xcore::vector_eraseback(mData, it);
}
// 0x83818710
unsigned int MessengerGroup::FindBuddy(const char *buddyName) const
{
    for (unsigned int i = 0; i < mData.size(); ++i)
    {
        if (mData[i].name == buddyName)
            return i;
    }
    return static_cast<unsigned int>(-1);
}
// 0x838187A8
unsigned int MessengerGroup::FindBuddy(__int64 peerID)
{
    for (unsigned int i = 0; i < mData.size(); ++i)
    {
        if (mData[i].userId == peerID)
            return i;
    }
    return static_cast<unsigned int>(-1);
}
// 0x83818830
bool MessengerGroup::IsBuddyInGroup(const char *buddyName) const
{
    return FindBuddy(buddyName) != static_cast<unsigned int>(-1);
}
// 0x83818878
bool MessengerGroup::IsBuddyInGroup(__int64 userId)
{
    return FindBuddy(userId) != static_cast<unsigned int>(-1);
}
// 0x838188C0
void MessengerGroup::ToggleExpandCollapse()
{
    if (IsExpanded())
    {
        Collapse();
    }
    else
    {
        Expand();
    }
}

} // namespace FE
} // namespace Sk8
