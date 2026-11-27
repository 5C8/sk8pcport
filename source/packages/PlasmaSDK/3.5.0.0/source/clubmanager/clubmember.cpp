// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ClubMemberImpl, MyClubMemberImpl and PendingClubMemberImpl: the members of a looked-up club, the members
/// of the user's own clubs (attribute updates, owner changes) and their pending members (letting them in).

#include "fesl/callback.h"
#include "fesl/debug.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/clubmanager/clubmanagerimpl.h"
#include "fesl/internal/clubservice.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/communicator/plasmausermanagerimpl.h"
#include "fesl/transactor.h"

#include <string.h>

namespace Fesl {

// The most member attributes MyClubMemberImpl::Update sends.
enum { kMaxClubMemberAttributeCount = 256 };

// 0x83393890
ClubMember::~ClubMember()
{
}
// 0x833938C0
ClubMemberImpl::ClubMemberImpl()
{
    Clear();
}
// 0x83393918
ClubMemberImpl::~ClubMemberImpl()
{

    if (mUser != NULL)
    {
        // Other clubs' members are users of their own source in the user manager.
        GetPUM()->ReleaseUser(PLASMA_USER_SOURCE_OTHER_CLUB_MEMBERS, mUser);
    }

    mAttributeArena.Clear();
    Clear();
}
// 0x833939A0
void ClubMemberImpl::Clear()
{
    mClub = NULL;
    mUser = NULL;
    mRole = CLUB_ROLE_NULL;
    mAttributes = NULL;
}
// 0x833939F0
void ClubMemberImpl::SetData(ClubImpl *club, ClubMemberListItem *item)
{
    mClub = club;

    // Other clubs' members are users of their own source in the user manager.

    mUser = GetPUM()->CreateUser(PLASMA_USER_SOURCE_OTHER_CLUB_MEMBERS, item->GetName(), item->GetUserId());

    mRole = item->GetRole();

    // Values in the club manager's attribute name order; one the item does not have stays NULL.
    const HeapArray<HeapString> &names = GetCM()->GetClubMemberAttributeNames();
    mAttributeArena.ReserveSpace(names.NumElements() * sizeof(char *));

    char name[64];
    char value[255];
    // Two passes: the first reserves each known attribute value's space so that the arena allocates once
    // (Preallocate), the second copies the values. GetNextAttribute walks the item's attributes from Reset on.
    for (int counter = 0; counter < names.NumElements(); ++counter)
    {
        item->Reset();
        while (item->GetNextAttribute(name, sizeof(name), value, sizeof(value)))
        {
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
        item->Reset();
        mAttributes[counter] = NULL;
        while (item->GetNextAttribute(name, sizeof(name), value, sizeof(value)))
        {
            if (strcmp(name, names[counter]) == 0)
            {
                mAttributes[counter] = mAttributeArena.CopyString(value);
                break;
            }
        }
    }
}
// 0x83393C58
const char *ClubMemberImpl::GetAttribute(const char *name) const
{
    int index = GetCM()->GetAttributeIndex(GetCM()->GetClubMemberAttributeNames(), name);
    return index >= 0 ? mAttributes[index] : NULL;
}




// 0x83393CE0
MyClubMember::~MyClubMember()
{
}
// 0x83393DA0
MyClubMemberImpl::MyClubMemberImpl()
{
    Clear();
}
// 0x83393E18
MyClubMemberImpl::~MyClubMemberImpl()
{


    if (mGameInviteHelper != NULL)
    {
        // The communicator owns the game invite and message helpers of every user.
        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->ReleaseGameInviteUser(mGameInviteHelper);
    }

    if (mMessageHelper != NULL)
    {
        // Likewise the message helper.
        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->ReleaseMessageUser(mMessageHelper);
    }

    // Members of the user's own clubs are users of their own source in the user manager.
    if (mUser != NULL)
    {
        // The user manager keeps the user while any source still holds it.
        GetPUM()->ReleaseUser(PLASMA_USER_SOURCE_MY_CLUB_MEMBERS, mUser);
    }

    Clear();
}
// 0x83393F48
void MyClubMemberImpl::Clear()
{
    mClub = NULL;
    mUser = NULL;
    mGameInviteHelper = NULL;
    mMessageHelper = NULL;
    mRole = CLUB_ROLE_NULL;
}
// 0x83393FA8
void MyClubMemberImpl::SetData(MyClubImpl *club, const char *name, __int64 id, ClubMemberRole role)
{
    mClub = club;
    mRole = role;

    if (mRole == CLUB_ROLE_OWNER && mClub->GetOwner() != this)
    {
        if (mClub->GetOwner() != NULL)
        {
            mClub->GetOwner()->SetRole(CLUB_ROLE_MEMBER);
        }
        mClub->SetOwnerImmediate(this);
    }

    // The user, the helpers and the attributes are made once (SetData runs again on every record update).
    if (mUser == NULL)
    {
        // Members of the user's own clubs are users of their own source in the user manager, which keeps one
        // user object per user id.
        mUser = GetPUM()->CreateUser(PLASMA_USER_SOURCE_MY_CLUB_MEMBERS, name, id);
    }

    // The member's game invitations and messages go through the communicator's helpers.
    if (mGameInviteHelper == NULL)
    {
        // The communicator owns the helpers: it keeps one game invite helper and one message helper per user
        // (released in the destructor).
        mGameInviteHelper = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->CreateGameInviteUser(mUser);
    }

    if (mMessageHelper == NULL)
    {
        // Text and application messages to and from the member.

        mMessageHelper = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->CreateMessageUser(mUser);
    }

    // One empty value per attribute name of the club manager.
    if (mAttributes.NumElements() == 0)
    {
        const HeapArray<HeapString> &names = GetCM()->GetClubMemberAttributeNames();
        mAttributes.Allocate(names.NumElements());
        for (int counter = 0; counter < names.NumElements(); ++counter)
        {
            mAttributes[counter][0] = 0;
        }
    }
}
// 0x83394218
void MyClubMemberImpl::SetData(MyClubImpl *club, ClubMemberListItem *item)
{
    SetData(club, item->GetName(), item->GetUserId(), item->GetRole());

    char name[64];
    char value[255];

    // Each attribute value in the club manager's attribute name order; one the item does not have is empty.
    const HeapArray<HeapString> &names = GetCM()->GetClubMemberAttributeNames();
    for (int counter = 0; counter < names.NumElements(); ++counter)
    {
        item->Reset();
        mAttributes[counter][0] = 0;
        while (item->GetNextAttribute(name, sizeof(name), value, sizeof(value)))
        {
            if (strcmp(name, names[counter]) == 0)
            {
                Utilities::StringCopy(mAttributes[counter], sizeof(mAttributes[counter]), value);
                break;
            }
        }
    }
}
// 0x83394380
const char *MyClubMemberImpl::GetAttribute(const char *name) const
{
    int index = GetCM()->GetAttributeIndex(GetCM()->GetClubMemberAttributeNames(), name);
    return index >= 0 ? mAttributes[index] : NULL;
}
// 0x83394400
void MyClubMemberImpl::SetAttribute(const char *name, const char *value)
{
    int index = GetCM()->GetAttributeIndex(GetCM()->GetClubMemberAttributeNames(), name);
    if (index >= 0)
    {
        Utilities::StringCopy(mAttributes[index], sizeof(mAttributes[index]), value);
    }
}
// 0x83394498
void MyClubMemberImpl::Update()
{
    NameValuePair<const char *> attribs[kMaxClubMemberAttributeCount];

    const HeapArray<HeapString> &names = GetCM()->GetClubMemberAttributeNames();
    for (int counter = 0; counter < names.NumElements(); ++counter)
    {
        attribs[counter].Set(names[counter], mAttributes[counter]);
    }

    char buf[512];

    Transaction txn(buf, sizeof(buf));

    GetCS()->UpdateMember(&txn, mClub->GetId(), mUser->GetUserId(), mRole, attribs, names.NumElements());
    GetCS()->GetTransactor()->Nonblock(&txn, this, &MyClubMemberImpl::UpdateCb, NULL, kClubTxnTimeoutMillis);
}
// 0x83394670
void MyClubMemberImpl::UpdateCb(Transaction *res, void *)
{

    if (!res->IsInError())
    {
        if (mRole == CLUB_ROLE_OWNER && mClub->GetOwner() != this)
        {
            if (mClub->GetOwner() != NULL)
            {
                mClub->GetOwner()->SetRole(CLUB_ROLE_MEMBER);
            }

            mClub->SetOwnerImmediate(this);
        }
    }

    // The listeners get the result either way.

    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubMemberUpdateComplete, static_cast<MyClubMember *>(this), GetCM()->TranslateErrorCode(res->GetErrorCode()));
}




// 0x833947A8
PendingClubMember::~PendingClubMember()
{
}
// 0x833947D8
PendingClubMemberImpl::PendingClubMemberImpl()
{
    Clear();
}
// 0x83394828
PendingClubMemberImpl::~PendingClubMemberImpl()
{
    if (mUser != NULL)
    {
        // Pending members are users of their own source in the user manager.
        GetPUM()->ReleaseUser(PLASMA_USER_SOURCE_MY_CLUB_PENDING_MEMBERS, mUser);
    }

    Clear();
}
// 0x83394898
void PendingClubMemberImpl::Clear()
{
    mClub = NULL;
    mUser = NULL;
    mPendingType = CLUB_PENDING_NULL;
}

// 0x833948E0
void PendingClubMemberImpl::Init(MyClubImpl *club, const char *name, __int64 id, PendingClubMember::ClubPendingType type)
{
    mClub = club;
    mUser = GetPUM()->CreateUser(PLASMA_USER_SOURCE_MY_CLUB_PENDING_MEMBERS, name, id);
    mPendingType = type;
}

// 0x83394960
void PendingClubMemberImpl::AllowEntry(bool allow)
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));

    if (allow)
    {
        ClubMemberState state = CLUB_MEMBER_STATE_NULL;
        if (mPendingType == PendingClubMember::CLUB_PENDING_INVITE_NEEDS_APPROVAL)
        {
            state = CLUB_MEMBER_STATE_APPROVED;
        }
        else if (mPendingType == PendingClubMember::CLUB_PENDING_REQUESTED_ENTRY)
        {
            state = CLUB_MEMBER_STATE_ACTIVE;
        }
        else
        {
            FESL_VERIFY(false && "Bad club pending type.");
        }

        GetCS()->ChangeMemberState(&txn, mClub->GetId(), mUser->GetUserId(), state);

        GetCS()->GetTransactor()->Nonblock(&txn, this, &PendingClubMemberImpl::AllowEntryCb, NULL, kClubTxnTimeoutMillis);

    }
    else
    {
        GetCS()->RemoveMember(&txn, mClub->GetId(), mUser->GetUserId());
        GetCS()->GetTransactor()->Nonblock(&txn, this, &PendingClubMemberImpl::RemovePendingMemberCb, NULL, kClubTxnTimeoutMillis);
    }
}
// 0x83394BD0
void PendingClubMemberImpl::AllowEntryCb(Transaction *res, void *data)
{
    if (!res->IsInError())
    {
        if (mPendingType == PendingClubMember::CLUB_PENDING_INVITE_NEEDS_APPROVAL)
        {
            mPendingType = PendingClubMember::CLUB_PENDING_INVITED;
        }
        else if (mPendingType == PendingClubMember::CLUB_PENDING_REQUESTED_ENTRY)
        {
            // A member now; FinishApprovalCb drops this pending member and reports it once the user is synced.
            mClub->ActivateMember(this);

            // Sync all of the user's subscriptions (-1).
            DelayedFunctor df;
            MakeDelayedFunctor(df, this, &PendingClubMemberImpl::FinishApprovalCb);
            GetPUM()->Sync(PLASMA_USER_SOURCE_MY_CLUB_MEMBERS, &df, mUser, -1);
            return;
        }
    }

    // An error, or an invitation that is approved now (the user still has to accept it).
    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubAllowEntry, static_cast<PendingClubMember *>(this), true, GetCM()->TranslateErrorCode(res->GetErrorCode()));

}
// 0x83394CF8
void PendingClubMemberImpl::FinishApprovalCb()
{
    mClub->RemovePendingMemberImmediate(this, false);

    // Reported after the member left the club's pending list.
    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubAllowEntry, static_cast<PendingClubMember *>(this), true, ERR_OK);

    this->~PendingClubMemberImpl();
}

// 0x83394D80
void PendingClubMemberImpl::RemovePendingMemberCb(Transaction *res, void *data)
{
    if (!res->IsInError())
    {
        // The list does not destroy the member (false): it is still reported below.
        mClub->RemovePendingMemberImmediate(this, false);
    }

    // As shipped, the error code passed on is IsInError's result (1 or 0), not the transaction's error code.

    GetCM()->GetDispatcher()->Dispatch(&ClubListener::OnClubAllowEntry, static_cast<PendingClubMember *>(this), false, GetCM()->TranslateErrorCode(res->IsInError()));

    if (!res->IsInError())
    {
        // The destructor runs in place: the object's memory is not freed here.
        this->~PendingClubMemberImpl();
    }
}

} // namespace Fesl
