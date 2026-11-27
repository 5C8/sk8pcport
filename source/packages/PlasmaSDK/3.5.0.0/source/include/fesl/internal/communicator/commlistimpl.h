// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::CommUserListBase, the implementation the communicator's user lists share, and the block and friend
/// lists built on it.

#ifndef FESL_INTERNAL_COMMUNICATOR_COMMLISTIMPL_H
#define FESL_INTERNAL_COMMUNICATOR_COMMLISTIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "commuserimpl.h"
#include "plasmauserimpl.h"
#include "fesl/communicator/commlist.h"


#include <string.h>

namespace Fesl {

class MessengerMutualRosterNoticeResult;
class MessengerRosterResult;
class MessengerUserResult;
class Transaction;

/// The user lists' implementation (48 bytes): the users (UserImpl items) in a HeapLinkedList, found by user name,
/// reference, user id or index, and sorted with a compare function of any of the four user interfaces (the list
/// passes it on to the HeapLinkedList unchanged, so it gets the UserImpl items).
///   UserImpl  the list's item: CommBlockedUserImpl, CommFriendImpl360, CommRecentPlayerImpl or PlasmaUserImpl.
///   User      the interface the public list returns: CommBlockedUser, CommFriend, CommRecentPlayer, PlasmaUser.
///   List      the public list interface: CommBlockList, CommFriendList, CommRecentPlayersList, CommUserList.
/// The address comments name each instantiation by its UserImpl.
template <typename UserImpl, typename User, typename List>
class CommUserListBase : public List
{
protected:
    HeapLinkedList<UserImpl> mList;

public:
    // 0x8337BEC8: CommBlockedUserImpl
    // 0x8337B448: CommFriendImpl360
    // 0x8337C480: CommRecentPlayerImpl
    // 0x8337CC20: PlasmaUserImpl
    virtual int GetCount() const
    {
        return mList.GetSize();
    }

    // 0x8337BF00: CommBlockedUserImpl
    // 0x8337B480: CommFriendImpl360
    // 0x8337C4B8: CommRecentPlayerImpl
    // 0x8337CC58: PlasmaUserImpl
    virtual User *GetByName(const char *userName) const
    {
        return GetByNameInternal(userName);
    }

    /**
      \brief Returns the first user whose user name (the name part of userName, without the domain and
             resource) equals the item's, ignoring case; NULL when there is none.
    */
    // 0x8337F758: CommBlockedUserImpl
    // 0x8337B4B8: CommFriendImpl360
    // 0x8337C4F0: CommRecentPlayerImpl
    // 0x833807E0: PlasmaUserImpl
    UserImpl *GetByNameInternal(const char *userName) const
    {
        UserImpl *result = NULL;
        CommUserName name(userName, NULL);
        void *pos = mList.GetHeadPos();

        while (pos != NULL)
        {
            UserImpl *user = mList.GetNext(pos);

            if (stricmp(name.mUsername, user->GetUsername()) == 0)
            {
                result = user;
                break;
            }
        }
        return result;
    }

    // 0x8337BF38: CommBlockedUserImpl
    // 0x8337B5A0: CommFriendImpl360
    // 0x8337C5D8: CommRecentPlayerImpl
    // 0x8337CC90: PlasmaUserImpl
    virtual User *GetByReference(int ref) const
    {
        return GetByReferenceInternal(ref);
    }

    // 0x8337F840: CommBlockedUserImpl
    // 0x8337F1E8: CommFriendImpl360
    // 0x83380010: CommRecentPlayerImpl
    // 0x833808C8: PlasmaUserImpl
    UserImpl *GetByReferenceInternal(int ref) const
    {
        UserImpl *result = NULL;
        void *pos = mList.GetHeadPos();

        while (pos != NULL)
        {
            UserImpl *user = mList.GetNext(pos);

            if (ref == user->GetReference())
            {
                result = user;
                break;
            }
        }
        return result;
    }

    // 0x8337BF70: CommBlockedUserImpl
    // 0x8337B5D8: CommFriendImpl360
    // 0x8337C610: CommRecentPlayerImpl
    // 0x8337CCC8: PlasmaUserImpl
    virtual User *GetByUserId(__int64 id) const
    {
        return GetByUserIdInternal(id);
    }

