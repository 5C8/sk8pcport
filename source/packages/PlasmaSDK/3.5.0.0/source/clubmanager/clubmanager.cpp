// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ClubManagerImpl: the club manager of the service hub (the user's own clubs, invitations and membership
/// requests, club searches by name, id and member, the club service's notifications), with ClubInviteImpl and
/// ClubRequestImpl.

#include "fesl/callback.h"
#include "fesl/chunkservice.h"
#include "fesl/debug.h"
#include "fesl/feslgeneral.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/clubmanager/clubmanagerimpl.h"
#include "fesl/internal/clubservice.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/communicator/plasmausermanagerimpl.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/telemetrymanager.h"

#include <string.h>

namespace Fesl {

// The club service errors that are logged to telemetry (TranslateErrorCode).
enum
{
    kClubServiceError2006 = 2006,
    kClubServiceError2007 = 2007,
    kClubServiceError2009 = 2009,
    kClubServiceError2014 = 2014
};
// 0x8338E7A0
Manager *CreateClubManager(ServiceHubImpl *shi)
{
    return new ClubManagerImpl(shi);
}

// 0x8338E810
ClubManager::~ClubManager()
{
}
// 0x8338E848
ClubManagerImpl::ClubManagerImpl(ServiceHubImpl *shi)
{
    Clear();
    MakeFunctor(mByMemberLookupCb, this, &ClubManagerImpl::ByMemberLookupCb);
    MakeFunctor(mAddInviteGetClubCb, this, &ClubManagerImpl::AddInviteGetClubCb);

    ConnectionImpl::Instance()->AddSubSystemListener(this);
}

// 0x8338EA18
ClubManagerImpl::~ClubManagerImpl()
{
    ConnectionImpl::Instance()->RemoveSubSystemListener(this);

    Uninitialize();
}
// 0x8338EBA8
void ClubManagerImpl::Uninitialize()
{
    // The found clubs first: they hold references on pool clubs.
    mFoundClubList.Dealloc();
    mFoundClubByMemberList.Dealloc();

    mMyClubList.Dealloc();
    mClubInviteList.Dealloc();
    mClubRequestList.Dealloc();
    mClubPool.Dealloc();
    Clear();

    GetPUM()->UnregisterMediator(PLASMA_USER_SUBSCRIPTION_CLUB_INFO);
}
// 0x8338EC28
void ClubManagerImpl::Clear()
{
    mMaxMyClubCount = 1;
    mLastInternalError = 0;

    mFindClubMoreFlag = false;

    mFindClubsByIdList = NULL;
    mFindClubsByIdFinishCb = NULL;

    mFoundClubByMemberLookupList = NULL;
    mFoundClubByMemberCb = NULL;
    mUserLookupList = NULL;
    mUserLookupCount = 0;
    mByMemberGetMemberInfoFlag = false;

    mSubSystemState = SUBSYSTEM_STATE_PREINIT;
    mSubSystemConnectError = 0;
}

// 0x8338ECD8
int ClubManagerImpl::GetAttributeIndex(const HeapArray<HeapString> &attrs, const char *name) const
{
    int numAttrs = attrs.NumElements();
    for (int i = 0; i < numAttrs; ++i)
    {
        if (strcmp(name, attrs[i]) == 0)
        {
            return i;
        }
    }
    return -1;
}

// 0x8338ED80
int ClubManagerImpl::TranslateErrorCode(int code)
{
    int result = code;

    // Server errors worth a telemetry event.


    if (code == kClubServiceError2006 || code == kClubServiceError2007 || code == kClubServiceError2009 || code == kClubServiceError2014)
    {
        // The original code, before the translation.


        TelemetryHelperLogIntEvent(kClubTelemetryModule, kClubTelemetryError, code);
    }

    switch (code)
    {
        case ERR_OK:
            result = ERR_OK;
            break;
        case -102:
            result = -102;
            break;
        case 99:
            result = kClubErrorRequestFailed;
            break;
        case -100:
        case -103:
        case kTransactionErrorCancelled:
        case -105:
        case -109:
        case 20:
            result = kClubErrorTransaction;
            break;
        default:
            // Any other code is passed on.
            result = code;
            break;
    }

    mLastInternalError = code;

    return result;
}


/**
  \brief Returns the pool club with an id, referenced once more, or a new pool club with that id.
*/
// 0x8338F1D8
ClubImpl *ClubManagerImpl::GetOrCreateClub(__int64 id)
{
    ClubImpl *club = GetClubByClubIdInternal(id);
    if (club != NULL)
    {
        // A club in the pool is shared: one more reference.
        club->AddRef();
    }
    else
    {
        // A new pool club with this id (filled by the caller).
        club = mClubPool.PushTail(NULL);
        club->AddRef();
        club->SetId(id);
    }

    return club;
}
// 0x8338F278
void ClubManagerImpl::ReleaseOrRemoveClub(ClubImpl *club)
{
    if (club->ReleaseRef())
    {
        // The last reference: the pool destroys the club.
        mClubPool.Remove(club, true);
    }
}
// 0x8338F2C8
ClubImpl *ClubManagerImpl::GetClubByClubIdInternal(__int64 id)
{
    return mClubPool.GetByKey(id, &ClubImpl::GetId);
}
// 0x8338F330
MyClub *ClubManagerImpl::GetMyClubByClubId(__int64 id)
{
    return mMyClubList.GetByKey(id, &MyClubImpl::GetId);
}
/**
  \brief Sets the manager up once the connection's subsystems connect: the title's club parameters (maximum own
         clubs, club and member attribute names), the lists, and the communicator listener whose OnCommConnect
         starts the club sync.
*/
// 0x8338F398
void ClubManagerImpl::OnSubSystemConnect()
{
    ClubManagerParametersImpl *clubParams = ServiceHubImpl::Instance()->GetTitleParameters()->GetClubManagerParams();

    mMaxMyClubCount = clubParams->GetMaxMyClubCount();

    const char *const *attribNames = clubParams->GetClubAttributeNames();
    int attribNameCount = clubParams->GetClubAttributeNameCount();
    mClubAttributeNames.Allocate(attribNameCount);
    for (int counter = 0; counter < attribNameCount; ++counter)
    {
        mClubAttributeNames[counter].Set(attribNames[counter]);
    }

    const char *const *memberAttribNames = clubParams->GetMemberAttributeNames();
    int memberAttribNameCount = clubParams->GetMemberAttributeNameCount();
    mClubMemberAttributeNames.Allocate(memberAttribNameCount);
    for (int counter = 0; counter < memberAttribNameCount; ++counter)
    {
        mClubMemberAttributeNames[counter].Set(memberAttribNames[counter]);
    }

    // Growing by 1 (the pool by 8), each list holds the items it was given (no references, no pointers to them).

    mMyClubList.Alloc(0, 1, false, false);
    mClubInviteList.Alloc(0, 1, false, false);
    mClubRequestList.Alloc(0, 1, false, false);
    mClubPool.Alloc(0, 8, false, false);

    mSubSystemState = SUBSYSTEM_STATE_INIT;

    // OnCommConnect continues once the communicator is connected.
    static_cast<CommunicatorImpl *>(ServiceHubImpl::Instance()->GetCommunicator())->AddInternalListener(this);
}
// 0x8338F650
void ClubManagerImpl::OnCommConnect(int err)
{
    if (err == ERR_OK)
    {
        // The users' club info comes through mClubMediator.
        DelayedFunctor regCb;
        MakeDelayedFunctor(regCb, this, &ClubManagerImpl::RegisterMediatorCb);
        GetPUM()->RegisterMediator(PLASMA_USER_SUBSCRIPTION_CLUB_INFO, &mClubMediator, &regCb);
    }

}
// 0x8338F710
void ClubManagerImpl::RegisterMediatorCb()
{
    char buf[256];

    Transaction txn(buf, sizeof(buf));
    // Every club the local user is related to (any member state), with its extra info, members and member
    // attributes, in one chunk.
    ServiceHubImpl::Instance()->GetClubService()->ListClubs(&txn, NULL, true, GetPUM()->GetLocalUser()->GetUserId(), CLUB_MEMBER_STATE_NULL, true, true, true, 0);

    ServiceHubImpl::Instance()->GetClubService()->GetTransactor()->Nonblock(&txn, this, &ClubManagerImpl::SyncCb, NULL, kClubTxnTimeoutMillis);
}
// 0x8338F898
void ClubManagerImpl::SyncCb(Transaction *res, void *)
{
    ClubListClubsResult result(res);

    if (!res->IsInError())
    {
        ClubResultItem item;
        while (result.GetNextClubResultItem(&item))
        {
            // The local user's state in the club decides what the club is to the user.
            switch (item.GetMemberState())
            {
                case CLUB_MEMBER_STATE_ACTIVE:
                {
                    MyClubImpl *club = mMyClubList.PushTail(NULL);

                    // One of the user's own clubs.
                    club->SetData(&item);

                    FESL_VERIFY(mMyClubList.GetSize() <= mMaxMyClubCount);

                    break;
                }
                case CLUB_MEMBER_STATE_REQUESTED:
                {
                    ClubImpl *club = GetOrCreateClub(item.GetClubId());
                    club->SetData(&item);

                    // The user asked to join the club and waits for the owner's answer.
                    ClubRequestImpl *request = mClubRequestList.PushTail(NULL);
                    request->Init(club, false);

                    break;
                }
                case CLUB_MEMBER_STATE_PENDING:
                case CLUB_MEMBER_STATE_APPROVED:
                {
                    bool found = false;
                    ClubMemberListItem memberItem;
                    for (unsigned int counter = 0; counter < item.GetMemberCount(); ++counter)
                    {
                        item.GetMemberAtIndex(counter, &memberItem);
                        if (memberItem.GetUserId() == GetPUM()->GetLocalUser()->GetUserId())
                        {
                            found = true;
                            break;
                        }
                    }

                    // An invitation of the local user (its member record names the inviter), unless the inviter
                    // is blocked.
                    if (found && !IsBlockedForClubTransactions(memberItem.GetInviterName()))
                    {

                        ClubImpl *club = GetOrCreateClub(item.GetClubId());
                        club->SetData(&item);

                        // Approved: the club's owner already let the user in; the user only has to accept.
                        ClubInviteImpl *invite = mClubInviteList.PushTail(NULL);
                        invite->Init(club, item.GetMemberState() == CLUB_MEMBER_STATE_APPROVED, memberItem.GetInviterId());
                    }

                    break;
                }
                case CLUB_MEMBER_STATE_BLOCKED:
                    break;

                default:
                    FESL_VERIFY(false && "Invalid Club State!");
            }
        }

        // The ids of the clubs the user is invited to, then of the pending members of the user's own clubs. As shipped,
        // the array is filled and then left unused.


        HeapArray<__int64> exceptionIds;
        if (mClubInviteList.GetSize() > 0)
        {
            exceptionIds.Allocate(mClubInviteList.GetSize());
            int counter = 0;
            void *pos = mClubInviteList.GetHeadPos();
            while (pos != NULL)
            {
                ClubInviteImpl *invite = mClubInviteList.GetNext(pos);
                exceptionIds[counter++] = invite->GetClubId();
            }
        }


        if (mMyClubList.GetSize() > 0)
        {
            // The pending members of all of the user's clubs.
            int userCount = 0;
            void *pos = mMyClubList.GetHeadPos();
            while (pos != NULL)
            {
                MyClubImpl *club = mMyClubList.GetNext(pos);
                userCount += club->GetPendingMemberCount();
            }

            exceptionIds.Allocate(userCount);

            userCount = 0;
            pos = mMyClubList.GetHeadPos();
            while (pos != NULL)
            {
                MyClubImpl *club = mMyClubList.GetNext(pos);
                for (int counter = 0; counter < club->GetPendingMemberCount(); ++counter)
                {

                    exceptionIds[userCount++] = club->GetPendingMemberByIndex(counter)->GetUser()->GetUserId();
                }
            }
        }

        // From now on the server's club notifications are handled.

        RegisterNotificationHandlers();

        DelayedFunctor df;
        MakeDelayedFunctor(df, this, &ClubManagerImpl::OnUserManagerSyncFinished);
        // The users of the clubs' members and pending members (all subscriptions: -1); the subsystem is connected
        // once the second sync finished.
        GetPUM()->Sync(PLASMA_USER_SOURCE_MY_CLUB_MEMBERS, NULL, NULL, -1);
        GetPUM()->Sync(PLASMA_USER_SOURCE_MY_CLUB_PENDING_MEMBERS, &df, NULL, -1);
    }
    else
    {
        // Without the user's clubs the club manager cannot run.
        Uninitialize();

        mSubSystemState = SUBSYSTEM_STATE_ERROR;
        mSubSystemConnectError = res->GetErrorCode();
    }
}
// 0x8338FE98
void ClubManagerImpl::OnUserManagerSyncFinished()
{
    // The club subsystem is ready.
    mSubSystemState = SUBSYSTEM_STATE_CONNECTED;
}
// 0x8338FEC8
bool ClubManagerImpl::IsBlockedForClubTransactions(const char *userName)
{
    // A user blocked only for voice may still invite the local user.
    CommBlockedUser *user = HubSingle::Instance()->GetCommunicator()->GetBlockList()->GetByName(userName);

    return user != NULL && user->GetBlockType() != MESSENGER_ATTRIBUTE_VOIP;
}


/**
  \brief Searches clubs by name (ListClubs, resultsPerLookup clubs per chunk); FindClubCb takes the first chunk,
         RetrieveNextFindResults asks for the next.
*/
// 0x8338FFB8
void ClubManagerImpl::FindClubs(const char *searchPattern, int resultsPerLookup, bool getMemberInfo)
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    // A new search drops the clubs found by the last one.
    DropFoundClubList();
    mFindClubMoreFlag = false;

