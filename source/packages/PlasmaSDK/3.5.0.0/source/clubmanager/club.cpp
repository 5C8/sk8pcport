// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ClubImpl and MyClubImpl: a club the user looked up (data, members on demand, membership requests) and one
/// of the user's own clubs (two data sets for local edits, members, pending members, invitations, leaving).

#include "fesl/callback.h"
#include "fesl/debug.h"
#include "fesl/feslgeneral.h"
#include "fesl/internal/clubmanager/clubmanagerimpl.h"
#include "fesl/internal/clubservice.h"
#include "fesl/internal/communicator/plasmausermanagerimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/telemetrymanager.h"

#include <string.h>

namespace Fesl {

// MyClubImpl keeps two data sets: kDataSetCurrent holds what the server has, kDataSetEdit the local edits that
// Update sends (UpdateCb copies the set that won over the other).
enum { kDataSetCurrent = 0, kDataSetEdit = 1 };

// The most attributes MyClubImpl::Update sends, and the most it removes.
enum { kMaxClubAttributeCount = 256 };


// 0x8338B4D0
Club::~Club()
{
}
// 0x8338B500
ClubImpl::ClubImpl()
{
    Clear();
}
// 0x8338B580
ClubImpl::~ClubImpl()
{
    // A transaction still running for this club must not call back into it.
    static_cast<TransactorImpl *>(GetCS()->GetTransactor())->CancelByTransactorObject(this);

    DropMemberInfo();
    mArena.Clear();
    mAttributeArena.Clear();
    Clear();
}
// 0x8338B650
void ClubImpl::Clear()
{
    mId = 0;
    mJoinState = CLUB_STATE_NULL;
    mAccessType = CLUB_ACCESS_NULL;
    mMemberState = CLUB_MEMBER_STATE_NULL;
    mName[0] = 0;
    mDescription[0] = 0;
    mRefCount = 0;
    mValid = false;

    mAttributes = NULL;
    mOwner = NULL;
    mHasMemberInfo = false;
    mNumMemberIds = 0;
}

// 0x8338B710
void ClubImpl::SetData(const ClubResultItem *item)
{
    // The club data.
    mValid = true;
    mId = item->GetClubId();
    mJoinState = item->GetClubState();
    mAccessType = item->GetAccess();
    mMemberState = item->GetMemberState();

    // mArena keeps one allocation for the name and description strings (reserved, then preallocated); the
    // club itself reads them from its fixed-size copies.
    mArena.Clear();
    mArena.ReserveStringSpace(item->GetName());
    mArena.ReserveStringSpace(item->GetDescription());
    mArena.Preallocate();
    Utilities::StringCopy(mName, sizeof(mName), item->GetName());
    Utilities::StringCopy(mDescription, sizeof(mDescription), item->GetDescription());

    if (item->HasMembers())
    {
        mHasMemberInfo = true;
        ClubMemberListItem memberItem;

        FESL_VERIFY(mMemberList.NumElements() == 0);

        // Only the active members become club members: count them, then fill the member list with them in the
        // result's order.
        int activeCount = 0;
        for (unsigned int counter = 0; counter < item->GetMemberCount(); ++counter)
        {
            item->GetMemberAtIndex(counter, &memberItem);
            if (memberItem.GetState() == CLUB_MEMBER_STATE_ACTIVE)
                ++activeCount;
        }
        mMemberList.Allocate(activeCount);

        // (activeCount is reused as the index of the next member.)
        activeCount = 0;
        for (unsigned int counter = 0; counter < item->GetMemberCount(); ++counter)
        {
            item->GetMemberAtIndex(counter, &memberItem);
            if (memberItem.GetState() == CLUB_MEMBER_STATE_ACTIVE)
            {
                mMemberList.ElementAt(activeCount++)->SetData(this, &memberItem);
            }
        }

        mOwner = static_cast<ClubMemberImpl *>(GetMemberByUser(item->GetOwnerId()));
    }

    if (item->HasExtraInfo())
    {
        // The attribute values are kept in the order of the club manager's club attribute names.
        const HeapArray<HeapString> &names = GetCM()->GetClubAttributeNames();
        if (names.NumElements() > 0)
        {
            mAttributeArena.ReserveSpace(names.NumElements() * sizeof(char *));
            char name[64];
            char value[255];

            // Two passes, as in ClubMemberImpl::SetData: the first reserves each known attribute value's space so
            // that the arena allocates once, the second copies the values (one the item lacks stays NULL).
            for (int counter = 0; counter < names.NumElements(); ++counter)
            {
                for (unsigned int counter2 = 0; counter2 < item->GetAttributeCount(); ++counter2)
                {
                    item->GetAttributeAtIndex(counter2, name, sizeof(name), value, sizeof(value));
                    if (strcmp(name, names[counter]) == 0)
                    {
                        mAttributeArena.ReserveStringSpace(value);
                        break;
                    }
                }
            }
            mAttributeArena.Preallocate();

            mAttributes = (char **)mAttributeArena.Alloc(names.NumElements() * sizeof(char *), true);
            for (int counter = 0; counter < names.NumElements(); ++counter)
            {
                mAttributes[counter] = NULL;
                for (unsigned int counter2 = 0; counter2 < item->GetAttributeCount(); ++counter2)
                {
                    item->GetAttributeAtIndex(counter2, name, sizeof(name), value, sizeof(value));
                    if (strcmp(name, names[counter]) == 0)
                    {
                        mAttributes[counter] = mAttributeArena.CopyString(value);
                        break;
                    }
                }
            }
        }
    }
}
// 0x8338BC00
void ClubImpl::AddMemberRef(__int64 id)
{
    if (mMemberIdList.NumElements() < mNumMemberIds + 1)
        mMemberIdList.Reallocate(mMemberIdList.NumElements() + 8);

    mMemberIdList[mNumMemberIds++] = id;
}
// 0x8338BCA8
bool ClubImpl::HasMember(__int64 id) const
{
    bool result = false;

    if (mHasMemberInfo)
        result = GetMemberByUser(id) != NULL;
    else
    {
        for (int counter = 0; counter < mNumMemberIds; ++counter)
        {
            if (mMemberIdList[counter] == id)
            {
                result = true;
                break;
            }
        }
    }

    return result;
}


// 0x8338BDA0
const char *ClubImpl::GetAttribute(const char *name) const
{
    int index = GetCM()->GetAttributeIndex(GetCM()->GetClubAttributeNames(), name);
    return index >= 0 ? mAttributes[index] : NULL;
}

// 0x8338BE28
void ClubImpl::LookupMemberInfoInternal(Functor2<ClubImpl *,int> *internalCb)
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    DropMemberInfo();
    // This one club with its extra info, members and member attributes, in one chunk.
    ServiceHubImpl::Instance()->GetClubService()->ListClubs(&txn, &mId, 1, true, true, true, 1);

