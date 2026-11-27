// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ClubServiceImpl: the Fesl club service ("club": create, update, list and remove clubs and their
/// members) and the readers of its replies (club and member items, their attributes, club id lists).

#include "fesl/debug.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/clubservice.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/util.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

// The service's name in its transaction kinds.
const char *CLUB_SERVICE_NAME = "club";

// The service's transactions and notifications; ClubServiceImpl::Init names them.



TransactionKind CLUB_TXN_ADD_CLUB;
TransactionKind CLUB_TXN_ADD_MEMBER;
TransactionKind CLUB_TXN_CHANGE_MEMBER_STATE;
TransactionKind CLUB_TXN_REMOVE_MEMBER;
TransactionKind CLUB_TXN_UPDATE_MEMBER;
TransactionKind CLUB_TXN_UPDATE_CLUB;
TransactionKind CLUB_TXN_REMOVE_CLUB;
TransactionKind CLUB_TXN_LIST_CLUBS;
TransactionKind CLUB_TXN_GET_CLUB;
TransactionKind CLUB_TXN_GET_MEMBERS;
TransactionKind CLUB_TXN_GET_CLUB_IDS_BY_MEMBER_IDS;
TransactionKind CLUB_TXN_EXCEPTION;
TransactionKind CLUB_TXN_UPDATE_CLUB_NOTIFICATION;
TransactionKind CLUB_TXN_REMOVE_CLUB_NOTIFICATION;
TransactionKind CLUB_TXN_ADD_CLUB_MEMBER_NOTIFICATION;
TransactionKind CLUB_TXN_UPDATE_CLUB_MEMBER_NOTIFICATION;
TransactionKind CLUB_TXN_REMOVE_CLUB_MEMBER_NOTIFICATION;

// The service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gClubServiceTxnKinds[18] =
{
    &CLUB_TXN_ADD_CLUB,
    &CLUB_TXN_ADD_MEMBER,
    &CLUB_TXN_CHANGE_MEMBER_STATE,
    &CLUB_TXN_REMOVE_MEMBER,
    &CLUB_TXN_UPDATE_MEMBER,
    &CLUB_TXN_UPDATE_CLUB,
    &CLUB_TXN_REMOVE_CLUB,
    &CLUB_TXN_LIST_CLUBS,
    &CLUB_TXN_GET_CLUB,
    &CLUB_TXN_GET_MEMBERS,
    &CLUB_TXN_GET_CLUB_IDS_BY_MEMBER_IDS,
    &CLUB_TXN_EXCEPTION,
    &CLUB_TXN_UPDATE_CLUB_NOTIFICATION,
    &CLUB_TXN_REMOVE_CLUB_NOTIFICATION,
    &CLUB_TXN_ADD_CLUB_MEMBER_NOTIFICATION,
    &CLUB_TXN_UPDATE_CLUB_MEMBER_NOTIFICATION,
    &CLUB_TXN_REMOVE_CLUB_MEMBER_NOTIFICATION
};




/// Implementation of the Plasma club service (12 bytes): starts the club transactions (add, update and remove
/// clubs and members, list clubs, get a club and its members, club ids by user ids) on a Transaction, and in Init
/// registers the transaction kinds and the club and club member notifications.
class ClubServiceImpl : private ClubService, private ServiceImpl
{
    friend Service *CreateClubService(ServiceHubImpl *shi);
    static bool mInitialized;
    // Source order (the PDB lists overloads in vtable order, last declared first): PDB lines 280 then 288.





