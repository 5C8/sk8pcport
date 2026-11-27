// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ExtensibleMessageServiceImpl: the Fesl extensible message service ("xmsg": messages with attachments
/// between users, kept in an inbox and an outbox) and the readers of its replies and asynchronous events.

#include "fesl/date.h"
#include "fesl/extensiblemessageservice.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/util.h"


#include <stdio.h>
#include <string.h>

namespace Fesl {

// The kind of the service's transactions.
extern const int EXTENSIBLE_MESSAGE_KIND = 'xmsg';

// Mailboxes (GetMessages box).
const char *EXTENSIBLE_MESSAGE_INBOX = "inbox";
const char *EXTENSIBLE_MESSAGE_OUTBOX = "outbox";
// Data types of attachments.
const char *EXTENSIBLE_MESSAGE_ATTACHMENT_TYPE_BINARY = "application/octet-stream";
const char *EXTENSIBLE_MESSAGE_ATTACHMENT_TYPE_TEXT = "text/plain";
// Message types (SendMessage messageType, the GetMessages and ModifySettings type filters).
const char *EXTENSIBLE_MESSAGE_TYPE_LEGACY_CHAT = "TYPE/C";
const char *EXTENSIBLE_MESSAGE_TYPE_LEGACY_APPLICATION = "TYPE/A";
const char *EXTENSIBLE_MESSAGE_TYPE_FRIEND_INVITE = "invite/friend";
const char *EXTENSIBLE_MESSAGE_TYPE_FRIEND_INVITE_RESPONSE = "inviteResp/friend";
const char *EXTENSIBLE_MESSAGE_TYPE_GAME_INVITE = "invite/game";
const char *EXTENSIBLE_MESSAGE_TYPE_GAME_INVITE_RESPONSE = "inviteResp/game";
const char *EXTENSIBLE_MESSAGE_TYPE_CLUB_INVITE = "invite/club";
const char *EXTENSIBLE_MESSAGE_TYPE_CLUB_INVITE_RESPONSE = "inviteResp/club";
const char *EXTENSIBLE_MESSAGE_TYPE_PLAYGROUP_INVITE = "invite/playgroup";
const char *EXTENSIBLE_MESSAGE_TYPE_PLAYGROUP_INVITE_RESPONSE = "inviteResp/playgroup";

// The service's name in its transaction kinds.
const char *EXTENSIBLE_MESSAGE_SERVICE_NAME = "xmsg";
// The deliveryType and purgeStrategy values of SendMessage, indexed by DeliveryType and PurgeStrategyType.
const char *DELIVERY_TYPE_STR[2] = { "standard", "direct" };
const char *PURGE_STRATEGY_TYPE_STR[3] = { "all", "all-recipients", "on-logoff" };
// The service's transactions; ExtensibleMessageServiceImpl::Init names them.

TransactionKind EXTENSIBLE_MESSAGE_TXN_SEND_MESSAGE;
TransactionKind EXTENSIBLE_MESSAGE_TXN_GET_MESSAGES;
TransactionKind EXTENSIBLE_MESSAGE_TXN_GET_MESSAGE_ATTACHMENTS;
TransactionKind EXTENSIBLE_MESSAGE_TXN_DELETE_MESSAGES;
TransactionKind EXTENSIBLE_MESSAGE_TXN_PURGE_MESSAGES;
TransactionKind EXTENSIBLE_MESSAGE_TXN_MODIFY_SETTINGS;
TransactionKind EXTENSIBLE_MESSAGE_TXN_ASYNC_MESSAGE_EVENT;
TransactionKind EXTENSIBLE_MESSAGE_TXN_ASYNC_PURGED_EVENT;

// The service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gFeslExtensibleMessageServiceTxnKinds[9] =
{
    &EXTENSIBLE_MESSAGE_TXN_SEND_MESSAGE,
    &EXTENSIBLE_MESSAGE_TXN_GET_MESSAGES,
    &EXTENSIBLE_MESSAGE_TXN_GET_MESSAGE_ATTACHMENTS,
    &EXTENSIBLE_MESSAGE_TXN_DELETE_MESSAGES,
    &EXTENSIBLE_MESSAGE_TXN_PURGE_MESSAGES,
    &EXTENSIBLE_MESSAGE_TXN_MODIFY_SETTINGS,
    &EXTENSIBLE_MESSAGE_TXN_ASYNC_MESSAGE_EVENT,
    &EXTENSIBLE_MESSAGE_TXN_ASYNC_PURGED_EVENT
};




enum
{
    kTxnNameSize = 32,      // Size of a "TXN" name buffer.
    kMessageTypeSize = 64   // Size of the buffer GetMessageType fills.
};





/// Implementation of the extensible message service: every call fills the transaction with the request
/// fields (messageType, to, attachments, expires, deliveryType, purgeStrategy, messageIds, ...).
class ExtensibleMessageServiceImpl : private ExtensibleMessageService, private ServiceImpl
{
public:
    static bool mInitialized;
    friend Service *CreateExtensibleMessageService(ServiceHubImpl *shi);













