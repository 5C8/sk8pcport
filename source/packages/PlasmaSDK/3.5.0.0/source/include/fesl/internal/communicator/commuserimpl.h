// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The communicator's user implementations: the shared game invite and message helpers of a Plasma user, and the
/// friend, blocked user, recent player and local user objects built on them.

#ifndef FESL_INTERNAL_COMMUNICATOR_COMMUSERIMPL_H
#define FESL_INTERNAL_COMMUNICATOR_COMMUSERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "plasmauserimpl.h"
#include "fesl/communicator/commuser.h"
#include "fesl/internal/theaterservice.h"
#include "commmessageimpl.h"

namespace Fesl {

class CommMessageList;
class MessengerGameInviteNoticeResult;
class MessengerMutualRosterNoticeResult;
class MessengerRosterResult;
class PlasmaUser;
class PlasmaUserImpl;
class Transaction;

/// Communicator (XMPP style) user name "user@messaging.ea.com/resource" split into user name, resource,
/// domain and subdomain; the domain is appended when missing, the resource defaults to "CSO".
struct CommUserName
{
    char mFullname[128];
    char mUsername[32];
    char mResource[128];
    char mDomain[128];
    char mSubdomain[128];

    CommUserName(const char *fullname, const char *resource);
};

/// The game invite side of a Plasma user (16 bytes): whether a game invite was received from or sent to the user,
/// and answering, sending and revoking one through the messenger. The communicator keeps one per user
/// (CommunicatorImpl::CreateGameInviteUser); the friend, recent player and club member objects of that user share
/// it through the reference count.
class CommGameInviteUserImpl
{
    PlasmaUserImpl *mPlasmaUser;
    bool mIsGameInviteReceived : 1;
    bool mIsGameInviteSent : 1;
    int mRefCount;

public:
    // 0x83379220
    virtual bool IsGameInviteReceived() const
    {
        return mIsGameInviteReceived;
    }

    virtual void RespondToGameInvite(MessengerInviteResponse response);

    virtual void SendGameInvite();

    virtual void RevokeGameInvite();

    // 0x83379258
    virtual bool IsGameInviteSent() const
    {
        return mIsGameInviteSent;
    }

    CommGameInviteUserImpl();

    virtual ~CommGameInviteUserImpl();

    void HandleGameInviteNotification(MessengerGameInviteNoticeResult *result);

    bool UserIsBlockedForGameInvites(const char *user);

    // 0x83377548
    void SetUser(PlasmaUserImpl *user)
    {
        mPlasmaUser = user;
    }

    // 0x83377518
    PlasmaUserImpl *GetUser() const
    {
        return mPlasmaUser;
    }

    // 0x83377578
    void AddRef()
    {
        ++mRefCount;
    }

    /**
      \brief Drops one reference.
      \return  true when it was the last one (the communicator then frees the helper).
    */
    // 0x833775B0
    bool ReleaseRef()
    {
        return --mRefCount == 0;
    }

private:
    void RespondToGameInviteCb(Transaction *response, void *inviteResponse);

    void SendGameInviteCb(Transaction *response, void *);

    void RevokeGameInviteCb(Transaction *response, void *);
};

/// The message side of a Plasma user (64 bytes): the text messages from and to the user (a sub list of the
/// communicator's message list) and sending app and text messages through the messenger. Kept by the communicator
/// (CommunicatorImpl::CreateMessageUser) and shared through the reference count like CommGameInviteUserImpl.
class CommMessageUserImpl
{
    PlasmaUserImpl *mPlasmaUser;
    CommMessageSubListImpl mMessageList;
    int mRefCount;

public:
    virtual void SendAppMessage(const char *message);

    virtual void SendTextMessage(const char *subject, const char *message, int secs);

    // 0x83379340
    virtual CommMessageList *GetMessages()
    {
        return &mMessageList;
    }

    CommMessageUserImpl();

    virtual ~CommMessageUserImpl();

    // 0x83377600
    void SetUser(PlasmaUserImpl *user)
    {
        mPlasmaUser = user;
    }

    // 0x83375488
    PlasmaUserImpl *GetUser() const
    {
        return mPlasmaUser;
    }

    // 0x83377630
    void AddRef()
    {
        ++mRefCount;
    }

