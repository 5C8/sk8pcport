// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The communicator's users: user name parsing (CommUserName), friends (CommFriendImpl), the game invite and
/// message helpers a friend or recent player delegates to (CommGameInviteUserImpl, CommMessageUserImpl), blocked
/// users, recent players and the local user (presence, e-mail forwarding, gag orders).

#include "fesl/internal/communicator/commuserimpl.h"

#include "fesl/communicator/commlistener.h"
#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/gamemanager/gamemanager.h"
#include "fesl/gamemanager/gamemanagergame.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/messengerservice.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/util.h"
#include "fesl/servicehub.h"
#include "fesl/telemetrymanager.h"
#include "fesl/threads.h"

#include <stdio.h>
#include <string.h>

// The resource a user name gets when it has none.
static const char *DEFAULT_RESOURCE = "CSO";

namespace Fesl {

// Constants of the communicator's users (no header names them; the names are guesses, only the values are in the
// binary). A request in the wrong state (no add request or game invite to answer, an invite already sent or none
// to revoke) sets COMMUNICATOR_ERR_STATE (-403, fesl/error.h; the PDB's name).
enum
{
    kMessengerErrorAddress = 'addr',        // the messenger rejected the e-mail forwarding address
    kCommTelemetryTextMessageSent = 'ACTS', // telemetry event group of a chat message the local user sends
    kMessageBufferOverhead = 256,           // a message transaction's room besides the subject and the text
    kMessageListGrow = 16                   // nodes a user's message list adds whenever it runs out
};





// 0x8336E7A0
CommUserName::CommUserName(const char *fullname, const char *resource)
{
    mFullname[0] = 0;
    mUsername[0] = 0;
    mResource[0] = 0;
    mDomain[0] = 0;
    mSubdomain[0] = 0;

    const char *defaultResource = resource != NULL ? resource : DEFAULT_RESOURCE;


    if (fullname == NULL)
    {
        return;
    }

    Utilities::StringCopy(mFullname, sizeof(mFullname), fullname);

    // The domain starts at the '@'.
    char *at = strstr(mFullname, "@messaging.ea.com");
    if (at == NULL)
    {
        strcat(mFullname, "@messaging.ea.com");
        at = strstr(mFullname, "@messaging.ea.com");
    }

    char *slash = strchr(at, '/');
    if (slash == NULL)
    {
        if (*defaultResource != '/')
            strcat(mFullname, "/");
        strcat(mFullname, defaultResource);
        slash = strchr(at, '/');
    }

    // The user name is everything before the '@'.
    int userLength = at - mFullname;
    Utilities::StringNCopy(mUsername, sizeof(mUsername), mFullname, userLength);
    mUsername[userLength] = 0;

    // A second '/' after the resource starts the subdomain; the domain is the part between the two.
    slash = strchr(at, '/');
    char *subslash = strchr(slash + 1, '/');


    if (subslash != NULL)
    {
        Utilities::StringNCopy(mDomain, sizeof(mDomain), slash + 1, subslash - (slash + 1));
        mDomain[subslash - (slash + 1)] = 0;


        Utilities::StringCopy(mSubdomain, sizeof(mSubdomain), subslash + 1);
    }


    Utilities::StringCopy(mResource, sizeof(mResource), slash);
}








// 0x8336EA00
CommFriendImpl::CommFriendImpl()
{
    Clear();
}
// 0x8336EA70
CommFriendImpl::~CommFriendImpl()
{
    if (mPlasmaUser != NULL)
    {

        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->ReleaseUser(PLASMA_USER_SOURCE_COMM_FRIENDS, mPlasmaUser);
    }

    if (mGameInviteHelper != NULL)
    {

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->ReleaseGameInviteUser(mGameInviteHelper);
    }

    if (mMessageHelper != NULL)
    {

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->ReleaseMessageUser(mMessageHelper);
    }

    Clear();
}
// 0x8336EBB0
void CommFriendImpl::Clear()
{
    mPendingStatus = COMMUNICATOR_NOT_PENDING;
    mPlasmaUser = NULL;
    mGameInviteHelper = NULL;
    mMessageHelper = NULL;
}
// 0x8336EC00
void CommFriendImpl::Init(const char *name, const __int64 id)
{

    mPlasmaUser = static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->CreateUser(PLASMA_USER_SOURCE_COMM_FRIENDS, name, id);


    mGameInviteHelper = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->CreateGameInviteUser(mPlasmaUser);
    mMessageHelper = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->CreateMessageUser(mPlasmaUser);
}

// 0x8336ECE8
bool CommFriendImpl::IsJoinable() const
{
    // Already playing with the local user.

    if (HubSingle::Instance()->GetGameManager() != NULL && HubSingle::Instance()->GetGameManager()->GetGame() != NULL && HubSingle::Instance()->GetGameManager()->GetGame()->GetPlayerByUser(mPlasmaUser) != NULL)
    {

        return false;
    }

    return mPlasmaUser->IsJoinable();
}
// 0x8336EE30
void CommFriendImpl::HandleRosterNotice(MessengerRosterResult *result)
{
    CommUserName username(result->GetUser(), NULL);


    Init(username.mUsername, result->GetUserId());



    unsigned __int64 xuid = result->GetXuid();
    mPlasmaUser->SetXuid(xuid);






    // A friend request still waiting for an answer, or a friend.
    switch (result->GetAttribute())
    {
        case MESSENGER_ATTRIBUTE_RECV_INVITE:
            mPendingStatus = COMMUNICATOR_PENDING_RECEIVED;
            break;
        case MESSENGER_ATTRIBUTE_SENT_INVITE:
            mPendingStatus = COMMUNICATOR_PENDING_SENT;
            break;
        default:
            mPendingStatus = COMMUNICATOR_NOT_PENDING;
            mPlasmaUser->SetReceivingPresenceImmediate(true);
            break;
    }
}
// 0x8336EF30
void CommFriendImpl::HandleMutualRosterNotification(MessengerMutualRosterNoticeResult *result)
{
    switch (result->GetChange())
    {
        case MESSENGER_CHANGE_ADDED:


            if (result->GetStatus() == MESSENGER_ATTRIBUTE_RECV_INVITE)
            {
                // A friend request from the user.
                mPlasmaUser->SetId(result->GetUserId());

                mPendingStatus = COMMUNICATOR_PENDING_RECEIVED;


                static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnAddFriend, static_cast<CommFriend *>(this), ERR_OK);
            }
            else if (result->GetStatus() == MESSENGER_ATTRIBUTE_SENT_INVITE)
            {
                // The local user's friend request reached the user.
                mPlasmaUser->SetId(result->GetUserId());
            }
            else
            {
                // A friend at once.
                mPlasmaUser->SetId(result->GetUserId());
                mPlasmaUser->SetReceivingPresenceImmediate(true);




                mPendingStatus = COMMUNICATOR_NOT_PENDING;






                static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnAddFriend, static_cast<CommFriend *>(this), ERR_OK);
            }






