// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ClubManagerImpl: the club manager (club searches, the user's clubs, invitations and membership requests)
/// and its club invitation and request objects.

#ifndef FESL_INTERNAL_CLUBMANAGER_CLUBMANAGERIMPL_H
#define FESL_INTERNAL_CLUBMANAGER_CLUBMANAGERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "clubimpl.h"
#include "fesl/clubmanager/clublistener.h"
#include "fesl/clubmanager/clubmanager.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/servicehubimpl.h"

namespace Fesl {

class Club;
class ClubListenerInternal;
class ClubMember;
class ClubService;
class PlasmaUser;
class PlasmaUserImpl;
class ServiceHub;
class Transaction;

/// An invitation of the user into a club (48 bytes): the club, whether the club already approved it, the inviting
/// user's id and the callback of the club synchronization that follows the user's answer.
class ClubInviteImpl : public ClubInvite
{
    ClubImpl *mClub;
    bool mIsApproved;
    __int64 mSenderId;
    Functor1<int> mSyncCb;

public:
    // 0x83396FA0
    virtual Club *GetClub() const
    {
        return mClub;
    }

    // 0x83396FD0
    virtual bool IsApproved() const
    {
        return mIsApproved;
    }

    virtual PlasmaUser *GetSender() const;

    virtual void RespondToMembershipInvitation(bool response);

    ClubInviteImpl();

    virtual ~ClubInviteImpl();

    void Init(ClubImpl *club, bool approved, __int64 inviter);

    void SetApproved(bool approved);

    // 0x83396A70
    __int64 GetClubId() const
    {
        return mClub->GetId();
    }

    void HandleStateChange(ClubMemberState state);

    void HandleRevoke();

    void RespondToMembershipInvitationCb(Transaction *res, void *data);

    void MyClubSyncCb(int err);
};

/// The user's request for membership in a club (32 bytes): the club and the callback of the club synchronization that
/// follows the club's answer or the cancellation.
class ClubRequestImpl : public ClubRequest
{
    ClubImpl *mClub;
    Functor1<int> mSyncCb;

public:
    // 0x83397148
    virtual Club *GetClub() const
    {
        return mClub;
    }

    virtual void CancelMembershipRequest();

    ClubRequestImpl();

    virtual ~ClubRequestImpl();

    // 0x83397178
    virtual __int64 GetClubId() const
    {
        return mClub->GetId();
    }

    void Init(ClubImpl *club, bool addRef);

    void HandleResponse(bool response);

    void CancelMembershipRequestCb(Transaction *res, void *);

    void MyClubSyncCb(int err);
};

/// The club manager (588 bytes): finds clubs (by name pattern, by id, by member), keeps the clubs it has seen in a
/// pool, the user's own clubs, the invitations and membership requests, and the club and member attribute names of
/// the title. Tells the ClubListeners (mDispatcher) and the internal listeners about changes, follows the
/// communicator's connection (CommListenerInternal) and is a subsystem of the Plasma connection
/// (ConnSubSystemListener).
class ClubManagerImpl : public ClubManager, public CommListenerInternal, public HeapStore, private ConnSubSystemListener
{
public:
    /// The PlasmaUserMediator of the club manager (72 bytes): looks up the clubs of the users the Plasma user manager
    /// adds (mFindList) and drops a removed user's club.
    class ClubMediator : public PlasmaUserMediator
    {
        Functor1<int> mFindClubCb;
        HeapLinkedList<ClubImpl> mFindList;

    public:
        ClubMediator();

        virtual void OnUserAdded(PlasmaUserSource source, PlasmaDataSubscription subscription, PlasmaUserImpl *user);

        virtual void OnBatchAdd(PlasmaUserSource source, PlasmaDataSubscription subscription);

        virtual void OnUserRemoved(PlasmaUserSource source, PlasmaUserImpl *user);

        void FindClubCb(int err);
    };

private:
    Dispatcher<ClubListener,8> mDispatcher;
    Dispatcher<ClubListenerInternal,8> mInternalDispatcher;
    ConnSubSystemState mSubSystemState;
    int mSubSystemConnectError;
    ClubManagerImpl::ClubMediator mClubMediator;
    int mMaxMyClubCount;
    int mLastInternalError;
    HeapLinkedList<ClubImpl> mFoundClubList;
    bool mFindClubMoreFlag;
    HeapLinkedList<ClubImpl> *mFindClubsByIdList;
    Functor1<int> *mFindClubsByIdFinishCb;
    HeapLinkedList<ClubImpl> mFoundClubByMemberList;
    HeapLinkedList<ClubImpl> *mFoundClubByMemberLookupList;
    Functor1<int> *mFoundClubByMemberCb;
    __int64 *mUserLookupList;
    int mUserLookupCount;
    Functor1<int> mByMemberLookupCb;
    bool mByMemberGetMemberInfoFlag;
    Functor2<ClubImpl *,int> mAddInviteGetClubCb;
    HeapLinkedList<ClubImpl> mClubPool;
    HeapLinkedList<MyClubImpl> mMyClubList;
    HeapLinkedList<ClubInviteImpl> mClubInviteList;
    HeapLinkedList<ClubRequestImpl> mClubRequestList;
    HeapArray<HeapString> mClubAttributeNames;
    HeapArray<HeapString> mClubMemberAttributeNames;

public:
    // 0x83395EB0
    virtual void AddListener(ClubListener *listener)
    {
        mDispatcher.AddListener(listener);
    }