    // 0x8337F910: CommBlockedUserImpl
    // 0x8337B610: CommFriendImpl360
    // 0x833800E0: CommRecentPlayerImpl
    // 0x83380998: PlasmaUserImpl
    UserImpl *GetByUserIdInternal(__int64 id) const
    {
        UserImpl *result = NULL;
        void *pos = mList.GetHeadPos();

        while (pos != NULL)
        {
            UserImpl *user = mList.GetNext(pos);

            if (id == user->GetUserId())
            {
                result = user;
                break;
            }
        }
        return result;
    }

    // 0x8337BFA8: CommBlockedUserImpl
    // 0x8337B6E0: CommFriendImpl360
    // 0x8337C648: CommRecentPlayerImpl
    // 0x8337CD00: PlasmaUserImpl
    virtual User *GetByIndex(int index) const
    {
        return mList.Get(index);
    }

    UserImpl *GetByIndexInternal(int) const;

    // 0x8337BFE8: CommBlockedUserImpl
    // 0x8337B720: CommFriendImpl360
    // 0x8337C688: CommRecentPlayerImpl
    // 0x8337CD40: PlasmaUserImpl
    virtual void Sort(int (*compareFunc)(PlasmaUser *, PlasmaUser *))
    {
        mList.Sort(reinterpret_cast<int (*)(UserImpl *, UserImpl *)>(compareFunc));
    }

    // 0x8337C020: CommBlockedUserImpl
    // 0x8337B758: CommFriendImpl360
    // 0x8337C6C0: CommRecentPlayerImpl
    // 0x8337CD78: PlasmaUserImpl
    virtual void Sort(int (*compareFunc)(CommFriend *, CommFriend *))
    {
        mList.Sort(reinterpret_cast<int (*)(UserImpl *, UserImpl *)>(compareFunc));
    }

    // 0x8337C058: CommBlockedUserImpl
    // 0x8337B790: CommFriendImpl360
    // 0x8337C6F8: CommRecentPlayerImpl
    // 0x8337CDB0: PlasmaUserImpl
    virtual void Sort(int (*compareFunc)(CommBlockedUser *, CommBlockedUser *))
    {
        mList.Sort(reinterpret_cast<int (*)(UserImpl *, UserImpl *)>(compareFunc));
    }

    // 0x8337C090: CommBlockedUserImpl
    // 0x8337B7C8: CommFriendImpl360
    // 0x8337C730: CommRecentPlayerImpl
    // 0x8337CDE8: PlasmaUserImpl
    virtual void Sort(int (*compareFunc)(CommRecentPlayer *, CommRecentPlayer *))
    {
        mList.Sort(reinterpret_cast<int (*)(UserImpl *, UserImpl *)>(compareFunc));
    }

    // 0x8337C0C8: CommBlockedUserImpl
    // 0x8337B800: CommFriendImpl360
    // 0x8337C768: CommRecentPlayerImpl
    // 0x8337CE20: PlasmaUserImpl
    virtual ~CommUserListBase()
    {
        Dealloc();
    }

    /**
      \brief Empties the list and allocates its nodes.
      \param initialAlloc  Number of nodes to allocate now (grow when it is not positive).
      \param grow          Number of nodes to add whenever the list runs out of them.
    */
    // 0x8337C118: CommBlockedUserImpl
    // 0x8337B850: CommFriendImpl360
    // 0x8337C7B8: CommRecentPlayerImpl
    // 0x8337CE70: PlasmaUserImpl
    virtual void Alloc(int initialAlloc, int grow)
    {
        mList.Alloc(initialAlloc > 0 ? initialAlloc : grow, grow, false, false);
    }

    // 0x8337C188: CommBlockedUserImpl
    // 0x8337B8C0: CommFriendImpl360
    // 0x8337C828: CommRecentPlayerImpl
    // 0x8337CEE0: PlasmaUserImpl
    virtual void Dealloc()
    {
        mList.Dealloc();
    }
};

/// The block list (48 bytes): the blocked users; blocking and unblocking go to the messenger's roster.
class CommBlockListImpl : public CommUserListBase<CommBlockedUserImpl,CommBlockedUser,CommBlockList>
{
public:
    // 0x83375E70
    virtual void BlockUser(const char *userName, MessengerAttributeType type)
    {
        BlockUserInternal(userName, type, true);
    }

