// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::CommListener, the interface through which the communicator reports its events to the game.

#ifndef FESL_COMMUNICATOR_COMMLISTENER_H
#define FESL_COMMUNICATOR_COMMLISTENER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class CommBlockedUser;
class CommFriend;
class CommLocalUser;
class CommRecentPlayer;
class CommTextMessage;
class CommUserList;
class PlasmaUser;

/// Receives the communicator's events (Communicator::AddListener): presence updates, friend, block and
/// recent player list changes, sent and received messages, game invites, user search results, admin gags
/// and email forwarding changes; the int arguments are the requests' error codes (OnMessageBroadcasted also
/// gets an error count and an error code per recipient).
class CommListener
{
public:
    // 0x82CBDDC0
    virtual ~CommListener()
    {
    }

    virtual void OnUserPresenceUpdate(PlasmaUser *) = 0;

    virtual void OnReceivingPresenceSet(PlasmaUser *, int) = 0;

    virtual void OnLocalPresenceUpdated(CommLocalUser *, int) = 0;

    virtual void OnAddFriend(CommFriend *, int) = 0;

    virtual void OnRemoveFriend(CommFriend *, int) = 0;

    virtual void OnPendingFriendResponse(CommFriend *, bool) = 0;

    virtual void OnPendingFriendResponseSent(CommFriend *, bool, int) = 0;

    virtual void OnBlockUser(CommBlockedUser *, int) = 0;

    virtual void OnUnblockUser(CommBlockedUser *, int) = 0;

    virtual void OnSetBlockType(CommBlockedUser *, int) = 0;

    virtual void OnAddRecentPlayer(CommRecentPlayer *, int) = 0;

    virtual void OnRemoveRecentPlayer(CommRecentPlayer *, int) = 0;

    virtual void OnMessageSent(PlasmaUser *, CommTextMessage *, int) = 0;

    virtual void OnMessageBroadcasted(int, int, PlasmaUser **, int *) = 0;

    virtual void OnChatMessageReceived(CommTextMessage *) = 0;

    virtual void OnAppMessageReceived(const char *, const char *) = 0;

    virtual void OnGameInviteSent(PlasmaUser *, int) = 0;

    virtual void OnGameInviteCancelled(PlasmaUser *, int) = 0;

    virtual void OnGameInviteReceived(PlasmaUser *) = 0;

    virtual void OnGameInviteRevoked(PlasmaUser *) = 0;

    virtual void OnGameInviteResponse(PlasmaUser *, bool) = 0;

    virtual void OnGameInviteResponseSent(PlasmaUser *, bool, int) = 0;

    virtual void OnFindUserResult(CommUserList *, int) = 0;

    virtual void OnAdminGag(CommLocalUser *, bool) = 0;

    virtual void OnSystemMessage(CommTextMessage *) = 0;

    virtual void OnEmailForwardingChanged(CommLocalUser *, int) = 0;
};

} // namespace Fesl

#endif // FESL_COMMUNICATOR_COMMLISTENER_H