            break;

        case MESSENGER_CHANGE_DELETED:
            // A request declined (whichever side sent it), or the friendship ended.

            if (mPendingStatus == COMMUNICATOR_PENDING_RECEIVED)
            {


                static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnPendingFriendResponseSent, static_cast<CommFriend *>(this), false, ERR_OK);
            }
            else if (mPendingStatus == COMMUNICATOR_PENDING_SENT)
            {


                static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnPendingFriendResponse, static_cast<CommFriend *>(this), false);
            }
            else
            {


                static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnRemoveFriend, static_cast<CommFriend *>(this), ERR_OK);
            }

            break;

        case MESSENGER_CHANGE_STATUS:
        {
            mPlasmaUser->SetId(result->GetUserId());

            // The user name without the domain.
            char name[32];
            Utilities::StringCopy(name, sizeof(name), result->GetUser());
            char *end = strchr(name, '@');
            if (end != NULL)
            {
                *end = 0;
            }
            mPlasmaUser->ForcefulSetName(name);
            DelayedFunctor fn;
            if (mPendingStatus == COMMUNICATOR_PENDING_SENT)
            {
                // The user accepted the local user's request: reported once the friend is synced.
                static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->DelayedDispatch(&fn, &CommListener::OnPendingFriendResponse, static_cast<CommFriend *>(this), true);
            }

            mPendingStatus = COMMUNICATOR_NOT_PENDING;

            static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->Sync(PLASMA_USER_SOURCE_COMM_FRIENDS, &fn, mPlasmaUser, -1);



            break;
        }
        default: FESL_VERIFY(false && "Unknown Change type!");
    }
}
// 0x8336F318
void CommFriendImpl::RespondToAddRequest(MessengerRosterResponse response)
{
    if (GetPendingStatus() == COMMUNICATOR_PENDING_RECEIVED)
    {
        char buf[256];
        Transaction txn(buf, sizeof(buf));

        // The answer goes to the user name in the local user's domain.
        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->AddRosterResponse(&txn, GetUsername(), static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetLocalUserInternal()->GetDomain(), response, true);

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommFriendImpl::RespondToAddRequestCb, reinterpret_cast<void *>(response), kCommTxnTimeoutMillis);
    }
    else
    {

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(COMMUNICATOR_ERR_STATE);

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnPendingFriendResponseSent, static_cast<CommFriend *>(this), response == MESSENGER_RESPONSE_YES, static_cast<int>(COMMUNICATOR_ERR_SYSTEM));
    }
}
// 0x8336F538
void CommFriendImpl::RespondToAddRequestCb(Transaction *response, void *_responseCode)
{
    int error = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->TranslateErrorCode(response->GetErrorCode());
    MessengerRosterResponse result = static_cast<MessengerRosterResponse>(reinterpret_cast<int>(_responseCode));

    if (error == ERR_OK)
    {
        mPendingStatus = COMMUNICATOR_NOT_PENDING;

        if (result == MESSENGER_RESPONSE_IGNORE)
        {


            static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetBlockListInternal()->BlockUserInternal(GetUsername(), MESSENGER_ATTRIBUTE_BLOCK_ALL, false);
        }
        if (result != MESSENGER_RESPONSE_YES)
        {
            // Out of the list, but not deleted by it: destroyed below, once the listeners know.


            static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetFriendListInternal()->RemoveFriendInternal(static_cast<CommFriendImpl360 *>(this), false);
        }
    }




    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(response->GetErrorCode());


    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnPendingFriendResponseSent, static_cast<CommFriend *>(this), result == MESSENGER_RESPONSE_YES, error);

    if (error == ERR_OK && result != MESSENGER_RESPONSE_YES)
    {


        this->~CommFriendImpl();
    }
}