    ServiceHubImpl::Instance()->GetClubService()->GetTransactor()->Nonblock(&txn, this, &ClubImpl::LookupMemberInfoCb, internalCb, kClubTxnTimeoutMillis);
}

// 0x8338BF80
void ClubImpl::LookupMemberInfoCb(Transaction *res, void *cb)
{
    if (!res->IsInError())
    {
        ClubListClubsResult result(res);
        ClubResultItem item;
        if (result.GetNextClubResultItem(&item))
        {
            SetData(&item);
        }
    }

    if (cb != NULL)
    {
        // The internal callback gets the transaction's own error code.
        (*static_cast<Functor2<Club *,int> *>(cb))(this,
                                                   res->GetErrorCode());
    }
    else
    {

        GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubLookupMemberInfoComplete, static_cast<Club *>(this), GetCM()->TranslateErrorCode(res->GetErrorCode()));
    }
}
// 0x8338C080
void ClubImpl::DropMemberInfo()
{

    mOwner = NULL;


    mMemberList.Clear();

    mHasMemberInfo = false;
}
// 0x8338C0D0
ClubMember *ClubImpl::GetMemberByUser(__int64 id) const
{
    ClubMember *result = NULL;

    // No valid user id: no member.
    if (id <= 0)
        return NULL;

    for (int counter = 0; counter < mMemberList.NumElements(); ++counter)
    {
        if (mMemberList.ElementAt(counter)->GetUser()->GetUserId() == id)
        {
            result = mMemberList.ElementAt(counter);
            break;
        }
    }

    return result;
}





