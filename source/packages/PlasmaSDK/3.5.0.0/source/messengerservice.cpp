// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::MessengerServiceImpl: the Fesl messenger service ("msgr": authentication, presence, rosters, game invites,
/// messages, e-mail forwarding, ping), which writes the messenger requests into transactions.

#include "lobbybase64.h"
#include "fesl/debug.h"
#include "fesl/feslgeneral.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/messengerservice.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/util.h"

#include <string.h>

namespace Fesl {

// The service's name in its transaction kinds.
const char *MESSENGER_SERVICE_NAME = "msgr";

// The service's transactions (MessengerServiceImpl::Init gives each its four-character kind).

TransactionKind MESSENGER_TXN_AUTHENTICATE;
TransactionKind MESSENGER_TXN_DISCONNECT;
TransactionKind MESSENGER_TXN_FIND_USERS;
TransactionKind MESSENGER_TXN_USER;
TransactionKind MESSENGER_TXN_ADD_PRESENCE;
TransactionKind MESSENGER_TXN_DEL_PRESENCE;
TransactionKind MESSENGER_TXN_SET_PRESENCE;
TransactionKind MESSENGER_TXN_GET_PRESENCE;
TransactionKind MESSENGER_TXN_ADD_ROSTER;
TransactionKind MESSENGER_TXN_ADD_ROSTER_REQUEST;
TransactionKind MESSENGER_TXN_ADD_ROSTER_RESPONSE;
TransactionKind MESSENGER_TXN_DEL_ROSTER;
TransactionKind MESSENGER_TXN_DEL_ROSTER_MUTUAL;
TransactionKind MESSENGER_TXN_MUTUAL_ROSTER_NOTICE;
TransactionKind MESSENGER_TXN_GET_ROSTER;
TransactionKind MESSENGER_TXN_ROSTER;
TransactionKind MESSENGER_TXN_UPDATE_MUTED_LIST;
TransactionKind MESSENGER_TXN_UPDATE_PRESENCE;
TransactionKind MESSENGER_TXN_GAME_INVITE_REQUEST;
TransactionKind MESSENGER_TXN_GAME_INVITE_RESPONSE;
TransactionKind MESSENGER_TXN_CANCEL_GAME_INVITE;
TransactionKind MESSENGER_TXN_GAME_INVITE_NOTICE;
TransactionKind MESSENGER_TXN_SEND;
TransactionKind MESSENGER_TXN_RECEIVE;
TransactionKind MESSENGER_TXN_BROADCAST;
TransactionKind MESSENGER_TXN_SET_EMAIL_FORWARDING;
TransactionKind MESSENGER_TXN_GET_EMAIL_FORWARDING;
TransactionKind MESSENGER_TXN_ADMIN;
TransactionKind MESSENGER_TXN_PING;
const TransactionKind *gMessengerServiceTxnKinds[30] = { &MESSENGER_TXN_AUTHENTICATE, &MESSENGER_TXN_DISCONNECT,
    &MESSENGER_TXN_FIND_USERS, &MESSENGER_TXN_USER, &MESSENGER_TXN_ADD_PRESENCE, &MESSENGER_TXN_DEL_PRESENCE,
    &MESSENGER_TXN_SET_PRESENCE, &MESSENGER_TXN_GET_PRESENCE, &MESSENGER_TXN_ADD_ROSTER, &MESSENGER_TXN_ADD_ROSTER_RESPONSE,
    &MESSENGER_TXN_ADD_ROSTER_REQUEST, &MESSENGER_TXN_DEL_ROSTER, &MESSENGER_TXN_DEL_ROSTER_MUTUAL,
    &MESSENGER_TXN_MUTUAL_ROSTER_NOTICE, &MESSENGER_TXN_GET_ROSTER, &MESSENGER_TXN_ROSTER, &MESSENGER_TXN_UPDATE_MUTED_LIST,
    &MESSENGER_TXN_UPDATE_PRESENCE, &MESSENGER_TXN_GAME_INVITE_REQUEST, &MESSENGER_TXN_GAME_INVITE_RESPONSE,
    &MESSENGER_TXN_CANCEL_GAME_INVITE, &MESSENGER_TXN_GAME_INVITE_NOTICE, &MESSENGER_TXN_SEND, &MESSENGER_TXN_RECEIVE,
    &MESSENGER_TXN_BROADCAST, &MESSENGER_TXN_SET_EMAIL_FORWARDING, &MESSENGER_TXN_GET_EMAIL_FORWARDING, &MESSENGER_TXN_ADMIN,
    &MESSENGER_TXN_PING };  // NULL-terminated

/// Implementation of the messenger service (12 bytes; every member is private, it is used through the interface): each
/// call clears the transaction, sets its four-character kind and writes the request's fields (four-letter names).
/// The transactions go out over the messenger connection (GetTransactor).
class MessengerServiceImpl : private MessengerService, private ServiceImpl
{
    friend Service *CreateMessengerService(ServiceHubImpl *shi);
    static bool mInitialized;





























