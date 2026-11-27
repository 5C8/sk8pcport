// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::MessengerService, the interface of the Plasma messenger service (presence, roster, game
/// invites, messages), and the messenger transaction results that read a reply or notice.

#ifndef FESL_INTERNAL_MESSENGERSERVICE_H
#define FESL_INTERNAL_MESSENGERSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/feslgeneral.h"
#include "fesl/messengertypes.h"
#include "fesl/service.h"
#include "fesl/transaction.h"

#include <string.h>

namespace Fesl {

class ServiceHubImpl;

/// Admin notice from the messenger server (boot, gag, ungag, duplicate login) and its time ("SECS").
class MessengerAdminResult
{
    Transaction *mTransaction;
    char mType[128];
    int mTime;

public:
    // 0x83377A68
    MessengerAdminResult(Transaction *ft)
    : mTransaction(ft)
    {
        // Only 8 characters of the type are read, although mType holds 128.
        mTransaction->GetString("TYPE", mType, 8);
        mTime = mTransaction->GetInt("SECS", 0);
    }

    // 0x83377AE8
    MessengerAdminType GetType() const
    {
        if (strcmp("BOOT", mType) == 0)
            return MESSENGER_ADMIN_BOOT;
        if (strcmp("GAG", mType) == 0)
            return MESSENGER_ADMIN_GAG;
        if (strcmp("UNGAG", mType) == 0)
            return MESSENGER_ADMIN_UNGAG;
        if (strcmp("DUPL", mType) == 0)
            return MESSENGER_ADMIN_DUPLICATE;
        return MESSENGER_ADMIN_UNKNOWN;
    }

    int GetTime() const;
};

/// Reply to a messenger Authenticate: the user name, title name and title id the session runs under.
class MessengerAuthenticateResult
{
    Transaction *mTransaction;
    char mUser[128];
    char mTitle[128];
    unsigned int mTitleId;

public:
    // 0x83376FD0
    MessengerAuthenticateResult(Transaction *ft)
    : mTransaction(ft)
    {
        mTransaction->GetString("USER", mUser, sizeof(mUser));
        if (!mTransaction->GetString("TITL", mTitle, sizeof(mTitle)))
            mTitle[0] = '\0';
        mTitleId = mTransaction->GetInt("TIID", 0);
    }

    // 0x83377088
    char *GetUser()
    {
        return mUser;
    }

    // 0x833770B8
    const char *GetTitle() const
    {
        return mTitle;
    }

    // 0x833770E8
    unsigned int GetTitleId() const
    {
        return mTitleId;
    }
};

/// Reply to a messenger Broadcast: the errors the server reported ("ERRS"), empty when none.
class MessengerBroadcastResult
{
    Transaction *mTransaction;
    char mErrors[256];

public:
    // 0x83377850
    MessengerBroadcastResult(Transaction *ft)
    : mTransaction(ft)
    {
        if (!mTransaction->GetString("ERRS", mErrors, sizeof(mErrors)))
            mErrors[0] = '\0';
    }

    // 0x833778C8
    char *GetErrors()
    {
        return mErrors;
    }
};

/// Reply to a messenger FindUsers: the number of users found; each then arrives as a
/// MessengerUserResult.
class MessengerFindUsersResult
{
    Transaction *mTransaction;
    int mSize;

public:
    // 0x833776E8
    MessengerFindUsersResult(Transaction *ft)
    : mTransaction(ft)
    {
        mSize = mTransaction->GetInt("SIZE", 0);
    }