// 0x8338C1D8
void ClubImpl::RequestMembership()
{
    RequestMembershipSendCb();
}
// 0x8338C200
void ClubImpl::RequestMembershipSendCb()
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    // The local user, without member attributes.
    GetCS()->AddMember(&txn, mId, GetPUM()->GetLocalUser()->GetUserId(), NULL, 0);
    GetCS()->GetTransactor()->Nonblock(&txn, this, &ClubImpl::RequestMembershipCb, NULL, kClubTxnTimeoutMillis);
}
// 0x8338C338
void ClubImpl::RequestMembershipCb(Transaction *res, void *data)
{
    if (res->IsInError())
    {

        GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubMembershipRequestSent, static_cast<ClubRequest *>(NULL), GetCM()->TranslateErrorCode(res->GetErrorCode()));
    }
    else
    {
        ClubRequestImpl *request = GetCM()->CreateClubRequest();
        request->Init(this, true);


        if (request->GetClub()->GetAccessType() == CLUB_ACCESS_PUBLIC && request->GetClub()->GetJoinState() == CLUB_STATE_OPEN)
        {
            // A public, open club takes the user in at once: that counts as joining it (the request then only
            // tells the listeners; the club manager's member notification follows).

            TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryJoined, NULL);
        }


        GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubMembershipRequestSent, static_cast<ClubRequest *>(request), ERR_OK);
    }
}




// 0x8338C4A8
MyClub::~MyClub()
{
}


// 0x8338C4D8
MyClubImpl::MyClubImpl() : mId(0), mLocalMyClubMember(NULL)
{
    memset(mOwner, 0, sizeof(mOwner));
    memset(mName, 0, sizeof(mName));
    memset(mDescription, 0, sizeof(mDescription));
    memset(mJoinState, 0, sizeof(mJoinState));
    memset(mAccessType, 0, sizeof(mAccessType));

    const HeapArray<HeapString> &names = GetCM()->GetClubAttributeNames();
    if (names.NumElements() > 0)
    {
        mAttributes[kDataSetCurrent].Allocate(names.NumElements());
        mAttributes[kDataSetEdit].Allocate(names.NumElements());
        for (int counter = 0; counter < names.NumElements(); ++counter)
        {
            mAttributes[kDataSetCurrent][counter][0] = 0;
            mAttributes[kDataSetEdit][counter][0] = 0;
        }
    }
}
// 0x8338C688
MyClubImpl::~MyClubImpl()
{
    // A transaction still running for this club must not call back into it.
    static_cast<TransactorImpl *>(GetCS()->GetTransactor())->CancelByTransactorObject(this);

    Clear();
    mAttributes[kDataSetCurrent].Clear();
    mAttributes[kDataSetEdit].Clear();
    mMemberList.Dealloc();
    mPendingMemberList.Dealloc();
}
// 0x8338C770
void MyClubImpl::Clear()
{
    mId = 0;
    mJoinState[kDataSetCurrent] = CLUB_STATE_NULL;
    mAccessType[kDataSetCurrent] = CLUB_ACCESS_NULL;
    mName[kDataSetCurrent][0] = 0;
    mDescription[kDataSetCurrent][0] = 0;
    mOwner[kDataSetCurrent] = NULL;

    CopyDataSet(kDataSetEdit, kDataSetCurrent);

    mLocalMyClubMember = NULL;
}
// 0x8338C7F8
void MyClubImpl::CopyDataSet(int toIndex, int fromIndex)
{
    mJoinState[toIndex] = mJoinState[fromIndex];
    mAccessType[toIndex] = mAccessType[fromIndex];
    Utilities::StringCopy(mName[toIndex], sizeof(mName[toIndex]), mName[fromIndex]);

    Utilities::StringCopy(mDescription[toIndex], sizeof(mDescription[toIndex]), mDescription[fromIndex]);
    mOwner[toIndex] = mOwner[fromIndex];

    for (int counter = 0; counter < mAttributes[fromIndex].NumElements(); ++counter)
    {

        Utilities::StringCopy(mAttributes[toIndex][counter], sizeof(mAttributes[toIndex][counter]), mAttributes[fromIndex][counter]);
    }
}
// 0x8338C998
MyClubMember *MyClubImpl::GetMemberByUser(__int64 id) const
{
    return mMemberList.GetByKey(id, &MyClubMemberImpl::GetUserId);
}

