// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::CommTextMessageImpl and CommMessageListImpl: the communicator's text messages and the base of its message
/// lists.

#ifndef FESL_INTERNAL_COMMUNICATOR_COMMMESSAGEIMPL_H
#define FESL_INTERNAL_COMMUNICATOR_COMMMESSAGEIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "plasmauserimpl.h"
#include "fesl/communicator/commmessage.h"
#include "fesl/internal/util.h"
#include "fesl/internal/util.h"

namespace Fesl {

class CommMessageList;
class CommMessageUserImpl;
class CommunicatorImpl;
class MessengerReceiveResult;
class PlasmaUser;
class PlasmaUserImpl;

/// A text message (40 bytes): the user it came from or went to, its time, subject and body (copies in its own
/// allocation arena, made by Init), whether it was received and is still new, and its reference.
class CommTextMessageImpl : public CommTextMessage
{
    PlasmaUserImpl *mUser;
    int mTimestamp;
    char *mSubject;
    char *mBody;
    bool mReceived;
    bool mNew;
    CommRef mReferenceId;
    AllocationArena mArena;

public:
    // 0x83375068
    virtual CommRef GetReference() const
    {
        return mReferenceId;
    }

    // 0x833750E8
    virtual PlasmaUser *GetUser() const
    {
        return mUser;
    }

    // 0x83375118
    virtual bool IsReceived() const
    {
        return mReceived;
    }

    // 0x83375148
    virtual const char *GetSubject() const
    {
        return mSubject;
    }

    // 0x83375178
    virtual const char *GetBody() const
    {
        return mBody;
    }

    // 0x833751A8
    virtual int GetTimestamp() const
    {
        return mTimestamp;
    }

    // 0x833751D8
    virtual bool IsNew() const
    {
        return mNew;
    }

    virtual void SetNew(bool isNew);

    // 0x83375208
    virtual bool CanSendReply()
    {
        // Only a received message from a known user can be answered.
        return mReceived && mUser != NULL;
    }

    CommTextMessageImpl();

    virtual ~CommTextMessageImpl();

    void Init(PlasmaUserImpl *user, int timestamp, const char *subject, const char *body, bool received);
};

/// The base of the message lists (48 bytes): the messages in a HeapLinkedList; the master list (all messages)
/// and the sub lists (views on it, such as one user's messages) implement allocation, adding and removing.
/// The communicator the lists report to is shared (SetCommunicatorImpl).
class CommMessageListImpl : public CommMessageList
{
protected:
    HeapLinkedList<CommTextMessageImpl> mList;
private:
    static CommunicatorImpl *msCommunicatorImpl;

public:
    // 0x83375F88
    virtual int GetMessageCount() const
    {
        return mList.GetSize();
    }

    // 0x83375FC0
    virtual CommTextMessage *GetMessageAtIndex(int index)
    {
        return mList.Get(index);
    }

    virtual CommTextMessage *GetMessageByReference(CommRef ref);

    virtual void RemoveMessageAtIndex(int index);

    virtual void RemoveMessage(CommTextMessage *msg);

    virtual void ClearMessages();

    virtual void Trim(int count);

    virtual void Alloc(int, int) = 0;

    virtual void Dealloc() = 0;

    // 0x83375428
    HeapLinkedList<CommTextMessageImpl> *GetList()
    {
        return &mList;
    }

    virtual CommTextMessageImpl *AddTextMessage(CommMessageUserImpl *, int, const char *, const char *, bool) = 0;

    virtual void RemoveFromCopy(CommTextMessageImpl *) = 0;

    // 0x83375AC8
    static void SetCommunicatorImpl(CommunicatorImpl *comm)
    {
        msCommunicatorImpl = comm;
    }

    // 0x83375458
    static CommunicatorImpl *GetCommunicatorImpl()
    {
        return msCommunicatorImpl;
    }
};

/// Master list of the text messages of the communicator: HandleMessageNotification turns a received messenger message
/// into a text message of its sender (AddTextMessage, timestamp, subject, body, received) and tells the listeners.
class CommMessageMasterListImpl : public CommMessageListImpl
{
public:
    virtual void Alloc(int initialAlloc, int grow);

    virtual void Dealloc();

    virtual void RemoveFromCopy(CommTextMessageImpl *msg);

    void HandleMessageNotification(MessengerReceiveResult *result);

    virtual CommTextMessageImpl *AddTextMessage(CommMessageUserImpl *owner, int timestamp, const char *subject, const char *body, bool received);
};

/// Sub list of the text messages, a view on a parent list (SetParent, mParent): AddTextMessage hands the message to the
/// parent list and RemoveFromCopy removes one from the parent's list; both assert that a parent was set.
class CommMessageSubListImpl : public CommMessageListImpl
{
    CommMessageListImpl *mParent;

public:
    virtual void Alloc(int initialAlloc, int grow);

    virtual void Dealloc();

    virtual CommTextMessageImpl *AddTextMessage(CommMessageUserImpl *owner, int timestamp, const char *subject, const char *body, bool received);

    virtual void RemoveFromCopy(CommTextMessageImpl *msg);

    void SetParent(CommMessageListImpl *list);

    CommMessageList *GetParent();
};

} // namespace Fesl

#endif // FESL_INTERNAL_COMMUNICATOR_COMMMESSAGEIMPL_H