    // 0x83377748
    int GetSize()
    {
        return mSize;
    }
};

/// Game invite notice: host and user, invite type (invite, revoke, accept, decline), game session id,
/// title id and the additional info string ("GSTR").
class MessengerGameInviteNoticeResult
{
    Transaction *mTransaction;
    char mHost[128];
    char mUser[128];
    char mType[128];
    Guid mSessionId;
    unsigned int mTitleId;
    char mGeneral[256];

public:
    // 0x83377BA8
    MessengerGameInviteNoticeResult(Transaction *ft)
    {
        char sessionStr[128];

        // Assigned in the body: the binary constructs mSessionId before storing the transaction.
        mTransaction = ft;
        mTransaction->GetString("HOST", mHost, sizeof(mHost));
        mTransaction->GetString("USER", mUser, sizeof(mUser));
        mTransaction->GetString("TYPE", mType, 8);
        mTransaction->GetString("SESS", sessionStr, sizeof(sessionStr));
        mSessionId.SetGuid(sessionStr);
        mTitleId = mTransaction->GetInt("TIID", 0);
        if (!mTransaction->GetString("GSTR", mGeneral, sizeof(mGeneral)))
            mGeneral[0] = '\0';
    }

    // 0x83377D08
    char *GetHost()
    {
        return mHost;
    }

    // 0x83377D38
    char *GetUser()
    {
        return mUser;
    }

    // 0x83377D68
    MessengerInviteType GetType()
    {
        // The type is a set of letters; the first one found in this order decides.
        if (mType[0] == '\0')
            return MESSENGER_INVITE_NULL;
        if (strchr(mType, 'I') != NULL)
            return MESSENGER_INVITE_INVITE;
        if (strchr(mType, 'R') != NULL)
            return MESSENGER_INVITE_REVOKE;
        if (strchr(mType, 'A') != NULL)
            return MESSENGER_INVITE_ACCEPT;
        if (strchr(mType, 'D') != NULL)
            return MESSENGER_INVITE_DECLINE;
        return MESSENGER_INVITE_NULL;
    }

    const Guid *GetSessionId();

    unsigned int GetTitleId();

    char *GetAdditionalInfo();
};

/// Reply to a messenger GetEmailForwarding: the forwarding address and whether forwarding is on.
class MessengerGetEmailForwardingResult
{
    Transaction *mTransaction;
    char mEmail[64];
    char mEnabled[8];

public:
    // 0x833773F0
    MessengerGetEmailForwardingResult(Transaction *ft)
    : mTransaction(ft)
    {
        mTransaction->GetString("ADDR", mEmail, sizeof(mEmail));
        mTransaction->GetString("ENAB", mEnabled, sizeof(mEnabled));
    }

    // 0x83377470
    const char *GetEmail() const
    {
        return mEmail;
    }

    // 0x833774A0
    bool IsEnabled() const
    {
        // "T" or "F", as SetEmailForwarding sends it.
        if (mEnabled[0] == 'T')
            return true;
        return false;
    }
};

/// Reply to a messenger GetRoster: the number of roster entries; each then arrives as a
/// MessengerRosterResult.
class MessengerGetRosterResult
{
    Transaction *mTransaction;
    int mSize;

public:
    // 0x83377118
    MessengerGetRosterResult(Transaction *ft)
    : mTransaction(ft)
    {
        mSize = mTransaction->GetInt("SIZE", 0);
    }

    // 0x83377178
    int GetSize()
    {
        return mSize;
    }
};

/// Notice of a change to a mutual roster entry: the user, user id and XUID, group, change (added,
/// deleted, status) and attribute (invite sent or received, textable).
class MessengerMutualRosterNoticeResult
{
    Transaction *mTransaction;
    char mUser[128];
    __int64 mUserId;
    char mGroup[128];
    char mChange[8];
    char mAttribute[8];
    unsigned __int64 mXuid;

public:
    // 0x83377E30
    MessengerMutualRosterNoticeResult(Transaction *ft)
    : mTransaction(ft)
    {
        mTransaction->GetString("USER", mUser, sizeof(mUser));
        mUserId = mTransaction->GetInt64("UID", 0);
        // Up to 256 characters are read, although mGroup holds 128.
        if (!mTransaction->GetString("GROUP", mGroup, 256))
            mGroup[0] = '\0';
        mTransaction->GetString("CHNG", mChange, sizeof(mChange));
        if (!mTransaction->GetString("ATTR", mAttribute, sizeof(mAttribute)))
            mAttribute[0] = '\0';
        mXuid = mTransaction->GetInt64("XUID", 0);
    }

