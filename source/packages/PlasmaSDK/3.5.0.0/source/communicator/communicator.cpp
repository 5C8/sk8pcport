// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::CommunicatorImpl, the communicator manager: logs in to the messenger once the connection is up, syncs the
/// friend, block and recent player rosters and the e-mail settings, finds users, broadcasts messages and turns the
/// messenger's notices (roster, presence, game invites, messages, pings, admin orders) into listener calls.

#include "fesl/communicator/commlistener.h"
#include "fesl/domainpartition.h"
#include "fesl/error.h"
#include "fesl/feslgeneral.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/messengerservice.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/util.h"
#include "fesl/internal/xb360messengerinterceptor.h"
#include "fesl/telemetrymanager.h"
#include "fesl/threads.h"

#include <string.h>

// The messenger protocol version the communicator logs in with.
static const char *MESSENGER_VERSION = "2.0";
namespace Fesl {

unsigned int CommunicatorImpl::msCurrentRef;
CommunicatorImpl *CommunicatorImpl::msInstance;

// The communicator's defaults and limits (names are guesses).
enum
{
    kDefaultMaxMessageCount = 128,          // text messages kept before the oldest go
    kDefaultMaxRecentPlayersCount = 32,     // recent players kept before the oldest go
    kListAllocGrow = 16,                    // nodes a user or message list adds whenever it runs out
    kBroadcastBufferOverhead = 256          // a broadcast transaction's room besides the recipients and texts
};

// The connection errors an admin order disconnects with are fesl/error.h's (the Skate 1 PDB's names):
//   CONN_ERR_SERVER_FORCED_LOGOFF (-204): the account logged in elsewhere ("Admin Notice: Duplicate");
//   CONN_ERR_BANNED (-208): an admin booted the user ("Admin Notice: Boot").
// A transaction that timed out has ERR_TIMEOUT (-102, fesl/feslgeneral.h).




// 0x8336AA58
Communicator::~Communicator()
{
}

// 0x8336AA90
Manager *CreateCommunicator(ServiceHubImpl *shi)
{

    return new CommunicatorImpl360(shi);



}

// 0x8336AB00
CommunicatorImpl::CommunicatorImpl(ServiceHubImpl *impl)
{
    mServiceHubImpl = impl;
    mLastInternalError = 0;

    mMaxMessageCount = kDefaultMaxMessageCount;
    mMaxRecentPlayersCount = kDefaultMaxRecentPlayersCount;

    // Nothing to wait for yet.
    mRosterWaitCount = 0;
    mRosterAsyncTimer = 0;
    mFriendListComplete = false;
    mFindUsersWaitCount = 0;
    mFindUsersAsyncTimeout = 0;

    // Presence subscriptions of the Plasma users go through the communicator.

    static_cast<PlasmaUserManagerImpl *>(mServiceHubImpl->GetPlasmaUserManager())->RegisterMediator(PLASMA_USER_SUBSCRIPTION_PRESENCE, &mPresenceMediator, NULL);


    CommMessageListImpl::SetCommunicatorImpl(this);
    CommunicatorImpl::msInstance = this;


    mGlobalMessageList.Alloc(0, kListAllocGrow);
    mSystemMessageList.Alloc(0, kListAllocGrow);


    mSubSystemConnectError = 0;
    mSubSystemState = SUBSYSTEM_STATE_PREINIT;
    ConnectionImpl::Instance()->AddSubSystemListener(this);
}
// 0x8336AD78
CommunicatorImpl::~CommunicatorImpl()
{
    Unsync();

    ConnectionImpl::Instance()->RemoveSubSystemListener(this);
}
// 0x8336AF10
int CommunicatorImpl::TranslateErrorCode(int code)
{
    int result = code;

    switch (code)
    {
        // Errors the listeners know as they are.
        case ERR_OK:
        case ERR_TIMEOUT:
        case -112:
        case -201:
        case -210:
        case -211:
        case -212:
        case -213:
        case -250:
        case -251:
            break;

        case kMessengerErrorNetwork:
        case kMessengerErrorBsod:
            result = COMMUNICATOR_ERR_SERVER;
            break;

        case kMessengerErrorPassword:
        case kMessengerErrorMissing:
        case kMessengerErrorResource:
        case kMessengerErrorSession:
        case kMessengerErrorUser:
        case kMessengerErrorAuth:
        case -100:
        case -103:
        case kTransactionErrorCancelled:
        case -105:
        case -109:
            result = COMMUNICATOR_ERR_SYSTEM;
            break;
        default:
            FESL_VERIFY(false && "CommunicatorImpl::TranslateError() - ERROR CODE NOT WRAPPED!!!!");
            break;
    }

    return result;
}
// 0x8336B350
void CommunicatorImpl::SetInternalError(int code)
{
    mLastInternalError = code;
}
// 0x8336B380
void CommunicatorImpl::Idle(unsigned long curMillis)
{
    if (mFindUsersWaitCount > 0)
    {

        if (curMillis > mFindUsersAsyncTimeout)
        {


            GetDispatcher()->Dispatch(&CommListener::OnFindUserResult, static_cast<CommUserList *>(&mFindUsersList), static_cast<int>(ERR_TIMEOUT));

            mFindUsersList.Dealloc();
            mFindUsersWaitCount = 0;
        }
    }
}
// 0x8336B438
void CommunicatorImpl::OnSubSystemConnIdle(unsigned long curMillis)
{
    if (mRosterWaitCount > 0)
    {

        if (curMillis > mRosterAsyncTimer)
        {
            // The sync cannot finish without the rest of the roster.



            mServiceHubImpl->MessengerDisconnect(ERR_TIMEOUT);
            mRosterWaitCount = 0;
        }
    }

}

/**
  \brief The connection is up: logs in to the messenger with the connection's login key; LoginCb goes on.
*/
// 0x8336B4A0
void CommunicatorImpl::OnSubSystemConnect()
{
    mSubSystemState = SUBSYSTEM_STATE_INIT;


    mMessengerService = mServiceHubImpl->GetMessengerService();
    RegisterAsyncCallbacks();


    mRosterWaitCount = 0;
    mRosterAsyncTimer = 0;
    mFriendListComplete = false;
    mFindUsersWaitCount = 0;
    mFindUsersAsyncTimeout = 0;


    mServiceHubImpl->AddIdler(this);

    char buf[256];

    Transaction txn(buf, sizeof(buf));


    const char *lkey = ConnectionImpl::Instance()->GetLkey();
    const char *sku = mServiceHubImpl->GetTitleParameters()->GetTitleInfo()->GetSKU();
    const char *clientString = mServiceHubImpl->GetTitleParameters()->GetServerInfo()->GetClientString();
    char resource[128];
    mServiceHubImpl->GetDefaultDomainPartition()->GetDomainPartitionString(resource);

    mMessengerService->Authenticate(&txn, lkey, sku, MESSENGER_VERSION, clientString, resource);
    mMessengerService->GetTransactor()->Nonblock(&txn, this, &CommunicatorImpl::LoginCb, NULL, kCommTxnTimeoutMillis);
}
// 0x8336B740
void CommunicatorImpl::LoginCb(Transaction *response, void *)
{
    int error = ERR_OK;

    // Bad credentials and resources reach the connection untranslated.

    if (response->GetErrorCode() == kMessengerErrorAuth || response->GetErrorCode() == kMessengerErrorResource)
    {
        error = response->GetErrorCode();
    }
    else
    {
        error = TranslateErrorCode(response->GetErrorCode());
    }

    if (error == ERR_OK)
    {

        MessengerAuthenticateResult result(response);

        PlasmaUser *user = mServiceHubImpl->GetPlasmaUserManager()->GetLocalUser();
        __int64 loginUserId = user != NULL ? user->GetUserId() : 0;

        mLocalUser.SetFullname(result.GetUser(), loginUserId);
        mLocalUser.OverrideTitleString(result.GetTitle());
        mLocalUser.OverrideTitleId(result.GetTitleId());

        // The rosters next: friends, blocked users, recent players, then the e-mail settings.
        SyncFriendRoster();
    }

    else
    {

        mSubSystemState = SUBSYSTEM_STATE_ERROR;
        mSubSystemConnectError = response->GetErrorCode();
    }
}
// 0x8336B928
void CommunicatorImpl::SyncFriendRoster()
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));


    mFriendListComplete = false;
    mRosterWaitCount = 0;


    mMessengerService->GetRoster(&txn, MESSENGER_ROSTER_BUDDY, NULL, mLocalUser.GetDomain(), true, true);
    mMessengerService->GetTransactor()->Nonblock(&txn, this, &CommunicatorImpl::GetRosterFriendCb, NULL, kCommTxnTimeoutMillis);
}
// 0x8336BA48
void CommunicatorImpl::GetRosterFriendCb(Transaction *response, void *)
{
    int error = TranslateErrorCode(response->GetErrorCode());

    if (error == ERR_OK)
    {

        MessengerGetRosterResult result(response);

        mFriendList.Alloc(result.GetSize(), kListAllocGrow);
        mGameInviteUserList.Alloc(0, kListAllocGrow, false, false);
        mMessageUserList.Alloc(0, kListAllocGrow, false, false);

        mRosterWaitCount = result.GetSize();


        if (mRosterWaitCount == 0)
        {

            SyncBlockRoster();
        }
        else
        {
            // OnSubSystemConnIdle disconnects when the notices stop coming.

            mRosterAsyncTimer = Threads::Instance()->GetCurMillis() + kCommRosterNoticeTimeoutMillis;
        }




        TelemetryHelperLogIntEvent(kCommTelemetryHardwareModule, kCommTelemetryFriendCount, result.GetSize());
    }
    else
    {

        mSubSystemState = SUBSYSTEM_STATE_ERROR;
        mSubSystemConnectError = response->GetErrorCode();
    }
}
// 0x8336BBD0
void CommunicatorImpl::SyncBlockRoster()
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    mFriendListComplete = true;
    mRosterWaitCount = 0;


    mMessengerService->GetRoster(&txn, MESSENGER_ROSTER_IGNORE, NULL, mLocalUser.GetDomain(), false, false);
    mMessengerService->GetTransactor()->Nonblock(&txn, this, &CommunicatorImpl::GetRosterBlockCb, NULL, kCommTxnTimeoutMillis);
}
// 0x8336BCF0
void CommunicatorImpl::GetRosterBlockCb(Transaction *response, void *)
{
    int error = TranslateErrorCode(response->GetErrorCode());

    if (error == ERR_OK)
    {

        MessengerGetRosterResult result(response);

        mBlockList.Alloc(result.GetSize(), kListAllocGrow);
        mRosterWaitCount = result.GetSize();


        if (mRosterWaitCount == 0)
        {

            SyncRecentPlayersRoster();
        }
        else
        {


            mRosterAsyncTimer = Threads::Instance()->GetCurMillis() + kCommRosterNoticeTimeoutMillis;
        }
    }
    else
    {

        mSubSystemState = SUBSYSTEM_STATE_ERROR;
        mSubSystemConnectError = response->GetErrorCode();
    }
}
// 0x8336BE20
void CommunicatorImpl::SyncRecentPlayersRoster()
{



    mRecentPlayersList.Alloc(kListAllocGrow, kListAllocGrow);

    SyncEmail();
}
// 0x8336BE70
void CommunicatorImpl::OnRosterNotice(Transaction *response)
{

    MessengerRosterResult result(response);



    if (mRosterWaitCount > 0)
    {


        mRosterAsyncTimer = Threads::Instance()->GetCurMillis() + kCommRosterNoticeTimeoutMillis;

        if (!mFriendListComplete)
        {

            mFriendList.AddFromRosterResult(&result);

            mRosterWaitCount--;
            if (mRosterWaitCount == 0)
            {
                SyncBlockRoster();
            }
        }
        else
        {

            mBlockList.AddFromRosterResult(&result);

            mRosterWaitCount--;
            if (mRosterWaitCount == 0)
            {
                SyncRecentPlayersRoster();
            }
        }
    }
}
// 0x8336BF98
void CommunicatorImpl::SyncEmail()
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    mMessengerService->GetEmailForwarding(&txn);
    mMessengerService->GetTransactor()->Nonblock(&txn, this, &CommunicatorImpl::GetEmailCb, NULL, kCommTxnTimeoutMillis);
}
// 0x8336C080
void CommunicatorImpl::GetEmailCb(Transaction *response, void *)
{

    int error = TranslateErrorCode(response->GetErrorCode());
    if (error == ERR_OK)
    {
        MessengerGetEmailForwardingResult result(response);
        mLocalUser.SetEmailForwardingData(result.IsEnabled(), result.GetEmail());

        // A sync that got this far clears an error of an earlier one.
        SetInternalError(ERR_OK);

        // All subscriptions (-1); the rosters' users are synced in order, the last one finishes.
        DelayedFunctor df;
        MakeDelayedFunctor(df, this, &CommunicatorImpl::FinishSync);

        static_cast<PlasmaUserManagerImpl *>(mServiceHubImpl->GetPlasmaUserManager())->Sync(PLASMA_USER_SOURCE_COMM_FRIENDS, NULL, NULL, -1);

        static_cast<PlasmaUserManagerImpl *>(mServiceHubImpl->GetPlasmaUserManager())->Sync(PLASMA_USER_SOURCE_COMM_BLOCKS, NULL, NULL, -1);

        static_cast<PlasmaUserManagerImpl *>(mServiceHubImpl->GetPlasmaUserManager())->Sync(PLASMA_USER_SOURCE_COMM_RECENT_PLAYERS, &df, NULL, -1);
    }
    else
    {

        mSubSystemState = SUBSYSTEM_STATE_ERROR;
        mSubSystemConnectError = response->GetErrorCode();
    }
}
// 0x8336C230
void CommunicatorImpl::FinishSync()
{


    ServiceHubImpl::Instance()->GetXB360MessengerInterceptor()->EnableNotificationListening();


    mInternalDispatcher.Dispatch(&CommListenerInternal::OnCommConnect, ERR_OK);
    mSubSystemState = SUBSYSTEM_STATE_CONNECTED;
}