    // 0x832672F0
    MessengerServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x83267360
    void Init()
    {
        if (!mInitialized)
        {
            MESSENGER_TXN_AUTHENTICATE.Init(MESSENGER_SERVICE_NAME, 'AUTH');
            MESSENGER_TXN_DISCONNECT.Init(MESSENGER_SERVICE_NAME, 'DISC');
            MESSENGER_TXN_FIND_USERS.Init(MESSENGER_SERVICE_NAME, 'USCH');
            MESSENGER_TXN_USER.Init(MESSENGER_SERVICE_NAME, 'USER');
            MESSENGER_TXN_ADD_PRESENCE.Init(MESSENGER_SERVICE_NAME, 'PADD');
            MESSENGER_TXN_DEL_PRESENCE.Init(MESSENGER_SERVICE_NAME, 'PDEL');
            MESSENGER_TXN_SET_PRESENCE.Init(MESSENGER_SERVICE_NAME, 'PSET');
            MESSENGER_TXN_GET_PRESENCE.Init(MESSENGER_SERVICE_NAME, 'PGET');
            MESSENGER_TXN_ADD_ROSTER.Init(MESSENGER_SERVICE_NAME, 'RADD');
            MESSENGER_TXN_ADD_ROSTER_REQUEST.Init(MESSENGER_SERVICE_NAME, 'RADM');
            MESSENGER_TXN_ADD_ROSTER_RESPONSE.Init(MESSENGER_SERVICE_NAME, 'RRSP');
            MESSENGER_TXN_DEL_ROSTER.Init(MESSENGER_SERVICE_NAME, 'RDEL');
            MESSENGER_TXN_DEL_ROSTER_MUTUAL.Init(MESSENGER_SERVICE_NAME, 'RDEM');
            MESSENGER_TXN_MUTUAL_ROSTER_NOTICE.Init(MESSENGER_SERVICE_NAME, 'RNOT');
            MESSENGER_TXN_GET_ROSTER.Init(MESSENGER_SERVICE_NAME, 'RGET');
            MESSENGER_TXN_ROSTER.Init(MESSENGER_SERVICE_NAME, 'ROST');
            MESSENGER_TXN_UPDATE_MUTED_LIST.Init(MESSENGER_SERVICE_NAME, 'MLST');
            MESSENGER_TXN_UPDATE_PRESENCE.Init(MESSENGER_SERVICE_NAME, 'TCKL');
            MESSENGER_TXN_GAME_INVITE_REQUEST.Init(MESSENGER_SERVICE_NAME, 'GINV');
            MESSENGER_TXN_GAME_INVITE_RESPONSE.Init(MESSENGER_SERVICE_NAME, 'GRSP');
            MESSENGER_TXN_CANCEL_GAME_INVITE.Init(MESSENGER_SERVICE_NAME, 'GRVK');
            MESSENGER_TXN_GAME_INVITE_NOTICE.Init(MESSENGER_SERVICE_NAME, 'GNOT');
            MESSENGER_TXN_SEND.Init(MESSENGER_SERVICE_NAME, 'SEND');
            MESSENGER_TXN_RECEIVE.Init(MESSENGER_SERVICE_NAME, 'RECV');
            MESSENGER_TXN_BROADCAST.Init(MESSENGER_SERVICE_NAME, 'BRDC');
            MESSENGER_TXN_SET_EMAIL_FORWARDING.Init(MESSENGER_SERVICE_NAME, 'EPST');
            MESSENGER_TXN_GET_EMAIL_FORWARDING.Init(MESSENGER_SERVICE_NAME, 'EPGT');
            MESSENGER_TXN_ADMIN.Init(MESSENGER_SERVICE_NAME, 'ADMN');
            MESSENGER_TXN_PING.Init(MESSENGER_SERVICE_NAME, 'PING');
            mInitialized = true;
        }
    }
    /// Clears ft for a request of kind txnKind; messenger requests go out once the connection is up.
    // 0x83267870
    void InitTxn(Transaction *ft, const int txnKind)
    {
        ft->Clear();
        ft->SetKind(txnKind);
        ft->SetAllowedServiceState(kFeslConnConnected);
    }