    /// Creates the service and initializes its transaction kinds.
    // 0x8325C130
    ClubServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x8325C1A0
    void Init()
    {
        if (!mInitialized)
        {
            CLUB_TXN_ADD_CLUB.Init(CLUB_SERVICE_NAME, "AddClub");
            CLUB_TXN_ADD_MEMBER.Init(CLUB_SERVICE_NAME, "AddMember");
            CLUB_TXN_CHANGE_MEMBER_STATE.Init(CLUB_SERVICE_NAME, "ChangeMemberState");
            CLUB_TXN_REMOVE_MEMBER.Init(CLUB_SERVICE_NAME, "RemoveMember");
            CLUB_TXN_UPDATE_MEMBER.Init(CLUB_SERVICE_NAME, "UpdateMember");
            CLUB_TXN_UPDATE_CLUB.Init(CLUB_SERVICE_NAME, "UpdateClub");
            CLUB_TXN_REMOVE_CLUB.Init(CLUB_SERVICE_NAME, "RemoveClub");
            CLUB_TXN_LIST_CLUBS.Init(CLUB_SERVICE_NAME, "ListClubs");
            CLUB_TXN_GET_CLUB.Init(CLUB_SERVICE_NAME, "GetClub");
            CLUB_TXN_GET_MEMBERS.Init(CLUB_SERVICE_NAME, "GetMembers");
            CLUB_TXN_GET_CLUB_IDS_BY_MEMBER_IDS.Init(CLUB_SERVICE_NAME, "GetClubIdsByUserIds");
            CLUB_TXN_EXCEPTION.Init(CLUB_SERVICE_NAME, "TransactionException");
            CLUB_TXN_UPDATE_CLUB_NOTIFICATION.Init(CLUB_SERVICE_NAME, "UpdateClubNotification");
            CLUB_TXN_REMOVE_CLUB_NOTIFICATION.Init(CLUB_SERVICE_NAME, "RemoveClubNotification");
            CLUB_TXN_ADD_CLUB_MEMBER_NOTIFICATION.Init(CLUB_SERVICE_NAME, "AddClubMemberNotification");
            CLUB_TXN_UPDATE_CLUB_MEMBER_NOTIFICATION.Init(CLUB_SERVICE_NAME, "UpdateClubMemberNotification");
            CLUB_TXN_REMOVE_CLUB_MEMBER_NOTIFICATION.Init(CLUB_SERVICE_NAME, "RemoveClubMemberNotification");
            mInitialized = true;
        }
    }
    // 0x8325C610
    void InitTxn(Transaction *ft, const char *txnType)
    {
        ft->Clear();
        ft->SetKind(CLUB_KIND);
        ft->AddString("TXN", txnType);
    }

    /// Fills an AddClub transaction; only attributes with a non-empty value are sent, renumbered from 0.
    // 0x8325C408
    virtual void AddClub(Transaction *ft, const char *name, const char *desc, ClubAccess access, ClubState state, const NameValuePair<char const *> attribs[], unsigned int attribCount)
    {
        InitTxn(ft, CLUB_TXN_ADD_CLUB.GetTransactionName());
        ft->AddString("name", name);
        ft->AddString("description", desc);
        ft->AddInt("access", access);
        ft->AddInt("state", state);


        int realAttribCount = 0;
        for (unsigned int i = 0; i < attribCount; ++i)
        {
            char fname[64] = "";


            if (attribs[i].GetValue() != NULL && strlen(attribs[i].GetValue()) != 0)
            {
                sprintf(fname, "attributes.%d.key", realAttribCount);
                ft->AddString(fname, attribs[i].GetName());
                sprintf(fname, "attributes.%d.value", realAttribCount);
                ft->AddString(fname, attribs[i].GetValue());
                realAttribCount++;
            }
        }

        ft->AddInt("attributes.[]", realAttribCount);
    }

    // 0x8325C668
    virtual void AddMember(Transaction *ft, __int64 clubId, __int64 uid, NameValuePair<char const *> *attribs, unsigned int attribCount)
    {
        InitTxn(ft, CLUB_TXN_ADD_MEMBER.GetTransactionName());
        ft->AddInt64("clubId", clubId);
        ft->AddInt64("userId", uid);
        ft->AddInt("attributes.[]", attribCount);
        for (unsigned int i = 0; i < attribCount; ++i)
        {
            char fname[64] = "";

            sprintf(fname, "attributes.%d.key", i);
            ft->AddString(fname, attribs[i].GetName());
            sprintf(fname, "attributes.%d.value", i);
            ft->AddString(fname, attribs[i].GetValue());
        }
    }

    // 0x8325C7E8
    virtual void ChangeMemberState(Transaction *ft, __int64 clubId, __int64 uid, ClubMemberState state)
    {
        InitTxn(ft, CLUB_TXN_CHANGE_MEMBER_STATE.GetTransactionName());
        ft->AddInt64("clubId", clubId);
        ft->AddInt64("userId", uid);
        ft->AddInt("state", state);
    }

    // 0x8325C870
    virtual void RemoveMember(Transaction *ft, __int64 clubId, __int64 uid)
    {
        InitTxn(ft, CLUB_TXN_REMOVE_MEMBER.GetTransactionName());
        ft->AddInt64("clubId", clubId);
        ft->AddInt64("userId", uid);
    }