/**
  \brief Fills the current data set from a ListClubs result item (data, attributes, members, owner) and copies
         it to the edit set.
*/
// 0x8338CA00
void MyClubImpl::SetData(const ClubResultItem *item)
{
    mId = item->GetClubId();
    mAccessType[kDataSetCurrent] = item->GetAccess();
    mJoinState[kDataSetCurrent] = item->GetClubState();
    Utilities::StringCopy(mName[kDataSetCurrent], sizeof(mName[kDataSetCurrent]), item->GetName());
    Utilities::StringCopy(mDescription[kDataSetCurrent], sizeof(mDescription[kDataSetCurrent]), item->GetDescription());

    const HeapArray<HeapString> &names = GetCM()->GetClubAttributeNames();
    if (item->HasExtraInfo() && names.NumElements() > 0)
    {
        char name[64];
        char value[255];
        for (int counter = 0; counter < names.NumElements(); ++counter)
        {
            mAttributes[kDataSetCurrent][counter][0] = 0;
            for (unsigned int counter2 = 0; counter2 < item->GetAttributeCount(); ++counter2)
            {
                item->GetAttributeAtIndex(counter2, name, sizeof(name), value, sizeof(value));
                if (strcmp(name, names[counter]) == 0)
                {
                    Utilities::StringCopy(mAttributes[kDataSetCurrent][counter], sizeof(mAttributes[kDataSetCurrent][counter]), value);
                    break;
                }
            }
        }
    }

    if (item->HasMembers())
    {
        AddFromGetMembersResult(item, false);
    }

    mOwner[kDataSetCurrent] = static_cast<MyClubMemberImpl *>(GetMemberByUser(item->GetOwnerId()));

    CopyDataSet(kDataSetEdit, kDataSetCurrent);
}