    /// Logs in with a login key (lkey) instead of a user name and password.
    // 0x83267748
    virtual void Authenticate(Transaction *ft, const char *lkey, const char *sku, const char *version, const char *presence, const char *resource)
    {
        InitTxn(ft, 'AUTH');
        ft->AddString("LKEY", lkey);
        ft->AddString("PROD", sku);
        ft->AddString("VERS", version);
        ft->AddString("PRES", presence);
        if (resource != NULL && resource[0] != 0)
        {
            ft->AddString("RSRC", resource);
        }

        else
        {
            FESL_VERIFY(false && "No resource string specified!");
        }
    }


    // 0x832678B8
    virtual void Authenticate(Transaction *ft, const char *user, const char *password, const char *sku, const char *version, const char *presence, const char *resource)
    {
        InitTxn(ft, 'AUTH');
        ft->AddString("USER", user);
        ft->AddString("PASS", password);
        ft->AddString("PROD", sku);
        ft->AddString("VERS", version);
        ft->AddString("PRES", presence);
        if (resource != NULL && resource[0] != 0)
        {
            ft->AddString("RSRC", resource);
        }

        else
        {
            FESL_VERIFY(false && "No resource string specified!");
        }
    }

    // 0x832679F8
    virtual void Disconnect(Transaction *ft)
    {
        InitTxn(ft, 'DISC');
    }

    /// Searches users by name prefix (in a domain and resource when given); distinct and max limit the answer.
    // 0x83267A30
    virtual void FindUsers(Transaction *ft, const char *prefix, const char *domain, const char *resource, bool distinct, int max)
    {
        InitTxn(ft, 'USCH');
        ft->AddString("USER", prefix);
        if (domain != NULL && strlen(domain) > 0)
            ft->AddString("DOMN", domain);

        if (resource != NULL && strlen(resource) > 0)
            ft->AddString("RSRC", resource);

        if (distinct)
            ft->AddString("DIST", "T");
        else
            ft->AddString("DIST", "F");

        ft->AddInt("MAXR", max);
    }

    // 0x83267B48
    virtual void AddPresence(Transaction *ft, const char *user)
    {
        InitTxn(ft, 'PADD');
        ft->AddString("USER", user);
    }

    // 0x83267B98
    virtual void DelPresence(Transaction *ft, const char *user)
    {
        InitTxn(ft, 'PDEL');
        ft->AddString("USER", user);
    }


    /// Sets the user's presence: status (SHOW), status and product text, attribute flags (as the letters V, J, P, D), game
    /// session, title and extra data; the optional fields only when given.
    // 0x83267BE8
    virtual void SetPresence(Transaction *ft, const char *resource, MessengerPresenceStatus status, const char *statusText, const char *productText, int attributes, const Guid *sessionId, const char *titleStr, int titleId, const char *extra)
    {
        InitTxn(ft, 'PSET');
        if (resource != NULL)
            ft->AddString("RSRC", resource);

        switch (status)
        {
            case MESSENGER_PRESENCE_CHAT:    ft->AddString("SHOW", "CHAT"); break;
            case MESSENGER_PRESENCE_AWAY:    ft->AddString("SHOW", "AWAY"); break;
            case MESSENGER_PRESENCE_XA:      ft->AddString("SHOW", "XA"); break;
            case MESSENGER_PRESENCE_DND:     ft->AddString("SHOW", "DND"); break;
            case MESSENGER_PRESENCE_GAME:    ft->AddString("SHOW", "GAME"); break;
            case MESSENGER_PRESENCE_OFFLINE: ft->AddString("SHOW", "DISC"); break;
            default:                         FESL_VERIFY(false && "Bad presence state."); break;
        }
        ft->AddString("STAT", statusText);
        if (productText != NULL)
            ft->AddString("PROD", productText);

        if (attributes != 0)
        {
            char attrstr[5] = "";
            if (Utilities::CheckFlags(attributes, MESSENGER_FLAG_VOIP))
                strcat(attrstr, "V");

            if (Utilities::CheckFlags(attributes, MESSENGER_FLAG_INVITES))
                strcat(attrstr, "J");

            if (Utilities::CheckFlags(attributes, MESSENGER_FLAG_SUSPEND))
                strcat(attrstr, "P");

            if (Utilities::CheckFlags(attributes, MESSENGER_FLAG_BLOCK_TEXT))
                strcat(attrstr, "D");

            ft->AddString("ATTR", attrstr);
        }

        // The game session, as its GUID text.
        if (sessionId != NULL && sessionId->GetGuid() != NULL)
            ft->AddString("SESS", sessionId->GetGuid());

        // The title: its name and its numeric id; then the game's own extra data.
        // (Each one is optional: a NULL or 0 leaves the field out, and the server keeps what the user's presence
        // had.)






        if (titleStr != NULL)
            ft->AddString("TITL", titleStr);

        if (titleId != 0)
            ft->AddInt("TIID", titleId);


        if (extra != NULL)
            ft->AddString("EXTR", extra);

    }

