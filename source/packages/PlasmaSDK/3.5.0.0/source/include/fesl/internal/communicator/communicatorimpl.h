// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::CommunicatorImpl, the Plasma communicator (friends, block list, messages, game invites, user
/// search) over the messenger service, its Xbox 360 variant and its internal listener interface.

#ifndef FESL_INTERNAL_COMMUNICATOR_COMMUNICATORIMPL_H
#define FESL_INTERNAL_COMMUNICATOR_COMMUNICATORIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "plasmausermanagerimpl.h"
#line 16
#include "fesl/error.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/internal/idler.h"
#include "commlistimpl.h"

namespace Fesl {

class CommBlockList;
class CommFriendList;
class CommLocalUser;
class CommMessageList;
class CommRecentPlayersList;
class MessengerService;
class PlasmaUser;
class PlasmaUserImpl;
class ServiceHubImpl;
class Transaction;

/// Internal listener of the communicator (ClubManagerImpl): told when the messenger connection comes up
/// or goes down.
class CommListenerInternal
{
public:
    // 0x833965E8
    virtual ~CommListenerInternal()
    {
    }

    virtual void OnCommConnect(int) = 0;

    virtual void OnCommDisconnect(int) = 0;
};

/// Implementation of the Plasma communicator: keeps the friend, block, recent players, message and found
/// user lists in sync with the messenger service, as an Idler of the ServiceHub and a connection
/// subsystem (ConnSubSystemListener).
class CommunicatorImpl : public Communicator, public HeapStore, public Idler, private ConnSubSystemListener
{
public:
    /// Plasma user mediator that turns on presence receiving for the users the Plasma user manager adds
    /// (other than the local user) and reports the presence sync back to it.
    class CommunicatorPresenceMediator : public PlasmaUserMediator
    {
        PlasmaUserSource mCurrentSource;
        void *mCurrentUserPos;
        Functor1<int> mSetPresenceCb;
        Functor1<int> mSetPresenceBatchCb;
        Functor1<int> mRemoveCb;

    public:
        CommunicatorPresenceMediator();

        virtual void OnUserAdded(PlasmaUserSource source, PlasmaDataSubscription subscription, PlasmaUserImpl *user);

        virtual void OnBatchAdd(PlasmaUserSource source, PlasmaDataSubscription subscription);

        virtual void OnUserRemoved(PlasmaUserSource source, PlasmaUserImpl *user);

        void SetPresenceCb(int err);

        void SetPresenceBatchCb(int err);

        void RemoveCb(int err);
    };

private:
    ServiceHubImpl *mServiceHubImpl;
    MessengerService *mMessengerService;
    Dispatcher<CommListener,8> mDispatcher;
    Dispatcher<CommListenerInternal,8> mInternalDispatcher;
    ConnSubSystemState mSubSystemState;
    int mSubSystemConnectError;
    int mLastInternalError;
    int mRosterWaitCount;
    unsigned long mRosterAsyncTimer;
    bool mFriendListComplete;
    CommFriendListImpl mFriendList;
    HeapLinkedList<CommGameInviteUserImpl> mGameInviteUserList;
    CommBlockListImpl mBlockList;
    CommLocalUserImpl mLocalUser;
    CommRecentPlayersListImpl mRecentPlayersList;
    int mMaxRecentPlayersCount;
    int mMaxMessageCount;
    HeapLinkedList<CommMessageUserImpl> mMessageUserList;
    CommMessageMasterListImpl mGlobalMessageList;
    CommMessageSubListImpl mSystemMessageList;
    int mFindUsersWaitCount;
    unsigned long mFindUsersAsyncTimeout;
    CommFoundUserListImpl mFindUsersList;
    CommunicatorImpl::CommunicatorPresenceMediator mPresenceMediator;
    static CommunicatorImpl *msInstance;
    static unsigned int msCurrentRef;

public:
    // 0x83374D30
    static CommunicatorImpl *Instance()
    {
        return msInstance;
    }

    // 0x83375278
    static int GetNextRef()
    {
        return ++msCurrentRef;
    }

    // 0x83396A08
    void AddInternalListener(CommListenerInternal *listener)
    {
        mInternalDispatcher.AddListener(listener);
    }

    void RemoveInternalListener(CommListenerInternal *);

    // 0x83375670
    virtual void AddListener(CommListener *listener)
    {
        mDispatcher.AddListener(listener);
    }

    // 0x833756A8
    virtual void RemoveListener(CommListener *listener)
    {
        mDispatcher.RemoveListener(listener);
    }

