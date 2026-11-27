// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::XB360MessengerInterceptor: the Xbox 360 stand-in for the Plasma messenger service's transport.

#ifndef FESL_INTERNAL_XB360MESSENGERINTERCEPTOR_H
#define FESL_INTERNAL_XB360MESSENGERINTERCEPTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ariestransport.h"
#include "heapstore.h"
#include "util.h"
#include "fesl/transaction.h"

#include <winbase.h>
#include <xonline.h>

namespace Fesl {

class MessengerService;
class PlasmaUser;
class Transactor;
class TransactorImpl;

/// On Xbox 360 the messenger service's transactor is tapped (Tap) onto this transport: the messenger
/// transactions (users, lists, attributes, presence) are answered from Xbox Live, the friends and presence
/// lists it enumerates and their change notifications, or with emulated generic or "unsupported platform"
/// responses; the responses wait in mArrivedTransactionQueue until Idle delivers them.
class XB360MessengerInterceptor : public AriesTransport, private AriesTransportListener, public HeapStore
{
public:
    /// An emulated response waiting for delivery, with the buffer its transaction encodes into.
    struct QueuedTransaction
    {
        Transaction txn;
        char buf[128];

        // 0x8327BB40
        QueuedTransaction()
            : txn(buf, sizeof(buf))
        {
        }
    };

    /// A friend whose presence is subscribed: XUID, gamertag and the time of its last update.
    struct PresenceTracker
    {
        unsigned __int64 xuid;
        char gamerTag[16];
        _FILETIME lastUpdate;
    };

private:
    HeapLinkedList<XB360MessengerInterceptor::QueuedTransaction> mArrivedTransactionQueue;
    bool mTapped;
    bool mAuthenticated;
    MessengerService *mMessengerService;
    TransactorImpl *mTransactor;
    AriesTransport *mInternetTransport;
    void *mNotificationHandle;
    int mCurrentFriendCount;
    _XONLINE_FRIEND mCurrentFriendList[100];
    int mPresenceSubscriptionCount;
    XB360MessengerInterceptor::PresenceTracker mPresenceTracker[100];
    unsigned __int64 mPresenceSubscriptionList[100];

public:
    XB360MessengerInterceptor(MessengerService *messengerService);

    virtual ~XB360MessengerInterceptor();

    void Tap(Transactor *t);

    void Untap();

    void EnableNotificationListening();

    virtual void SetListener(AriesTransportListener *acl);

    virtual int Idle(unsigned long curMillis);

    virtual int SendPacket(AriesPacket *ap);

    virtual void ConnMade();

    virtual void ConnBroken();

    virtual void ConnError(int err);

    virtual void PacketArrived(AriesPacket &ap);

    void SetupCrossTitleJoin(const char *);

private:
    void Clear();

    static void CopyTid(Transaction *res, Transaction *req);

    void TransactionArrived(Transaction *res);

    void EmulateGenericResponse(Transaction *request, Transaction **response);

    void EmulateUnsupportedPlatformError(Transaction *req);

    void EmulatePresenceNotification(const char *username, unsigned long state, unsigned long titleId, wchar_t *presence, unsigned long presenceSize);

    void EmulatePresenceNotification(_XONLINE_FRIEND *friendObject);

    void RosterUserIdLookupCb(Transaction *txn, void *);

    void HandleFriendsChange();

    int FindCurrentFriendIndex(unsigned __int64 id);

    void AddFriendUserIdLookupCb(Transaction *res, void *data);

    void HandlePresenceChange();

    void AddPresence(PlasmaUser *user);

    void RemovePresence(PlasmaUser *user);

    int EnumerateFriends(_XONLINE_FRIEND *const friendList, int arraySize);

    int EnumeratePresence(_XONLINE_PRESENCE *const presenceList, int arraySize);

    void AddPresenceXuidLookupCb(Transaction *res, void *userdata);

    void SendInviteXuidLookupCb(Transaction *res, void *userdata);
};

} // namespace Fesl

#endif // FESL_INTERNAL_XB360MESSENGERINTERCEPTOR_H