// 0x8336F730
CommGameInviteUserImpl::CommGameInviteUserImpl()
{
    mIsGameInviteReceived = false;
    mIsGameInviteSent = false;
    mRefCount = 0;
}
// 0x8336F7A0
CommGameInviteUserImpl::~CommGameInviteUserImpl()
{
}
// 0x8336F7D0
bool CommGameInviteUserImpl::UserIsBlockedForGameInvites(const char *user)
{
    CommBlockList *list = HubSingle::Instance()->GetCommunicator()->GetBlockList();

    char name[32];
    Utilities::StringCopy(name, sizeof(name), user);
    char *end = strchr(name, '@');
    if (end != NULL)
    {
        *end = 0;
    }
    CommBlockedUser *blockedUser = list->GetByName(name);

    if (blockedUser == NULL)
    {
        return false;
    }

    // Blocked altogether, or just the invites.

    return blockedUser->GetBlockType() == MESSENGER_ATTRIBUTE_BLOCK_ALL || blockedUser->GetBlockType() == MESSENGER_ATTRIBUTE_INVITES;
}
// 0x8336F938
void CommGameInviteUserImpl::HandleGameInviteNotification(MessengerGameInviteNoticeResult *result)
{

    if (UserIsBlockedForGameInvites(GetUser()->GetUsername()))
    {
        return;
    }

    switch (result->GetType())
    {
        case MESSENGER_INVITE_INVITE:


            mIsGameInviteReceived = true;

            // The invite shows the user's presence while it is open.
            if (!GetUser()->IsReceivingPresence())
            {

                GetUser()->SetReceivingPresence(true);


                GetUser()->SetTemporaryPresence(true);
            }


            static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnGameInviteReceived, static_cast<PlasmaUser *>(GetUser()));
            break;
        case MESSENGER_INVITE_REVOKE:
            if (IsGameInviteReceived())
            {

                mIsGameInviteReceived = false;


                if (GetUser()->GetTemporaryPresence() == true)
                {

                    GetUser()->SetReceivingPresence(false);
                    GetUser()->SetTemporaryPresence(false);
                }
                static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnGameInviteRevoked, static_cast<PlasmaUser *>(GetUser()));
            }
            break;
        case MESSENGER_INVITE_ACCEPT:
        case MESSENGER_INVITE_DECLINE:
        {
            mIsGameInviteSent = false;


            static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnGameInviteResponse, static_cast<PlasmaUser *>(GetUser()), result->GetType() == MESSENGER_INVITE_ACCEPT);

            // The answered invite is withdrawn.
            char buf[256];
            Transaction txn(buf, sizeof(buf));
            static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->CancelGameInvite(&txn, GetUser()->GetUsername(), static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetLocalUserInternal()->GetResourceString(), 0);
            // Sent as a response: no callback.
            static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor()->Respond(&txn);
            break;
        }
        default:
            FESL_VERIFY(false && "Unknown notification type!");
            break;
    }
}