    // Any club whose name matches, regardless of the local user's membership; the members and their attributes
    // only when asked for.

    ServiceHubImpl::Instance()->GetClubService()->ListClubs(&txn, searchPattern, false, 0, CLUB_MEMBER_STATE_NULL, true, getMemberInfo, getMemberInfo, resultsPerLookup);

    ServiceHubImpl::Instance()->GetClubService()->GetTransactor()->Nonblock(&txn, this, &ClubManagerImpl::FindClubCb, NULL, kClubTxnTimeoutMillis);
}
// 0x83390130
void ClubManagerImpl::RetrieveNextFindResults()
{
    char buf[256];

    Transaction txn(buf, sizeof(buf));

    // The next chunk replaces the clubs found so far.
    DropFoundClubList();
    mFindClubMoreFlag = false;

    HubSingle::Instance()->GetChunkService()->GetNextChunk(&txn);

    HubSingle::Instance()->GetChunkService()->GetTransactor()->Nonblock(&txn, this, &ClubManagerImpl::FindClubCb, NULL, kClubTxnTimeoutMillis);
}
// 0x83390278
void ClubManagerImpl::FindClubCb(Transaction *txn, void *)
{
    mFindClubMoreFlag = false;
    if (!txn->IsInError())
    {

        ClubListClubsResult result(txn);
        mFindClubMoreFlag = result.ThereAreMoreClubChunks();

        mFoundClubList.Alloc(result.GetCount(), 0, true, false);
        ClubResultItem item;
        while (result.GetNextClubResultItem(&item))
        {
            ClubImpl *club = GetOrCreateClub(item.GetClubId());
            club->SetData(&item);
            mFoundClubList.PushTail(club);
        }
    }

    if (GetFoundClubListCount() == 0)
    {
        // A search that found nothing.


        TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryNotFound, NULL);
    }


    GetDispatcher()->Dispatch(&ClubListener::OnFindClubsComplete, mFindClubMoreFlag, TranslateErrorCode(txn->GetErrorCode()));
}