    /// Adds user to the buddy or ignore list (LIST B/I), with a group, a resource, presence and an attribute (A: block
    /// all, M: voice, I: invites); the entry replaces an existing one (RPLC).
    // 0x83268000
    virtual void AddRoster(Transaction *ft, MessengerRosterType type, const char *user, const char *group, const char *resource, bool presence, MessengerAttributeType attribute)
    {
        InitTxn(ft, 'RADD');
        switch (type)
        {
            case MESSENGER_ROSTER_BUDDY:  ft->AddString("LIST", "B"); break;
            case MESSENGER_ROSTER_IGNORE: ft->AddString("LIST", "I"); break;
            default:                      FESL_VERIFY(false && "Bad roster type"); break;
        }
        ft->AddString("USER", user);
        if (group != NULL)
            ft->AddString("GROUP", group);

        if (resource != NULL)
            ft->AddString("LRSC", resource);

        ft->AddString("PRES", presence ? "Y" : "N");
        if (attribute != MESSENGER_ATTRIBUTE_NULL)
        {
            char attrstr[4] = "";
            if (attribute == MESSENGER_ATTRIBUTE_BLOCK_ALL)
                strcat(attrstr, "A");

            else if (attribute == MESSENGER_ATTRIBUTE_VOIP)
                strcat(attrstr, "M");

            else if (attribute == MESSENGER_ATTRIBUTE_INVITES)
                strcat(attrstr, "I");

            ft->AddString("ATTR", attrstr);
        }
        ft->AddString("RPLC", "Y");
    }


    /// Asks user to become a mutual buddy, with an optional voice message (Base64EncodeVoiceAttachment).
    // 0x83268290
    virtual void AddRosterRequest(Transaction *ft, const char *user, const char *group, const char *resource, bool presence, int voiceDuration, int voiceDataLength, const void *voiceData)
    {
        InitTxn(ft, 'RADM');
        ft->AddString("USER", user);
        if (group != NULL)
            ft->AddString("GROUP", group);

        if (resource != NULL)
            ft->AddString("LRSC", resource);

        ft->AddString("PRES", presence ? "Y" : "N");

        // The voice message, when there is one.
        if (voiceDuration > 0 && voiceDataLength > 0 && voiceData != NULL)
        {
            Base64EncodeVoiceAttachment(ft, voiceDuration, voiceDataLength, voiceData);
        }
    }

    /// Answers a buddy request of user (ANSW Y, N or B); presence only goes with a yes.
    // 0x832683B8
    virtual void AddRosterResponse(Transaction *ft, const char *user, const char *resource, MessengerRosterResponse response, bool presence)
    {
        InitTxn(ft, 'RRSP');
        ft->AddString("USER", user);
        if (resource != NULL)
            ft->AddString("LRSC", resource);

        // (B: blocked, the user is ignored from now on.)
        switch (response)
        {
            case MESSENGER_RESPONSE_YES:
            {
                ft->AddString("ANSW", "Y");
                break;
            }
            case MESSENGER_RESPONSE_NO:
            {
                ft->AddString("ANSW", "N");
                break;
            }
            case MESSENGER_RESPONSE_IGNORE:
            {
                ft->AddString("ANSW", "B");
                break;
            }
        }
        if (response == MESSENGER_RESPONSE_YES)
            ft->AddString("PRES", presence ? "Y" : "N");

    }

    /// Updates the Xbox LIVE mute list (users: the list as text).
    // 0x83268518
    virtual void XblUpdateMuteList(Transaction *ft, const char *users, const char *group, const char *resource)
    {
        InitTxn(ft, 'MLST');
        ft->AddString("USER", users);
        if (group != NULL)
            ft->AddString("GROUP", group);

        if (resource != NULL)
            ft->AddString("LRSC", resource);

    }