// 0x8336FD78
void CommGameInviteUserImpl::RespondToGameInvite(MessengerInviteResponse response)
{
    if (IsGameInviteReceived())
    {

        char buf[256];
        Transaction txn(buf, sizeof(buf));


        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GameInviteResponse(&txn, GetUser()->GetUsername(), static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetLocalUserInternal()->GetResourceString(), response);

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommGameInviteUserImpl::RespondToGameInviteCb, reinterpret_cast<void *>(response), kCommTxnTimeoutMillis);
    }
    else
    {

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(COMMUNICATOR_ERR_STATE);
        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnGameInviteResponseSent, static_cast<PlasmaUser *>(GetUser()), response == MESSENGER_INVITE_YES, static_cast<int>(COMMUNICATOR_ERR_SYSTEM));
    }
}
// 0x8336FF90
void CommGameInviteUserImpl::RespondToGameInviteCb(Transaction *response, void *_inviteResponse)
{
    MessengerInviteResponse inviteResponse = static_cast<MessengerInviteResponse>(reinterpret_cast<int>(_inviteResponse));
    int error = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->TranslateErrorCode(response->GetErrorCode());

    if (error == ERR_OK)
    {

        mIsGameInviteReceived = false;
    }

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(response->GetErrorCode());


    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnGameInviteResponseSent, static_cast<PlasmaUser *>(GetUser()), inviteResponse == MESSENGER_INVITE_YES, error);


    if (GetUser()->GetTemporaryPresence() == true)
    {
        GetUser()->SetReceivingPresence(false);
        GetUser()->SetTemporaryPresence(false);
    }
}
// 0x83370110
void CommGameInviteUserImpl::SendGameInvite()
{
    if (!IsGameInviteSent())
    {

        if (!static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetLocalUserInternal()->IsGagged())
        {
            char buf[256];
            Transaction txn(buf, sizeof(buf));





            CommLocalUserImpl *localUser = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetLocalUserInternal();

            // The invite names the local user's title, resource and product status.






            static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GameInviteRequest(&txn, GetUser()->GetUsername(), 0, localUser->GetTitleId(), localUser->GetResourceString(), localUser->GetProductStatusText(), 0, 0, NULL);

            static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommGameInviteUserImpl::SendGameInviteCb, NULL, kCommTxnTimeoutMillis);
        }
        else
        {
            // No request: the callback gets the error from the transactor's queue.

            static_cast<TransactorImpl *>(static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor())->QueueError(COMMUNICATOR_ERR_GAGGED, this, &CommGameInviteUserImpl::SendGameInviteCb, NULL);
        }

    }
    else
    {
        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(COMMUNICATOR_ERR_STATE);
        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnGameInviteSent, static_cast<PlasmaUser *>(GetUser()), static_cast<int>(COMMUNICATOR_ERR_SYSTEM));
    }
}
// 0x83370418
void CommGameInviteUserImpl::SendGameInviteCb(Transaction *response, void *)
{
    int error = response->GetErrorCode();
    if (error != COMMUNICATOR_ERR_GAGGED)
    {

        error = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->TranslateErrorCode(error);
    }







    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(response->GetErrorCode());

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnGameInviteSent, static_cast<PlasmaUser *>(GetUser()), error);
}
// 0x83370518
void CommGameInviteUserImpl::RevokeGameInvite()
{
    if (IsGameInviteSent())
    {

        char buf[256];
        Transaction txn(buf, sizeof(buf));


        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->CancelGameInvite(&txn, GetUser()->GetUsername(), static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetLocalUserInternal()->GetResourceString(), 0);

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommGameInviteUserImpl::RevokeGameInviteCb, NULL, kCommTxnTimeoutMillis);
    }
    else
    {
        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(COMMUNICATOR_ERR_STATE);
        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnGameInviteCancelled, static_cast<PlasmaUser *>(GetUser()), static_cast<int>(COMMUNICATOR_ERR_SYSTEM));
    }
}
// 0x83370718
void CommGameInviteUserImpl::RevokeGameInviteCb(Transaction *response, void *)
{
    int error = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->TranslateErrorCode(response->GetErrorCode());
    if (error == ERR_OK)
    {
        mIsGameInviteSent = false;
    }
    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(response->GetErrorCode());

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnGameInviteCancelled, static_cast<PlasmaUser *>(GetUser()), error);
}