// 0x833903F8
void ClubManagerImpl::FindClubs(const __int64 ids[], int numClubs, bool getMemberInfo)
{
    DropFoundClubList();

    FindClubsInternal(ids, numClubs, getMemberInfo, &mFoundClubList, NULL);
}

// 0x83390470
void ClubManagerImpl::BuildIdArrayFromList(HeapLinkedList<ClubImpl> *list, HeapArray<__int64> &array)
{
    int counter = 0;

    array.Allocate(list->GetSize());
    void *pos = list->GetHeadPos();
    while (pos != NULL)
    {
        ClubImpl *club = list->GetNext(pos);
        array[counter++] = club->GetId();
    }
}

// 0x83390558
void ClubManagerImpl::FindClubsInternal(const __int64 ids[], int numClubs, bool getMemberInfo, HeapLinkedList<ClubImpl> *list, Functor1<int> *cb)
{
    AllocNamePusher tempMemPusher("ClubManagerImpl::FindClubsInternal");

    mFindClubsByIdList = list;
    mFindClubsByIdFinishCb = cb;

    // The request's size grows with the number of ids; its buffer is temporary (the transactor keeps a copy).
    unsigned int bufSize = numClubs * 16 + 256;
    char *buf = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE);
    Transaction txn(buf, bufSize);

    GetCS()->ListClubs(&txn, ids, numClubs, true, getMemberInfo, getMemberInfo, 0);
    GetCS()->GetTransactor()->Nonblock(&txn, this, &ClubManagerImpl::FindClubsByIdCb, NULL, kClubTxnTimeoutMillis);


    AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x83390700