    /// Creates the service and initializes its transaction kinds.
    // 0x83260208
    ExtensibleMessageServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x83260278
    void Init()
    {
        if (!mInitialized)
        {
            EXTENSIBLE_MESSAGE_TXN_SEND_MESSAGE.Init(EXTENSIBLE_MESSAGE_SERVICE_NAME, "SendMessage");
            EXTENSIBLE_MESSAGE_TXN_GET_MESSAGES.Init(EXTENSIBLE_MESSAGE_SERVICE_NAME, "GetMessages");
            EXTENSIBLE_MESSAGE_TXN_GET_MESSAGE_ATTACHMENTS.Init(EXTENSIBLE_MESSAGE_SERVICE_NAME, "GetMessageAttachments");
            EXTENSIBLE_MESSAGE_TXN_DELETE_MESSAGES.Init(EXTENSIBLE_MESSAGE_SERVICE_NAME, "DeleteMessages");
            EXTENSIBLE_MESSAGE_TXN_PURGE_MESSAGES.Init(EXTENSIBLE_MESSAGE_SERVICE_NAME, "PurgeMessages");
            EXTENSIBLE_MESSAGE_TXN_MODIFY_SETTINGS.Init(EXTENSIBLE_MESSAGE_SERVICE_NAME, "ModifySettings");
            EXTENSIBLE_MESSAGE_TXN_ASYNC_MESSAGE_EVENT.Init(EXTENSIBLE_MESSAGE_SERVICE_NAME, "AsyncMessageEvent");
            EXTENSIBLE_MESSAGE_TXN_ASYNC_PURGED_EVENT.Init(EXTENSIBLE_MESSAGE_SERVICE_NAME, "AsyncPurgedEvent");
            mInitialized = true;
        }
    }
    /// Clears a transaction and makes it a request of this service named txnType.
    // 0x832605E0
    void InitTxn(Transaction *ft, const char *txnType)
    {
        ft->Clear();
        ft->SetKind(EXTENSIBLE_MESSAGE_KIND);
        ft->AddString("TXN", txnType);
    }
    /// Fills a SendMessage request: the message type, the recipients (to.N), the attachments, the expiry time in
    /// seconds and the delivery and purge strategies.
    // 0x832603C0
    virtual void SendMessage(Transaction *ft, const char *messageType, const __int64 *users, unsigned int usersCount, const AttachmentMap *attachments, MessageExpirationType expireType, DeliveryType delivery, PurgeStrategyType purgeStrategy)
    {
        InitTxn(ft, EXTENSIBLE_MESSAGE_TXN_SEND_MESSAGE.GetTransactionName());

        ft->AddString("messageType", messageType);

        for (unsigned int i = 0; i < usersCount; i++)
        {
            ft->AddInt("to.[]", usersCount);

            char name[32];
            sprintf(name, "to.%d", i);
            ft->AddInt64(name, users[i]);
        }

        if (attachments != NULL)
        {
            attachments->WriteToTxnAsArray(ft, "attachments");
        }

        __int64 expireSecs = 0;
        switch (expireType)
        {
            case EXPIRE_IN_1_MINUTE:    expireSecs = 60; break;
            case EXPIRE_IN_1_HOUR:      expireSecs = 60 * 60; break;
            case EXPIRE_IN_1_DAY:       expireSecs = 24 * 60 * 60; break;
            case EXPIRE_IN_1_WEEK:      expireSecs = 7 * 24 * 60 * 60; break;
            case EXPIRE_IN_1_MONTH:
            default:
                // A month is 30 days.
                expireSecs = 30 * 24 * 60 * 60;
                break;
        }
        ft->AddInt64("expires", expireSecs);

        ft->AddString("deliveryType", DELIVERY_TYPE_STR[delivery]);

        ft->AddString("purgeStrategy", PURGE_STRATEGY_TYPE_STR[purgeStrategy]);
    }