    // 0x83395EE8
    virtual void RemoveListener(ClubListener *listener)
    {
        mDispatcher.RemoveListener(listener);
    }

    // 0x83395F20
    virtual int GetLastInternalError()
    {
        return mLastInternalError;
    }

    virtual void FindClubs(const __int64 ids[], int numClubs, bool getMemberInfo);

    virtual void FindClubs(const char *searchPattern, int resultsPerLookup, bool getMemberInfo);

    virtual void RetrieveNextFindResults();

    virtual void DropFoundClubList();

    // 0x83395F50
    virtual int GetFoundClubListCount()
    {
        return mFoundClubList.GetSize();
    }

    // 0x83395F88
    virtual Club *GetFoundClubByIndex(int index)
    {
        return mFoundClubList.Get(index);
    }

    virtual void FindClubsByMembers(const __int64 ids[], int numIds, bool getMemberInfo);

    virtual void DropFoundClubByMemberList();

    virtual Club *GetClubByClubId(__int64 id);

    // 0x83395FC8
    virtual Club *GetClubByUser(PlasmaUser *user)
    {
        return user != NULL ? GetClubByUser(user->GetUserId()) : NULL;
    }

    virtual Club *GetClubByUser(__int64 id);

    // 0x83396058
    virtual ClubMember *GetClubMemberByUser(PlasmaUser *user)
    {
        return user != NULL ? GetClubMemberByUser(user->GetUserId()) : NULL;
    }

    virtual ClubMember *GetClubMemberByUser(__int64 id);

    // 0x833960E8
    virtual int GetMyClubCount()
    {
        return mMyClubList.GetSize();
    }

    // 0x83396120
    virtual MyClub *GetMyClubByIndex(int index)
    {
        return mMyClubList.Get(index);
    }

    virtual MyClub *GetMyClubByClubId(__int64 id);

    // 0x83396160
    virtual int GetClubInviteCount()
    {
        return mClubInviteList.GetSize();
    }

    // 0x83396198
    virtual ClubInvite *GetClubInviteByIndex(int index)
    {
        return mClubInviteList.Get(index);
    }

    // 0x833961D8
    virtual int GetClubRequestCount()
    {
        return mClubRequestList.GetSize();
    }

    // 0x83396210
    virtual ClubRequest *GetClubRequestByIndex(int index)
    {
        return mClubRequestList.Get(index);
    }

    virtual void CreateClub(const char *name, const char *desc, ClubAccess access, ClubState state, const NameValuePair<char const *> attribs[], unsigned int attribCount);

    virtual void DestroyClub(MyClub *club);

    ClubManagerImpl(ServiceHubImpl *shi);

    virtual ~ClubManagerImpl();

    void Clear();

    void Uninitialize();

    static void *operator new(unsigned int, void *);