/**
  \brief An unused helper whose message list views the communicator's list of all text messages.
*/
// 0x83370828
CommMessageUserImpl::CommMessageUserImpl()
{
    mRefCount = 0;
    mPlasmaUser = NULL;
    mMessageList.SetParent(static_cast<CommMessageListImpl *>(HubSingle::Instance()->GetCommunicator()->GetAllTextMessages()));
    mMessageList.Alloc(0, kMessageListGrow);
}
// 0x83370908
CommMessageUserImpl::~CommMessageUserImpl()
{
    mPlasmaUser = NULL;
    mMessageList.Dealloc();
}
// 0x83370970
void CommMessageUserImpl::SendAppMessage(const char *message)
{
    SendMessage(MESSENGER_MESSAGE_APP, NULL, message, 0);
}
// 0x833709C0
void CommMessageUserImpl::SendTextMessage(const char *subject, const char *message, int secs)
{



    TelemetryHelperLogEvent(TELEMETRY_MODULE_ID_COMMUNICATOR, kCommTelemetryTextMessageSent, NULL);

    SendMessage(MESSENGER_MESSAGE_CHAT, subject, message, secs);
}
// 0x83370A30
void CommMessageUserImpl::SendMessage(MessengerMessageType type, const char *subject, const char *message, int secs)
{
    AllocNamePusher tempMemPusher("CommMessageUserImpl::SendMessage");

    if (type == MESSENGER_MESSAGE_APP || !static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetLocalUserInternal()->IsGagged())
    {

        int bufSize = kMessageBufferOverhead;
        bufSize += subject != NULL ? strlen(subject) : 0;
        bufSize += message != NULL ? strlen(message) : 0;
        char *buf = static_cast<char *>(AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE));
        Transaction txn(buf, bufSize);

        int time = Threads::Instance()->GetCurMillis();

        CommTextMessageImpl *msg = NULL;
        if (type == MESSENGER_MESSAGE_CHAT)
            msg = mMessageList.AddTextMessage(this, time, subject, message, false);

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->Send(&txn, type, GetUser()->GetUsername(), subject, message, secs);

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommMessageUserImpl::SendMessageCb, msg, kCommTxnTimeoutMillis);

        AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
    }
    else
    {
        // No request: the callback gets the error from the transactor's queue.

        static_cast<TransactorImpl *>(static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor())->QueueError(COMMUNICATOR_ERR_GAGGED, this, &CommMessageUserImpl::SendMessageCb, NULL);
    }
}
// 0x83370D98
void CommMessageUserImpl::SendMessageCb(Transaction *response, void *_msg)
{
    int error = response->GetErrorCode();
    if (error != COMMUNICATOR_ERR_GAGGED)
    {
        error = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->TranslateErrorCode(error);
    }

    CommTextMessage *msg = static_cast<CommTextMessage *>(_msg);

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(response->GetErrorCode());

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnMessageSent, static_cast<PlasmaUser *>(GetUser()), msg, error);

    if (error != ERR_OK)
    {


        if (msg != NULL)
            mMessageList.RemoveMessage(msg);
    }
}