void ClubManagerImpl::FindClubsByIdCb(Transaction *res, void *)
{
    if (!res->IsInError())
    {
        ClubListClubsResult result(res);
        ClubResultItem item;

        bool alreadyExists = true;
        if (mFindClubsByIdList->GetSize() == 0)
        {
            // An empty list gets the found clubs (pool clubs, referenced).
            mFindClubsByIdList->Alloc(result.GetCount(), 0, true, false);
            alreadyExists = false;
        }

        while (result.GetNextClubResultItem(&item))
        {
            if (alreadyExists)
            {
                // A list that has the clubs already: refresh them.
                ClubImpl *club = mFindClubsByIdList->GetByKey(item.GetClubId(), &ClubImpl::GetId);
                club->SetData(&item);
            }
            else
            {

                ClubImpl *club = GetOrCreateClub(item.GetClubId());
                club->SetData(&item);
                mFindClubsByIdList->PushTail(club);
            }
        }
    }



    if (mFindClubsByIdFinishCb != NULL)
    {
        (*mFindClubsByIdFinishCb)(res->GetErrorCode());
    }
    else
    {
        if (GetFoundClubListCount() == 0)
        {
            // A search that found nothing.


            TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryNotFound, NULL);
        }


        GetDispatcher()->Dispatch(&ClubListener::OnFindClubsComplete, false, TranslateErrorCode(res->GetErrorCode()));
    }
}

// 0x83390918
void ClubManagerImpl::DropFoundClubList()
{

    void *pos = mFoundClubList.GetHeadPos();
    while (pos != NULL)
    {
        ClubImpl *club = mFoundClubList.GetNext(pos);
        ReleaseOrRemoveClub(club);
    }

    mFoundClubList.Dealloc();
}

// 0x833909B0
void ClubManagerImpl::FindClubsByMembers(const __int64 ids[], int numIds, bool getMemberInfo)
{
    DropFoundClubByMemberList();
    FindClubsByMembersInternal(ids, numIds, getMemberInfo, &mFoundClubByMemberList, NULL);
}

// 0x83390A18
void ClubManagerImpl::FindClubsByMembersInternal(const __int64 ids[], int numIds, bool getMemberInfo, HeapLinkedList<ClubImpl> *list, Functor1<int> *cb)
{
    AllocNamePusher tempMemPusher("ClubManagerImpl::FindClubsByMembersInternal");

    // One lookup at a time.
    FESL_VERIFY(numIds > 0);

    // (Checked, not enforced.)
    FESL_VERIFY(mUserLookupCount == 0);
    FESL_VERIFY(mUserLookupList == 0);

    mFoundClubByMemberLookupList = list;
    mFoundClubByMemberCb = cb;
    mByMemberGetMemberInfoFlag = getMemberInfo;

    // At most one club per user, as references to pool clubs.
    mFoundClubByMemberLookupList->Alloc(numIds, numIds, true, false);

    // The user ids are kept until the club ids arrive.
    mUserLookupList = (__int64 *)AllocatorImpl::InternalInstance()->Alloc(numIds * sizeof(__int64), ALLOCATION_TYPE_DEFAULT);
    memcpy(mUserLookupList, ids, numIds * sizeof(__int64));
    mUserLookupCount = numIds;

    // The request's size grows with the number of ids; its buffer is temporary (the transactor keeps a copy).

    unsigned int bufSize = numIds * 32 + 256;
    char *buf = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE);
    Transaction txn(buf, bufSize);

    ServiceHubImpl::Instance()->GetClubService()->GetClubIdsByMemberIds(&txn, mUserLookupList, mUserLookupCount);

    ServiceHubImpl::Instance()->GetClubService()->GetTransactor()->Nonblock(&txn, this, &ClubManagerImpl::FindClubsByMembersCb, NULL, kClubTxnTimeoutMillis);

    AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x83390D68
void ClubManagerImpl::FindClubsByMembersCb(Transaction *res, void *data)
{
    if (!res->IsInError())
    {
        // Per user, the ids of the user's clubs.

        ClubGetClubIdsByMemberIdsResult result(res);
        ClubGetClubIdsByMemberIdsItem item;
        __int64 tempClubId;
        // A club several users belong to is listed once, with each of them as a member id.
        for (int counter = 0; counter < mUserLookupCount; ++counter)
        {
            if (result.GetClubIds(mUserLookupList[counter], &item))
            {

                while (item.GetNextClubId(tempClubId))
                {

                    ClubImpl *club = mFoundClubByMemberLookupList->GetByKey(tempClubId, &ClubImpl::GetId);
                    if (club == NULL)
                    {

                        club = GetOrCreateClub(tempClubId);
                        club->AddMemberRef(mUserLookupList[counter]);
                        mFoundClubByMemberLookupList->PushTail(club);
                    }


                }
            }
        }

        AllocatorImpl::InternalInstance()->Free(mUserLookupList, ALLOCATION_TYPE_DEFAULT);
        mUserLookupList = NULL;
        mUserLookupCount = 0;

        // The clubs themselves, by id (ByMemberLookupCb reports them).
        if (mFoundClubByMemberLookupList->GetSize() > 0)
        {
            HeapArray<__int64> idArray;
            BuildIdArrayFromList(mFoundClubByMemberLookupList, idArray);

            FindClubsInternal(idArray.Array(), mFoundClubByMemberLookupList->GetSize(), mByMemberGetMemberInfoFlag, mFoundClubByMemberLookupList, &mByMemberLookupCb);
            idArray.Clear();
        }
        else
        {
            ByMemberLookupCb(ERR_OK);
        }
    }
    else
    {
        AllocatorImpl::InternalInstance()->Free(mUserLookupList, ALLOCATION_TYPE_DEFAULT);
        mUserLookupList = NULL;
        mUserLookupCount = 0;

        if (mFoundClubByMemberCb != NULL)
        {
            (*mFoundClubByMemberCb)(TranslateErrorCode(res->GetErrorCode()));
        }
        else
        {
            if (GetFoundClubListCount() == 0)
            {
                // A search that found nothing.



                TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryNotFound, NULL);
            }
            GetDispatcher()->Dispatch(&ClubListener::OnFindClubsByMembersComplete, TranslateErrorCode(res->GetErrorCode()));
        }
    }
}
// 0x83391098
void ClubManagerImpl::ByMemberLookupCb(int err)
{
    if (err != ERR_OK)
    {
        // No clubs on an error.
        void *pos = mFoundClubByMemberLookupList->GetHeadPos();
        while (pos != NULL)
        {
            ClubImpl *club = mFoundClubByMemberLookupList->GetNext(pos);
            ReleaseOrRemoveClub(club);
        }
        mFoundClubByMemberLookupList->Dealloc();
    }

    if (mFoundClubByMemberCb != NULL)
    {
        (*mFoundClubByMemberCb)(TranslateErrorCode(err));
    }
    else
    {
        if (GetFoundClubListCount() == 0)
        {
            // A search that found nothing.


            TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryNotFound, NULL);
        }
        GetDispatcher()->Dispatch(&ClubListener::OnFindClubsByMembersComplete, TranslateErrorCode(err));
    }
}
// 0x833911E0
void ClubManagerImpl::DropFoundClubByMemberList()
{

    void *pos = mFoundClubByMemberList.GetHeadPos();
    while (pos != NULL)
    {
        ClubImpl *club = mFoundClubByMemberList.GetNext(pos);
        ReleaseOrRemoveClub(club);
    }

    mFoundClubByMemberList.Dealloc();
}