    /// Fills a GetMessages request: the optional message type, message id and attachment type filters, the mailbox
    /// (when one is given) and the number of messages per chunk.
    // 0x83260638
    virtual void GetMessages(Transaction *ft, const char *box, const char *messageTypesFilterOverride[], unsigned int messageTypesCount, const int *messageIdsFilterOverride, unsigned int messageIdsCount, const char *attachmentTypesFilterOverride[], unsigned int attachmentTypesCount, int chunkCount)
    {
        InitTxn(ft, EXTENSIBLE_MESSAGE_TXN_GET_MESSAGES.GetTransactionName());

        for (unsigned int i = 0; i < messageTypesCount; i++)
        {
            ft->AddInt("messageTypes.[]", messageTypesCount);

            char name[32];
            sprintf(name, "messageTypes.%d", i);
            ft->AddString(name, messageTypesFilterOverride[i]);
        }

        for (unsigned int i = 0; i < messageIdsCount; i++)
        {
            ft->AddInt("messageIds.[]", messageIdsCount);

            char name[32];
            sprintf(name, "messageIds.%d", i);
            ft->AddInt(name, messageIdsFilterOverride[i]);
        }

        for (unsigned int i = 0; i < attachmentTypesCount; i++)
        {
            ft->AddInt("attachmentTypes.[]", attachmentTypesCount);

            char name[32];
            sprintf(name, "attachmentTypes.%d", i);
            ft->AddString(name, attachmentTypesFilterOverride[i]);
        }

        if (box != NULL && strlen(box) > 0)
        {
            ft->AddString("box", box);
        }

        ft->AddInt("chunkSize", chunkCount);
    }
    /// Fills a GetMessageAttachments request: the message id and the keys of the attachments wanted.
    // 0x83260850
    virtual void GetMessageAttachments(Transaction *ft, int messageId, const char *attachmentKeys[], unsigned int keyCount)
    {
        InitTxn(ft, EXTENSIBLE_MESSAGE_TXN_GET_MESSAGE_ATTACHMENTS.GetTransactionName());

        ft->AddInt("messageId", messageId);

        for (unsigned int i = 0; i < keyCount; i++)
        {
            ft->AddInt("keys.[]", keyCount);

            char name[32];
            sprintf(name, "keys.%d", i);
            ft->AddString(name, attachmentKeys[i]);
        }
    }
    /// Fills a DeleteMessages request with the ids of the messages.
    // 0x83260950
    virtual void DeleteMessages(Transaction *ft, const int *messageId, unsigned int messageIdCount)
    {
        InitTxn(ft, EXTENSIBLE_MESSAGE_TXN_DELETE_MESSAGES.GetTransactionName());

        for (unsigned int i = 0; i < messageIdCount; i++)
        {
            ft->AddInt("messageIds.[]", messageIdCount);

            char name[32];
            sprintf(name, "messageIds.%d", i);
            ft->AddInt(name, messageId[i]);
        }
    }
    /// Fills a PurgeMessages request with the ids of the messages.
    // 0x83260A38
    virtual void PurgeMessages(Transaction *ft, const int *messageIds, unsigned int messageIdCount)
    {
        InitTxn(ft, EXTENSIBLE_MESSAGE_TXN_PURGE_MESSAGES.GetTransactionName());

        for (unsigned int i = 0; i < messageIdCount; i++)
        {
            ft->AddInt("messageIds.[]", messageIdCount);

            char name[32];
            sprintf(name, "messageIds.%d", i);
            ft->AddInt(name, messageIds[i]);
        }
    }