/**
  \brief The connection went down: stops idling and the presence mediation and empties the lists.
*/
// 0x8336C280
void CommunicatorImpl::OnSubSystemDisconnect()
{
    mSubSystemState = SUBSYSTEM_STATE_PREINIT;

    mServiceHubImpl->RemoveIdler(this);


    static_cast<PlasmaUserManagerImpl *>(mServiceHubImpl->GetPlasmaUserManager())->UnregisterMediator(PLASMA_USER_SUBSCRIPTION_PRESENCE);

    Unsync();
}
// 0x8336C328
void CommunicatorImpl::Unsync()
{
    mFriendList.Dealloc();
    mBlockList.Dealloc();
    mFindUsersList.Dealloc();
    mRecentPlayersList.Dealloc();
    mLocalUser.Clear();

    mSystemMessageList.Dealloc();
    mGlobalMessageList.Dealloc();
}

/**
  \brief Returns the game invite user of a Plasma user; NULL when there is none.
*/
// 0x8336C400
CommGameInviteUserImpl *CommunicatorImpl::GetGameInviteUser(PlasmaUserImpl *user)
{
    CommGameInviteUserImpl *result = NULL;


    void *pos = mGameInviteUserList.GetHeadPos();
    while (pos != NULL && result == NULL)
    {
        CommGameInviteUserImpl *test = mGameInviteUserList.GetNext(pos);


        if (test->GetUser() == user)
        {
            result = test;
        }
    }

    return result;
}
// 0x8336C4C8
CommGameInviteUserImpl *CommunicatorImpl::CreateGameInviteUser(PlasmaUserImpl *user)
{
    CommGameInviteUserImpl *result = GetGameInviteUser(user);

    if (result == NULL)
    {

        result = mGameInviteUserList.PushTail(NULL);
        result->SetUser(user);
    }


    result->AddRef();

    return result;
}
// 0x8336C548
void CommunicatorImpl::ReleaseGameInviteUser(CommGameInviteUserImpl *user)
{
    if (user->ReleaseRef())
    {

        mGameInviteUserList.Remove(user, true);
    }
}
// 0x8336C598
void CommunicatorImpl::RevokeAllGameInvites()
{
    void *pos = mGameInviteUserList.GetHeadPos();
    while (pos != NULL)
    {
        CommGameInviteUserImpl *user = mGameInviteUserList.GetNext(pos);
        if (user->IsGameInviteSent())
        {
            user->RevokeGameInvite();
        }
    }
}
// 0x8336C650
CommMessageUserImpl *CommunicatorImpl::GetMessageUser(PlasmaUserImpl *user)
{
    CommMessageUserImpl *result = NULL;


    void *pos = mMessageUserList.GetHeadPos();
    while (pos != NULL && result == NULL)
    {
        CommMessageUserImpl *test = mMessageUserList.GetNext(pos);


        if (test->GetUser() == user)
        {
            result = test;
        }
    }

    return result;
}
// 0x8336C718
CommMessageUserImpl *CommunicatorImpl::CreateMessageUser(PlasmaUserImpl *user)
{
    CommMessageUserImpl *result = GetMessageUser(user);

    if (result == NULL)
    {

        result = mMessageUserList.PushTail(NULL);
        result->SetUser(user);
    }

    result->AddRef();

    return result;
}
// 0x8336C798
void CommunicatorImpl::ReleaseMessageUser(CommMessageUserImpl *user)
{
    if (user->ReleaseRef())
    {

        mMessageUserList.Remove(user, true);
    }

}


