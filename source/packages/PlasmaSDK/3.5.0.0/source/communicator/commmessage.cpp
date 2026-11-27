// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The communicator's text messages (CommTextMessageImpl) and message lists: the master list of all messages
/// and the per-user sub lists that view it.

#include "fesl/internal/communicator/commmessageimpl.h"

#include "fesl/communicator/commlistener.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/messengerservice.h"
#include "fesl/servicehub.h"
#include "fesl/telemetrymanager.h"

namespace Fesl {

// The communicator the message lists report to (CommunicatorImpl sets it).
CommunicatorImpl *CommMessageListImpl::msCommunicatorImpl;

/**
  \brief An empty message with the communicator's next reference (Init fills it in when the list hands it
         out).
*/
// 0x83369EB8
CommTextMessageImpl::CommTextMessageImpl()
    : mReferenceId(CommunicatorImpl::GetNextRef())
{}
// 0x83369F20
CommTextMessageImpl::~CommTextMessageImpl()
{
    mArena.Clear();
}
// 0x83369F70
void CommTextMessageImpl::SetNew(bool isNew)
{
    mNew = isNew;
}
// 0x83369FA0
void CommTextMessageImpl::Init(PlasmaUserImpl *user, int timestamp, const char *subject, const char *body, bool received)
{
    mUser = user;
    mTimestamp = timestamp;
    mReceived = received;
    mNew = mReceived;   // a received message starts unread

    // Subject and body are copied into the message's own arena, sized for both in one allocation.



    mArena.Clear();
    mArena.ReserveStringSpace(subject);
    mArena.ReserveStringSpace(body);
    mArena.Preallocate();
    mSubject = mArena.CopyString(subject);
    mBody = mArena.CopyString(body);
}



/**
  \brief Removes and destroys the message at index and takes it out of the list it is copied to.
*/
// 0x8336A070
void CommMessageListImpl::RemoveMessageAtIndex(int index)
{
    CommTextMessageImpl *msg = mList.Get(index);
    if (msg != NULL)
    {
        mList.Remove(msg, true);

        RemoveFromCopy(msg);
    }
    else
        FESL_VERIFY(false && "CommMessageListImpl::RemoveMessageAtIndex: Could not find message to remove.");
}
// 0x8336A148
void CommMessageListImpl::RemoveMessage(CommTextMessage *msg)
{
    mList.Remove(static_cast<CommTextMessageImpl *>(msg), true);
    RemoveFromCopy(static_cast<CommTextMessageImpl *>(msg));
}
// 0x8336A1A0
void CommMessageListImpl::ClearMessages()
{
    // One by one, so that every message also leaves the list it is copied to.


    while (mList.GetSize() > 0)
    {
        RemoveMessageAtIndex(0);
    }
}
// 0x8336A1F8
CommTextMessage *CommMessageListImpl::GetMessageByReference(CommRef ref)
{
    CommTextMessage *result = NULL;

    void *pos = mList.GetHeadPos();
    while (pos != NULL)
    {
        CommTextMessageImpl *msg = mList.GetNext(pos);

        if (msg->GetReference() == ref)
        {
            result = msg;
            break;
        }
    }

    return result;
}
// 0x8336A2E8
void CommMessageListImpl::Trim(int count)
{

    int toRemove = count > GetMessageCount() ? GetMessageCount() : count;

    for (int counter = 0; counter < toRemove; ++counter)
    {
        // The oldest message is the tail.
        CommTextMessageImpl *msg = mList.Get(mList.GetSize() - 1);


        RemoveFromCopy(msg);


        mList.PopTail();
    }
}






// 0x8336A3F0
void CommMessageMasterListImpl::Alloc(int initialAlloc, int grow)
{
    mList.Alloc(initialAlloc, grow, false, false);
}
// 0x8336A438
void CommMessageMasterListImpl::Dealloc()
{
    mList.Dealloc();
}
// 0x8336A468
void CommMessageMasterListImpl::RemoveFromCopy(CommTextMessageImpl *msg)
{
    CommMessageUserImpl *owner = GetCommunicatorImpl()->GetMessageUser(static_cast<PlasmaUserImpl *>(msg->GetUser()));

    if (owner != NULL)
    {
        static_cast<CommMessageListImpl *>(owner->GetMessages())->GetList()->Remove(msg, true);
    }
    else
    {
        static_cast<CommMessageListImpl *>(GetCommunicatorImpl()->GetSystemTextMessages())->GetList()->Remove(msg, true);
    }
}
// 0x8336A540
CommTextMessageImpl *CommMessageMasterListImpl::AddTextMessage(CommMessageUserImpl *owner, int timestamp, const char *subject, const char *body, bool received)
{

    if (mList.GetSize() >= GetCommunicatorImpl()->GetMaxMessageCount())
    {

        Trim(1);
    }

    CommTextMessageImpl *msg = mList.PushHead(NULL);
    msg->Init(owner != NULL ? owner->GetUser() : NULL, timestamp, subject, body, received);

    if (owner != NULL)
    {
        static_cast<CommMessageListImpl *>(owner->GetMessages())->GetList()->PushHead(msg);
    }
    else
    {
        static_cast<CommMessageListImpl *>(GetCommunicatorImpl()->GetSystemTextMessages())->GetList()->PushHead(msg);
    }

    return msg;
}

// 0x8336A6B0
void CommMessageMasterListImpl::HandleMessageNotification(MessengerReceiveResult *result)
{
    CommUserName username(result->GetUser(), NULL);

    PlasmaUserImpl *user = static_cast<PlasmaUserImpl *>(HubSingle::Instance()->GetPlasmaUserManager()->GetByName(username.mUsername));
    CommMessageUserImpl *owner = GetCommunicatorImpl()->GetMessageUser(user);


    CommTextMessageImpl *msg = AddTextMessage(owner, result->GetTime(), result->GetSubject(), result->GetBody(), true);




    TelemetryHelperLogEvent(TELEMETRY_MODULE_ID_COMMUNICATOR, kCommTelemetryMessageReceived, NULL);


    GetCommunicatorImpl()->GetDispatcher()->Dispatch(&CommListener::OnChatMessageReceived, static_cast<CommTextMessage *>(msg));
}







// 0x8336A808
void CommMessageSubListImpl::Alloc(int initialAlloc, int grow)
{
    mList.Alloc(initialAlloc, grow, true, false);
}
// 0x8336A850
void CommMessageSubListImpl::Dealloc()
{
    mList.Dealloc();
}

// 0x8336A880
CommTextMessageImpl *CommMessageSubListImpl::AddTextMessage(CommMessageUserImpl *owner, int timestamp, const char *subject, const char *body, bool received)
{
    CommTextMessageImpl *msg = NULL;
    // Without a parent: the shipped assert text names RemoveFromCopy here too.

    if (mParent != NULL)
    {
        msg = mParent->AddTextMessage(owner, timestamp, subject, body, received);
    }
    else
        FESL_VERIFY(false && "CommMessageSubListImpl::RemoveFromCopy() - Sublist does not have parent.");

    return msg;
}
void CommMessageSubListImpl::RemoveFromCopy(CommTextMessageImpl *msg)  // 0x8336A970
{
    if (mParent != NULL)
    {
        mParent->GetList()->Remove(msg, true);
    }
    else
        FESL_VERIFY(false && "CommMessageSubListImpl::RemoveFromCopy() - Sublist does not have parent.");
}
// 0x8336AA28
void CommMessageSubListImpl::SetParent(CommMessageListImpl *list)
{
    mParent = list;
}

} // namespace Fesl