    // 0x8325C8E0
    virtual void UpdateMember(Transaction *ft, __int64 clubId, __int64 uid, ClubMemberRole role, const NameValuePair<char const *> *attribs, unsigned int attribCount)
    {
        InitTxn(ft, CLUB_TXN_UPDATE_MEMBER.GetTransactionName());
        ft->AddInt64("clubId", clubId);
        ft->AddInt64("userId", uid);

        switch (role) // The server's role codes: general member, director, owner.
        {
        case CLUB_ROLE_MEMBER:
            ft->AddString("role", "GE");
            break;
        case CLUB_ROLE_DIRECTOR:
            ft->AddString("role", "DR");
            break;
        case CLUB_ROLE_OWNER:
            ft->AddString("role", "OW");
            break;
        default:
            FESL_VERIFY(false && "Unknown Club Role");
            break;
        }

        ft->AddInt("attributes.[]", attribCount);
        for (unsigned int i = 0; i < attribCount; ++i)
        {
            char fname[64] = "";

            sprintf(fname, "attributes.%d.key", i);
            ft->AddString(fname, attribs[i].GetName());
            sprintf(fname, "attributes.%d.value", i);
            ft->AddString(fname, attribs[i].GetValue());
        }
    }


    /// Fills an UpdateClub transaction: only the fields that are set, the attributes and the keys to remove.
    // 0x8325CB30
    virtual void UpdateClub(Transaction *ft, __int64 clubId, const char *name, const char *desc, ClubAccess access, ClubState state, __int64 ownerId, const NameValuePair<char const *> *attribs, unsigned int attribCount, const char *removeKeys[], unsigned int removeCount)
    {
        InitTxn(ft, CLUB_TXN_UPDATE_CLUB.GetTransactionName());
        ft->AddInt64("clubId", clubId);
        if (name != NULL && strlen(name) != 0)
            ft->AddString("name", name);

        if (desc != NULL && strlen(desc) != 0)
            ft->AddString("description", desc);

        if (access != CLUB_ACCESS_NULL)
            ft->AddInt("access", access);

        if (state != CLUB_STATE_NULL)
            ft->AddInt("state", state);

        if (ownerId != 0)
            ft->AddInt64("owner", ownerId);

        if (attribCount > 0)
            ft->AddInt("attributes.[]", attribCount);

        for (unsigned int i = 0; i < attribCount; ++i)
        {
            char fname[64] = "";

            sprintf(fname, "attributes.%d.key", i);
            ft->AddString(fname, attribs[i].GetName());
            sprintf(fname, "attributes.%d.value", i);
            ft->AddString(fname, attribs[i].GetValue());
        }
        if (removeCount > 0)
            ft->AddInt("removeKeys.[]", removeCount);

        for (unsigned int i = 0; i < removeCount; ++i)
        {
            char fname[64] = "";

            sprintf(fname, "removeKeys.%d", i);
            ft->AddString(fname, removeKeys[i]);
        }
    }
    // 0x8325CE18
    virtual void RemoveClub(Transaction *ft, __int64 clubId)
    {
        InitTxn(ft, CLUB_TXN_REMOVE_CLUB.GetTransactionName());
        ft->AddInt64("clubId", clubId);
    }

    /// Lists the clubs matching a lookup string (or the user's clubs).
    // 0x8325CE70
    virtual void ListClubs(Transaction *ft, const char *lookup, bool memberOnly, __int64 userId, ClubMemberState state, bool clubExtraInfoFlag, bool membersFlag, bool memberAttributesFlag, int chunkCount)
    {

        ListClubsInternal(ft, lookup, NULL, 0, memberOnly, userId, state, clubExtraInfoFlag, membersFlag, memberAttributesFlag, chunkCount);
    }

    /// Lists the clubs with the given ids.
    // 0x8325CEF0
    virtual void ListClubs(Transaction *ft, const __int64 clubIds[], int clubIdCount, bool clubExtraInfoFlag, bool membersFlag, bool memberAttributesFlag, int chunkCount)
    {

        ListClubsInternal(ft, NULL, clubIds, clubIdCount, false, 0, CLUB_MEMBER_STATE_NULL, clubExtraInfoFlag, membersFlag, memberAttributesFlag, chunkCount);
    }