/**
  \brief Sets how many recent players are kept, dropping the oldest ones beyond it.
*/
// 0x8336C7E8
void CommunicatorImpl::SetMaxRecentPlayersCount(int count)
{
    mMaxRecentPlayersCount = count;


    while (mRecentPlayersList.GetCount() > count)
    {


        mRecentPlayersList.RemovePlayer(mRecentPlayersList.GetByIndex(mRecentPlayersList.GetCount() - 1));
    }
}
/**
  \brief Searches the messenger's users; FindUsersCb and the user notices fill the found users list.
  \param global  Search all domains, not only the local user's resource.
*/
// 0x8336C8A0
void CommunicatorImpl::FindUsers(const char *searchString, bool global, int maxUsers)
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));



    mMessengerService->FindUsers(&txn, searchString, NULL, global ? NULL : mLocalUser.GetResourceString(), false, maxUsers);
    mMessengerService->GetTransactor()->Nonblock(&txn, this, &CommunicatorImpl::FindUsersCb, NULL, kCommTxnTimeoutMillis);
}
// 0x8336C9D0
void CommunicatorImpl::FindUsersCb(Transaction *response, void *)
{
    int error = TranslateErrorCode(response->GetErrorCode());

    if (error == ERR_OK)
    {
        MessengerFindUsersResult result(response);
        mFindUsersWaitCount = result.GetSize();

        if (mFindUsersWaitCount > 0)
        {
            mFindUsersList.Alloc(mFindUsersWaitCount, kListAllocGrow);

            // Idle ends the search when the notices stop coming.
            mFindUsersAsyncTimeout = Threads::Instance()->GetCurMillis() + kCommUserNoticeTimeoutMillis;
        }
        else
        {


            GetDispatcher()->Dispatch(&CommListener::OnFindUserResult, static_cast<CommUserList *>(&mFindUsersList), ERR_OK);
        }
    }
    else
    {

        SetInternalError(response->GetErrorCode());

        GetDispatcher()->Dispatch(&CommListener::OnFindUserResult, static_cast<CommUserList *>(NULL), error);
    }
}


