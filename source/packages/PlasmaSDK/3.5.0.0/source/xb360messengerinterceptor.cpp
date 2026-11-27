// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::XB360MessengerInterceptor: on Xbox 360 the messenger transactions are answered from Xbox Live (friends,
/// presence, invites) instead of the Plasma messenger server.

#include "fesl/accountservice.h"
#include "fesl/debug.h"
#include "fesl/hubsingle.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/internal/communicator/plasmauserimpl.h"
#include "fesl/internal/connection/xb360connectionimpl.h"
#include "fesl/internal/messengerservice.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/xb360messengerinterceptor.h"

#include <string.h>
#include <xtl.h>
#include <xbox.h>
#include <xonline.h>

namespace Fesl {
/// The index of the signed-in user the connection uses.
static int GetLocalUserIndex() { return HubSingle::ConnInstance()->GetActiveUserIndex(); }  // 0x8324E050

enum
{
    kUnsupportedPlatformError = -112,  // the error of the emulated responses to transactions Xbox Live has no match for
    kMaxListSize = 100,                // the size of the friend and presence lists (XONLINE_MAX_FRIENDS)
    kLookupTimeoutMillis = 10000       // the timeout of the account lookups
};

/// An interceptor for the messenger service; Tap puts it between the service's transactor and its transport.
// 0x8324CF38
XB360MessengerInterceptor::XB360MessengerInterceptor(MessengerService *messengerService)
{
    Clear();
    mTapped = false;
    mAuthenticated = false;
    mMessengerService = messengerService;

    // Room for 4 responses (growing by 4).
    mArrivedTransactionQueue.Alloc(4, 4, false, false);
}

// 0x8324CFF0
XB360MessengerInterceptor::~XB360MessengerInterceptor()
{
    Untap();

    Clear();


    mArrivedTransactionQueue.Dealloc();
}

// 0x8324D098
void XB360MessengerInterceptor::Clear()
{
    mTapped = false;
    mMessengerService = NULL;
    mTransactor = NULL;
    mInternetTransport = NULL;

    mNotificationHandle = INVALID_HANDLE_VALUE;
}
/// Puts the interceptor between transactor t and its transport, and reads the friends list.
// 0x8324D0F8
void XB360MessengerInterceptor::Tap(Transactor *t)
{
    mTapped = true;
    mTransactor = static_cast<TransactorImpl *>(t);
    mInternetTransport = mTransactor->GetTransport();

    // The transactor sends to the interceptor; the transport's packets come to it too.
    mTransactor->SetTransport(this);
    mInternetTransport->SetListener(this);

    // The friends, and no presence subscriptions yet.
    memset(mCurrentFriendList, 0, sizeof(mCurrentFriendList));
    mCurrentFriendCount = EnumerateFriends(mCurrentFriendList, kMaxListSize);

    XPresenceInitialize(kMaxListSize);
    mPresenceSubscriptionCount = 0;
    memset(mPresenceSubscriptionList, 0, sizeof(mPresenceSubscriptionList));
    memset(mPresenceTracker, 0, sizeof(mPresenceTracker));
}
/// Gives the transactor its transport back.
// 0x8324D218
void XB360MessengerInterceptor::Untap()
{
    if (!mTapped) {}
    else
    {
        mTransactor->SetTransport(mInternetTransport);
        mInternetTransport->SetListener(mTransactor);

        mTapped = false;
        mAuthenticated = false;
    }
    CloseHandle(mNotificationHandle);
}
/// After the messenger login: listens for the Xbox Live notifications and sets the presence to chat.
// 0x8324D2E0
void XB360MessengerInterceptor::EnableNotificationListening()
{
    mAuthenticated = true;

    // Friends, presence and invites come as notifications (Idle).
    mNotificationHandle = XNotifyCreateListener(XNOTIFY_ALL);

    char buf[256];
    Transaction t(buf, sizeof(buf));

    ServiceHubImpl::Instance()->GetMessengerService()->SetPresence(&t, "", MESSENGER_PRESENCE_CHAT, NULL, NULL, 0, NULL, NULL, 0, NULL);
    ServiceHubImpl::Instance()->GetMessengerConnTransactor()->Nonblock(&t);

}
// 0x8324D400
void XB360MessengerInterceptor::SetListener(AriesTransportListener *acl)
{
    // (The transactor stays the listener.)
}
/// Delivers one queued response per call, idles the transport and handles the Xbox Live notifications.
int XB360MessengerInterceptor::Idle(unsigned long curMillis)  // 0x8324D428
{

    if (mArrivedTransactionQueue.GetSize() > 0)
    {
        XB360MessengerInterceptor::QueuedTransaction *t = mArrivedTransactionQueue.Get(0);
        TransactionArrived(&t->txn);
        mArrivedTransactionQueue.PopHead();
    }


    mInternetTransport->Idle(curMillis);

    if (mAuthenticated)
    {
        unsigned long notification;
        unsigned long param;

        while (XNotifyGetNext(mNotificationHandle, 0, &notification, &param))
        {
            // Friends, presence or an accepted game invite.





            switch (notification)
            {
                case XN_FRIENDS_PRESENCE_CHANGED:
                case XN_FRIENDS_FRIEND_ADDED:
                case XN_FRIENDS_FRIEND_REMOVED:

                    HandleFriendsChange();

                    break;

                case XN_LIVE_PRESENCE_CHANGED:

                    HandlePresenceChange();

                    break;

                case XN_LIVE_INVITE_ACCEPTED:
                {
                    XINVITE_INFO inviteInfo;


#if defined(EA_PLATFORM_XENON)
                    if (XInviteGetAcceptedInfo(param, &inviteInfo) == ERROR_SUCCESS)

                        if (Xb360ConnectionImpl::Instance() != NULL)

                            Xb360ConnectionImpl::Instance()->DispatchGameInvite(param, &inviteInfo);
#else
                    // PC: the connection is WinConnectionImpl, which has no LIVE invites (the
                    // offline XOnline layer never accepts one), so there is nothing to dispatch.
                    (void)inviteInfo;
#endif
                }
            }




        }
    }

    return 0;
}

/// The transactor sends a messenger transaction: those Xbox Live answers are answered (as queued responses), the
/// others go on to the internet transport.
// 0x8324D5D8
int XB360MessengerInterceptor::SendPacket(AriesPacket *ap)
{
    Transaction txn;

    txn.SetBuffer(ap->mBody);
    txn.SetSize(ap->mSize);
    txn.SetCode(ap->mCode);
    txn.SetKind(ap->mKind);

    bool sendTransaction = true;

    // The user the transaction is about, without its domain.
    char tempUser[128];
    txn.GetString("USER", tempUser, sizeof(tempUser));


    char *at = strchr(tempUser, '@');
    if (at != NULL)
        *at = '\0';

    switch (txn.GetKind())
    {
        // Sent to the server.
        case 'AUTH':
        case 'DISC':
        case 'MLST':
        case 'PSET':
        case 'TCKL':

            sendTransaction = true;

            break;

        // Not supported on Xbox 360.
        case 'EPST':
        case 'GRSP':
        case 'GRVK':
        case 'RADM':
        case 'RDEM':
        case 'RRSP':
        case 'USCH':

            EmulateUnsupportedPlatformError(&txn);
            sendTransaction = false;

            break;

        case 'RADD':
        {
            // Only ignore lists without mute.
            char listType[8];
            char attr[8];
            txn.GetString("LIST", listType, sizeof(listType));
            txn.GetString("ATTR", attr, sizeof(attr));

            if ((listType[0] == 'I') && (strchr(attr, 'M') == NULL))
            {

                sendTransaction = true;
            }
            else
            {
                EmulateUnsupportedPlatformError(&txn);
                sendTransaction = false;
            }

            break;
        }

        case 'RDEL':
        {
            char listType[8];
            txn.GetString("LIST", listType, sizeof(listType));

            if (listType[0] == 'I')
            {

                sendTransaction = true;
            }
            else
            {
                EmulateUnsupportedPlatformError(&txn);
                sendTransaction = false;
            }

            break;
        }

        case 'BRDC':
        case 'SEND':


            sendTransaction = true;

            break;

        // The Xbox Live address book is not enabled.
        case 'EPGT':
        {
            Transaction *response;
            EmulateGenericResponse(&txn, &response);
            response->AddString("ADDR", "");
            response->AddString("ENAB", "F");
            sendTransaction = false;

            break;
        }
        // A game invite, to the user's XUID (looked up first when it is not known).
        case 'GINV':
        {
            PlasmaUser *user = HubSingle::Instance()->GetPlasmaUserManager()->GetByName(tempUser);
            unsigned __int64 xuid;
            if (user->GetXuid(&xuid))
            {
                XInviteSend(GetLocalUserIndex(), 1, &xuid, L"", NULL);
            }
            else
            {

                __int64 id = user->GetUserId();

                FESL_VERIFY(id > 0);
                if (id > 0)
                {
                    char buf[512];
                    Transaction lookupTxn(buf, sizeof(buf));
                    HubSingle::Instance()->GetAccountService()->LookupUserInfo(&lookupTxn, &id, 1, NULL, 0, NULL, 0);

                    HubSingle::Instance()->GetAccountService()->GetTransactor()->Nonblock(&lookupTxn, this, &XB360MessengerInterceptor::SendInviteXuidLookupCb, NULL, kLookupTimeoutMillis);
                }
            }

            EmulateGenericResponse(&txn, NULL);
            sendTransaction = false;

            break;
        }
        // The buddy list is the friends list.
        case 'RGET':
        {
            char listType[8];
            txn.GetString("LIST", listType, sizeof(listType));

            if (listType[0] == 'B')
            {
                Transaction *response;
                EmulateGenericResponse(&txn, &response);
                response->AddInt("SIZE", mCurrentFriendCount);
                response->AddString("LIST", "B");
                sendTransaction = false;
            }

            else
            {
                sendTransaction = true;
            }

            break;
        }
        // Presence subscriptions (the XUID is looked up first when it is not known).
        case 'PADD':
        {

            PlasmaUser *user = HubSingle::Instance()->GetPlasmaUserManager()->GetByName(tempUser);
            FESL_VERIFY(user != NULL);
            if (user != NULL)
            {
                unsigned __int64 xuid;
                if (!user->GetXuid(&xuid))
                {
                    char buf[512];
                    Transaction lookupTxn(buf, sizeof(buf));
                    __int64 id = user->GetUserId();
                    HubSingle::Instance()->GetAccountService()->LookupUserInfo(&lookupTxn, &id, 1, NULL, 0, NULL, 0);

                    HubSingle::Instance()->GetAccountService()->GetTransactor()->Nonblock(&lookupTxn, this, &XB360MessengerInterceptor::AddPresenceXuidLookupCb, NULL, kLookupTimeoutMillis);
                }
                else
                {

                    AddPresence(user);
                }
            }

            EmulateGenericResponse(&txn, NULL);
            sendTransaction = false;

            break;
        }
        case 'PDEL':
        {

            PlasmaUser *user = HubSingle::Instance()->GetPlasmaUserManager()->GetByName(tempUser);
            FESL_VERIFY(user != NULL);
            if (user != NULL)
            {
                unsigned __int64 xuid;
                if (user->GetXuid(&xuid))

                    RemovePresence(user);
            }


            EmulateGenericResponse(&txn, NULL);
            sendTransaction = false;
            break;
        }
    }


    return sendTransaction ? mInternetTransport->SendPacket(ap) : 0;
}
// 0x8324E0A0
void XB360MessengerInterceptor::AddPresenceXuidLookupCb(Transaction *res, void *userdata)
{

    AccountLookupUserInfoResult result(res);
    AccountLookupUserInfo info;
    unsigned int counter = 0;

    while (result.GetUserInfoAtIndex(counter, &info))
    {
        PlasmaUserImpl *user = static_cast<PlasmaUserImpl *>(HubSingle::Instance()->GetPlasmaUserManager()->GetById(info.GetUserId()));
        user->SetXuid(*info.GetXUID());
        AddPresence(user);
        counter++;
    }
}
// 0x8324E1A8
void XB360MessengerInterceptor::SendInviteXuidLookupCb(Transaction *res, void *userdata)
{

    AccountLookupUserInfoResult result(res);
    AccountLookupUserInfo info;
    unsigned int counter = 0;

    while (result.GetUserInfoAtIndex(counter, &info))
    {
        PlasmaUserImpl *user = static_cast<PlasmaUserImpl *>(HubSingle::Instance()->GetPlasmaUserManager()->GetById(info.GetUserId()));
        user->SetXuid(*info.GetXUID());
        XInviteSend(GetLocalUserIndex(), 1, info.GetXUID(), L"", NULL);
        counter++;
    }
}
// The transport's events go on to the transactor.
// 0x8324E2E0
void XB360MessengerInterceptor::ConnMade()
{
    mTransactor->ConnMade();
}

// 0x8324E328
void XB360MessengerInterceptor::ConnBroken()
{

    mAuthenticated = false;

    mTransactor->ConnBroken();
}

// 0x8324E378
void XB360MessengerInterceptor::ConnError(int err)
{
    mTransactor->ConnError(err);
}
// 0x8324E3C8
void XB360MessengerInterceptor::PacketArrived(AriesPacket &ap)
{
    Transaction txn;

    txn.SetBuffer(ap.mBody);
    txn.SetSize(ap.mSize);
    txn.SetErrorCode(ap.mCode);
    txn.SetCode(ap.mCode);
    txn.SetKind(ap.mKind);

    mTransactor->PacketArrived(ap);

    if (txn.GetErrorCode() == 0)
    {
        if (txn.GetKind() == 'RGET')
        {
            char listType[2];

            if (txn.GetString("LIST", listType, sizeof(listType)) && (listType[0] == 'B') && (mCurrentFriendCount > 0))
            {
                // The friends' user ids.
                unsigned __int64 xuids[kMaxListSize];

                for (int counter = 0; counter < mCurrentFriendCount; counter++)
                {
                    xuids[counter] = mCurrentFriendList[counter].xuid;
                }

                char buf[3712];
                Transaction lookupTxn(buf, sizeof(buf));
                HubSingle::Instance()->GetAccountService()->LookupUserInfo(&lookupTxn, NULL, 0, NULL, 0, xuids, mCurrentFriendCount);

                HubSingle::Instance()->GetAccountService()->GetTransactor()->Nonblock(&lookupTxn, this, &XB360MessengerInterceptor::RosterUserIdLookupCb, NULL, kLookupTimeoutMillis);
            }
        }
    }
}
// 0x8324E658
void XB360MessengerInterceptor::TransactionArrived(Transaction *res)
{
    AriesPacket ap;
    ap.mKind = res->GetKind();
    ap.mCode = res->GetErrorCode();
    ap.mBody = res->GetBuffer();
    ap.mSize = res->GetSize();

    PacketArrived(ap);
}
/// Copies the "TID" and "ID" fields of req (that has them) to res.
// 0x8324E708
void XB360MessengerInterceptor::CopyTid(Transaction *res, Transaction *req)
{
    int tid = req->GetInt("TID", -1);
    if (tid != -1)
    {
        res->AddInt("TID", tid);
    }

    int id = req->GetInt("ID", -1);
    if (id != -1)
    {
        res->AddInt("ID", id);
    }
}




/// Queues an empty response to request (its fields can be added through response).
// 0x8324E7B0
void XB360MessengerInterceptor::EmulateGenericResponse(Transaction *request, Transaction **response)
{
    XB360MessengerInterceptor::QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    CopyTid(&q->txn, request);
    q->txn.SetKind(request->GetKind());
    if (response != NULL)
        *response = &q->txn;
}
// 0x8324E830
void XB360MessengerInterceptor::EmulateUnsupportedPlatformError(Transaction *req)
{
    XB360MessengerInterceptor::QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    CopyTid(&q->txn, req);
    q->txn.SetKind(req->GetKind());


    q->txn.SetErrorCode(kUnsupportedPlatformError);
}
// 0x8324E8A0
void XB360MessengerInterceptor::RosterUserIdLookupCb(Transaction *txn, void *)
{
    AccountLookupUserInfoResult result(txn);
    AccountLookupUserInfo info;


    char buf[512];
    AriesPacket rostPacket;
    rostPacket.mBody = buf;
    rostPacket.mKind = 'ROST';
    rostPacket.mCode = 0;

    Transaction rostTxn(buf, sizeof(buf));
    rostTxn.SetKind('ROST');
    rostTxn.SetCode(0);
    rostTxn.SetErrorCode(0);

    for (int counter = 0; counter < mCurrentFriendCount; counter++)
    {
        result.GetUserInfoAtIndex(counter, &info);

        rostTxn.AddString("USER", mCurrentFriendList[counter].szGamertag);
        rostTxn.AddInt64("XUID", mCurrentFriendList[counter].xuid);

        rostTxn.AddInt64("UID", info.GetUserId());

        rostPacket.mSize = rostTxn.GetSize();
        mTransactor->PacketArrived(rostPacket);
    }


    for (int counter = 0; counter < mCurrentFriendCount; counter++)
    {
        EmulatePresenceNotification(&mCurrentFriendList[counter]);
    }
}
// 0x8324EAA0
int XB360MessengerInterceptor::EnumerateFriends(XONLINE_FRIEND *const friendList, int arraySize)
{
    HANDLE enumeratorHandle;
    unsigned long bufSize, itemsReturned;
    int total = 0;

    if (XFriendsCreateEnumerator(GetLocalUserIndex(), 0, kMaxListSize, &bufSize, &enumeratorHandle) == ERROR_SUCCESS)
    {
        FESL_VERIFY(bufSize <= sizeof(XONLINE_FRIEND) * arraySize);

        XEnumerate(enumeratorHandle, friendList, sizeof(XONLINE_FRIEND) * arraySize, &itemsReturned, NULL);
        CloseHandle(enumeratorHandle);

        // Requests are removed (the last one stays, uncounted: binary).
        for (unsigned int counter = 0; counter < itemsReturned; counter++)
        {

            if ((friendList[counter].dwFriendState & XONLINE_FRIENDSTATE_FLAG_RECEIVEDREQUEST) || (friendList[counter].dwFriendState & XONLINE_FRIENDSTATE_FLAG_SENTREQUEST))
            {

                if (counter < itemsReturned - 1)
                {

                    memmove(&friendList[counter], &friendList[counter + 1], sizeof(XONLINE_FRIEND) * (itemsReturned - counter - 1));


                    counter--;
                    itemsReturned--;
                }
            }
            else
            {
                total++;
            }
        }
    }

    return total;
}
// 0x8324EC88
int XB360MessengerInterceptor::EnumeratePresence(XONLINE_PRESENCE *const presenceList, int arraySize)
{
    HANDLE enumeratorHandle; unsigned long bufSize;
    unsigned long itemsReturned = 0;

    if (XPresenceCreateEnumerator(GetLocalUserIndex(), mPresenceSubscriptionCount, mPresenceSubscriptionList, 0, mPresenceSubscriptionCount, &bufSize, &enumeratorHandle) == ERROR_SUCCESS)
    {
        FESL_VERIFY(bufSize <= sizeof(XONLINE_PRESENCE) * arraySize);

        XEnumerate(enumeratorHandle, presenceList, sizeof(XONLINE_PRESENCE) * arraySize, &itemsReturned, NULL);
        CloseHandle(enumeratorHandle);
    }

    return itemsReturned;
}
// 0x8324EDB0
int XB360MessengerInterceptor::FindCurrentFriendIndex(unsigned __int64 id)
{
    int result = -1;
    for (int counter = 0; counter < mCurrentFriendCount; counter++)
    {

        if (IsEqualXUID(id, mCurrentFriendList[counter].xuid))
        {

            result = counter;
            break;
        }
    }

    return result;
}
// 0x8324EEB8
void XB360MessengerInterceptor::HandleFriendsChange()
{
    bool exists[kMaxListSize];
    XONLINE_FRIEND newFriends[kMaxListSize];
    int newFriendCount = EnumerateFriends(newFriends, kMaxListSize);

    // Which current friends are still friends.
    memset(exists, 0, sizeof(exists));


    for (int counter = 0; counter < newFriendCount; counter++)
    {
        int currentFriendIndex = FindCurrentFriendIndex(newFriends[counter].xuid);
        if (currentFriendIndex > -1)
        {

            exists[currentFriendIndex] = true;

            // Its presence changed?



            if ((memcmp(&newFriends[counter].ftUserTime, &mCurrentFriendList[currentFriendIndex].ftUserTime, sizeof(FILETIME)) != 0) || (newFriends[counter].dwFriendState != mCurrentFriendList[currentFriendIndex].dwFriendState))
            {

                EmulatePresenceNotification(&newFriends[counter]);
            }
        }

        else
        {
            // A new friend: its user id first (the callback frees the XUID copy).





            unsigned __int64 *xuidptr = (unsigned __int64 *)AllocatorImpl::InternalInstance()->Alloc(sizeof(unsigned __int64), ALLOCATION_TYPE_TEMPORARY_USE);
            memcpy(xuidptr, &newFriends[counter].xuid, sizeof(unsigned __int64));

            char buf[512];
            Transaction txn(buf, sizeof(buf));
            HubSingle::Instance()->GetAccountService()->LookupUserInfo(&txn, NULL, 0, NULL, 0, &newFriends[counter].xuid, 1);

            HubSingle::Instance()->GetAccountService()->GetTransactor()->Nonblock(&txn, this, &XB360MessengerInterceptor::AddFriendUserIdLookupCb, xuidptr, kLookupTimeoutMillis);
        }
    }

    for (int counter = 0; counter < mCurrentFriendCount; counter++)
    {
        if (!exists[counter])
        {
            // Removed.
            char buf[512];
            Transaction txn(buf, sizeof(buf));
            txn.SetKind('RNOT');
            txn.SetErrorCode(0);

            txn.AddString("USER", mCurrentFriendList[counter].szGamertag);
            txn.AddString("CHNG", "D");

            TransactionArrived(&txn);
        }
    }

    memcpy(mCurrentFriendList, newFriends, sizeof(XONLINE_FRIEND) * newFriendCount);
    mCurrentFriendCount = newFriendCount;
}
// 0x8324F248
void XB360MessengerInterceptor::AddFriendUserIdLookupCb(Transaction *res, void *data)
{
    unsigned __int64 *xuidptr = (unsigned __int64 *)data;


    int friendIndex = FindCurrentFriendIndex(*xuidptr);
    if (friendIndex > -1)
    {
        AccountLookupUserInfoResult result(res);
        AccountLookupUserInfo info;
        result.GetUserInfoAtIndex(0, &info);

        char buf[512];
        Transaction txn(buf, sizeof(buf));
        txn.SetKind('RNOT');
        txn.SetErrorCode(0);

        txn.AddString("USER", mCurrentFriendList[friendIndex].szGamertag);
        txn.AddInt64("UID", info.GetUserId());
        txn.AddInt64("XUID", mCurrentFriendList[friendIndex].xuid);
        txn.AddString("CHNG", "A");
        txn.AddString("ATTR", "T");


        TransactionArrived(&txn);

        EmulatePresenceNotification(&mCurrentFriendList[friendIndex]);
    }

    AllocatorImpl::InternalInstance()->Free(xuidptr, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x8324F408
void XB360MessengerInterceptor::AddPresence(PlasmaUser *user)
{
    unsigned __int64 xuid;

    user->GetXuid(&xuid);
    mPresenceSubscriptionList[mPresenceSubscriptionCount] = xuid;
    mPresenceTracker[mPresenceSubscriptionCount].xuid = xuid;

    Utilities::StringCopy(mPresenceTracker[mPresenceSubscriptionCount].gamerTag, sizeof(mPresenceTracker[0].gamerTag), user->GetUsername());
    GetSystemTimeAsFileTime(&mPresenceTracker[mPresenceSubscriptionCount].lastUpdate);
    mPresenceSubscriptionCount++;

    XPresenceSubscribe(GetLocalUserIndex(), 1, &xuid);


    HandlePresenceChange();
}
// 0x8324F548
void XB360MessengerInterceptor::RemovePresence(PlasmaUser *user)
{
    unsigned __int64 xuid;
    user->GetXuid(&xuid);


    for (int counter = 0; counter < mPresenceSubscriptionCount; counter++)
    {
        if (IsEqualXUID(xuid, mPresenceSubscriptionList[counter]))
        {
            // Close the gap (the tracker array is moved even for the last one: 0 bytes).
            if (counter < mPresenceSubscriptionCount - 1)



                memcpy(&mPresenceSubscriptionList[counter], &mPresenceSubscriptionList[counter + 1], sizeof(unsigned __int64) * (mPresenceSubscriptionCount - counter - 1));

            memcpy(&mPresenceTracker[counter], &mPresenceTracker[counter + 1], sizeof(PresenceTracker) * (mPresenceSubscriptionCount - counter - 1));



            mPresenceSubscriptionCount--;
            break;
        }
    }

    unsigned long result = XPresenceUnsubscribe(GetLocalUserIndex(), 1, &xuid);
    FESL_VERIFY(result == ERROR_SUCCESS);
}
// 0x8324F738
void XB360MessengerInterceptor::HandlePresenceChange()
{
    XONLINE_PRESENCE newPresence[kMaxListSize];
    int newPresenceCount = EnumeratePresence(newPresence, kMaxListSize);

    FESL_VERIFY(newPresenceCount == mPresenceSubscriptionCount);


    for (int counter = 0; counter < newPresenceCount; counter++)
    {
        for (int counter2 = 0; counter2 < mPresenceSubscriptionCount; counter2++)
        {

            if (IsEqualXUID(newPresence[counter].xuid, mPresenceTracker[counter2].xuid))
            {

                // (Spaces of other platforms' code.)
                if (memcmp(&newPresence[counter].ftUserTime, &mPresenceTracker[counter2].lastUpdate, sizeof(FILETIME)) != 0)
                {



                    EmulatePresenceNotification(mPresenceTracker[counter2].gamerTag, newPresence[counter].dwState, newPresence[counter].dwTitleID, newPresence[counter].wszRichPresence, newPresence[counter].cchRichPresence);
                }
            }

        }
    }
}
// 0x8324F938
void XB360MessengerInterceptor::EmulatePresenceNotification(XONLINE_FRIEND *friendObject)
{

    EmulatePresenceNotification(friendObject->szGamertag, friendObject->dwFriendState, friendObject->dwTitleID, friendObject->wszRichPresence, friendObject->cchRichPresence);
}
/// Delivers a presence notification ("SHOW", "ATTR", "TIID", "RICH") built from an Xbox Live friend state.
// 0x8324F990
void XB360MessengerInterceptor::EmulatePresenceNotification(const char *username, unsigned long state, unsigned long titleId, wchar_t *presence, unsigned long presenceSize)
{
    char buf[512];
    Transaction txn(buf, sizeof(buf));
    txn.SetKind('PGET');
    txn.SetErrorCode(0);

    txn.AddString("USER", username);


    if (state & XONLINE_FRIENDSTATE_FLAG_ONLINE)
    {
        if (XOnlineIsUserAway(state))

            txn.AddString("SHOW", "AWAY");

        else if (XOnlineIsUserBusy(state))

            txn.AddString("SHOW", "DND");

        else if (state & XONLINE_FRIENDSTATE_FLAG_PLAYING)

            txn.AddString("SHOW", "GAME");

        else

            txn.AddString("SHOW", "CHAT");
    }

    else
    {
        txn.AddString("SHOW", "DISC");
    }

    char attr[4];
    memset(attr, 0, sizeof(attr));
    if (state & XONLINE_FRIENDSTATE_FLAG_VOICE)
    {
        strcat(attr, "V");
    }

    if (state & XONLINE_FRIENDSTATE_FLAG_JOINABLE)
    {
        strcat(attr, "J");
    }

    txn.AddString("ATTR", attr);


    txn.AddInt("TIID", titleId);


    if (presenceSize > 0)
    {
        char presenceUtf8[256];

        WideCharToMultiByte(CP_UTF8, 0, presence, presenceSize + 1, presenceUtf8, sizeof(presenceUtf8), NULL, NULL);
        txn.AddString("RICH", presenceUtf8);
    }


    TransactionArrived(&txn);
}

} // namespace Fesl