/**
  \brief Returns the pool club with an id, NULL when there is none or it has no data yet.
*/
// 0x83391278
Club *ClubManagerImpl::GetClubByClubId(__int64 id)
{
    ClubImpl *result = GetClubByClubIdInternal(id);

    if (result != NULL && !result->IsValid())
        result = NULL;

    return result;
}
// 0x83391300
Club *ClubManagerImpl::GetClubByUser(__int64 id)
{
    ClubImpl *result = GetClubByUserInternal(id);

    if (result != NULL && !result->IsValid())
        result = NULL;

    return result;
}

// 0x83391388
ClubImpl *ClubManagerImpl::GetClubByUserInternal(__int64 id)
{
    ClubImpl *result = NULL;

    void *pos = mClubPool.GetHeadPos();
    while (pos != NULL)
    {
        ClubImpl *club = mClubPool.GetNext(pos);
        if (club->HasMember(id))
        {
            result = club;
            break;
        }
    }

    return result;
}
// 0x83391450
ClubMember *ClubManagerImpl::GetClubMemberByUser(__int64 id)
{

    ClubMember *result = NULL;

    void *pos = mClubPool.GetHeadPos();
    while (pos != NULL)
    {
        ClubImpl *club = mClubPool.GetNext(pos);
        result = club->GetMemberByUser(id);
        if (result != NULL)
        {
            break;
        }
    }

    return result;
}



/**
  \brief Creates a club owned by the local user (AddClub); CreateClubCb takes the result. Beyond the title's
         maximum number of own clubs the request fails with kClubErrorTooManyClubs.
*/
// 0x83391520
void ClubManagerImpl::CreateClub(const char *name, const char *desc, ClubAccess access, ClubState state, const NameValuePair<char const *> attribs[], unsigned int attribCount)
{
    // The club is added to the user's clubs at once (id 0 until the server's answer).

    if (GetMyClubCount() < mMaxMyClubCount)
    {

        MyClubImpl *club = mMyClubList.PushTail(NULL);
        // The local user owns it.
        club->SetData(0, name, desc, access, state, attribs, attribCount, HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser());

        char buf[512];
        Transaction txn(buf, sizeof(buf));


        ServiceHubImpl::Instance()->GetClubService()->AddClub(&txn, name, desc, access, state, attribs, attribCount);

        ServiceHubImpl::Instance()->GetClubService()->GetTransactor()->Nonblock(&txn, this, &ClubManagerImpl::CreateClubCb, club, kClubTxnTimeoutMillis);
    }
    else
    {
        // Reported through CreateClubCb like a transaction error, with no club.

        static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetClubService()->GetTransactor())->QueueError(kClubErrorTooManyClubs, this, &ClubManagerImpl::CreateClubCb, NULL);
    }
}
// 0x83391788
void ClubManagerImpl::CreateClubCb(Transaction *txn, void *data)
{
    MyClubImpl *club = static_cast<MyClubImpl *>(data);
    FieldValidationError errContainer(txn);

    if (txn->IsInError())
    {
        // Reported with no club.
        if (club != NULL)
        {
            mMyClubList.Remove(club, true);
            club = NULL;
        }
    }
    else
    {
        ClubAddClubResult result(txn);
        club->SetId(result.GetClubId());

        // The local user created a club.



        TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryCreated, NULL);
    }




    GetDispatcher()->Dispatch(&ClubListener::OnClubCreated, static_cast<MyClub *>(club), TranslateErrorCode(txn->GetErrorCode()), txn->GetErrorCode() == kClubTxnErrorFieldValidation ? &errContainer : NULL);
}
// 0x833918C8
MyClubImpl *ClubManagerImpl::JoinClubInternal(const ClubImpl *club)
{
    MyClubImpl *result = mMyClubList.PushTail(NULL);

    result->SetData(club->GetId(), club->GetName(), club->GetDescription(), club->GetAccessType(), club->GetJoinState(), NULL, 0, NULL);
    return result;
}
// 0x833919C0
void ClubManagerImpl::DestroyClub(MyClub *club)
{
    char buf[512];
    Transaction txn(buf, sizeof(buf));

    // The club stays in the list until the server's answer.
    ServiceHubImpl::Instance()->GetClubService()->RemoveClub(&txn, club->GetId());

    ServiceHubImpl::Instance()->GetClubService()->GetTransactor()->Nonblock(&txn, this, &ClubManagerImpl::DestroyClubCb, club, kClubTxnTimeoutMillis);
}
// 0x83391B00
void ClubManagerImpl::DestroyClubCb(Transaction *txn, void *data)
{
    MyClubImpl *club = static_cast<MyClubImpl *>(data);

    if (!txn->IsInError())
    {
        // The list does not destroy the club (false): it is still reported below.
        mMyClubList.Remove(club, false);
    }


    GetDispatcher()->Dispatch(&ClubListener::OnClubDestroyed, static_cast<MyClub *>(club), TranslateErrorCode(txn->GetErrorCode()));

    if (!txn->IsInError())
    {
        // The destructor runs in place: the list's storage is not freed here.
        club->~MyClubImpl();



        TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryDestroyed, NULL);
    }
}