// 0x8336CB48
void CommunicatorImpl::OnUserNotice(Transaction *response)
{


    if (mFindUsersWaitCount > 0)
    {
        MessengerUserResult result(response);
        mFindUsersList.AddFromUserResult(&result);

        mFindUsersWaitCount--;


        mFindUsersAsyncTimeout = Threads::Instance()->GetCurMillis() + kCommUserNoticeTimeoutMillis;
        if (mFindUsersWaitCount == 0)
        {


            GetDispatcher()->Dispatch(&CommListener::OnFindUserResult, static_cast<CommUserList *>(&mFindUsersList), ERR_OK);
            mFindUsersList.Dealloc();
        }
    }
}

/**
  \brief Sends a message to several users at once (BroadcastCb reports it); no recipients and a gagged local
         user get COMMUNICATOR_ERR_EMPTY_LIST and COMMUNICATOR_ERR_GAGGED.
*/
// 0x8336CC68
void CommunicatorImpl::Broadcast(PlasmaUser *recipients[], int recipientCount, MessengerMessageType type, const char *subject, const char *message, int secs)
{
    AllocNamePusher tempMemPusher("CommunicatorImpl::Broadcast");

    if (recipientCount > 0)
    {
        if (!mLocalUser.IsGagged())
        {
            // The recipients as one string: "name1<resource>,name2<resource>,...".
            const char *resourceString = mLocalUser.GetResourceString();
            int resourceStringLen = strlen(resourceString);

            int userStringSize = 0;
            for (int counter = 0; counter < recipientCount; ++counter)
            {
                userStringSize += strlen(recipients[counter]->GetUsername()) + resourceStringLen + 1;
            }

            char *userString = (char *)AllocatorImpl::InternalInstance()->Alloc(userStringSize, ALLOCATION_TYPE_TEMPORARY_USE);
            userString[0] = '\0';
            for (int counter = 0; counter < recipientCount - 1; ++counter)
            {
                strcat(userString, recipients[counter]->GetUsername());
                strcat(userString, resourceString);
                strcat(userString, ",");
            }
            strcat(userString, recipients[recipientCount - 1]->GetUsername());
            strcat(userString, resourceString);
            userString[userStringSize - 1] = '\0';

            // The transaction holds the recipients, subject and message.
            int bufSize = kBroadcastBufferOverhead;
            bufSize += Utilities::SafeStringAllocSize(subject);
            bufSize += Utilities::SafeStringAllocSize(message);
            bufSize += userStringSize;

            char *buf = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE);
            Transaction txn(buf, bufSize);

            mMessengerService->Broadcast(&txn, type, userString, subject, message, secs);
            mMessengerService->GetTransactor()->Nonblock(&txn, this, &CommunicatorImpl::BroadcastCb, NULL, kCommTxnTimeoutMillis);

            AllocatorImpl::InternalInstance()->Free(userString, ALLOCATION_TYPE_TEMPORARY_USE);
            AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
        }
        else
        {
            static_cast<TransactorImpl *>(mMessengerService->GetTransactor())->QueueError(COMMUNICATOR_ERR_GAGGED, this, &CommunicatorImpl::BroadcastCb, NULL);
        }
    }
    else
    {
        static_cast<TransactorImpl *>(mMessengerService->GetTransactor())->QueueError(COMMUNICATOR_ERR_EMPTY_LIST, this, &CommunicatorImpl::BroadcastCb, NULL);
    }
}
// 0x8336D100
void CommunicatorImpl::BroadcastCb(Transaction *response, void *)
{
    AllocNamePusher tempMemPusher("CommunicatorImpl::BroadcastCb");

    MessengerBroadcastResult result(response);

    int error = response->GetErrorCode();

    int errCount = 0;
    PlasmaUser **users = NULL;
    int *errors = NULL;

    // The errors the communicator queued itself and the partial failure are reported as they are.

    if (error != kMessengerErrorBroadcast && error != COMMUNICATOR_ERR_EMPTY_LIST && error != COMMUNICATOR_ERR_GAGGED)
    {
        error = TranslateErrorCode(error);
    }
    else if (error == kMessengerErrorBroadcast)
    {
        // The result lists "name: code" pairs separated by spaces; every space starts one more.
        char *errorString = result.GetErrors();
        while ((errorString = strchr(errorString, ' ')) != NULL)
        {
            ++errCount;
            ++errorString;
        }


        users = (PlasmaUser **)AllocatorImpl::InternalInstance()->Alloc(errCount * sizeof(PlasmaUser *), ALLOCATION_TYPE_TEMPORARY_USE);
        errors = (int *)AllocatorImpl::InternalInstance()->Alloc(errCount * sizeof(int), ALLOCATION_TYPE_TEMPORARY_USE);


        errorString = result.GetErrors();
        // As shipped, counter never advances: every pair is written to the first entry.
        char *user = strtok(errorString, ": ");
        char *errCode = strtok(NULL, ": ");
        int counter = 0;
        if (user != NULL && errCode != NULL)
        {
            do
            {
                users[counter] = mServiceHubImpl->GetPlasmaUserManager()->GetByName(user);
                FESL_VERIFY(users[counter] != 0);

                // As shipped, the "rate" and "full" tests miss "== 0": any other code reads as 'rate'.


                if (strcmp(errCode, "user") == 0 || strcmp(errCode, "rsrc") == 0 || strcmp(errCode, "auth") == 0)
                {
                    errors[counter] = COMMUNICATOR_ERR_SYSTEM;
                }
                else if (strcmp(errCode, "rate"))
                {
                    errors[counter] = kMessengerErrorRate;
                }
                else if (strcmp(errCode, "full"))
                {
                    errors[counter] = kMessengerErrorFull;
                }
                else
                {
                    FESL_VERIFY(false && "CommunicatorImpl::BroadcastCb - Unknown error code.");
                    errors[counter] = 0;
                }

            } while ((user = strtok(NULL, ": ")) != NULL && (errCode = strtok(NULL, ": ")) != NULL);
        }
        else
            FESL_VERIFY(false && "CommunicatorImpl::BroadcastCb - No errors on a brde.");
    }


    GetDispatcher()->Dispatch(&CommListener::OnMessageBroadcasted, error, errCount, users, errors);

    if (users != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(users, ALLOCATION_TYPE_TEMPORARY_USE);
        AllocatorImpl::InternalInstance()->Free(errors, ALLOCATION_TYPE_TEMPORARY_USE);
    }
}
// 0x8336D5D0
void CommunicatorImpl::SetMaxMessageCount(int count)
{
    mMaxMessageCount = count;


    if (count < mGlobalMessageList.GetMessageCount())
        mGlobalMessageList.Trim(mGlobalMessageList.GetMessageCount() - count);
}