    /// Fills a ListClubs transaction: club ids or lookup string, user and member state filters, what to return.
    // 0x8325CF70
    void ListClubsInternal(Transaction *ft, const char *lookup, const __int64 clubIds[], int clubIdCount, bool memberOnly, __int64 userId, ClubMemberState state, bool clubExtraInfoFlag, bool membersFlag, bool memberAttributesFlag, int chunkCount)
    {
        InitTxn(ft, CLUB_TXN_LIST_CLUBS.GetTransactionName());


        if (clubIdCount > 0)
        {
            char keyVal[64];
            ft->AddInt("clubIds.[]", clubIdCount);
            for (int counter = 0; counter < clubIdCount; counter++)
            {
                sprintf(keyVal, "clubIds.%i", counter);
                ft->AddInt64(keyVal, clubIds[counter]);
            }
        }

        if (lookup != NULL && strlen(lookup) != 0)
            ft->AddString("lookupString", lookup);


        ft->AddBool("memberOnly", memberOnly);
        if (userId != 0)
            ft->AddInt64("userId", userId);

        if (state != CLUB_MEMBER_STATE_NULL)
            ft->AddInt("state", state);


        ft->AddBool("clubExtraInfoFlag", clubExtraInfoFlag);
        ft->AddBool("membersFlag", membersFlag);
        ft->AddBool("memberAttributesFlag", memberAttributesFlag);

        ft->AddInt("chunkSize", chunkCount);
    }
    // 0x8325D148
    virtual void GetClub(Transaction *ft, __int64 clubId)
    {
        InitTxn(ft, CLUB_TXN_GET_CLUB.GetTransactionName());
        ft->AddInt64("clubId", clubId);
    }

    // 0x8325D1A0
    virtual void GetMembers(Transaction *ft, __int64 clubId, ClubMemberState state, __int64 user)
    {
        InitTxn(ft, CLUB_TXN_GET_MEMBERS.GetTransactionName());
        ft->AddInt64("clubId", clubId);
        if (state != CLUB_MEMBER_STATE_NULL)
            ft->AddInt("state", state);


        if (user != 0)
        {
            ft->AddInt64("userId", user);
        }
    }
    /// Fills a GetClubIdsByUserIds transaction with the user ids.
    // 0x8325D240
    virtual void GetClubIdsByMemberIds(Transaction *ft, const __int64 userIds[], int userIdCount)
    {
        InitTxn(ft, CLUB_TXN_GET_CLUB_IDS_BY_MEMBER_IDS.GetTransactionName());
        ft->AddInt("userIds.[]", userIdCount);

        char key[64];
        for (int counter = 0; counter < userIdCount; counter++)
        {
            sprintf(key, "userIds.%i", counter);
            ft->AddInt64(key, userIds[counter]);
        }
    }
    // 0x8325D328
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }

    // 0x8325D370
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[CLUB_MAX_TXN_NAME_LEN];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind *const *ftkpp = gClubServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }
};

bool ClubServiceImpl::mInitialized;  // Whether the transaction kinds are initialized (Init, once for all instances).






/// Creates the club service of a service hub.
// 0x83224AB8
Service *CreateClubService(ServiceHubImpl *shi)
{
    return static_cast<ClubService *>(new ClubServiceImpl(shi));
}

// 0x83224B28
ClubService::~ClubService()
{
}

// 0x83224B60
bool ClubMembersResultItem::Init(Transaction *ft, const char *prefix, bool members, bool memberAttributes)
{
    char fname[64];

    mTransaction = ft;
    Utilities::StringCopy(mPrefix, sizeof(mPrefix), prefix);
    mMembersFlag = members;
    mMemberAttributesFlag = memberAttributes;

    sprintf(fname, "%sClubId", mPrefix);
    mClubId = ft->GetInt64(fname, 0);
    if (mClubId == 0)
        return false;

    sprintf(fname, "%sMembers.[]", mPrefix);
    mMemberCount = ft->GetInt(fname, 0);

    return true;
}