    // 0x83374E50
    char *GetUser()
    {
        return mUser;
    }

    // 0x83374E80
    __int64 GetUserId()
    {
        return mUserId;
    }

    // 0x83374EB0
    unsigned __int64 GetXuid()
    {
        return mXuid;
    }

    char *GetGroup();

    // 0x83374EE0
    MessengerRosterChangeType GetChange()
    {
        if (mChange[0] == '\0')
            return MESSENGER_CHANGE_NULL;
        if (strchr(mChange, 'A') != NULL)
            return MESSENGER_CHANGE_ADDED;
        if (strchr(mChange, 'D') != NULL)
            return MESSENGER_CHANGE_DELETED;
        if (strchr(mChange, 'X') != NULL)
            return MESSENGER_CHANGE_STATUS;
        return MESSENGER_CHANGE_NULL;
    }

    // 0x83379148
    MessengerAttributeType GetStatus()
    {
        if (mAttribute[0] == '\0')
            return MESSENGER_ATTRIBUTE_NULL;
        if (strchr(mAttribute, 'S') != NULL)
            return MESSENGER_ATTRIBUTE_SENT_INVITE;
        if (strchr(mAttribute, 'R') != NULL)
            return MESSENGER_ATTRIBUTE_RECV_INVITE;
        if (strchr(mAttribute, 'T') != NULL)
            return MESSENGER_ATTRIBUTE_TEXTABLE;
        return MESSENGER_ATTRIBUTE_NULL;
    }
};

/// Reply to a messenger Ping: the echoed data, which stays in the transaction's buffer.
class MessengerPingResult
{
    Transaction *mTransaction;

public:
    // 0x833779B8
    MessengerPingResult(Transaction *ft)
    : mTransaction(ft)
    {
    }

    // 0x833779F8
    char *GetData()
    {
        return mTransaction->GetBuffer();
    }

    // 0x83377A30
    unsigned int GetSize() const
    {
        return mTransaction->GetSize();
    }
};

/// Presence of a user: address (user, domain, resource), status and its texts, game session, title,
/// extra data, attribute flags (MessengerAttributeFlag) and rich presence.
class MessengerPresenceResult
{
    Transaction *mTransaction;
    char mUser[128];
    char mDomain[128];
    char mResource[128];
    char mStatus[8];
    char mStatusText[128];
    char mProductText[128];
    char mSessionId[128];
    char mTitleStr[128];
    unsigned int mTitleId;
    char mExtra[256];
    int mAttributeFlags;
    char mRichPresence[256];

public:
    // 0x83377F60
    MessengerPresenceResult(Transaction *ft)
    : mTransaction(ft)
    {
        char attrString[16];

        mTransaction->GetString("USER", mUser, sizeof(mUser));
        // No domain: the user is on the EA messaging server (GetString left mDomain empty).
        if (!mTransaction->GetString("DOMN", mDomain, sizeof(mDomain)))
            strcat(mDomain, "messaging.ea.com");
        if (!mTransaction->GetString("RSRC", mResource, sizeof(mResource)))
            mResource[0] = '\0';
        mTransaction->GetString("SHOW", mStatus, sizeof(mStatus));
        mTransaction->GetString("STAT", mStatusText, sizeof(mStatusText));
        if (!mTransaction->GetString("PROD", mProductText, sizeof(mProductText)))
            mProductText[0] = '\0';
        if (!mTransaction->GetString("SESS", mSessionId, sizeof(mSessionId)))
            mSessionId[0] = '\0';
        if (!mTransaction->GetString("TITL", mTitleStr, sizeof(mTitleStr)))
            mTitleStr[0] = '\0';
        mTitleId = mTransaction->GetInt("TIID", 0);
        if (!mTransaction->GetString("EXTR", mExtra, sizeof(mExtra)))
            mExtra[0] = '\0';

        // Each letter of the attribute string sets one flag; 'A' sets them all.
        mAttributeFlags = MESSENGER_FLAG_NONE;
        if (mTransaction->GetString("ATTR", attrString, sizeof(attrString)))
        {
            if (strchr(attrString, 'V') != NULL)
                mAttributeFlags |= MESSENGER_FLAG_VOIP;
            if (strchr(attrString, 'J') != NULL)
                mAttributeFlags |= MESSENGER_FLAG_INVITES;
            if (strchr(attrString, 'P') != NULL)
                mAttributeFlags |= MESSENGER_FLAG_SUSPEND;
            if (strchr(attrString, 'D') != NULL)
                mAttributeFlags |= MESSENGER_FLAG_BLOCK_TEXT;
            if (strchr(attrString, 'A') != NULL)
                mAttributeFlags |= MESSENGER_FLAG_ALL;
        }

        if (!mTransaction->GetString("RICH", mRichPresence, sizeof(mRichPresence)))
            mRichPresence[0] = '\0';
    }