static void _UpdateClubNotificationCb(Transaction *txn, void *cm) { static_cast<ClubManagerImpl *>(cm)->UpdateClubNotificationCb(txn); } // 0x83391DB0
static void _RemoveClubNotificationCb(Transaction *txn, void *cm) { static_cast<ClubManagerImpl *>(cm)->RemoveClubNotificationCb(txn); } // 0x83391DE0
static void _AddClubMemberNotificationCb(Transaction *txn, void *cm) { static_cast<ClubManagerImpl *>(cm)->AddClubMemberNotificationCb(txn); } // 0x83391E10
static void _UpdateClubMemberNotificationCb(Transaction *txn, void *cm) { static_cast<ClubManagerImpl *>(cm)->UpdateClubMemberNotificationCb(txn); } // 0x83391E40
static void _RemoveClubMemberNotificationCb(Transaction *txn, void *cm) { static_cast<ClubManagerImpl *>(cm)->RemoveClubMemberNotificationCb(txn); } // 0x83391E70
// 0x83391BE0
void ClubManagerImpl::RegisterNotificationHandlers()
{
    GetCS()->GetTransactor()->SetAsyncCallback(CLUB_TXN_UPDATE_CLUB_NOTIFICATION, _UpdateClubNotificationCb, this);
    GetCS()->GetTransactor()->SetAsyncCallback(CLUB_TXN_REMOVE_CLUB_NOTIFICATION, _RemoveClubNotificationCb, this);
    GetCS()->GetTransactor()->SetAsyncCallback(CLUB_TXN_ADD_CLUB_MEMBER_NOTIFICATION, _AddClubMemberNotificationCb, this);
    GetCS()->GetTransactor()->SetAsyncCallback(CLUB_TXN_UPDATE_CLUB_MEMBER_NOTIFICATION, _UpdateClubMemberNotificationCb, this);
    GetCS()->GetTransactor()->SetAsyncCallback(CLUB_TXN_REMOVE_CLUB_MEMBER_NOTIFICATION, _RemoveClubMemberNotificationCb, this);
}
// 0x83391EA0
void ClubManagerImpl::UpdateClubNotificationCb(Transaction *txn)
{

    ClubResultItem result(txn);


    MyClubImpl *club = static_cast<MyClubImpl *>(GetMyClubByClubId(result.GetClubId()));
    if (club != NULL)
    {
        club->SetData(&result);

        GetDispatcher()->Dispatch(&ClubListener::OnClubUpdated, static_cast<MyClub *>(club));
    }
}
// 0x83391F70
void ClubManagerImpl::RemoveClubNotificationCb(Transaction *txn)
{
    ClubRemoveClubNotificationResult result(txn);

    // One of the user's own clubs?

    MyClubImpl *club = static_cast<MyClubImpl *>(GetMyClubByClubId(result.GetClubId()));
    if (club != NULL)
    {
        // Not destroyed by the list (false): it is still reported below, then destroyed in place.
        mMyClubList.Remove(club, false);




        TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryDestroyed, NULL);


        GetDispatcher()->Dispatch(&ClubListener::OnClubDestroyed, static_cast<MyClub *>(club), ERR_OK);


        club->~MyClubImpl();
    }
    else
    {
        // A club the user is invited to or asked to join.


        ClubInviteImpl *invite = mClubInviteList.GetByKey(result.GetClubId(), &ClubInviteImpl::GetClubId);
        if (invite != NULL)
        {
            // HandleRevoke destroys the invitation.
            invite->HandleRevoke();
        }


        ClubRequestImpl *request = mClubRequestList.GetByKey(result.GetClubId(), &ClubRequestImpl::GetClubId);
        if (request != NULL)
        {
            request->HandleResponse(false);
        }
    }
}
// 0x83392100
void ClubManagerImpl::AddClubMemberNotificationCb(Transaction *txn)
{
    ClubMembersResultItem result(txn);

    // One member per notification.

    FESL_VERIFY(result.GetMemberCount() <= 1);

    if (result.GetMemberCount() != 0)
    {
        // One of the user's own clubs?
        MyClubImpl *club = static_cast<MyClubImpl *>(GetMyClubByClubId(result.GetClubId()));
        if (club != NULL)
        {
            // Reported to the listeners (OnClubPendingMemberAdded).
            club->AddFromGetMembersResult(&result, true);
        }
        else
        {
            ClubMemberListItem item;
            // Another club: only a member record of the local user makes sense here.
            result.GetMemberAtIndex(0, &item);

            if (item.GetUserId() == GetPUM()->GetLocalUser()->GetUserId())
            {
                switch (item.GetState())
                {
                    case CLUB_MEMBER_STATE_ACTIVE:
                        // The local user cannot become an active member of a club that is not one of the
                        // user's clubs.
                        FESL_VERIFY(false && "Bad club member state.");

                        break;

                    case CLUB_MEMBER_STATE_PENDING:
                    case CLUB_MEMBER_STATE_APPROVED:
                        // An invitation, unless the inviter is blocked.
                        if (!IsBlockedForClubTransactions(item.GetInviterName()))
                        {
                            // The club and the invitation; the listeners get OnClubInviteReceived once the
                            // club's member info arrived (AddInviteGetClubCb).
                            ClubImpl *club = GetOrCreateClub(result.GetClubId());
                            club->SetMemberState(item.GetState());

                            // Approved: the club's owner already let the user in; the user only has to accept.
                            ClubInviteImpl *invite = mClubInviteList.PushTail(NULL);
                            invite->Init(club, item.GetState() == CLUB_MEMBER_STATE_APPROVED, item.GetInviterId());

                            club->LookupMemberInfoInternal(&mAddInviteGetClubCb);
                        }

                        break;
                    case CLUB_MEMBER_STATE_REQUESTED:
                    case CLUB_MEMBER_STATE_BLOCKED:
                        break;
                    default:
                        FESL_VERIFY(false && "Bad Club member state.");
                }


            }
            else
                FESL_VERIFY(false && "Add Club Member Error: No club and not the local user.");
        }
    }
}
// 0x83392450
void ClubManagerImpl::AddInviteGetClubCb(ClubImpl *club, int err)
{
    ClubInviteImpl *invite = mClubInviteList.GetByKey(club->GetId(), &ClubInviteImpl::GetClubId);
    if (invite != NULL)
    {
        // Reported whether the lookup succeeded or not.
        GetDispatcher()->Dispatch(&ClubListener::OnClubInviteReceived, static_cast<ClubInvite *>(invite));
    }
}
// 0x833924F8
void ClubManagerImpl::UpdateClubMemberNotificationCb(Transaction *txn)
{
    ClubMembersResultItem result(txn);

    if (result.GetMemberCount() != 0)
    {
        // One of the user's own clubs?
        MyClubImpl *club = static_cast<MyClubImpl *>(GetMyClubByClubId(result.GetClubId()));
        if (club != NULL)
        {
            // Reported to the listeners there.
            club->UpdateFromGetMembersResult(&result);
        }
        else
        {
            ClubMemberListItem item;
            result.GetMemberAtIndex(0, &item);

            // Another club: only the local user's own record matters.
            if (GetPUM()->GetLocalUser()->GetUserId() == item.GetUserId())
            {
                // An invitation (its state changes), else maybe a request to join.

                ClubInviteImpl *invite = mClubInviteList.GetByKey(result.GetClubId(), &ClubInviteImpl::GetClubId);
                if (invite != NULL)
                {
                    // E.g. approved by the club's owner.
                    invite->HandleStateChange(item.GetState());
                }
                else
                {
                    // An active member now: the request was accepted.
                    ClubRequestImpl *request = mClubRequestList.GetByKey(result.GetClubId(), &ClubRequestImpl::GetClubId);
                    if (request != NULL && item.GetState() == CLUB_MEMBER_STATE_ACTIVE)
                    {
                        // HandleResponse joins the club and destroys the request.
                        request->HandleResponse(true);
                    }
                }
            }
        }
    }
}
// 0x833926B0
void ClubManagerImpl::RemoveClubMemberNotificationCb(Transaction *txn)
{
    ClubRemoveClubMemberNotificationResult result(txn);

    MyClubImpl *club = static_cast<MyClubImpl *>(GetMyClubByClubId(result.GetClubId()));
    if (club != NULL)
    {
        club->HandleRemoveNotification(result.GetUserId());
    }
    else
    {
        // Another club: only the local user matters.
        if (GetPUM()->GetLocalUser()->GetUserId() == result.GetUserId())
        {
            // An invitation, else maybe a request to join.
            ClubInviteImpl *invite = mClubInviteList.GetByKey(result.GetClubId(), &ClubInviteImpl::GetClubId);
            if (invite != NULL)
            {
                // HandleRevoke destroys the invitation.
                invite->HandleRevoke();
            }
            else
            {
                // HandleResponse destroys the request.
                ClubRequestImpl *request = mClubRequestList.GetByKey(result.GetClubId(), &ClubRequestImpl::GetClubId);
                if (request != NULL)
                {
                    // The request was turned down.
                    request->HandleResponse(false);
                }
            }
        }
    }
}