// 0x83370EE8
CommBlockedUserImpl::CommBlockedUserImpl()
{
    mPlasmaUser = NULL;
    mBlockType = MESSENGER_ATTRIBUTE_BLOCK_ALL;
}
// 0x83370F48
CommBlockedUserImpl::~CommBlockedUserImpl()
{
    if (mPlasmaUser != NULL)
    {

        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->ReleaseUser(PLASMA_USER_SOURCE_COMM_BLOCKS, mPlasmaUser);
    }
    mPlasmaUser = NULL;
}
// 0x83370FE8
void CommBlockedUserImpl::Init(const char *name, const __int64 id)
{

    mPlasmaUser = static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->CreateUser(PLASMA_USER_SOURCE_COMM_BLOCKS, name, id);
}
// 0x83371058
void CommBlockedUserImpl::HandleRosterNotice(MessengerRosterResult *result)
{

    CommUserName username(result->GetUser(), NULL);
    Init(username.mUsername, result->GetUserId());







    mBlockType = result->GetAttribute();
}
// 0x833710E8
void CommBlockedUserImpl::SetBlockType(MessengerAttributeType type)
{

    char buf[256];
    Transaction txn(buf, sizeof(buf));



    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->AddRoster(&txn, MESSENGER_ROSTER_IGNORE, GetUsername(), NULL, static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetLocalUserInternal()->GetDomain(), false, type);

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommBlockedUserImpl::SetBlockTypeCb, reinterpret_cast<void *>(type), kCommTxnTimeoutMillis);
}

// 0x83371258
void CommBlockedUserImpl::SetBlockTypeCb(Transaction *response, void *_type)
{
    int error = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->TranslateErrorCode(response->GetErrorCode());
    if (error == ERR_OK)
    {

        mBlockType = static_cast<MessengerAttributeType>(reinterpret_cast<int>(_type));
    }

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(response->GetErrorCode());

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnSetBlockType, static_cast<CommBlockedUser *>(this), error);
}






// 0x83371358
CommRecentPlayerImpl::CommRecentPlayerImpl()
{
    mPlasmaUser = NULL;
    mGameInviteHelper = NULL;
}
// 0x833713B8
CommRecentPlayerImpl::~CommRecentPlayerImpl()
{
    if (mPlasmaUser != NULL)
    {

        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->ReleaseUser(PLASMA_USER_SOURCE_COMM_RECENT_PLAYERS, mPlasmaUser);
        mPlasmaUser = NULL;
    }

    if (mGameInviteHelper != NULL)
    {

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->ReleaseGameInviteUser(mGameInviteHelper);
        mGameInviteHelper = NULL;
    }
}
// 0x833714A8
void CommRecentPlayerImpl::Init(const char *name, const __int64 id)
{

    mPlasmaUser = static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->CreateUser(PLASMA_USER_SOURCE_COMM_RECENT_PLAYERS, name, id);


    mGameInviteHelper = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->CreateGameInviteUser(mPlasmaUser);
}






// 0x83371550
CommLocalUserImpl::CommLocalUserImpl()
{
    Clear();
}
// 0x833715A0
CommLocalUserImpl::~CommLocalUserImpl()
{
    Clear();
}
// 0x833715E0
void CommLocalUserImpl::Clear()
{
    mPlasmaUser = NULL;
    mPresenceStatus = MESSENGER_PRESENCE_OFFLINE;
    mProductStatusText[0] = 0;
    mTitleString[0] = 0;
    mTitleId = 0;
    mIsVoiceEnabled = false;
    mIsJoinable = false;
    mHasSuspendedTextMessages = false;
    mHasSuspendedMessages = false;
    mIsEmailForwarded = false;
    mForwardedEmail[0] = 0;
    mNewIsEmailForwarded = false;
    mNewForwardedEmail[0] = 0;
    mIsGagged = false;
    mIsXboxGagged = false;
    mResource[0] = 0;
    mDomain[0] = 0;
    mSubdomain[0] = 0;
}
// 0x83371718
void CommLocalUserImpl::SetFullname(const char *fullname, __int64 localUserId)
{

    CommUserName username(fullname, NULL);

    PlasmaUserManager *plasmaUserManager = HubSingle::Instance()->GetPlasmaUserManager();
    mPlasmaUser = static_cast<PlasmaUserImpl *>(plasmaUserManager->GetLocalUser());
    if (mPlasmaUser != NULL)
    {
        mPlasmaUser->SetName(username.mUsername);
    }

    Utilities::StringCopy(mResource, sizeof(mResource), username.mResource);
    Utilities::StringCopy(mDomain, sizeof(mDomain), username.mDomain);
    Utilities::StringCopy(mSubdomain, sizeof(mSubdomain), username.mSubdomain);














}