    // 0x833782E0
    const char *GetUser() const
    {
        return mUser;
    }

    const char *GetDomain() const;

    const char *GetResource() const;

    // 0x8337A7B0
    MessengerPresenceStatus GetStatus() const
    {
        if (strcmp("DISC", mStatus) == 0)
            return MESSENGER_PRESENCE_OFFLINE;
        if (strcmp("CHAT", mStatus) == 0)
            return MESSENGER_PRESENCE_CHAT;
        if (strcmp("AWAY", mStatus) == 0)
            return MESSENGER_PRESENCE_AWAY;
        if (strcmp("XA", mStatus) == 0)
            return MESSENGER_PRESENCE_XA;
        if (strcmp("DND", mStatus) == 0)
            return MESSENGER_PRESENCE_DND;
        if (strcmp("GAME", mStatus) == 0)
            return MESSENGER_PRESENCE_GAME;
        return MESSENGER_PRESENCE_UNKNOWN;
    }

    const char *GetStatusText() const;

    // 0x8337A8B8
    const char *GetProductText() const
    {
        return mProductText;
    }

    const char *GetSessionId() const;

    // 0x8337A8E8
    const char *GetTitleString() const
    {
        return mTitleStr;
    }

    // 0x8337A918
    const unsigned int GetTitleId() const
    {
        return mTitleId;
    }

    const char *GetExtra() const;

    // 0x8337A948
    const int GetAttributes() const
    {
        return mAttributeFlags;
    }

    // 0x8337A978
    const char *GetRichPresence() const
    {
        return mRichPresence;
    }
};

/// A received message: type (chat or application), sender address, time, subject, body and whether
/// the sender takes no replies.
class MessengerReceiveResult
{
    Transaction *mTransaction;
    char mType[8];
    char mUser[128];
    char mDomain[128];
    char mResource[128];
    int mTime;
    char mSubject[32];
    char mBody[256];
    int mNoReply;

public:
    // 0x83378310
    MessengerReceiveResult(Transaction *ft)
    : mTransaction(ft)
    {
        mTransaction->GetString("TYPE", mType, sizeof(mType));
        mTransaction->GetString("USER", mUser, sizeof(mUser));
        // No domain: the sender is on the EA messaging server (GetString left mDomain empty).
        if (!mTransaction->GetString("DOMN", mDomain, sizeof(mDomain)))
            strcat(mDomain, "messaging.ea.com");
        if (!mTransaction->GetString("RSRC", mResource, sizeof(mResource)))
            mResource[0] = '\0';
        mTime = mTransaction->GetInt("TIME", 1);
        mTransaction->GetString("SUBJ", mSubject, sizeof(mSubject));
        mTransaction->GetString("BODY", mBody, sizeof(mBody));
        mNoReply = mTransaction->GetInt("NOREPLY", 1);
    }

