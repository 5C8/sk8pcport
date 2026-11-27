// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ExtensibleMessageService: interface of the FESL extensible message service.

#ifndef FESL_EXTENSIBLEMESSAGESERVICE_H
#define FESL_EXTENSIBLEMESSAGESERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "service.h"

namespace Fesl {

class ExtensibleMessageUser;
class FeslDateTime;
class SendMessageRecipientResult;
class ServiceHubImpl;
class Transaction;

/// Interface of a map of named attachments, each with a data type (MIME) and its data; it can be written to and read
/// from a transaction as an array.
class AttachmentMap
{
public:
    virtual ~AttachmentMap();

    static AttachmentMap *Create(unsigned int maxAttachments);

    static void Destroy(AttachmentMap *attachmentMap);

    virtual const char *GetAttachmentDataType(const char *) const = 0;

    virtual unsigned int GetDataSize(const char *) const = 0;

    virtual const char *GetData(const char *, unsigned int &) const = 0;

    virtual void SetData(const char *, const char *, const char *, unsigned int) = 0;

    virtual void DropData(const char *) = 0;

    virtual void DropAllData() = 0;

    virtual void DropAttachment(const char *) = 0;

    virtual unsigned int GetCount() const = 0;

    virtual const char *GetKeyByIndex(unsigned int) const = 0;

    virtual void WriteToTxnAsArray(Transaction *, const char *) const = 0;

    virtual void ReadFromTxnAsArray(Transaction *, const char *) = 0;

    static bool IsAttachmentTypeText(const char *dataMimeType);
};

/// How the extensible message service delivers a message (standard or direct).
enum DeliveryType
{
    DELIVERY_STANDARD = 0,
    DELIVERY_DIRECT = 1,
};

/// How long an extensible message is kept before it expires.
enum MessageExpirationType
{
    EXPIRE_IN_1_MINUTE = 0,
    EXPIRE_IN_1_HOUR = 1,
    EXPIRE_IN_1_DAY = 2,
    EXPIRE_IN_1_WEEK = 3,
    EXPIRE_IN_1_MONTH = 4,
};

/// When the extensible message service purges a sent message.
enum PurgeStrategyType
{
    PURGE_STRATEGY_ALL = 0,
    PURGE_STRATEGY_ALL_RECIPIENTS = 1,
    PURGE_STRATEGY_ON_LOGOFF = 2,
};

/// Interface of the FESL extensible message service: sends messages with attachments to users, fetches
/// the messages and attachments of a mailbox, deletes or purges messages and changes the message
/// settings (type filters, notifications).
class ExtensibleMessageService : public Service
{
public:
    virtual ~ExtensibleMessageService();

    virtual void SendMessage(Transaction *ft, const char *messageType, const __int64 *users, unsigned int usersCount, const AttachmentMap *attachments, MessageExpirationType expireType, DeliveryType delivery, PurgeStrategyType purgeStrategy) = 0;

    virtual void GetMessages(Transaction *ft, const char *box, const char **messageTypesFilterOverride, unsigned int messageTypesCount, const int *messageIdsFilterOverride, unsigned int messageIdsCount, const char **attachmentTypesFilterOverride, unsigned int attachmentTypesCount, int chunkCount) = 0;

    virtual void GetMessageAttachments(Transaction *ft, int messageId, const char **attachmentKeys, unsigned int keyCount) = 0;

    virtual void DeleteMessages(Transaction *ft, const int *messageId, unsigned int messageIdCount) = 0;

    virtual void PurgeMessages(Transaction *ft, const int *messageIds, unsigned int messageIdCount) = 0;

    virtual void ModifySettings(Transaction *ft, const char **messageTypeFilters, unsigned int messageTypesCount, const char **attachmentTypeFilters, unsigned int attachmentTypesCount, bool notifyMessages) = 0;
};

/// Payload of the asynchronous "messages purged" event: the message ids in messageIds[].
class ExtensibleAsyncPurgedEventResult
{
    Transaction *mTransaction;
    unsigned int mCount;

public:
    ExtensibleAsyncPurgedEventResult(Transaction *ft);