    virtual void FindUsers(const char *searchString, bool global, int maxUsers);

    virtual void Broadcast(PlasmaUser *recipients[], int recipientCount, MessengerMessageType type, const char *subject, const char *message, int secs);

    // 0x833756E0
    virtual CommFriendList *GetFriendList()
    {
        return &mFriendList;
    }

    // 0x83375710
    virtual CommBlockList *GetBlockList()
    {
        return &mBlockList;
    }

    virtual void SetMaxRecentPlayersCount(int count);

    // 0x83375AF8
    virtual int GetMaxRecentPlayersCount() const
    {
        return mMaxRecentPlayersCount;
    }

    // 0x83375B28
    virtual CommRecentPlayersList *GetRecentPlayersList()
    {
        return &mRecentPlayersList;
    }

    // 0x83375B58
    virtual CommLocalUser *GetLocalUser()
    {
        if (mLocalUser.GetUser() != NULL)
            return &mLocalUser;
        else
            return NULL;
    }

    virtual void SetMaxMessageCount(int count);

    // 0x83375BD0
    virtual int GetMaxMessageCount() const
    {
        return mMaxMessageCount;
    }

    // 0x83375C00
    virtual CommMessageList *GetAllTextMessages()
    {
        return &mGlobalMessageList;
    }

    // 0x83375C30
    virtual CommMessageList *GetSystemTextMessages()
    {
        return &mSystemMessageList;
    }

    // 0x83375740
    virtual int GetLastInternalError()
    {
        return mLastInternalError;
    }

    CommunicatorImpl(ServiceHubImpl *impl);

    virtual ~CommunicatorImpl();

    static void *operator new(unsigned int, void *);

    // 0x833755C8
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "CommunicatorImpl");
    }

    static void *operator new[](unsigned int);

    void Clear();

    // 0x83374D90
    MessengerService *GetMessengerService()
    {
        return mMessengerService;
    }

    int TranslateErrorCode(int code);

    void SetInternalError(int code);

    virtual void Idle(unsigned long curMillis);

    // 0x83374E20
    Dispatcher<CommListener,8> *GetDispatcher()
    {
        return &mDispatcher;
    }

    // 0x83333CC8
    CommFriendListImpl *GetFriendListInternal()
    {
        return &mFriendList;
    }

    // 0x833791F0
    CommBlockListImpl *GetBlockListInternal()
    {
        return &mBlockList;
    }

    CommRecentPlayersListImpl *GetRecentPlayersListInternal();

    // 0x83374DC0
    CommLocalUserImpl *GetLocalUserInternal()
    {
        return &mLocalUser;
    }

    void Login();

    void SyncFriendRoster();

    void SyncBlockRoster();

    void SyncRecentPlayersRoster();

    void SyncEmail();

    void FinishSync();

    void Unsync();

    CommGameInviteUserImpl *CreateGameInviteUser(PlasmaUserImpl *user);

    void ReleaseGameInviteUser(CommGameInviteUserImpl *user);

    CommGameInviteUserImpl *GetGameInviteUser(PlasmaUserImpl *user);

    void RevokeAllGameInvites();

    CommMessageUserImpl *CreateMessageUser(PlasmaUserImpl *user);

    void ReleaseMessageUser(CommMessageUserImpl *user);

    CommMessageUserImpl *GetMessageUser(PlasmaUserImpl *user);

    void LoginCb(Transaction *response, void *formal);

    void GetRosterFriendCb(Transaction *response, void *formal);

    void GetRosterBlockCb(Transaction *response, void *formal);

    void GetEmailCb(Transaction *response, void *formal);

    void FindUsersCb(Transaction *response, void *formal);

    void BroadcastCb(Transaction *response, void *formal);

    void RegisterAsyncCallbacks();

    void OnGameInviteNotice(Transaction *response);

    void OnMutualRosterNotice(Transaction *response);

    void OnReceiveNotice(Transaction *response);

    void OnPingNotice(Transaction *response);

    void OnUserNotice(Transaction *response);

    void OnRosterNotice(Transaction *response);

    void OnPresenceNotice(Transaction *response);

    void OnAdminNotice(Transaction *response);

    // 0x83375770
    virtual void OnSubSystemInit()
    {
    }

    // 0x83375790
    virtual void OnSubSystemSwitchActiveUserIndex(int index)
    {
    }

    // 0x833757B8
    virtual void OnSubSystemXb360SigninChanged()
    {
    }

    virtual void OnSubSystemConnect();

    // 0x833757D8
    virtual void OnSubSystemLANConnect()
    {
    }

    virtual void OnSubSystemDisconnect();

    // 0x833757F8
    virtual void OnSubSystemDestroy()
    {
    }

    virtual void OnSubSystemConnIdle(unsigned long curMillis);

    // 0x83375818
    virtual ConnSubSystemState GetSubSystemState()
    {
        return mSubSystemState;
    }

    // 0x83375848
    virtual int GetSubSystemError()
    {
        return mSubSystemConnectError;
    }

    // 0x83375878
    virtual ConnSubSystemState GetLANSubSystemState()
    {
        return SUBSYSTEM_STATE_NULL;
    }

    // 0x833758A8
    virtual int GetLANSubSystemError()
    {
        return 0;
    }
};