    /**
      \brief Drops one reference.
      \return  true when it was the last one (the communicator then frees the helper).
    */
    // 0x83377668
    bool ReleaseRef()
    {
        return --mRefCount == 0;
    }

private:
    virtual void SendMessage(MessengerMessageType type, const char *subject, const char *message, int secs);

    void SendMessageCb(Transaction *response, void *msg);
};

/// A friend (28 bytes): the Plasma user, the state of a friend request (mPendingStatus), and the user's shared game
/// invite and message helpers, which the game invite and message functions forward to; the presence functions
/// forward to the Plasma user.
class CommFriendImpl : public CommFriend
{
    PlasmaUserImpl *mPlasmaUser;
    CommPendingStatus mPendingStatus;
    CommGameInviteUserImpl *mGameInviteHelper;
    CommMessageUserImpl *mMessageHelper;

public:
    // 0x83378500
    virtual PlasmaUser *GetUser()
    {
        return mPlasmaUser;
    }

    // 0x83378530
    virtual const char *GetUsername() const
    {
        return mPlasmaUser->GetUsername();
    }

    // 0x83378578
    virtual __int64 GetUserId() const
    {
        return mPlasmaUser->GetUserId();
    }

    // 0x833785C0
    virtual int GetReference() const
    {
        return mPlasmaUser->GetReference();
    }

    // 0x83378608
    virtual CommPendingStatus GetPendingStatus() const
    {
        return mPendingStatus;
    }

    virtual void RespondToAddRequest(MessengerRosterResponse response);

    // 0x83378638
    virtual bool IsGameInviteReceived() const
    {
        return mGameInviteHelper->IsGameInviteReceived();
    }

    // 0x83378680
    virtual void RespondToGameInvite(MessengerInviteResponse response)
    {
        mGameInviteHelper->RespondToGameInvite(response);
    }

    // 0x833786C8
    virtual void SendGameInvite()
    {
        mGameInviteHelper->SendGameInvite();
    }

    // 0x83378708
    virtual void RevokeGameInvite()
    {
        mGameInviteHelper->RevokeGameInvite();
    }

    // 0x83378748
    virtual bool IsGameInviteSent() const
    {
        return mGameInviteHelper->IsGameInviteSent();
    }

    // 0x83378790
    virtual void SendAppMessage(const char *message)
    {
        mMessageHelper->SendAppMessage(message);
    }

    // 0x833787D8
    virtual void SendTextMessage(const char *subject, const char *message, int secs)
    {
        mMessageHelper->SendTextMessage(subject, message, secs);
    }

    // 0x83378830
    virtual CommMessageList *GetMessages()
    {
        return mMessageHelper->GetMessages();
    }

    // 0x83378878
    virtual void SetReceivingPresence(const bool presence)
    {
        mPlasmaUser->SetReceivingPresence(presence);
    }

    // 0x833788C0
    virtual bool IsReceivingPresence() const
    {
        return mPlasmaUser->IsReceivingPresence();
    }

    // 0x83378908
    virtual MessengerPresenceStatus GetPresenceStatus() const
    {
        return mPlasmaUser->GetPresenceStatus();
    }

    // 0x83378950
    virtual const char *GetProductStatusText() const
    {
        return mPlasmaUser->GetProductStatusText();
    }

    // 0x83378998
    virtual const char *GetTitleString() const
    {
        return mPlasmaUser->GetTitleString();
    }

    // 0x833789E0
    virtual const char *GetRichPresence() const
    {
        return mPlasmaUser->GetRichPresence();
    }

    // 0x83378A28
    virtual unsigned int GetTitleId() const
    {
        return mPlasmaUser->GetTitleId();
    }

    // 0x83378A70
    virtual bool IsPlayingSameTitle() const
    {
        return mPlasmaUser->IsPlayingSameTitle();
    }

    // 0x83378AB8
    virtual bool IsVoiceEnabled() const
    {
        return mPlasmaUser->IsVoiceEnabled();
    }

    virtual bool IsJoinable() const;

    // 0x83378B00
    virtual bool HasSuspendedTextMessages() const
    {
        return mPlasmaUser->HasSuspendedTextMessages();
    }

    // 0x83378B48
    virtual bool HasSuspendedMessages() const
    {
        return mPlasmaUser->HasSuspendedMessages();
    }

    CommFriendImpl();

    virtual ~CommFriendImpl();

    void Clear();

    void Init(const char *name, const __int64 id);