// 0x8338CC30
void MyClubImpl::SetData(__int64 id, const char *name, const char *desc, ClubAccess access, ClubState state, const NameValuePair<char const *> *attribs, unsigned int attribCount, PlasmaUser *owner)
{
    mId = id;
    mAccessType[kDataSetCurrent] = access;
    mJoinState[kDataSetCurrent] = state;
    Utilities::StringCopy(mName[kDataSetCurrent], sizeof(mName[kDataSetCurrent]), name);
    Utilities::StringCopy(mDescription[kDataSetCurrent], sizeof(mDescription[kDataSetCurrent]), desc);

    // The attribute values in the order of the club manager's club attribute names; one the caller did not
    // give stays empty.
    const HeapArray<HeapString> &names = GetCM()->GetClubAttributeNames();
    if (names.NumElements() > 0)
    {
        for (int counter = 0; counter < names.NumElements(); ++counter)
        {
            mAttributes[kDataSetCurrent][counter][0] = 0;
            for (unsigned int counter2 = 0; counter2 < attribCount; ++counter2)
            {
                if (strcmp(attribs[counter2].GetName(), names[counter]) == 0)
                {

                    Utilities::StringCopy(mAttributes[kDataSetCurrent][counter], sizeof(mAttributes[kDataSetCurrent][counter]), attribs[counter2].GetValue());
                    break;
                }
            }
        }
    }

    if (owner != NULL)
    {
        if (mMemberList.GetAllocatedSize() == 0)
        {
            mMemberList.Alloc(1, 1, false, false);
            mPendingMemberList.Alloc(0, 1, false, false);
        }

        MyClubMemberImpl *member = static_cast<MyClubMemberImpl *>(GetMemberByUser(owner));
        if (member == NULL)
        {
            // The owner is the local user.
            member = mMemberList.PushTail(NULL);
            member->SetData(this, owner->GetUsername(), owner->GetUserId(), CLUB_ROLE_OWNER);
            mLocalMyClubMember = member;
        }

        mOwner[kDataSetCurrent] = member;
    }

    CopyDataSet(kDataSetEdit, kDataSetCurrent);
}
// 0x8338CEE8
void MyClubImpl::AddFromGetMembersResult(const ClubMembersResultItem *result, bool dispatch)
{

    if (mMemberList.GetAllocatedSize() == 0)
    {
        mMemberList.Alloc(result->GetMemberCount(), 1, false, false);
        mPendingMemberList.Alloc(0, 1, false, false);
    }

    ClubMemberListItem item;

    for (unsigned int counter = 0; counter < result->GetMemberCount(); ++counter)
    {
        result->GetMemberAtIndex(counter, &item);

        switch (item.GetState())
        {
            case CLUB_MEMBER_STATE_ACTIVE:
            {
                MyClubMemberImpl *clubmember = mMemberList.PushTail(NULL);
                clubmember->SetData(this, &item);

                // The local user's own membership.
                if (clubmember->GetUser()->GetUserId() == GetPUM()->GetLocalUser()->GetUserId())
                {
                    mLocalMyClubMember = clubmember;
                }

                break;
            }
            case CLUB_MEMBER_STATE_APPROVED:
                if (mPendingMemberList.GetByKey(item.GetUserId(), &PendingClubMemberImpl::GetUserId) == NULL)
                {
                    PendingClubMemberImpl *member = mPendingMemberList.PushTail(NULL);
                    member->Init(this, item.GetName(), item.GetUserId(), PendingClubMember::CLUB_PENDING_INVITED);

                    if (dispatch)
                    {
                        // An invitation the user has not answered yet.
                        GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubPendingMemberAdded, static_cast<PendingClubMember *>(member));
                    }
                }

                break;

            case CLUB_MEMBER_STATE_PENDING:
                if (mPendingMemberList.GetByKey(item.GetUserId(), &PendingClubMemberImpl::GetUserId) == NULL)
                {
                    PendingClubMemberImpl *member = mPendingMemberList.PushTail(NULL);
                    member->Init(this, item.GetName(), item.GetUserId(), PendingClubMember::CLUB_PENDING_INVITE_NEEDS_APPROVAL);

                    if (dispatch)
                    {
                        // An invitation the club's owner still has to approve.
                        GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubPendingMemberAdded, static_cast<PendingClubMember *>(member));
                    }
                }

                break;

            case CLUB_MEMBER_STATE_REQUESTED:
                // A request to join; requests by blocked users are ignored.
                if (mPendingMemberList.GetByKey(item.GetUserId(), &PendingClubMemberImpl::GetUserId) == NULL && !GetCM()->IsBlockedForClubTransactions(item.GetInviterName()))
                {
                    PendingClubMemberImpl *member = mPendingMemberList.PushTail(NULL);
                    member->Init(this, item.GetName(), item.GetUserId(), PendingClubMember::CLUB_PENDING_REQUESTED_ENTRY);

                    if (dispatch)
                    {

                        GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubPendingMemberAdded, static_cast<PendingClubMember *>(member));
                    }
                }

                break;


            case CLUB_MEMBER_STATE_BLOCKED:
                // Blocked users are not members.
                break;
            default:
                FESL_VERIFY(false && "Bad club member state.");
        }

    }
}
// 0x8338D328
void MyClubImpl::UpdateFromGetMembersResult(const ClubMembersResultItem *result)
{
    ClubMemberListItem item;

    for (unsigned int counter = 0; counter < result->GetMemberCount(); ++counter)
    {
        result->GetMemberAtIndex(counter, &item);

        // A member already?
        MyClubMemberImpl *member = static_cast<MyClubMemberImpl *>(GetMemberByUser(item.GetUserId()));
        if (member != NULL)
        {
            member->SetData(this, &item);


            GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubMemberUpdated,
                                               static_cast<MyClubMember *>(member));
        }
        else
        {
            PendingClubMemberImpl *pending = mPendingMemberList.GetByKey(item.GetUserId(), &PendingClubMemberImpl::GetUserId);
            if (pending != NULL)
                // A pending member: its state decides what it waits for.
                if (item.GetState() == CLUB_MEMBER_STATE_REQUESTED)
                {
                    pending->SetPendingType(PendingClubMember::CLUB_PENDING_REQUESTED_ENTRY);
                }
                else if (item.GetState() == CLUB_MEMBER_STATE_APPROVED)
                {
                    pending->SetPendingType(PendingClubMember::CLUB_PENDING_INVITED);
                }
                else if (item.GetState() == CLUB_MEMBER_STATE_ACTIVE)
                {
                    ActivateMember(pending);
                    MyClubMember *member = GetMemberByUser(pending->GetUserId());
                    mPendingMemberList.Remove(pending, true);

                    // The user joined the club.



                    TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryJoined, NULL);

                    DelayedFunctor df;
                    // Reported once the new member's user is synced (all subscriptions: -1).
                    GetCM()->GetDispatcher()->DelayedDispatch(&df, &ClubListener::OnClubPendingMemberActivated, member);
                    GetPUM()->Sync(PLASMA_USER_SOURCE_MY_CLUB_MEMBERS, &df, static_cast<PlasmaUserImpl *>(member->GetUser()), -1);
                }
        }
    }

}
/**
  \brief Asks for the club again (ListClubs, everything in one result); SyncCb refills it.
  \param cb  Who gets the error code (NULL: nobody).
*/
// 0x8338D568
void MyClubImpl::SyncInternal(Functor1<int> *cb)
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    // This one club with its extra info, members and member attributes.
    ServiceHubImpl::Instance()->GetClubService()->ListClubs(&txn, &mId, 1, true, true, true, 0);

    ServiceHubImpl::Instance()->GetClubService()->GetTransactor()->Nonblock(&txn, this, &MyClubImpl::SyncCb, cb, kClubTxnTimeoutMillis);
}
// 0x8338D6A8
void MyClubImpl::SyncCb(Transaction *res, void *cb)
{
    if (!res->IsInError())
    {
        ClubListClubsResult result(res);

        ClubResultItem info;
        if (result.GetNextClubResultItem(&info))
        {
            SetData(&info);
        }
    }
    // All of the club members' users, all subscriptions (-1).
    GetPUM()->Sync(PLASMA_USER_SOURCE_MY_CLUB_MEMBERS, NULL, NULL, -1);


    if (cb != NULL)
    {

        (*static_cast<Functor1<int> *>(cb))(res->GetErrorCode());
    }
}