/**
  \brief Binds the three presence callbacks to this mediator.
*/
// 0x8336D668
CommunicatorImpl::CommunicatorPresenceMediator::CommunicatorPresenceMediator()
{

    MakeFunctor(mSetPresenceCb, this, &CommunicatorPresenceMediator::SetPresenceCb);

    MakeFunctor(mSetPresenceBatchCb, this, &CommunicatorPresenceMediator::SetPresenceBatchCb);

    MakeFunctor(mRemoveCb, this, &CommunicatorPresenceMediator::RemoveCb);
}
/**
  \brief A user got a presence subscription: receives its presence, unless it is the local user.
*/
// 0x8336D718
void CommunicatorImpl::CommunicatorPresenceMediator::OnUserAdded(PlasmaUserSource source, PlasmaDataSubscription subscription, PlasmaUserImpl *user)
{


    if (HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId() != user->GetUserId())
    {
        user->SetReceivingPresenceInternal(true, &mSetPresenceCb);
    }
}
// 0x8336D7F0
void CommunicatorImpl::CommunicatorPresenceMediator::SetPresenceCb(int err)
{

    static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->SyncComplete(PLASMA_USER_SUBSCRIPTION_PRESENCE, err, false);
}

// 0x8336D860
void CommunicatorImpl::CommunicatorPresenceMediator::OnBatchAdd(PlasmaUserSource source, PlasmaDataSubscription subscription)
{


    const HeapLinkedList<PlasmaUserImpl> *userList = static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->GetUserList();

    mCurrentSource = source;
    mCurrentUserPos = userList->GetHeadPos();


    SetPresenceBatchCb(ERR_OK);
}
// 0x8336D8E8
void CommunicatorImpl::CommunicatorPresenceMediator::SetPresenceBatchCb(int err)
{


    const HeapLinkedList<PlasmaUserImpl> *userList = static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->GetUserList();

    PlasmaUser *localUser = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser();
    CommFriendListImpl *localFriendlist = NULL;
    localFriendlist = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetFriendListInternal();
    __int64 localUserId = 0;
    if (localUser != NULL)
    {
        localUserId = localUser->GetUserId();
    }


    PlasmaUserImpl *nextUser = NULL;
    while (mCurrentUserPos != NULL)
    {

        PlasmaUserImpl *test = userList->GetNext(mCurrentUserPos);


        bool isPendingFriend = false;
        if (mCurrentSource == PLASMA_USER_SOURCE_COMM_FRIENDS)
        {
            CommFriendImpl360 *friendTest = localFriendlist->GetByUserIdInternal(test->GetUserId());

            isPendingFriend = friendTest != NULL && friendTest->GetPendingStatus() != COMMUNICATOR_NOT_PENDING;
        }





        if (test->IsType(mCurrentSource) && test->GetUserId() != 0 && localUserId != test->GetUserId() && !isPendingFriend)
        {
            nextUser = test;
            break;
        }
    }

    if (err == ERR_OK && nextUser != NULL)
    {
        nextUser->SetReceivingPresenceInternal(true, &mSetPresenceBatchCb);
    }
    else
    {


        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->SyncComplete(PLASMA_USER_SUBSCRIPTION_PRESENCE, err, false);
    }
}