    /// Fills a ModifySettings request: the message types and attachment types to retrieve and whether to be
    /// notified of new messages.
    // 0x83260B20
    virtual void ModifySettings(Transaction *ft, const char *messageTypeFilters[], unsigned int messageTypesCount, const char *attachmentTypeFilters[], unsigned int attachmentTypesCount, bool notifyMessages)
    {
        InitTxn(ft, EXTENSIBLE_MESSAGE_TXN_MODIFY_SETTINGS.GetTransactionName());

        for (unsigned int i = 0; i < messageTypesCount; i++)
        {
            ft->AddInt("retrieveMessageTypes.[]", messageTypesCount);

            char name[32];
            sprintf(name, "retrieveMessageTypes.%d", i);
            ft->AddString(name, messageTypeFilters[i]);
        }

        for (unsigned int i = 0; i < attachmentTypesCount; i++)
        {
            ft->AddInt("retrieveAttachmentTypes.[]", messageTypesCount); // (sic) the message type count, as shipped

            char name[32];
            sprintf(name, "retrieveAttachmentTypes.%d", i);
            ft->AddString(name, attachmentTypeFilters[i]);
        }

        ft->AddBool("notifyMessages", notifyMessages);
    }
    /// The service's transactions go through the hub's FESL connection.
    // 0x83260C98
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }
    // 0x83260CE0
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[kTxnNameSize];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }

        for (const TransactionKind *const *ftkpp = gFeslExtensibleMessageServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }
};

bool ExtensibleMessageServiceImpl::mInitialized;  // whether Init named the transaction kinds (once for all instances)




/// Creates the extensible message service of a service hub.
// 0x8322BB48
Service *CreateExtensibleMessageService(ServiceHubImpl *shi)
{
    return static_cast<ExtensibleMessageService *>(new ExtensibleMessageServiceImpl(shi));
}

// 0x8322BBB8
ExtensibleMessageService::~ExtensibleMessageService()
{
}






// 0x8322BBF0
SendMessageRecipientResult::SendMessageRecipientResult() : mTransaction(NULL), mError(0)
{
}
// 0x8322BC38
SendMessageRecipientResult::~SendMessageRecipientResult()
{
}
// 0x8322BC58
void SendMessageRecipientResult::Init(Transaction *ft, unsigned int index)
{
    mTransaction = ft;

    char name[64];
    sprintf(name, "status.%d.userId", index);
    mUserId = mTransaction->GetInt64(name, 0);

    sprintf(name, "status.%d.error", index);
    mError = mTransaction->GetInt(name, 0);
}
// 0x8322BD18
__int64 SendMessageRecipientResult::GetUserId() const
{
    return mUserId;
}
// 0x8322BD48
int SendMessageRecipientResult::GetError() const
{
    return mError;
}