    virtual void UnblockUser(CommBlockedUser *user);

    void BlockUserInternal(const char *userName, MessengerAttributeType type, bool doAddRoster);

    /**
      \brief Appends a blocked user read from a roster result.
    */
    // 0x83377390
    void AddFromRosterResult(MessengerRosterResult *result)
    {
        CommBlockedUserImpl *user = mList.PushTail(NULL);
        user->HandleRosterNotice(result);
    }

    void BlockUserCb(Transaction *response, void *toAdd);

    void UnblockUserCb(Transaction *response, void *toRemove);
};

bool IsOnlineHelper(PlasmaUser *user);

int CommFriendListDefaultSort(PlasmaUser *lhs, PlasmaUser *rhs);

int CommFriendListDefaultSortPassThrough(CommFriendImpl *lhs, CommFriendImpl *rhs);

/// The friend list (48 bytes): the friends (Xbox 360 friends, CommFriendImpl360); adding, removing and the
/// mutual roster notifications go through the messenger. Only the PlasmaUser compare function sorts it.
class CommFriendListImpl : public CommUserListBase<CommFriendImpl360,CommFriend,CommFriendList>
{
    static int (*mCompareFunc)(PlasmaUser *, PlasmaUser *);

    // Calls mCompareFunc (commlist.cpp).
    friend int CommFriendListDefaultSortPassThrough(CommFriendImpl *lhs, CommFriendImpl *rhs);

public:
    virtual void AddFriend(const char *userName);

    virtual void RemoveFriend(CommFriend *toRemove);

    virtual void Broadcast(MessengerMessageType type, const char *subject, const char *message, int secs);

    /**
      \brief Appends a friend read from a roster result.
    */
    // 0x83377330
    void AddFromRosterResult(MessengerRosterResult *result)
    {
        CommFriendImpl360 *user = mList.PushTail(NULL);
        user->HandleRosterNotice(result);
    }

    virtual void HandleMutualRosterNotification(MessengerMutualRosterNoticeResult *result);

    void RemoveFriendInternal(CommFriendImpl360 *toRemove, bool deleteFriend);

    /**
      \brief Sorts the friends with compareFunc (CommFriendListDefaultSort when it is NULL).
    */
    // 0x83375D48
    virtual void Sort(int (*compareFunc)(PlasmaUser *, PlasmaUser *))
    {
        // The pass-through compares two items with mCompareFunc (or the default sort) on their Plasma users.
        mCompareFunc = compareFunc;
        mList.Sort(reinterpret_cast<int (*)(CommFriendImpl360 *, CommFriendImpl360 *)>(
            CommFriendListDefaultSortPassThrough));
    }

private:
    // 0x83375D90
    virtual void Sort(int (*)(CommRecentPlayer *, CommRecentPlayer *))
    {
    }

    // 0x83375DB8
    virtual void Sort(int (*)(CommBlockedUser *, CommBlockedUser *))
    {
    }

public:
    void AddFriendCb(Transaction *response, void *);

    void RemoveFriendCb(Transaction *response, void *toRemove);
};

/// List of the users a messenger user search found: a CommUserListBase of PlasmaUserImpl whose Alloc and Dealloc manage a
/// linked list (Dealloc releases the users, source PLASMA_USER_SOURCE_FOUND_USERS) and whose AddFromUserResult appends a
/// user created from a MessengerUserResult.
class CommFoundUserListImpl : public CommUserListBase<PlasmaUserImpl,PlasmaUser,CommUserList>
{
public:
    virtual void Alloc(int initialAlloc, int grow);

    virtual void Dealloc();

    void AddFromUserResult(MessengerUserResult *result);
};

} // namespace Fesl

namespace Fesl {

/// The communicator's list of recently met players: players are added by user name and id, and
/// removed.
class CommRecentPlayersListImpl : public CommUserListBase<CommRecentPlayerImpl,CommRecentPlayer,CommRecentPlayersList>
{
public:
    virtual void AddPlayer(const char *userName, __int64 id);

    virtual void RemovePlayer(CommRecentPlayer *user);
};

} // namespace Fesl

#endif // FESL_INTERNAL_COMMUNICATOR_COMMLISTIMPL_H