// 0x83392830
ClubManagerImpl::ClubMediator::ClubMediator()
{
    MakeFunctor(mFindClubCb, this, &ClubMediator::FindClubCb);
}

// 0x833928A8
void ClubManagerImpl::ClubMediator::OnUserAdded(PlasmaUserSource source, PlasmaDataSubscription subscription, PlasmaUserImpl *user)
{
    __int64 id = user->GetUserId();
    GetCM()->FindClubsByMembersInternal(&id, 1, false, &mFindList, &mFindClubCb);
}
// 0x83392948
void ClubManagerImpl::ClubMediator::OnBatchAdd(PlasmaUserSource source, PlasmaDataSubscription subscription)
{
    AllocNamePusher tempMemPusher("ClubManagerImpl::ClubMediator::OnBatchAdd");

    // The ids of the source's users (users without an id are skipped).
    const HeapLinkedList<PlasmaUserImpl> *list = GetPUM()->GetUserList();

    int userCount = 0;

    __int64 *userIds = (__int64 *)AllocatorImpl::InternalInstance()->Alloc(list->GetSize() * sizeof(__int64), ALLOCATION_TYPE_TEMPORARY_USE);
    void *pos = list->GetHeadPos();
    while (pos != NULL)
    {
        PlasmaUserImpl *user = list->GetNext(pos);
        if (user->IsType(source) && user->GetUserId() != 0)
            userIds[userCount++] = user->GetUserId();
    }

    if (userCount > 0)
    {
        // FindClubCb completes the sync.
        GetCM()->FindClubsByMembersInternal(userIds, userCount, false, &mFindList, &mFindClubCb);
    }
    else
    {

        GetPUM()->SyncComplete(PLASMA_USER_SUBSCRIPTION_CLUB_INFO, ERR_OK, false);
    }

    AllocatorImpl::InternalInstance()->Free(userIds, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x83392B20
void ClubManagerImpl::ClubMediator::OnUserRemoved(PlasmaUserSource source, PlasmaUserImpl *user)
{

    ClubImpl *club = GetCM()->GetClubByUserInternal(user);
    if (club != NULL)
        GetCM()->ReleaseOrRemoveClub(club);
}
// 0x83392BA8
void ClubManagerImpl::ClubMediator::FindClubCb(int err)
{
    // The clubs found are pool clubs with the users as member ids (GetClubByUser finds them there).

    mFindList.Dealloc();
    GetPUM()->SyncComplete(PLASMA_USER_SUBSCRIPTION_CLUB_INFO, err, false);
}





// 0x83392BF8
ClubInvite::~ClubInvite()
{
}
// 0x83392C28
ClubInviteImpl::ClubInviteImpl()
{
    mClub = NULL;
    mIsApproved = false;
    mSenderId = 0;

    MakeFunctor(mSyncCb, this, &ClubInviteImpl::MyClubSyncCb);
}
// 0x83392CB8
ClubInviteImpl::~ClubInviteImpl()
{
    if (mClub != NULL)
        GetCM()->ReleaseOrRemoveClub(mClub);
    mIsApproved = false;
    mClub = NULL;
    mSenderId = 0;

}
// 0x83392D40
void ClubInviteImpl::Init(ClubImpl *club, bool approved, __int64 inviter)
{
    mClub = club;
    mIsApproved = approved;
    mSenderId = inviter;
}
// 0x83392D90
PlasmaUser *ClubInviteImpl::GetSender() const
{
    return GetPUM()->GetById(mSenderId);
}
// 0x83392DF0
void ClubInviteImpl::RespondToMembershipInvitation(bool response)
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    // The local user's membership record in the club.

    if (response)
    {
        // Pending (not approved by the owner yet): a request to join; approved: active.
        ClubMemberState state = mClub->GetMemberState() == CLUB_MEMBER_STATE_PENDING ? CLUB_MEMBER_STATE_REQUESTED : CLUB_MEMBER_STATE_ACTIVE;

        GetCS()->ChangeMemberState(&txn, mClub->GetId(), HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId(), state);
    }
    else
    {
        // Declined.
        GetCS()->RemoveMember(&txn, mClub->GetId(), HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
    }

    // The answer goes along as the callback's data.
    GetCS()->GetTransactor()->Nonblock(&txn, this, &ClubInviteImpl::RespondToMembershipInvitationCb, (void *)response, kClubTxnTimeoutMillis);
}
// 0x83393028
void ClubInviteImpl::RespondToMembershipInvitationCb(Transaction *res, void *data)
{
    bool response = data != NULL;

    if (!res->IsInError())
    {
        if (response)
        {
            if (mClub->GetMemberState() == CLUB_MEMBER_STATE_PENDING)
            {
                // The user asked to join; the owner still has to let the user in.
                ClubRequestImpl *request = GetCM()->CreateClubRequest();
                request->Init(mClub, true);

                // The invitation is replaced by the request.
                GetCM()->RemoveClubInvite(this);
            }
            else
            {
                // The user is a member now: the club is synced first, MyClubSyncCb reports it.
                MyClubImpl *club = GetCM()->JoinClubInternal(mClub);
                club->SyncInternal(&mSyncCb);
                return;
            }
        }
        else
        {
            GetCM()->RemoveClubInvite(this);
        }
    }


    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubInviteResponseSent, static_cast<ClubInvite *>(this), GetCM()->TranslateErrorCode(res->GetErrorCode()));

    if (!res->IsInError())
    {
        // The destructor runs in place: the invitation list's storage is not freed here.
        this->~ClubInviteImpl();
    }
}
// 0x83393190
void ClubInviteImpl::MyClubSyncCb(int err)
{
    // The club is one of the user's clubs from now on, whether its sync succeeded or not.







    FESL_VERIFY(err == ERR_OK);

    GetCM()->RemoveClubInvite(this);

    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubInviteResponseSent, static_cast<ClubInvite *>(this), ERR_OK);

    // The destructor runs in place: the invitation list's storage is not freed here.
    this->~ClubInviteImpl();

}
// 0x83393278
void ClubInviteImpl::HandleStateChange(ClubMemberState state)
{
    // Only the approval of a pending invitation is followed.


    if (mClub->GetMemberState() == CLUB_MEMBER_STATE_PENDING && state == CLUB_MEMBER_STATE_APPROVED)
    {
        mClub->SetMemberState(state);
    }
}
// 0x833932D0
void ClubInviteImpl::HandleRevoke()
{
    GetCM()->RemoveClubInvite(this);

    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubInviteRevoked, static_cast<ClubInvite *>(this));

    this->~ClubInviteImpl();
}