// 0x8322BD78
ExtensibleMessageSendMessageResults::ExtensibleMessageSendMessageResults(Transaction *ft) : mTransaction(ft)
{
    mCount = mTransaction->GetInt("status.[]", 0);
}
// 0x8322BDD8
ExtensibleMessageSendMessageResults::~ExtensibleMessageSendMessageResults()
{
}
// 0x8322BDF8
bool ExtensibleMessageSendMessageResults::IsDeliveryDirect()
{
    if (mTransaction->GetInt("messageId", 0) == 0)
    {
        return true;
    }

    return false;
}
// 0x8322BE50
int ExtensibleMessageSendMessageResults::GetExtensibleMessageId() const
{
    return mTransaction->GetInt("messageId", 0);
}
// 0x8322BE90
unsigned int ExtensibleMessageSendMessageResults::GetCount() const
{
    return mCount;
}
// 0x8322BEC0
bool ExtensibleMessageSendMessageResults::GetRecipientByIndex(unsigned int index, SendMessageRecipientResult *recipient)
{

    if (mCount == 0 || index >= mCount)
    {
        return false;
    }

    recipient->Init(mTransaction, index);

    return true;
}




// 0x8322BF38
ExtensibleMessageUser::ExtensibleMessageUser() : mTransaction(NULL)
{
    mPrefix[0] = '\0';
}
// 0x8322BF80
ExtensibleMessageUser::~ExtensibleMessageUser()
{

}
// 0x8322BFA0
bool ExtensibleMessageUser::Init(Transaction *ft, const char *prefix)
{
    mTransaction = ft;
    Utilities::StringCopy(mPrefix, sizeof(mPrefix), prefix);

    char name[256];


    sprintf(name, "%sid", mPrefix);
    return mTransaction->GetInt64(name, -1) > 0;
}
// 0x8322C078
__int64 ExtensibleMessageUser::GetUserId() const
{
    char name[256];
    sprintf(name, "%sid", mPrefix);
    return mTransaction->GetInt64(name, 0);
}
// 0x8322C100
bool ExtensibleMessageUser::GetUsername(char *userName, unsigned int userNameSize) const
{
    char name[256];
    sprintf(name, "%sname", mPrefix);
    return mTransaction->GetString(name, userName, userNameSize);
}
// 0x8322C198
void ExtensibleMessageUser::GetXuid(unsigned __int64 &xuid) const
{
    char name[256];
    sprintf(name, "%sxuid", mPrefix);
    xuid = mTransaction->GetInt64(name, 0);
}







// 0x8322C220
ExtensibleMessage::ExtensibleMessage() : mTransaction(NULL), mRecipientCount(0)
{
    mPrefix[0] = '\0';
}
// 0x8322C280
ExtensibleMessage::~ExtensibleMessage()
{
}
// 0x8322C2B0
bool ExtensibleMessage::Init(Transaction *ft, const char *prefix)
{
    mTransaction = ft;
    Utilities::StringCopy(mPrefix, sizeof(mPrefix), prefix);

    char name[64];
    sprintf(name, "%sto.[]", mPrefix);
    mRecipientCount = mTransaction->GetInt(name, 0);

    // The result: whether the message has a send time (the value itself is not kept).
    sprintf(name, "%stimesent", mPrefix);
    char date[64];
    return mTransaction->GetString(name, date, sizeof(date));
}
// 0x8322C398
int ExtensibleMessage::GetExtensibleMessageId() const
{
    char name[64];
    sprintf(name, "%smessageId", mPrefix);
    return mTransaction->GetInt(name, 0);
}
// 0x8322C420
bool ExtensibleMessage::GetMessageType(char *messageType) const
{
    char name[64];
    sprintf(name, "%smessageType", mPrefix);
    return mTransaction->GetString(name, messageType, kMessageTypeSize);
}
// 0x8322C4B0
unsigned int ExtensibleMessage::GetRecipientCount() const
{
    return mRecipientCount;
}
// 0x8322C4E0
bool ExtensibleMessage::GetRecipientByIndex(unsigned int index, ExtensibleMessageUser *user)
{
    char userPrefix[64];
    sprintf(userPrefix, "%sto.%d.", mPrefix, index);
    bool exists = user->Init(mTransaction, userPrefix);
    if (!exists)
        return false;

    return true;
}
// 0x8322C590
bool ExtensibleMessage::GetSender(ExtensibleMessageUser *sender)
{
    char userPrefix[64];
    sprintf(userPrefix, "%sfrom.", mPrefix);
    bool exists = sender->Init(mTransaction, userPrefix);
    if (!exists)
        return false;

    return true;
}
// 0x8322C638
void ExtensibleMessage::GetAttachments(AttachmentMap *attachments) const
{
    attachments->ReadFromTxnAsArray(mTransaction, mPrefix);
}
// 0x8322C688
bool ExtensibleMessage::GetTimeSent(FeslDateTime *dateTime) const
{
    char name[64];
    char date[64];

    sprintf(name, "%stimeSent", mPrefix);

    if (mTransaction->GetString(name, date, sizeof(date)) == true)
    {
        if (dateTime->SetDate(date) == 0)
        {
            return true;
        }
    }

    return false;
}
// 0x8322C758
bool ExtensibleMessage::GetTimeExpires(FeslDateTime *dateTime) const
{
    FeslDateTime sent;
    GetTimeSent(&sent);
    return dateTime->SetDate(sent.ConvertToSeconds() + GetExpireSeconds()) == 0;
}
// 0x8322C818
__int64 ExtensibleMessage::GetExpireSeconds() const
{
    char name[64];
    sprintf(name, "%sexpiration", mPrefix);
    return mTransaction->GetInt64(name, 0);
}