    // 0x83378488
    MessengerMessageType GetType() const
    {
        switch (mType[0])
        {
        case 'C':
            return MESSENGER_MESSAGE_CHAT;
        case 'A':
            return MESSENGER_MESSAGE_APP;
        default:
            return MESSENGER_MESSAGE_UNKNOWN;
        }
    }

    // 0x833754B8
    const char *GetUser() const
    {
        return mUser;
    }

    const char *GetDomain() const;

    const char *GetResource() const;

    // 0x833754E8
    int GetTime() const
    {
        return mTime;
    }

    // 0x83375518
    const char *GetSubject() const
    {
        return mSubject;
    }

    // 0x83375548
    const char *GetBody() const
    {
        return mBody;
    }

    bool NoReply() const;
};

/// One roster entry: the user, user id and XUID, address (domain, resource), group and attribute
/// (blocked, voice, invites, invite sent or received, textable).
class MessengerRosterResult
{
    Transaction *mTransaction;
    char mUser[128];
    __int64 mUserId;
    char mDomain[128];
    char mResource[128];
    char mGroup[256];
    char mAttribute[8];
    unsigned __int64 mXuid;

public:
    // 0x833771A8
    MessengerRosterResult(Transaction *ft)
    : mTransaction(ft)
    {
        mTransaction->GetString("USER", mUser, sizeof(mUser));
        mUserId = mTransaction->GetInt64("UID", 0);
        // No domain: the user is on the EA messaging server (GetString left mDomain empty).
        if (!mTransaction->GetString("DOMN", mDomain, sizeof(mDomain)))
            strcat(mDomain, "messaging.ea.com");
        if (!mTransaction->GetString("RSRC", mResource, sizeof(mResource)))
            mResource[0] = '\0';
        if (!mTransaction->GetString("GROUP", mGroup, sizeof(mGroup)))
            mGroup[0] = '\0';
        // A missing attribute clears mGroup, not mAttribute (GetString already left mAttribute empty).
        if (!mTransaction->GetString("ATTR", mAttribute, sizeof(mAttribute)))
            mGroup[0] = '\0';
        mXuid = mTransaction->GetInt64("XUID", 0);
    }

    // 0x83378FB0
    char *GetUser()
    {
        return mUser;
    }

    // 0x83378FE0
    __int64 GetUserId()
    {
        return mUserId;
    }

    // 0x83379010
    unsigned __int64 GetXuid()
    {
        return mXuid;
    }

    char *GetDomain();

    char *GetResource();

    char *GetGroup();

    // 0x83379040
    MessengerAttributeType GetAttribute()
    {
        if (mAttribute[0] == '\0')
            return MESSENGER_ATTRIBUTE_NULL;
        if (strchr(mAttribute, 'A') != NULL)
            return MESSENGER_ATTRIBUTE_BLOCK_ALL;
        if (strchr(mAttribute, 'M') != NULL)
            return MESSENGER_ATTRIBUTE_VOIP;
        if (strchr(mAttribute, 'I') != NULL)
            return MESSENGER_ATTRIBUTE_INVITES;
        if (strchr(mAttribute, 'S') != NULL)
            return MESSENGER_ATTRIBUTE_SENT_INVITE;
        if (strchr(mAttribute, 'R') != NULL)
            return MESSENGER_ATTRIBUTE_RECV_INVITE;
        if (strchr(mAttribute, 'T') != NULL)
            return MESSENGER_ATTRIBUTE_TEXTABLE;
        return MESSENGER_ATTRIBUTE_NULL;
    }
};

/// Interface of the Plasma messenger service (implemented by MessengerServiceImpl): each call starts a
/// messenger transaction on the given Transaction.
class MessengerService : public Service
{
public:
    virtual ~MessengerService();

    // Source order (the PDB lists overloads in vtable order, last declared first).
    virtual void Authenticate(Transaction *, const char *, const char *, const char *, const char *, const char *) = 0;