    virtual void HandleRosterNotice(MessengerRosterResult *result);

    void HandleMutualRosterNotification(MessengerMutualRosterNoticeResult *result);

    // 0x83374DF0
    void SetPendingStatus(CommPendingStatus status)
    {
        mPendingStatus = status;
    }

private:
    void RespondToAddRequestCb(Transaction *response, void *responseCode);
};

/// The friend the Xbox 360 friend list holds (28 bytes): always receiving presence, never suspending messages, and
/// without a message list of its own.
class CommFriendImpl360 : public CommFriendImpl
{
public:
    // 0x833859E0
    virtual ~CommFriendImpl360()
    {
    }

    // 0x833858D0
    virtual bool IsReceivingPresence() const
    {
        return true;
    }

    // 0x83385900
    virtual bool HasSuspendedTextMessages() const
    {
        return false;
    }

    // 0x83385930
    virtual bool HasSuspendedMessages() const
    {
        return false;
    }

    // 0x83385960
    virtual CommMessageList *GetMessages()
    {
        return NULL;
    }
};

/// A user on the block list (12 bytes): the Plasma user and what is blocked (MessengerAttributeType), which
/// SetBlockType changes through the messenger.
class CommBlockedUserImpl : public CommBlockedUser
{
    PlasmaUserImpl *mPlasmaUser;
    MessengerAttributeType mBlockType;

public:
    // 0x833793C0
    virtual PlasmaUser *GetUser()
    {
        return mPlasmaUser;
    }

    // 0x833793F0
    virtual const char *GetUsername() const
    {
        return mPlasmaUser->GetUsername();
    }

    // 0x83379438
    virtual __int64 GetUserId() const
    {
        return mPlasmaUser->GetUserId();
    }

    // 0x83379480
    virtual int GetReference() const
    {
        return mPlasmaUser->GetReference();
    }

    // 0x833794C8
    virtual MessengerAttributeType GetBlockType() const
    {
        return mBlockType;
    }

    virtual void SetBlockType(MessengerAttributeType type);

    CommBlockedUserImpl();

    virtual ~CommBlockedUserImpl();

    void Init(const char *name, const __int64 id);

    virtual void HandleRosterNotice(MessengerRosterResult *result);

    // 0x83374F88
    void SetBlockTypeInternal(MessengerAttributeType type)
    {
        mBlockType = type;
    }

    void SetBlockTypeCb(Transaction *response, void *type);
};

/// A player the local user recently played with (12 bytes): the Plasma user and the user's shared game invite
/// helper, which the game invite functions forward to.
class CommRecentPlayerImpl : public CommRecentPlayer
{
    PlasmaUserImpl *mPlasmaUser;
    CommGameInviteUserImpl *mGameInviteHelper;

public:
    // 0x83379608
    virtual PlasmaUser *GetUser()
    {
        return mPlasmaUser;
    }

    // 0x83379638
    virtual const char *GetUsername() const
    {
        return mPlasmaUser->GetUsername();
    }

    // 0x83379680
    virtual __int64 GetUserId() const
    {
        return mPlasmaUser->GetUserId();
    }

    // 0x833796C8
    virtual int GetReference() const
    {
        return mPlasmaUser->GetReference();
    }

    // 0x83379710
    virtual bool IsGameInviteReceived() const
    {
        return mGameInviteHelper->IsGameInviteReceived();
    }

    // 0x83379758
    virtual void RespondToGameInvite(MessengerInviteResponse response)
    {
        mGameInviteHelper->RespondToGameInvite(response);
    }

    // 0x833797A0
    virtual void SendGameInvite()
    {
        mGameInviteHelper->SendGameInvite();
    }

    // 0x833797E0
    virtual void RevokeGameInvite()
    {
        mGameInviteHelper->RevokeGameInvite();
    }

    // 0x83379820
    virtual bool IsGameInviteSent() const
    {
        return mGameInviteHelper->IsGameInviteSent();
    }

    CommRecentPlayerImpl();

    virtual ~CommRecentPlayerImpl();