/// Reads a GetMessages reply: whether more chunks follow and the number of messages.
// 0x8322C8A0
ExtensibleMessageGetMessagesResult::ExtensibleMessageGetMessagesResult(Transaction *ft)
{
    mTransaction = ft;
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
    mCount = mTransaction->GetInt("messages.[]", 0);
}
// 0x8322C920
bool ExtensibleMessageGetMessagesResult::ThereAreMoreChunks()
{
    return mNextChunk;
}
// 0x8322C950
unsigned int ExtensibleMessageGetMessagesResult::GetCount() const
{
    return mCount;
}
// 0x8322C980
bool ExtensibleMessageGetMessagesResult::GetMessageByIndex(unsigned int index, ExtensibleMessage *msg)
{
    char prefix[64];
    sprintf(prefix, "messages.%i.", index);
    bool exists = msg->Init(mTransaction, prefix);
    if (!exists)
        return false;

    return true;
}

// 0x8322CA38
ExtensibleMessageGetMessageAttachmentsResult::ExtensibleMessageGetMessageAttachmentsResult(Transaction *ft) : mTransaction(ft)
{
}
// 0x8322CA78
void ExtensibleMessageGetMessageAttachmentsResult::GetAttachments(AttachmentMap *attachments) const
{
    attachments->ReadFromTxnAsArray(mTransaction, "");
}
// 0x8322CAC8
ExtensibleMessageReceiveMessageResult::ExtensibleMessageReceiveMessageResult(Transaction *ft)
{
    Init(ft, "");
}
// 0x8322CB28
bool ExtensibleMessageReceiveMessageResult::Init(Transaction *ft, const char *prefix)
{
    return ExtensibleMessage::Init(ft, "");
}
// 0x8322CB70
ExtensibleAsyncPurgedEventResult::ExtensibleAsyncPurgedEventResult(Transaction *ft)
{
    mTransaction = ft;

    char name[64];
    sprintf(name, "messageIds[]"); // (sic) without the "." of the "messageIds.[]" count key, as shipped
    mCount = mTransaction->GetInt(name, 0);
}
// 0x8322CC10
unsigned int ExtensibleAsyncPurgedEventResult::GetCount() const
{
    return mCount;
}
// 0x8322CC40
bool ExtensibleAsyncPurgedEventResult::GetMessageIdByIndex(unsigned int index, int &id)
{
    if (index < mCount)
    {
        char name[64];
        sprintf(name, "messageIds.%d", index);
        id = mTransaction->GetInt(name, 0);
        return true;
    }

    return false;
}

} // namespace Fesl