// 0x83393350
ClubRequest::~ClubRequest()
{
}
// 0x83393380
ClubRequestImpl::ClubRequestImpl()
{
    mClub = NULL;

    MakeFunctor(mSyncCb, this, &ClubRequestImpl::MyClubSyncCb);
}
// 0x833933F8
ClubRequestImpl::~ClubRequestImpl()
{
    if (mClub != NULL)
    {
        GetCM()->ReleaseOrRemoveClub(mClub);
        mClub = NULL;
    }
}
// 0x83393468
void ClubRequestImpl::Init(ClubImpl *club, bool addRef)
{
    mClub = club;
    if (addRef)
        mClub->AddRef();
}
// 0x833934B8
void ClubRequestImpl::CancelMembershipRequest()
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    // The local user's membership record in the club.
    GetCS()->RemoveMember(&txn, mClub->GetId(), HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
    GetCS()->GetTransactor()->Nonblock(&txn, this, &ClubRequestImpl::CancelMembershipRequestCb, NULL, kClubTxnTimeoutMillis);
}
// 0x83393608
void ClubRequestImpl::CancelMembershipRequestCb(Transaction *res, void *)
{
    if (!res->IsInError())
    {
        GetCM()->RemoveClubRequest(this);
    }


    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubMembershipRequestCancelled, static_cast<ClubRequest *>(this), GetCM()->TranslateErrorCode(res->GetErrorCode()));


    if (!res->IsInError())
    {
        this->~ClubRequestImpl();
    }
}
// 0x833936C0
void ClubRequestImpl::HandleResponse(bool response)
{
    if (response)
    {
        // MyClubSyncCb reports the entry once the club is synced.
        MyClubImpl *club = GetCM()->JoinClubInternal(mClub);
        club->SyncInternal(&mSyncCb);
        return;
    }
    else
    {
        // Turned down.
        GetCM()->RemoveClubRequest(this);


        GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubEntryResponse, static_cast<Club *>(mClub), false);

        this->~ClubRequestImpl();
    }
}
// 0x83393790
void ClubRequestImpl::MyClubSyncCb(int err)
{
    FESL_VERIFY(err == ERR_OK);

    GetCM()->RemoveClubRequest(this);

    // The user joined the club.


    TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryJoined, NULL);


    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubEntryResponse, static_cast<Club *>(mClub), true);

    this->~ClubRequestImpl();
}

} // namespace Fesl