    void Init(const char *name, const __int64 id);
};

/// The local user (788 bytes): the presence it publishes (status, product status text, title, voice, joinable,
/// suspended messages; UpdatePresence sends it), e-mail forwarding (the current setting and the one being set),
/// the gag state (Plasma's and Xbox Live's), and the resource, domain and subdomain of its messenger name.
class CommLocalUserImpl : public CommLocalUser
{
    PlasmaUserImpl *mPlasmaUser;
    MessengerPresenceStatus mPresenceStatus;
    char mProductStatusText[128];
    char mTitleString[128];
    unsigned int mTitleId;
    bool mIsVoiceEnabled : 1;
    bool mIsJoinable : 1;
    bool mHasSuspendedTextMessages : 1;
    bool mHasSuspendedMessages : 1;
    bool mIsGagged : 1;
    bool mIsXboxGagged : 1;
    bool mIsEmailForwarded : 1;
    char mForwardedEmail[64];
    bool mNewIsEmailForwarded : 1;
    char mNewForwardedEmail[64];
    char mResource[128];
    char mDomain[128];
    char mSubdomain[128];

public:
    // 0x83379988
    virtual PlasmaUser *GetUser()
    {
        return mPlasmaUser;
    }

    // 0x833799B8
    virtual const char *GetUsername() const
    {
        return mPlasmaUser->GetUsername();
    }

    // 0x83379A00
    virtual __int64 GetUserId() const
    {
        return mPlasmaUser->GetUserId();
    }

    // 0x83379A48
    virtual int GetReference() const
    {
        return mPlasmaUser->GetReference();
    }

    virtual void SetPresenceStatus(MessengerPresenceStatus status);

    // 0x83379A90
    virtual MessengerPresenceStatus GetPresenceStatus() const
    {
        return mPresenceStatus;
    }

    virtual void SetProductStatusText(const char *productStatusText);

    // 0x83379AC0
    virtual const char *GetProductStatusText() const
    {
        return mProductStatusText;
    }

    // 0x83379AF0
    virtual const char *GetTitleString() const
    {
        return mTitleString;
    }

    virtual void OverrideTitleString(const char *titleString);

    // 0x83379B20
    virtual unsigned int GetTitleId() const
    {
        return mTitleId;
    }

    virtual void OverrideTitleId(int titleid);

    // 0x83379B50
    virtual void SetVoiceEnabled(const bool enabled)
    {
        mIsVoiceEnabled = enabled;
    }

    // 0x83379B98
    virtual bool IsVoiceEnabled() const
    {
        return mIsVoiceEnabled;
    }

    // 0x83379BD0
    virtual void SetJoinable(const bool joinable)
    {
        mIsJoinable = joinable;
    }

    // 0x83379C18
    virtual bool IsJoinable() const
    {
        return mIsJoinable;
    }

    // 0x83379C50
    virtual void SuspendTextMessages(bool suspend)
    {
        mHasSuspendedTextMessages = suspend;
    }

    // 0x83379C98
    virtual bool HasSuspendedTextMessages() const
    {
        return mHasSuspendedTextMessages;
    }

    // 0x83379CD0
    virtual void SuspendMessages(bool suspend)
    {
        mHasSuspendedMessages = suspend;
    }

    // 0x83379D18
    virtual bool HasSuspendedMessages() const
    {
        return mHasSuspendedMessages;
    }

    virtual void UpdatePresence();

    // 0x83379D50
    virtual bool IsEmailForwarded() const
    {
        return mIsEmailForwarded;
    }

    // 0x83379D88
    virtual const char *GetForwardedEmail() const
    {
        return mForwardedEmail;
    }

    virtual void SetEmailForwarding(bool forwardEmail, const char *address);

    // 0x83379DB8
    virtual bool IsGagged() const
    {
        // Gagged by a Plasma gag order (HandleGagOrder) or on Xbox (mIsXboxGagged).
        return mIsGagged || mIsXboxGagged;
    }

    CommLocalUserImpl();

    virtual ~CommLocalUserImpl();

    void Clear();

    void SetEmailForwardingData(bool forwardEmail, const char *address);

    void HandleGagOrder(bool isGagged);

    void UpdatePresenceCb(Transaction *response, void *);

    void SetEmailForwardingCb(Transaction *response, void *);

    void SetFullname(const char *fullname, __int64 localUserId);

    // 0x83374D60
    const char *GetDomain() const
    {
        return mDomain;
    }

    const char *GetSubDomain() const;

    // 0x833776B8
    const char *GetResourceString() const
    {
        return mResource;
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_COMMUNICATOR_COMMUSERIMPL_H