    // 0x83395E28
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "ClubManagerImpl");
    }

    static void *operator new[](unsigned int);

    // 0x83395668
    Dispatcher<ClubListener,8> *GetDispatcher()
    {
        return &mDispatcher;
    }

    int TranslateErrorCode(int code);

    // 0x83395478
    const HeapArray<HeapString> &GetClubAttributeNames() const
    {
        return mClubAttributeNames;
    }

    // 0x83397428
    const HeapArray<HeapString> &GetClubMemberAttributeNames() const
    {
        return mClubMemberAttributeNames;
    }

    int GetAttributeIndex(const HeapArray<HeapString> &attrs, const char *name) const;

    bool IsBlockedForClubTransactions(const char *userName);

    ClubImpl *GetOrCreateClub(__int64 id);

    void ReleaseOrRemoveClub(ClubImpl *club);

    // 0x83395DF0
    void DestroyMyClubInternal(MyClubImpl *club)
    {
        mMyClubList.Remove(club, true);
    }

    virtual ClubImpl *GetClubByClubIdInternal(__int64 id);

    // 0x83396250
    virtual ClubImpl *GetClubByUserInternal(PlasmaUser *user)
    {
        return user != NULL ? GetClubByUserInternal(user->GetUserId()) : NULL;
    }

    virtual ClubImpl *GetClubByUserInternal(__int64 id);

    static void BuildIdArrayFromList(HeapLinkedList<ClubImpl> *list, HeapArray<__int64> &array);

    virtual void FindClubsInternal(const __int64 ids[], int numClubs, bool getMemberInfo, HeapLinkedList<ClubImpl> *list, Functor1<int> *cb);

    void FindClubsByMembersInternal(const __int64 ids[], int numIds, bool getMemberInfo, HeapLinkedList<ClubImpl> *list, Functor1<int> *cb);

    // 0x833956E8
    ClubRequestImpl *CreateClubRequest()
    {
        return mClubRequestList.PushTail(NULL);
    }

    // 0x83397250
    void RemoveClubRequest(ClubRequestImpl *request)
    {
        mClubRequestList.Remove(request, false);
    }

    ClubInviteImpl *CreateClubInvite();

    // 0x833970C0
    void RemoveClubInvite(ClubInviteImpl *invite)
    {
        mClubInviteList.Remove(invite, false);
    }

    MyClubImpl *JoinClubInternal(const ClubImpl *club);

    void OnUserManagerSyncFinished();

    void RegisterMediatorCb();

    void SyncCb(Transaction *res, void *);

    void CreateClubCb(Transaction *txn, void *data);

    void DestroyClubCb(Transaction *txn, void *data);

    void FindClubCb(Transaction *txn, void *);

    void FindMemberInfoCb(ClubImpl *club, int err);

    void FindClubsByIdCb(Transaction *res, void *);

    void FindClubsByMembersCb(Transaction *res, void *data);

    void ByMemberLookupCb(int err);

    void RegisterNotificationHandlers();

    void UpdateClubNotificationCb(Transaction *txn);

    void RemoveClubNotificationCb(Transaction *txn);

    void AddClubMemberNotificationCb(Transaction *txn);

    void UpdateClubMemberNotificationCb(Transaction *txn);

    void RemoveClubMemberNotificationCb(Transaction *txn);

    void AddInviteGetClubCb(ClubImpl *club, int err);

    virtual void OnCommConnect(int err);

    // 0x833962E0
    virtual void OnCommDisconnect(int err)
    {
    }

    // 0x83396308
    virtual void OnSubSystemInit()
    {
    }

    // 0x83396328
    virtual void OnSubSystemSwitchActiveUserIndex(int index)
    {
    }

    // 0x83396350
    virtual void OnSubSystemXb360SigninChanged()
    {
    }

    virtual void OnSubSystemConnect();

    // 0x83396370
    virtual void OnSubSystemLANConnect()
    {
    }

    // 0x83396390
    virtual void OnSubSystemDisconnect()
    {
    }

    // 0x833963B0
    virtual void OnSubSystemDestroy()
    {
    }

    // 0x833963D0
    virtual void OnSubSystemConnIdle(unsigned long curMillis)
    {
    }

    // 0x833963F8
    virtual ConnSubSystemState GetSubSystemState()
    {
        return mSubSystemState;
    }

    // 0x83396428
    virtual int GetSubSystemError()
    {
        return mSubSystemConnectError;
    }

    // 0x83396458
    virtual ConnSubSystemState GetLANSubSystemState()
    {
        return SUBSYSTEM_STATE_NULL;
    }

    // 0x83396488
    virtual int GetLANSubSystemError()
    {
        return 0;
    }
};

// How long a club transaction may take before the transactor reports a timeout.
enum { kClubTxnTimeoutMillis = 10000 };

// The transaction error with which the server rejects field values (FieldValidationError reads which ones).
enum { kClubTxnErrorFieldValidation = 21 };

// The club error codes the listeners get (no header names them): TranslateErrorCode's results and the errors the
// club manager queues itself.
enum
{
    kClubErrorTooManyClubs = -2020,     // CreateClub beyond the title's maximum number of own clubs
    kClubErrorRequestFailed = -2021,    // from the server's error 99
    kClubErrorTransaction = -2022,      // a failed transaction (-100, -103, -104, -105, -109) or the server's error 20
    kClubErrorInvalidMember = -2025     // InviteMember of a user without an id, RemoveMember of no member or of the local user
};

// The club telemetry module ('CLUB', TelemetryHelperLog*) and its event groups.
enum
{
    kClubTelemetryModule = 'CLUB',
    kClubTelemetryError = 'ERRR',       // a server error (TranslateErrorCode)
    kClubTelemetryNotFound = 'ENVZ',    // a club search that found nothing
    kClubTelemetryCreated = 'ACTC',     // the local user created a club
    kClubTelemetryDestroyed = 'ACTD',   // one of the local user's clubs was destroyed
    kClubTelemetryJoined = 'ACTJ',      // the local user joined a club
    kClubTelemetryLeft = 'ACTL'         // the local user left a club
};

/// The club manager of the service hub.
// 0x833954A8
inline ClubManagerImpl *GetCM()
{
    return (ClubManagerImpl *)HubSingle::Instance()->GetClubManager();
}

/// The club service of the service hub.
// 0x833951B8
inline ClubService *GetCS()
{
    return ServiceHubImpl::Instance()->GetClubService();
}

/// The Plasma user manager of the service hub.
// 0x83395698
inline PlasmaUserManagerImpl *GetPUM()
{
    return (PlasmaUserManagerImpl *)HubSingle::Instance()->GetPlasmaUserManager();
}

} // namespace Fesl

#endif // FESL_INTERNAL_CLUBMANAGER_CLUBMANAGERIMPL_H