// 0x8338D780
void MyClubImpl::SetName(const char *name)
{
    Utilities::StringCopy(mName[kDataSetEdit], sizeof(mName[kDataSetEdit]), name);
}
// 0x8338D7B8
void MyClubImpl::SetDescription(const char *description)
{
    Utilities::StringCopy(mDescription[kDataSetEdit], sizeof(mDescription[kDataSetEdit]), description);
}
// 0x8338D7F0
void MyClubImpl::SetJoinState(ClubState state)
{
    mJoinState[kDataSetEdit] = state;
}
// 0x8338D820
void MyClubImpl::SetAccessType(ClubAccess access)
{
    mAccessType[kDataSetEdit] = access;
}
// 0x8338D850
void MyClubImpl::SetOwner(MyClubMember *member)
{
    mOwner[kDataSetEdit] = static_cast<MyClubMemberImpl *>(member);
}
// 0x8338D880
void MyClubImpl::SetOwnerImmediate(MyClubMemberImpl *member)
{
    mOwner[kDataSetCurrent] = mOwner[kDataSetEdit] = member;
}
// 0x8338D8C0
const char *MyClubImpl::GetAttribute(const char *name) const
{
    int index = GetCM()->GetAttributeIndex(GetCM()->GetClubAttributeNames(), name);
    return index >= 0 ? mAttributes[kDataSetCurrent][index] : NULL;
}