// 0x83224C80
bool ClubMembersResultItem::GetMemberAtIndex(int index, ClubMemberListItem *item) const
{
    char prefix[64];
    sprintf(prefix, "%sMembers.%i.", mPrefix, index);
    return item->Init(mTransaction, prefix, mMemberAttributesFlag);
}
// 0x83224D20
bool ClubResultItem::Init(Transaction *ft, const char *prefix, bool extraInfo, bool members, bool memberCount, bool memberAttributes)
{
    if (!ClubMembersResultItem::Init(ft, prefix, members, memberAttributes))
        return false;

    char fname[64];
    mExtraInfoFlag = extraInfo;

    sprintf(fname, "%sName", mPrefix);
    ft->GetString(fname, mName, sizeof(mName));
    sprintf(fname, "%sDescription", mPrefix);
    ft->GetString(fname, mDesc, sizeof(mDesc));
    sprintf(fname, "%sAccess", mPrefix);
    mAccess = (ClubAccess)ft->GetInt(fname, 0);
    sprintf(fname, "%sState", mPrefix);
    mClubState = (ClubState)ft->GetInt(fname, 0);
    sprintf(fname, "%sUserState", mPrefix);
    mMemberState = (ClubMemberState)ft->GetInt(fname, 0);

    if (extraInfo)
    {
        sprintf(fname, "%sOwner", mPrefix);
        mOwnerId = ft->GetInt64(fname, 0);
        sprintf(fname, "%sAttributes.[]", mPrefix);
        mAttributeCount = ft->GetInt(fname, 0);
    }
    else
    {
        mAttributeCount = 0;
        mOwnerId = 0;
    }

    if (memberCount)
    {
        sprintf(fname, "%sMemberCount", mPrefix);
        mMemberCount = ft->GetInt(fname, 0);
    }
    else if (!members)
    {
        mMemberCount = 0;
    }

    return true;
}
// 0x83224FA0
bool ClubResultItem::GetAttributeAtIndex(int index, char *nameBuffer, unsigned int nameBufSize, char *valueBuffer, unsigned int valueBufSize) const
{
    char fname[64];
    bool exists;
    sprintf(fname, "%sAttributes.%d.Key", mPrefix, index);
    exists = mTransaction->GetString(fname, nameBuffer, nameBufSize);
    if (!exists)
        return false;

    sprintf(fname, "%sAttributes.%d.Value", mPrefix, index);
    mTransaction->GetString(fname, valueBuffer, valueBufSize);

    return true;
}
// 0x83225098
bool ClubResultItem::GetClubAttributeByName(const char *nameBuffer, const unsigned int nameBufSize, char *valueBuffer, const unsigned int valueBufSize) const
{
    AllocNamePusher tempMemPusher("ClubResultItem::GetClubAttributeByName");

    bool rval = false;

    if (mTransaction != NULL)
    {
        char base_name[32];
        int index = 0;
        char fname[64];
        char *found_name = NULL;
        bool exists = false;
        // Each attribute name is read into a temporary buffer as large as the value buffer.
        found_name = (char *)AllocatorImpl::InternalInstance()->Alloc(valueBufSize, ALLOCATION_TYPE_TEMPORARY_USE);


        sprintf(base_name, "%sAttributes", mPrefix);

        do
        {

            sprintf(fname, "%s.%d.Key", base_name, index);


            exists = mTransaction->GetString(fname, found_name, valueBufSize);
            if (exists == true)
            {
                if (strcmp(found_name, nameBuffer) == 0)
                {

                    sprintf(fname, "%s.%d.Value", base_name, index);

                    rval = mTransaction->GetString(fname, valueBuffer, valueBufSize);
                    break;
                }
            }


            index++;

        } while (exists);

        AllocatorImpl::InternalInstance()->Free(found_name, ALLOCATION_TYPE_TEMPORARY_USE);
    }

    return rval;

}
// 0x83225268
bool ClubMemberListItem::Init(Transaction *ft, const char *prefix, bool attribs)
{
    char fname[64];
    char temprole[64];
    mTransaction = ft;

    Utilities::StringCopy(mPrefix, sizeof(mPrefix), prefix);

    sprintf(fname, "%sName", mPrefix);
    bool exists = mTransaction->GetString(fname, mName, sizeof(mName));
    if (!exists)
        return false;

    sprintf(fname, "%sUserId", mPrefix);
    mUserId = mTransaction->GetInt64(fname, 0);
    sprintf(fname, "%sState", mPrefix);
    mState = (ClubMemberState)mTransaction->GetInt(fname, 0);

    mRole = CLUB_ROLE_MEMBER;
    sprintf(fname, "%sRole", mPrefix);
    if (mTransaction->GetString(fname, temprole, sizeof(temprole)))
    {
        if (strcmp(temprole, "GE") == 0)
            mRole = CLUB_ROLE_MEMBER;
        else if (strcmp(temprole, "DR") == 0)
            mRole = CLUB_ROLE_DIRECTOR;
        else if (strcmp(temprole, "OW") == 0)
            mRole = CLUB_ROLE_OWNER;
    }

    sprintf(fname, "%sinviterId", mPrefix);
    mInviterId = mTransaction->GetInt64(fname, 0);
    sprintf(fname, "%sinviterName", mPrefix);
    if (!mTransaction->GetString(fname, mInviterName, sizeof(mInviterName)))
    {
        mInviterName[0] = 0;
    }

    if (attribs)
    {
        sprintf(fname, "%sattributes.[]", mPrefix);
        mAttribCount = mTransaction->GetInt(fname, 0);
        Reset();
    }
    else
        mAttribCount = 0;

    return true;
}