/// Xbox 360 communicator: has no recent players list, local user or text message lists (their getters
/// return nothing, their setters do nothing).
class CommunicatorImpl360 : public CommunicatorImpl
{
public:
    // 0x83375600
    CommunicatorImpl360(ServiceHubImpl *impl)
    : CommunicatorImpl(impl)
    {
    }

    // 0x833758D8
    virtual void SetMaxRecentPlayersCount(int count)
    {
    }

    // 0x83375900
    virtual int GetMaxRecentPlayersCount() const
    {
        return 0;
    }

    // 0x83375930
    virtual CommRecentPlayersList *GetRecentPlayersList()
    {
        return NULL;
    }

    // 0x83375960
    virtual CommLocalUser *GetLocalUser()
    {
        return NULL;
    }

    // 0x83375990
    virtual void SetMaxMessageCount(int count)
    {
    }

    // 0x833759B8
    virtual int GetMaxMessageCount() const
    {
        return 0;
    }

    // 0x833759E8
    virtual CommMessageList *GetAllTextMessages()
    {
        return NULL;
    }

    // 0x83375A18
    virtual CommMessageList *GetSystemTextMessages()
    {
        return NULL;
    }
};

// How long a messenger transaction of the communicator may take before the transactor reports a timeout (name a
// guess).
enum { kCommTxnTimeoutMillis = 10000 };

// How long the communicator waits for the next roster or user notice before it gives up on the rest (names are
// guesses).
enum
{
    kCommRosterNoticeTimeoutMillis = 5000,
    kCommUserNoticeTimeoutMillis = 1000
};

// The communicator's telemetry modules and event groups (TelemetryHelperLog*; TELEMETRY_MODULE_ID_COMMUNICATOR is the Skate 1 PDB's S_CONSTANT name, the other names are guesses).
enum
{
    TELEMETRY_MODULE_ID_COMMUNICATOR = 'COMM',
    kCommTelemetryMessageReceived = 'EVNR', // a text message from another user arrived
    kCommTelemetryHardwareModule = 'HDWR',
    kCommTelemetryFriendCount = 'FRND'      // the friend roster's size at login
};

// Error codes of the communicator's sources (no header names them; the names are guesses, only the values are in
// the binary). The messenger's own error codes are four-character codes; TranslateErrorCode turns them into the
// communicator's negative codes, and some callbacks pass them to the listeners untranslated.
enum
{
    kMessengerErrorUser = 'user',       // the user named in the request
    kMessengerErrorBlocked = 'blck',    // the user blocks the local user
    kMessengerErrorExists = 'exst',     // the user already is on the roster
    kMessengerErrorFull = 'full',       // the roster is full
    kMessengerErrorPassword = 'pass',
    kMessengerErrorMissing = 'miss',
    kMessengerErrorResource = 'rsrc',
    kMessengerErrorSession = 'sess',
    kMessengerErrorAuth = 'auth',
    kMessengerErrorNetwork = 'netw',
    kMessengerErrorBsod = 'bsod',
    kMessengerErrorBroadcast = 'brde',  // a broadcast failed for some recipients (the result lists them)
    kMessengerErrorRate = 'rate'        // too many messages
};

// The communicator's own codes are fesl/error.h's (the Skate 1 PDB's names): COMMUNICATOR_ERR_SERVER (-401,
// TranslateErrorCode of 'netw' and 'bsod'), COMMUNICATOR_ERR_SYSTEM (-402, TranslateErrorCode of the other messenger
// errors and of failed transactions), COMMUNICATOR_ERR_EMPTY_LIST (-407, Broadcast to nobody) and
// COMMUNICATOR_ERR_GAGGED (-408, queued instead of a request while an admin has gagged the local user).

} // namespace Fesl

#endif // FESL_INTERNAL_COMMUNICATOR_COMMUNICATORIMPL_H