// 0x83371820
void CommLocalUserImpl::SetPresenceStatus(MessengerPresenceStatus status)
{
    mPresenceStatus = status;
}
// 0x83371850
void CommLocalUserImpl::SetProductStatusText(const char *productStatusText)
{
    Utilities::StringCopy(mProductStatusText, sizeof(mProductStatusText), productStatusText);
}
// 0x83371888
void CommLocalUserImpl::OverrideTitleString(const char *titleString)
{
    Utilities::StringCopy(mTitleString, sizeof(mTitleString), titleString);
}
// 0x833718C0
void CommLocalUserImpl::OverrideTitleId(int titleid)
{
    mTitleId = titleid;
}
// 0x833718F0
void CommLocalUserImpl::UpdatePresence()
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    char globalStatus[128];

    sprintf(globalStatus, "en=Playing %s", mTitleString);







    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->SetPresence(&txn, GetResourceString(), mPresenceStatus, globalStatus, mProductStatusText, (mIsVoiceEnabled ? MESSENGER_FLAG_VOIP : MESSENGER_FLAG_NONE) | (mIsJoinable ? MESSENGER_FLAG_INVITES : MESSENGER_FLAG_NONE) | (mHasSuspendedMessages ? MESSENGER_FLAG_SUSPEND : MESSENGER_FLAG_NONE) | (mHasSuspendedTextMessages ? MESSENGER_FLAG_BLOCK_TEXT : MESSENGER_FLAG_NONE), NULL, mTitleString, mTitleId, NULL);


    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommLocalUserImpl::UpdatePresenceCb, NULL, kCommTxnTimeoutMillis);
}
// 0x83371AF0
void CommLocalUserImpl::UpdatePresenceCb(Transaction *response, void *)
{
    int error = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->TranslateErrorCode(response->GetErrorCode());
    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(response->GetErrorCode());

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnLocalPresenceUpdated, static_cast<CommLocalUser *>(this), error);
}
// 0x83371BD8
void CommLocalUserImpl::SetEmailForwarding(bool forwardEmail, const char *address)
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    mNewIsEmailForwarded = forwardEmail;
    Utilities::StringCopy(mNewForwardedEmail, sizeof(mNewForwardedEmail), address);

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->SetEmailForwarding(&txn, address, forwardEmail);

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommLocalUserImpl::SetEmailForwardingCb, NULL, kCommTxnTimeoutMillis);
}
// 0x83371D28
void CommLocalUserImpl::SetEmailForwardingCb(Transaction *response, void *)
{
    int error = response->GetErrorCode();
    if (error != kMessengerErrorAddress)
    {

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->TranslateErrorCode(response->GetErrorCode());
    }
    if (error == ERR_OK)
    {

        SetEmailForwardingData(mNewIsEmailForwarded, mNewForwardedEmail);
    }


    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(response->GetErrorCode());

    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnEmailForwardingChanged, static_cast<CommLocalUser *>(this), error);
}
// 0x83371E58
void CommLocalUserImpl::SetEmailForwardingData(bool forwardEmail, const char *address)
{
    mIsEmailForwarded = forwardEmail;
    Utilities::StringCopy(mForwardedEmail, sizeof(mForwardedEmail), address);
}
// 0x83371EB8
void CommLocalUserImpl::HandleGagOrder(bool isGagged)
{
    mIsGagged = isGagged;



    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnAdminGag, static_cast<CommLocalUser *>(this), isGagged);
}

} // namespace Fesl