// 0x83225540
bool ClubMemberListItem::GetNextAttribute(char *nameBuffer, unsigned int nameBufSize, char *valueBuffer, unsigned int valueBufSize)
{
    char fname[64];
    bool exists;
    sprintf(fname, "%sattributes.%d.Key", mPrefix, mAttribIndex);
    exists = mTransaction->GetString(fname, nameBuffer, nameBufSize);
    if (!exists)
        return false;

    sprintf(fname, "%sattributes.%d.Value", mPrefix, mAttribIndex);
    mTransaction->GetString(fname, valueBuffer, valueBufSize);

    mAttribIndex++;

    return true;
}
// 0x83225650
bool ClubMemberListItem::GetClubMemberAttributeByName(char *nameBuffer, unsigned int nameBufSize, char *valueBuffer, unsigned int valueBufSize)
{
    AllocNamePusher tempMemPusher("ClubResultItem::GetClubMemberAttributeByName");

    bool rval = false;

    if (mTransaction != NULL)
    {
        char fname[64];
        char basename[32];
        int loop_index = 0;
        char *found_name = NULL;
        bool exists = false;


        sprintf(basename, "%sattributes", mPrefix);

        found_name = (char *)AllocatorImpl::InternalInstance()->Alloc(valueBufSize, ALLOCATION_TYPE_TEMPORARY_USE);

        // As the binary: the loop's exists shadows the outer one, so the while test (outer, false) ends the
        // search after the first attribute.
        do
        {
            sprintf(fname, "%s.%d.Key", basename, loop_index);
            bool exists = mTransaction->GetString(fname, found_name, valueBufSize);
            if (exists == true)
            {
                if (strcmp(found_name, nameBuffer) == 0)
                {

                    sprintf(fname, "%s.%d.Value", basename, loop_index);

                    rval = mTransaction->GetString(fname, valueBuffer, valueBufSize);
                    break;
                }
            }
            loop_index++;
        } while (exists);
        // Freed as default memory though allocated as temporary (as the binary).
        AllocatorImpl::InternalInstance()->Free(found_name, ALLOCATION_TYPE_DEFAULT);
    }

    return rval;
}


// 0x83225820
bool ClubListClubsResult::GetNextClubResultItem(ClubResultItem *li)
{
    char prefix[64];
    sprintf(prefix, "Clubs.%i.", mIndex);
    bool exists = li->Init(mTransaction, prefix, mExtraInfoFlag, mMembersFlag, false, mMembersAttributeFlag);
    if (!exists)
        return false;

    mIndex++;

    return true;
}
// 0x832258F8
bool ClubGetClubIdsByMemberIdsItem::Init(Transaction *transaction, __int64 id)
{
    mTransaction = transaction;
    sprintf(mUserKey, "clubIds.{%I64d}", id);

    mCurrentClub = mClubList;
    return mTransaction->GetString(mUserKey, mClubList, sizeof(mClubList));
}
// 0x83225980
void ClubGetClubIdsByMemberIdsItem::Reset()
{
    mCurrentClub = mClubList;
    mTransaction->GetString(mUserKey, mClubList, sizeof(mClubList));
}
// 0x832259D0
bool ClubGetClubIdsByMemberIdsItem::GetNextClubId(__int64 &id)
{


    bool result = false;
    id = 0;
    if (mCurrentClub != NULL && *mCurrentClub != 0)
    {
        char *idStart = mCurrentClub;
        mCurrentClub = strchr(mClubList, ','); // From the list start: the earlier commas are cut off.


        if (mCurrentClub != NULL)
        {
            *mCurrentClub = 0;
            mCurrentClub++;
        }


        sscanf(idStart, "%I64d", &id);
        result = true;
    }

    return result;
}

} // namespace Fesl