    // 0x832685B0
    virtual void XblUpdateFriendsList(Transaction *ft, const char *users)
    {
        InitTxn(ft, 'TCKL');
        if (users != NULL)
            ft->AddString("USER", users);

    }


    // 0x83268610
    virtual void DelRoster(Transaction *ft, MessengerRosterType type, const char *user, const char *group, const char *resource, bool presence)
    {
        InitTxn(ft, 'RDEL');
        switch (type)
        {
            case MESSENGER_ROSTER_BUDDY:  ft->AddString("LIST", "B"); break;
            case MESSENGER_ROSTER_IGNORE: ft->AddString("LIST", "I"); break;
            default:                      FESL_VERIFY(false && "Bad roster type"); break;
        }
        ft->AddString("USER", user);
        if (group != NULL && strlen(group) > 0)
            ft->AddString("GROUP", group);

        if (resource != NULL && strlen(resource) > 0)
            ft->AddString("LRSC", resource);

        ft->AddString("PRES", presence ? "Y" : "N");
    }


    // 0x832687C8
    virtual void DelRosterMutual(Transaction *ft, const char *user, const char *group, const char *resource)
    {
        InitTxn(ft, 'RDEM');
        ft->AddString("USER", user);
        if (group != NULL && strlen(group) > 0)
            ft->AddString("GROUP", group);

        if (resource != NULL && strlen(resource) > 0)
            ft->AddString("LRSC", resource);

    }

    // 0x83268880
    virtual void GetRoster(Transaction *ft, MessengerRosterType type, const char *group, const char *resource, bool presence, bool pending)
    {
        InitTxn(ft, 'RGET');
        switch (type)
        {
            case MESSENGER_ROSTER_BUDDY:  ft->AddString("LIST", "B"); break;
            case MESSENGER_ROSTER_IGNORE: ft->AddString("LIST", "I"); break;
            default:                      FESL_VERIFY(false && "Bad roster type"); break;
        }
        if (group != NULL && strlen(group) > 0)
            ft->AddString("GROUP", group);

        if (resource != NULL && strlen(resource) > 0)
            ft->AddString("LRSC", resource);

        ft->AddString("PRES", presence ? "Y" : "N");
        ft->AddString("PEND", pending ? "Y" : "N");
    }


    /// Invites user to a game session (title id, resource, additional text), with an optional voice message.
    // 0x83268A68
    virtual void GameInviteRequest(Transaction *ft, const char *user, int sessionId, int titleId, const char *resource, const char *additionalInfo, int voiceDuration, int voiceDataLength, const void *voiceData)
    {
        InitTxn(ft, 'GINV');
        ft->AddString("USER", user);

        ft->AddInt("SESS", sessionId);
        if (titleId != 0)
            ft->AddInt("TITL", titleId);
        if (resource != NULL)
            ft->AddString("RSRC", resource);
        if (additionalInfo != NULL && strlen(additionalInfo) > 0)
            ft->AddString("GSTR", additionalInfo);

        // The voice message, when there is one.
        if (voiceDuration > 0 && voiceDataLength > 0 && voiceData != NULL)
        {
            Base64EncodeVoiceAttachment(ft, voiceDuration, voiceDataLength, voiceData);
        }
    }

    /// Answers a game invite of user (ANSW Y, N or R: remove).
    // 0x83268B88
    virtual void GameInviteResponse(Transaction *ft, const char *user, const char *resource, MessengerInviteResponse response)
    {
        InitTxn(ft, 'GRSP');
        ft->AddString("USER", user);
        switch (response)
        {
            case MESSENGER_INVITE_YES:
            {
                ft->AddString("ANSW", "Y");
                break;
            }
            case MESSENGER_INVITE_NO:
            {
                ft->AddString("ANSW", "N");
                break;
            }
            case MESSENGER_INVITE_REMOVE:
            {
                ft->AddString("ANSW", "R");
                break;
            }
        }
        if (resource != NULL)
            ft->AddString("RSRC", resource);
    }


    // 0x83268C98
    virtual void CancelGameInvite(Transaction *ft, const char *user, const char *resource, int sessionId)
    {
        InitTxn(ft, 'GRVK');
        ft->AddString("USER", user);
        ft->AddInt("SESS", sessionId);
        if (resource != NULL)
            ft->AddString("RSRC", resource);
    }