    virtual void Authenticate(Transaction *, const char *, const char *, const char *, const char *, const char *, const char *) = 0;

    virtual void Disconnect(Transaction *) = 0;

    virtual void FindUsers(Transaction *, const char *, const char *, const char *, bool, int) = 0;

    virtual void AddPresence(Transaction *, const char *) = 0;

    virtual void DelPresence(Transaction *, const char *) = 0;

    virtual void SetPresence(Transaction *, const char *, MessengerPresenceStatus, const char *, const char *, int, const Guid *, const char *, int, const char *) = 0;

    virtual void AddRoster(Transaction *, MessengerRosterType, const char *, const char *, const char *, bool, MessengerAttributeType) = 0;

    virtual void AddRosterRequest(Transaction *, const char *, const char *, const char *, bool, int, int, const void *) = 0;

    virtual void AddRosterResponse(Transaction *, const char *, const char *, MessengerRosterResponse, bool) = 0;

    virtual void XblUpdateMuteList(Transaction *, const char *, const char *, const char *) = 0;

    virtual void XblUpdateFriendsList(Transaction *, const char *) = 0;

    virtual void DelRoster(Transaction *, MessengerRosterType, const char *, const char *, const char *, bool) = 0;

    virtual void DelRosterMutual(Transaction *, const char *, const char *, const char *) = 0;

    virtual void GetRoster(Transaction *, MessengerRosterType, const char *, const char *, bool, bool) = 0;

    virtual void GameInviteRequest(Transaction *, const char *, int, int, const char *, const char *, int, int, const void *) = 0;

    virtual void GameInviteResponse(Transaction *, const char *, const char *, MessengerInviteResponse) = 0;

    virtual void CancelGameInvite(Transaction *, const char *, const char *, int) = 0;

    virtual void Send(Transaction *, MessengerMessageType, const char *, const char *, const char *, int) = 0;

    virtual void Broadcast(Transaction *, MessengerMessageType, const char *, const char *, const char *, int) = 0;

    virtual void SetEmailForwarding(Transaction *, const char *, bool) = 0;

    virtual void GetEmailForwarding(Transaction *) = 0;

    virtual void Ping(Transaction *, char *, unsigned int) = 0;
};

/// One user found by FindUsers: user name, domain and resource.
class MessengerUserResult
{
    Transaction *mTransaction;
    char mUser[128];
    char mDomain[128];
    char mResource[128];

public:
    // 0x83377778
    MessengerUserResult(Transaction *ft)
    : mTransaction(ft)
    {
        mTransaction->GetString("USER", mUser, sizeof(mUser));
        // No domain: the user is on the EA messaging server (GetString left mDomain empty).
        if (!mTransaction->GetString("DOMN", mDomain, sizeof(mDomain)))
            strcat(mDomain, "messaging.ea.com");
        if (!mTransaction->GetString("RSRC", mResource, sizeof(mResource)))
            mResource[0] = '\0';
    }

    // 0x83374FF8
    char *GetUser()
    {
        return mUser;
    }

    char *GetDomain();

    char *GetResource();
};

Service *CreateMessengerService(ServiceHubImpl *shi);

// The kinds of the messenger's server notifications (defined in messengerservice.cpp; CommunicatorImpl registers its
// handlers for them).
extern TransactionKind MESSENGER_TXN_USER;
extern TransactionKind MESSENGER_TXN_GET_PRESENCE;
extern TransactionKind MESSENGER_TXN_MUTUAL_ROSTER_NOTICE;
extern TransactionKind MESSENGER_TXN_ROSTER;
extern TransactionKind MESSENGER_TXN_GAME_INVITE_NOTICE;
extern TransactionKind MESSENGER_TXN_RECEIVE;
extern TransactionKind MESSENGER_TXN_ADMIN;
extern TransactionKind MESSENGER_TXN_PING;

} // namespace Fesl

#endif // FESL_INTERNAL_MESSENGERSERVICE_H