// 0x8336DBA0
void CommunicatorImpl::CommunicatorPresenceMediator::OnUserRemoved(PlasmaUserSource source, PlasmaUserImpl *user)
{
    user->SetReceivingPresenceInternal(false, &mRemoveCb);
}
// 0x8336DBE0
void CommunicatorImpl::CommunicatorPresenceMediator::RemoveCb(int err)
{

    if (err != kTransactionErrorCancelled)
    {
        FESL_VERIFY(err == ERR_OK && "Error in PDEL (presence unsubscribe failed)");
    }
}





// 0x8336DC80
void OnGameInviteNoticeStatic(Transaction *response, void *data)
{
    static_cast<CommunicatorImpl *>(data)->OnGameInviteNotice(response);
}
// 0x8336DCB0
void OnMutualRosterNoticeStatic(Transaction *response, void *data)
{
    static_cast<CommunicatorImpl *>(data)->OnMutualRosterNotice(response);
}
// 0x8336DCE0
void OnReceiveNoticeStatic(Transaction *response, void *data)
{
    static_cast<CommunicatorImpl *>(data)->OnReceiveNotice(response);
}
// 0x8336DD10
void OnPingNoticeStatic(Transaction *response, void *data)
{
    static_cast<CommunicatorImpl *>(data)->OnPingNotice(response);
}
// 0x8336DD40
void OnUserNoticeStatic(Transaction *response, void *data)
{
    static_cast<CommunicatorImpl *>(data)->OnUserNotice(response);
}
// 0x8336DD70
void OnRosterNoticeStatic(Transaction *response, void *data)
{
    static_cast<CommunicatorImpl *>(data)->OnRosterNotice(response);
}
// 0x8336DDA0
void OnPresenceNoticeStatic(Transaction *response, void *data)
{
    static_cast<CommunicatorImpl *>(data)->OnPresenceNotice(response);
}
// 0x8336DDD0
void OnAdminNoticeStatic(Transaction *response, void *data)
{
    static_cast<CommunicatorImpl *>(data)->OnAdminNotice(response);
}
// 0x8336DE00
void CommunicatorImpl::RegisterAsyncCallbacks()
{
    mMessengerService->GetTransactor()->SetAsyncCallback(MESSENGER_TXN_ADMIN, OnAdminNoticeStatic, this);
    mMessengerService->GetTransactor()->SetAsyncCallback(MESSENGER_TXN_GAME_INVITE_NOTICE, OnGameInviteNoticeStatic, this);
    mMessengerService->GetTransactor()->SetAsyncCallback(MESSENGER_TXN_MUTUAL_ROSTER_NOTICE, OnMutualRosterNoticeStatic, this);
    mMessengerService->GetTransactor()->SetAsyncCallback(MESSENGER_TXN_PING, OnPingNoticeStatic, this);
    mMessengerService->GetTransactor()->SetAsyncCallback(MESSENGER_TXN_GET_PRESENCE, OnPresenceNoticeStatic, this);
    mMessengerService->GetTransactor()->SetAsyncCallback(MESSENGER_TXN_RECEIVE, OnReceiveNoticeStatic, this);
    mMessengerService->GetTransactor()->SetAsyncCallback(MESSENGER_TXN_ROSTER, OnRosterNoticeStatic, this);
    mMessengerService->GetTransactor()->SetAsyncCallback(MESSENGER_TXN_USER, OnUserNoticeStatic, this);
}
// 0x8336E0C0
void CommunicatorImpl::OnPingNotice(Transaction *response)
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    MessengerPingResult result(response);

    FESL_VERIFY(sizeof(buf) > result.GetSize() + 64);

    mMessengerService->Ping(&txn, result.GetData(), result.GetSize());
    mMessengerService->GetTransactor()->Respond(&txn);
}
// 0x8336E218
void CommunicatorImpl::OnAdminNotice(Transaction *response)
{
    MessengerAdminResult result(response);

    switch (result.GetType())
    {
        case MESSENGER_ADMIN_BOOT:
            ConnectionImpl::Instance()->Disconnect(CONN_ERR_BANNED, ConnError_ConnLost, GOODBYE_CLIENT_NORMAL, "Admin Notice: Boot");
            break;
        case MESSENGER_ADMIN_DUPLICATE:
            ConnectionImpl::Instance()->Disconnect(CONN_ERR_SERVER_FORCED_LOGOFF, ConnError_ConnLost, GOODBYE_CLIENT_NORMAL, "Admin Notice: Duplicate");
            break;
        case MESSENGER_ADMIN_GAG:
            mLocalUser.HandleGagOrder(true);
            break;
        case MESSENGER_ADMIN_UNGAG:
            mLocalUser.HandleGagOrder(false);
            break;
        default:
            FESL_VERIFY(false && "Bad admin message type.");
            break;
    }
}
// 0x8336E388
void CommunicatorImpl::OnGameInviteNotice(Transaction *response)
{
    MessengerGameInviteNoticeResult result(response);

    // The other user: the host of an invite or a revoke, else the user who answered.
    const char *other = (result.GetType() == MESSENGER_INVITE_INVITE || result.GetType() == MESSENGER_INVITE_REVOKE) ? result.GetHost() : result.GetUser();

    CommUserName username(other, NULL);

    PlasmaUserImpl *owner = static_cast<PlasmaUserImpl *>(mServiceHubImpl->GetPlasmaUserManager()->GetByName(username.mUsername));


    if (owner != NULL)
    {
        // The local user's own notices change nothing.
        if (owner->IsType(PLASMA_USER_SOURCE_LOCAL))
            return;


        CommGameInviteUserImpl *toChange = GetGameInviteUser(owner);

        if (toChange != NULL)
        {
            toChange->HandleGameInviteNotification(&result);
        }
        else
        {
            FESL_VERIFY(false && "ERROR! List is OUT of SYNC!!!!");
        }
    }
    else
    {
        FESL_VERIFY(false && "ERROR! List is OUT of SYNC!!!!");
    }
}
// 0x8336E578
void CommunicatorImpl::OnMutualRosterNotice(Transaction *response)
{
    MessengerMutualRosterNoticeResult result(response);
    mFriendList.HandleMutualRosterNotification(&result);
}
// 0x8336E5F8
void CommunicatorImpl::OnPresenceNotice(Transaction *response)
{
    MessengerPresenceResult result(response);


    CommUserName username(result.GetUser(), NULL);

    PlasmaUserImpl *user = static_cast<PlasmaUserImpl *>(mServiceHubImpl->GetPlasmaUserManager()->GetByName(username.mUsername));
    if (user != NULL)
    {
        user->HandlePresenceNotice(&result);
    }
}
// 0x8336E6C8
void CommunicatorImpl::OnReceiveNotice(Transaction *response)
{
    MessengerReceiveResult result(response);

    if (result.GetType() == MESSENGER_MESSAGE_CHAT)
    {

        if (!mLocalUser.IsGagged())
        {
            mGlobalMessageList.HandleMessageNotification(&result);
        }
    }
    else
    {

        GetDispatcher()->Dispatch(&CommListener::OnAppMessageReceived, result.GetUser(), result.GetBody());
    }
}

} // namespace Fesl