    /// Sends a chat or application message (TYPE C/A) to user; secs: how long it is kept.
    // 0x83268D28
    virtual void Send(Transaction *ft, MessengerMessageType type, const char *user, const char *subject, const char *body, int secs)
    {
        InitTxn(ft, 'SEND');
        switch (type)
        {
            case MESSENGER_MESSAGE_CHAT: ft->AddString("TYPE", "C"); break;
            case MESSENGER_MESSAGE_APP:  ft->AddString("TYPE", "A"); break;
            default:                     FESL_VERIFY(false && "Bad message type"); break;
        }
        ft->AddString("USER", user);
        ft->AddString("SUBJ", subject);
        ft->AddString("BODY", body);
        ft->AddInt("SECS", secs);
    }

    /// Send to several users (users: the list as text).
    // 0x83268E80
    virtual void Broadcast(Transaction *ft, MessengerMessageType type, const char *users, const char *subject, const char *body, int secs)
    {
        InitTxn(ft, 'BRDC');
        switch (type)
        {
            case MESSENGER_MESSAGE_CHAT: ft->AddString("TYPE", "C"); break;
            case MESSENGER_MESSAGE_APP:  ft->AddString("TYPE", "A"); break;
            default:                     FESL_VERIFY(false && "Bad message type"); break;
        }
        ft->AddString("USER", users);
        ft->AddString("SUBJ", subject);
        ft->AddString("BODY", body);
        ft->AddInt("SECS", secs);
    }


    // 0x83268FD8
    virtual void SetEmailForwarding(Transaction *ft, const char *email, bool enable)
    {
        InitTxn(ft, 'EPST');
        if (email != NULL && strlen(email) > 0)
            ft->AddString("ADDR", email);
        if (enable)
            ft->AddString("ENAB", "T");
        else
            ft->AddString("ENAB", "F");

    }

    // 0x83269088
    virtual void GetEmailForwarding(Transaction *ft)
    {
        InitTxn(ft, 'EPGT');
    }

    // 0x832690C0
    virtual void Ping(Transaction *ft, char *buf, unsigned int size)
    {
        InitTxn(ft, 'PING');
        ft->SetBuffer(buf);
        ft->SetSize(size);
    }

    // 0x83269148
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetMessengerConnTransactor();
    }
    /// The kind of a messenger transaction, by its four-character kind; NULL if it is none of the service's.
    // 0x832691C0
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        int txnKind;

        if ((txnKind = ft->GetKind()) == -1)
        {
            return NULL;
        }

        for (const TransactionKind **ftkpp = gMessengerServiceTxnKinds; *ftkpp != NULL; ftkpp++)
        {
            int curKind = (*ftkpp)->GetTransactionKind();
            if (curKind == txnKind)
            {
                return *ftkpp;
            }
        }

        return NULL;
    }
    /// terminating 0), encoded in a temporary buffer.
    // 0x832692B0
    static void Base64EncodeVoiceAttachment(Transaction *ft, int duration, int dataLength, const void *data)
    {
        // (Duration in the units the caller gives; length in bytes before encoding.)


        ft->AddInt("VLEN", dataLength);
        ft->AddInt("VDUR", duration);

        // Base64 makes 4 characters of every 3 bytes (the last group padded); the buffer takes the terminating 0 too.
        // LobbyBase64Encode writes it.





        char *tempBuffer = NULL;
        int base64Size = ((dataLength + 2) / 3) * 4;
        tempBuffer = (char *)AllocatorImpl::InternalInstance()->Alloc(base64Size + 1, ALLOCATION_TYPE_TEMPORARY_USE);
        if (tempBuffer == NULL)
        {
            Debug::Instance()->Logf(0, "--- out of memory\n");
            FESL_VERIFY(false && "Out of Memory");
            return;
        }

        LobbyBase64Encode(dataLength, (const char *)data, tempBuffer);

        ft->AddDataBlock("VDAT", tempBuffer, base64Size + 1);
        AllocatorImpl::InternalInstance()->Free(tempBuffer, ALLOCATION_TYPE_DEFAULT);
        // (Freed as ALLOCATION_TYPE_DEFAULT although allocated as ALLOCATION_TYPE_TEMPORARY_USE: as in the binary.)

    }
};

bool MessengerServiceImpl::mInitialized;  // whether the transaction kinds are initialized (Init, once for all instances)

// MessengerService




/// Makes the messenger service.
// 0x83231038
Service *CreateMessengerService(ServiceHubImpl *shi)
{
    return static_cast<MessengerService *>(new MessengerServiceImpl(shi));
}

// 0x832310A8
MessengerService::~MessengerService()
{
}

} // namespace Fesl