// 0x8338D940
void MyClubImpl::SetAttribute(const char *name, const char *value)
{
    int index = GetCM()->GetAttributeIndex(GetCM()->GetClubAttributeNames(), name);
    if (index >= 0)
    {
        Utilities::StringCopy(mAttributes[kDataSetEdit][index], sizeof(mAttributes[kDataSetEdit][index]), value);
    }
}
// 0x8338D9D8
void MyClubImpl::Update()
{
    NameValuePair<const char *> attribs[kMaxClubAttributeCount];
    const char *removes[kMaxClubAttributeCount];

    int attribCounter = 0, removeCounter = 0;

    const HeapArray<HeapString> &names = GetCM()->GetClubAttributeNames();
    for (int counter = 0; counter < names.NumElements(); ++counter)
    {
        // An attribute emptied in the edit set is removed; one with a value is sent.
        if (mAttributes[kDataSetEdit][counter][0] == 0 && mAttributes[kDataSetCurrent][counter][0] != 0)
        {
            removes[removeCounter++] = names[counter];
        }
        else if (mAttributes[kDataSetEdit][counter][0] != 0)
        {
            attribs[attribCounter++].Set(names[counter], mAttributes[kDataSetEdit][counter]);
        }
    }

    char buf[1024];
    Transaction txn(buf, sizeof(buf));

    // The owner id only when the owner changes (0: unchanged).

    GetCS()->UpdateClub(&txn, mId, mName[kDataSetEdit], mDescription[kDataSetEdit], mAccessType[kDataSetEdit], mJoinState[kDataSetEdit], mOwner[kDataSetCurrent] != mOwner[kDataSetEdit] ? mOwner[kDataSetEdit]->GetUserId() : 0, attribs, attribCounter, removes, removeCounter);
    GetCS()->GetTransactor()->Nonblock(&txn, this, &MyClubImpl::UpdateCb, NULL, kClubTxnTimeoutMillis);
}
// 0x8338DC70
void MyClubImpl::UpdateCb(Transaction *res, void *)
{
    FieldValidationError errContainer(res);


    if (res->IsInError())
    {
        CopyDataSet(kDataSetEdit, kDataSetCurrent);
    }
    else
    {
        CopyDataSet(kDataSetCurrent, kDataSetEdit);
    }



    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubUpdateComplete, static_cast<MyClub *>(this), GetCM()->TranslateErrorCode(res->GetErrorCode()), res->GetErrorCode() == kClubTxnErrorFieldValidation ? &errContainer : NULL);
}

