// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The communicator's user interfaces: the game invite, message and presence sides of a user, and the
/// blocked user, friend, local user and recent player interfaces built from them.

#ifndef FESL_COMMUNICATOR_COMMUSER_H
#define FESL_COMMUNICATOR_COMMUSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "communicatortypes.h"
#include "fesl/messengertypes.h"

namespace Fesl {

class CommMessageList;
class PlasmaUser;

/// A user on the block list (CommBlockList): the Plasma user and what is blocked (MessengerAttributeType).
class CommBlockedUser
{
public:
    // 0x833795D8
    virtual ~CommBlockedUser()
    {
    }

    virtual PlasmaUser *GetUser() = 0;

    virtual const char *GetUsername() const = 0;

    virtual __int64 GetUserId() const = 0;

    virtual int GetReference() const = 0;

    virtual MessengerAttributeType GetBlockType() const = 0;

    virtual void SetBlockType(MessengerAttributeType) = 0;
};

/// The game invite side of a user: invites received and sent, sending, revoking and answering one.
class CommGameInviteUser
{
public:
    // 0x83378DF0
    virtual ~CommGameInviteUser()
    {
    }

    virtual bool IsGameInviteReceived() const = 0;

    virtual void RespondToGameInvite(MessengerInviteResponse) = 0;

    virtual void SendGameInvite() = 0;

    virtual void RevokeGameInvite() = 0;

    virtual bool IsGameInviteSent() const = 0;
};

/// The message side of a user: sending application and text messages, and the messages from the user.
class CommMessageUser
{
public:
    // 0x83378E70
    virtual ~CommMessageUser()
    {
    }

    virtual void SendAppMessage(const char *) = 0;

    virtual void SendTextMessage(const char *, const char *, int) = 0;

    virtual CommMessageList *GetMessages() = 0;
};

/// The presence side of a user: whether presence is received, the status, product status text, title and
/// rich presence, and the voice, joinable and suspended-message flags.
class CommPresenceUser
{
public:
    // 0x83378D70
    virtual ~CommPresenceUser()
    {
    }

    virtual void SetReceivingPresence(const bool) = 0;

    virtual bool IsReceivingPresence() const = 0;

    virtual MessengerPresenceStatus GetPresenceStatus() const = 0;

    virtual const char *GetProductStatusText() const = 0;

    virtual const char *GetTitleString() const = 0;

    virtual const char *GetRichPresence() const = 0;

    virtual unsigned int GetTitleId() const = 0;

    virtual bool IsPlayingSameTitle() const = 0;

    virtual bool IsVoiceEnabled() const = 0;

    virtual bool IsJoinable() const = 0;

    virtual bool HasSuspendedTextMessages() const = 0;

    virtual bool HasSuspendedMessages() const = 0;
};

/// A user on the friend list (CommFriendList): game invites, messages and presence, and the state of a
/// pending friend request.
class CommFriend : public CommGameInviteUser, public CommMessageUser, public CommPresenceUser
{
public:
    // 0x83378CB0
    virtual ~CommFriend()
    {
    }

    virtual PlasmaUser *GetUser() = 0;

    virtual const char *GetUsername() const = 0;

    virtual __int64 GetUserId() const = 0;

    virtual int GetReference() const = 0;

    virtual CommPendingStatus GetPendingStatus() const = 0;

    virtual void RespondToAddRequest(MessengerRosterResponse) = 0;
};

/// The signed-in local user (Communicator::GetLocalUser): its own presence, title, voice and message
/// settings, presence updates and email forwarding.
class CommLocalUser
{
public:
    // 0x83379F20
    virtual ~CommLocalUser()
    {
    }

    virtual PlasmaUser *GetUser() = 0;

    virtual const char *GetUsername() const = 0;

    virtual __int64 GetUserId() const = 0;

    virtual int GetReference() const = 0;

    virtual void SetPresenceStatus(MessengerPresenceStatus) = 0;

    virtual MessengerPresenceStatus GetPresenceStatus() const = 0;

    virtual void SetProductStatusText(const char *) = 0;

    virtual const char *GetProductStatusText() const = 0;

    virtual const char *GetTitleString() const = 0;

    virtual void OverrideTitleString(const char *) = 0;

    virtual unsigned int GetTitleId() const = 0;

    virtual void OverrideTitleId(int) = 0;

    virtual void SetVoiceEnabled(const bool) = 0;

    virtual bool IsVoiceEnabled() const = 0;

    virtual bool IsJoinable() const = 0;

    virtual void SuspendTextMessages(bool) = 0;

    virtual bool HasSuspendedTextMessages() const = 0;

    virtual void SuspendMessages(bool) = 0;

    virtual bool HasSuspendedMessages() const = 0;

    virtual void UpdatePresence() = 0;

    virtual bool IsEmailForwarded() const = 0;

    virtual const char *GetForwardedEmail() const = 0;

    virtual void SetEmailForwarding(bool, const char *) = 0;

    virtual bool IsGagged() const = 0;
};

/// A user on the recent players list (CommRecentPlayersList), who can be sent game invites.
class CommRecentPlayer : public CommGameInviteUser
{
public:
    // 0x83379950
    virtual ~CommRecentPlayer()
    {
    }

    virtual PlasmaUser *GetUser() = 0;

    virtual const char *GetUsername() const = 0;

    virtual __int64 GetUserId() const = 0;

    virtual int GetReference() const = 0;
};

} // namespace Fesl

#endif // FESL_COMMUNICATOR_COMMUSER_H