    unsigned int GetCount() const;

    bool GetMessageIdByIndex(unsigned int index, int &id);
};

/// One extensible message read from a transaction under a key prefix: message id and type, sender,
/// recipients, send and expiry times, attachments.
class ExtensibleMessage
{
    Transaction *mTransaction;
    unsigned int mRecipientCount;
    char mPrefix[64];

public:
    ExtensibleMessage();

    virtual ~ExtensibleMessage();

    virtual bool Init(Transaction *ft, const char *prefix);

    int GetExtensibleMessageId() const;

    bool GetMessageType(char *messageType) const;

    unsigned int GetRecipientCount() const;

    bool GetRecipientByIndex(unsigned int index, ExtensibleMessageUser *user);

    bool GetSender(ExtensibleMessageUser *sender);

    void GetAttachments(AttachmentMap *attachments) const;

    bool GetTimeSent(FeslDateTime *dateTime) const;

    bool GetTimeExpires(FeslDateTime *dateTime) const;

    __int64 GetExpireSeconds() const;
};

/// Result of GetMessageAttachments: the attachments of one message.
class ExtensibleMessageGetMessageAttachmentsResult
{
    Transaction *mTransaction;

public:
    ExtensibleMessageGetMessageAttachmentsResult(Transaction *ft);

    void GetAttachments(AttachmentMap *attachments) const;
};

/// Result of GetMessages: the messages (messages.N.*) and whether more chunks follow (nextChunkFlag).
class ExtensibleMessageGetMessagesResult
{
    Transaction *mTransaction;
    int mCount;
    bool mNextChunk;

public:
    ExtensibleMessageGetMessagesResult(Transaction *ft);

    bool ThereAreMoreChunks();

    unsigned int GetCount() const;

    bool GetMessageByIndex(unsigned int index, ExtensibleMessage *msg);
};

/// An ExtensibleMessage delivered to the client by an asynchronous message event.
class ExtensibleMessageReceiveMessageResult : public ExtensibleMessage
{
public:
    ExtensibleMessageReceiveMessageResult(Transaction *ft);

private:
    virtual bool Init(Transaction *ft, const char *prefix);
};

/// Result of SendMessage: the message id, whether the delivery was direct and the status of each recipient
/// (status.N.*).
class ExtensibleMessageSendMessageResults
{
protected:
    Transaction *mTransaction;
    unsigned int mCount;

public:
    ExtensibleMessageSendMessageResults(Transaction *ft);

    ~ExtensibleMessageSendMessageResults();

    bool IsDeliveryDirect();

    int GetExtensibleMessageId() const;

    unsigned int GetCount() const;

    bool GetRecipientByIndex(unsigned int index, SendMessageRecipientResult *recipient);
};

/// A user (id, name, XUID) read from a message under a key prefix.
class ExtensibleMessageUser
{
    Transaction *mTransaction;
    char mPrefix[64];

public:
    ExtensibleMessageUser();

    ~ExtensibleMessageUser();

    bool Init(Transaction *ft, const char *prefix);

    __int64 GetUserId() const;

    bool GetUsername(char *userName, unsigned int userNameSize) const;

    void GetXuid(unsigned __int64 &xuid) const;
};

/// Per-recipient result of SendMessage (status.N.userId and status.N.error).
class SendMessageRecipientResult
{
    Transaction *mTransaction;
    __int64 mUserId;
    int mError;

public:
    SendMessageRecipientResult();

    ~SendMessageRecipientResult();

    void Init(Transaction *ft, unsigned int index);

    __int64 GetUserId() const;

    int GetError() const;
};

/// Creates the extensible message service implementation for a service hub.
Service *CreateExtensibleMessageService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_EXTENSIBLEMESSAGESERVICE_H