// 0x8338DD70
void MyClubImpl::InviteMember(PlasmaUser *user)
{
    if (user->GetUserId() == 0)
    {
        // Reported through InviteMemberCb like a transaction error, with no pending member.

        static_cast<TransactorImpl *>(GetCS()->GetTransactor())->QueueError(kClubErrorInvalidMember, this, &MyClubImpl::InviteMemberCb, NULL);
    }
    else
    {

        PendingClubMemberImpl *member = mPendingMemberList.PushTail(NULL);

        member->Init(this, user->GetUsername(), user->GetUserId(), PendingClubMember::CLUB_PENDING_INVITE_NEEDS_APPROVAL);

        char buf[4096];
        Transaction txn(buf, sizeof(buf));

        GetCS()->AddMember(&txn, mId, member->GetUser()->GetUserId(), NULL, 0);
        GetCS()->GetTransactor()->Nonblock(&txn, this, &MyClubImpl::InviteMemberCb, member, kClubTxnTimeoutMillis);
    }
}
// 0x8338DF88
void MyClubImpl::InviteMemberCb(Transaction *res, void *data)
{
    PendingClubMemberImpl *result = static_cast<PendingClubMemberImpl *>(data);

    if (res->IsInError())
    {
        // Reported with no pending member.
        if (result != NULL)
            mPendingMemberList.Remove(result, true);
        result = NULL;
    }


    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubInviteSent, static_cast<PendingClubMember *>(result), GetCM()->TranslateErrorCode(res->GetErrorCode()));

}
// 0x8338E038
void MyClubImpl::RemoveMember(MyClubMember *member)
{

    if (member != NULL && member != mLocalMyClubMember)
    {
        char buf[4096];
        Transaction txn(buf, sizeof(buf));

        GetCS()->RemoveMember(&txn, mId, member->GetUser()->GetUserId());
        GetCS()->GetTransactor()->Nonblock(&txn, this, &MyClubImpl::RemoveMemberCb, member, kClubTxnTimeoutMillis);
    }
    else
    {

        FESL_VERIFY(false && "Trying to remove yourself.");
        static_cast<TransactorImpl *>(GetCS()->GetTransactor())->QueueError(kClubErrorInvalidMember, this, &MyClubImpl::RemoveMemberCb, member);
    }
}
// 0x8338E230
void MyClubImpl::RemoveMemberCb(Transaction *res, void *data)
{
    MyClubMemberImpl *member = static_cast<MyClubMemberImpl *>(data);

    if (!res->IsInError())
    {
        // The list does not destroy the member (false): it is still reported below.
        mMemberList.Remove(member, false);
    }

    // As shipped, the error code passed on is IsInError's result (1 or 0), not the transaction's error code.
    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubMemberRemoved, static_cast<MyClubMember *>(member), GetCM()->TranslateErrorCode(res->IsInError()));

    if (!res->IsInError())
    {
        // The destructor runs in place: the list's storage is not freed here.
        member->~MyClubMemberImpl();
    }
}
// 0x8338E300
void MyClubImpl::LeaveClub()
{
    char buf[4096];

    Transaction txn(buf, sizeof(buf));

    // The local user.
    GetCS()->RemoveMember(&txn, mId, GetPUM()->GetLocalUser()->GetUserId());
    GetCS()->GetTransactor()->Nonblock(&txn, this, &MyClubImpl::LeaveClubCb, NULL, kClubTxnTimeoutMillis);
}
// 0x8338E438
void MyClubImpl::LeaveClubCb(Transaction *res, void *data)
{
    // As shipped, the error code passed on is IsInError's result (1 or 0), not the transaction's error code.


    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnLeaveClub, static_cast<MyClub *>(this), GetCM()->TranslateErrorCode(res->IsInError()));

    if (!res->IsInError())
    {
        // The club manager destroys this club: nothing below may use it.
        GetCM()->DestroyMyClubInternal(this);




        TelemetryHelperLogEvent(kClubTelemetryModule, kClubTelemetryLeft, NULL);
    }
}
// 0x8338E4D8
void MyClubImpl::HandleRemoveNotification(__int64 id)
{
    if (GetLocalMyClubMember()->GetUser()->GetUserId() == id)
    {
        // The local user was removed from the club.
        GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubMemberKicked, GetLocalMyClubMember());


        GetCM()->DestroyMyClubInternal(this);
    }
    else
    {
        MyClubMemberImpl *user = static_cast<MyClubMemberImpl *>(GetMemberByUser(id));
        if (user != NULL)
        {
            // Not destroyed by the list (false): it is still reported below, then destroyed in place.
            mMemberList.Remove(user, false);


            GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubMemberKicked, static_cast<MyClubMember *>(user));


            user->~MyClubMemberImpl();
        }
        else
        {
            // Maybe a pending member (an invitation revoked or a request withdrawn).

            PendingClubMemberImpl *pending = mPendingMemberList.GetByKey(id, &PendingClubMemberImpl::GetUserId);
            if (pending != NULL)
            {
                mPendingMemberList.Remove(pending, false);


                GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubPendingMemberDeleted, static_cast<PendingClubMember *>(pending));

                pending->~PendingClubMemberImpl();
            }
        }
    }
}

// 0x8338E6C8
void MyClubImpl::ActivateMember(PendingClubMemberImpl *member)
{
    // A plain member; the pending member is dropped by the caller.
    MyClubMemberImpl *newMember = mMemberList.PushTail(NULL);

    newMember->SetData(this, member->GetUser()->GetUsername(), member->GetUser()->GetUserId(), CLUB_ROLE_MEMBER);
}

} // namespace Fesl
