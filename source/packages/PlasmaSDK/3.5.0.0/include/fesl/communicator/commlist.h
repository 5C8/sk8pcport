// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The communicator's user list interfaces: the block list, the friend list, the recent players list and a
/// plain list of Plasma users.

#ifndef FESL_COMMUNICATOR_COMMLIST_H
#define FESL_COMMUNICATOR_COMMLIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/messengertypes.h"

namespace Fesl {

class CommBlockedUser;
class CommFriend;
class CommRecentPlayer;
class PlasmaUser;

/// The users the local user blocked: blocking (with what is blocked, MessengerAttributeType) and unblocking a
/// user, lookup by name, index or reference, sorting.
class CommBlockList
{
public:
    // 0x833768D0
    virtual ~CommBlockList()
    {
    }

    virtual void BlockUser(const char *, MessengerAttributeType) = 0;

    virtual void UnblockUser(CommBlockedUser *) = 0;

    virtual int GetCount() const = 0;

    virtual CommBlockedUser *GetByName(const char *) const = 0;

    virtual CommBlockedUser *GetByIndex(int) const = 0;

    virtual CommBlockedUser *GetByReference(int) const = 0;

    virtual void Sort(int (*)(CommBlockedUser *, CommBlockedUser *)) = 0;
};

/// The friend list: adding, removing, broadcasting a message to all friends, lookup and sorting.
class CommFriendList
{
public:
    // 0x83376778
    virtual ~CommFriendList()
    {
    }

    virtual void AddFriend(const char *) = 0;

    virtual void RemoveFriend(CommFriend *) = 0;

    virtual void Broadcast(MessengerMessageType, const char *, const char *, int) = 0;

    virtual int GetCount() const = 0;

    virtual CommFriend *GetByName(const char *) const = 0;

    virtual CommFriend *GetByIndex(int) const = 0;

    virtual CommFriend *GetByReference(int) const = 0;

    virtual void Sort(int (*)(CommFriend *, CommFriend *)) = 0;
};

/// The players the local user recently played with: adding, removing, lookup and sorting.
class CommRecentPlayersList
{
public:
    // 0x83376A28
    virtual ~CommRecentPlayersList()
    {
    }

    virtual void AddPlayer(const char *, __int64) = 0;

    virtual void RemovePlayer(CommRecentPlayer *) = 0;

    virtual int GetCount() const = 0;

    virtual CommRecentPlayer *GetByName(const char *) const = 0;

    virtual CommRecentPlayer *GetByIndex(int) const = 0;

    virtual CommRecentPlayer *GetByReference(int) const = 0;

    virtual void Sort(int (*)(CommRecentPlayer *, CommRecentPlayer *)) = 0;
};

/// A list of Plasma users (e.g. the users a search found): lookup by name, index or reference, sorting.
class CommUserList
{
public:
    // 0x83376C80
    virtual ~CommUserList()
    {
    }

    virtual int GetCount() const = 0;

    virtual PlasmaUser *GetByName(const char *) const = 0;

    virtual PlasmaUser *GetByIndex(int) const = 0;

    virtual PlasmaUser *GetByReference(int) const = 0;

    virtual void Sort(int (*)(PlasmaUser *, PlasmaUser *)) = 0;
};

} // namespace Fesl

#endif // FESL_COMMUNICATOR_COMMLIST_H
