// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Plasma club service interface (Fesl::ClubService) and the readers of its replies and
/// notifications: clubs, their members and attributes, read from the reply Transaction.

#ifndef FESL_INTERNAL_CLUBSERVICE_H
#define FESL_INTERNAL_CLUBSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "theaterservice.h"
#include "fesl/transaction.h"
#include "fesl/clubtypes.h"

namespace Fesl {

class ClubResultItem;
class ServiceHubImpl;

/// The reply to ClubService::AddClub: the new club's id ("ClubId").
class ClubAddClubResult
{
    Transaction *mTransaction;
    __int64 mClubId;

public:
    // 0x83396BF0
    ClubAddClubResult(Transaction *ft)
        : mTransaction(ft)
    {
        mClubId = mTransaction->GetInt64("ClubId", 0);
    }

    // 0x83396C50
    __int64 GetClubId() const
    {
        return mClubId;
    }
};

/// One user's entry of a GetClubIdsByMemberIds reply (1096 bytes): Init reads the reply's
/// "clubIds.{userId}" string (up to 1024 characters), GetNextClubId returns the next id of that
/// comma separated list. Defined here, not in source/clubservice.h: the inline GetClubIds below
/// and ClubManager (clubmanager.cpp, which includes only this header) use it as a complete type.
class ClubGetClubIdsByMemberIdsItem
{
    Transaction *mTransaction;
    char mUserKey[64];
    char mClubList[1024];
    char *mCurrentClub;

public:
    bool Init(Transaction *transaction, __int64 id);

    void Reset();

    bool GetNextClubId(__int64 &id);
};

/// The reply to ClubService::GetClubIdsByMemberIds: per user ("clubIds.{}" of them), the ids of
/// the clubs the user is a member of, read into a ClubGetClubIdsByMemberIdsItem.
class ClubGetClubIdsByMemberIdsResult
{
    Transaction *mTransaction;
    int mUserCount;

public:
    // 0x83396B18
    ClubGetClubIdsByMemberIdsResult(Transaction *txn)
        : mTransaction(txn)
    {
        mUserCount = txn->GetInt("clubIds.{}", 0);
    }

    // 0x83396B70
    bool GetClubIds(__int64 id, ClubGetClubIdsByMemberIdsItem *item) const
    {
        return item->Init(mTransaction, id);
    }

    int GetUserCount() const;
};

/// The reply to ClubService::ListClubs: the clubs ("clubs.[]") read one at a time into a
/// ClubResultItem, with what the request asked to include (extra info, members, member
/// attributes) and whether more chunks follow.
class ClubListClubsResult
{
    Transaction *mTransaction;
    int mIndex;
    int mCount;
    bool mNextChunk;
    bool mExtraInfoFlag;
    bool mMembersFlag;
    bool mMembersAttributeFlag;

public:
    // 0x83395560
    ClubListClubsResult(Transaction *ft)
    {
        mExtraInfoFlag = ft->GetBool("clubExtraInfoFlag", false);
        mMembersFlag = ft->GetBool("membersFlag", false);
        mMembersAttributeFlag = ft->GetBool("memberAttributesFlag", false);
        mTransaction = ft;
        mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
        mCount = mTransaction->GetInt("clubs.[]", 0);
        Reset();
    }

    // 0x83396AB8
    bool ThereAreMoreClubChunks() const
    {
        return mNextChunk;
    }

    // 0x83395638
    void Reset()
    {
        mIndex = 0;
    }

    // 0x83396AE8
    int GetCount() const
    {
        return mCount;
    }

    bool GetNextClubResultItem(ClubResultItem *li);
};

/// One member of a club in a reply (the fields under its prefix): name, user id, membership
/// state and role, who invited the user, and the member's attributes.
class ClubMemberListItem
{
    Transaction *mTransaction;
    char mPrefix[64];
    char mName[64];
    __int64 mUserId;
    ClubMemberState mState;
    int mAttribIndex;
    int mAttribCount;
    ClubMemberRole mRole;
    __int64 mInviterId;
    char mInviterName[128];

public:
    bool Init(Transaction *ft, const char *prefix, bool attribs);

    // 0x83395CA0
    const char *GetName() const
    {
        return mName;
    }

    // 0x83395CD0
    __int64 GetUserId() const
    {
        return mUserId;
    }

    // 0x83395208
    ClubMemberState GetState() const
    {
        return mState;
    }

    // 0x833973F8
    ClubMemberRole GetRole() const
    {
        return mRole;
    }

    int GetAttributeCount() const;

    // 0x83396A40
    __int64 GetInviterId() const
    {
        return mInviterId;
    }

    // 0x83395D00
    const char *GetInviterName() const
    {
        return mInviterName;
    }

    // 0x8325D5B0
    void Reset()
    {
        mAttribIndex = 0;
    }

    bool GetNextAttribute(char *nameBuffer, unsigned int nameBufSize, char *valueBuffer, unsigned int valueBufSize);

    bool GetClubMemberAttributeByName(char *nameBuffer, unsigned int nameBufSize, char *valueBuffer, unsigned int valueBufSize);
};

/// A club id with the club's member list (what GetMembers returns, and the base of
/// ClubResultItem): the members are read on demand with GetMemberAtIndex.
class ClubMembersResultItem
{
protected:
    Transaction *mTransaction;
    char mPrefix[64];
    __int64 mClubId;
    bool mMembersFlag;
    bool mMemberAttributesFlag;
    unsigned int mMemberCount;

public:
    // 0x83396DA0
    ClubMembersResultItem(Transaction *ft)
    {
        Init(ft, "", true, true);
    }

    // 0x83395530
    ClubMembersResultItem()
    {
    }

    bool Init(Transaction *ft, const char *prefix, bool members, bool memberAttributes);

    // 0x83395238
    bool HasMembers() const
    {
        return mMembersFlag;
    }

    bool HasMemberAttributes() const;

    // 0x83395268
    unsigned int GetMemberCount() const
    {
        return mMemberCount;
    }

    bool GetMemberAtIndex(int index, ClubMemberListItem *item) const;

    // 0x83395298
    __int64 GetClubId() const
    {
        return mClubId;
    }
};

/// The notification that a user was removed from a club ("clubId", "userId").
class ClubRemoveClubMemberNotificationResult
{
    Transaction *mTransaction;
    __int64 mClubId;
    __int64 mUserId;

public:
    // 0x83396E20
    ClubRemoveClubMemberNotificationResult(Transaction *ft)
        : mTransaction(ft)
    {
        mClubId = mTransaction->GetInt64("clubId", 0);
        mUserId = mTransaction->GetInt64("userId", 0);
    }

    // 0x83396EA0
    __int64 GetClubId() const
    {
        return mClubId;
    }

    // 0x83396ED0
    __int64 GetUserId() const
    {
        return mUserId;
    }
};

/// The notification that a club was removed ("clubId").
class ClubRemoveClubNotificationResult
{
    Transaction *mTransaction;
    __int64 mClubId;

public:
    // 0x83396D10
    ClubRemoveClubNotificationResult(Transaction *ft)
        : mTransaction(ft)
    {
        mClubId = mTransaction->GetInt64("clubId", 0);
    }

    // 0x83396D70
    __int64 GetClubId() const
    {
        return mClubId;
    }
};

/// One club of a ListClubs or GetClub reply: name, description, access, state, the user's
/// membership state, owner and the club's attributes, plus the member list of the base.
class ClubResultItem : public ClubMembersResultItem
{
    char mName[64];
    char mDesc[255];
    ClubAccess mAccess;
    ClubState mClubState;
    ClubMemberState mMemberState;
    bool mExtraInfoFlag;
    __int64 mOwnerId;
    unsigned int mAttributeCount;

public:
    // 0x83396CB0
    ClubResultItem(Transaction *ft)
    {
        Init(ft, "", true, false, true, false);
    }

    // 0x833954F8
    ClubResultItem()
    {
    }

    bool Init(Transaction *ft, const char *prefix, bool extraInfo, bool members, bool memberCount, bool memberAttributes);

    // 0x833952C8
    bool HasExtraInfo() const
    {
        return mExtraInfoFlag;
    }

    // 0x833952F8
    const char *GetName() const
    {
        return mName;
    }

    // 0x83395328
    const char *GetDescription() const
    {
        return mDesc;
    }

    // 0x83395358
    ClubAccess GetAccess() const
    {
        return mAccess;
    }

    // 0x83395388
    ClubState GetClubState() const
    {
        return mClubState;
    }

    // 0x833953B8
    ClubMemberState GetMemberState() const
    {
        return mMemberState;
    }

    // 0x833953E8
    __int64 GetOwnerId() const
    {
        return mOwnerId;
    }

    // 0x83395418
    unsigned int GetAttributeCount() const
    {
        return mAttributeCount;
    }

    bool GetAttributeAtIndex(int index, char *nameBuffer, unsigned int nameBufSize, char *valueBuffer, unsigned int valueBufSize) const;

    bool GetClubAttributeByName(const char *nameBuffer, const unsigned int nameBufSize, char *valueBuffer, const unsigned int valueBufSize) const;
};

/// The Plasma club service: create, update, list and remove clubs and their members (each call
/// sends a request in the given Transaction). Implemented by ClubServiceImpl.
class ClubService : public Service
{
public:
    virtual ~ClubService();

    virtual void AddClub(Transaction *ft, const char *name, const char *desc, ClubAccess access, ClubState state, const NameValuePair<char const *> attribs[], unsigned int attribCount) = 0;

    virtual void AddMember(Transaction *ft, __int64 clubId, __int64 uid, NameValuePair<char const *> *attribs, unsigned int attribCount) = 0;

    virtual void ChangeMemberState(Transaction *ft, __int64 clubId, __int64 uid, ClubMemberState state) = 0;

    virtual void RemoveMember(Transaction *ft, __int64 clubId, __int64 uid) = 0;

    virtual void UpdateMember(Transaction *ft, __int64 clubId, __int64 uid, ClubMemberRole role, const NameValuePair<char const *> *attribs, unsigned int attribCount) = 0;

    virtual void UpdateClub(Transaction *ft, __int64 clubId, const char *name, const char *desc, ClubAccess access, ClubState state, __int64 ownerId, const NameValuePair<char const *> *attribs, unsigned int attribCount, const char *removeKeys[], unsigned int removeCount) = 0;

    virtual void RemoveClub(Transaction *ft, __int64 clubId) = 0;

    // Declared in this order: the compiler puts an overload set at its first declaration in the
    // vtable, last-declared first, which gives the binary's (and the PDB's) order.
    virtual void ListClubs(Transaction *ft, const char *lookup, bool memberOnly, __int64 userId, ClubMemberState state, bool clubExtraInfoFlag, bool membersFlag, bool memberAttributesFlag, int chunkCount) = 0;

    virtual void ListClubs(Transaction *ft, const __int64 clubIds[], int clubIdCount, bool clubExtraInfoFlag, bool membersFlag, bool memberAttributesFlag, int chunkCount) = 0;

    virtual void GetClub(Transaction *ft, __int64 clubId) = 0;

    virtual void GetMembers(Transaction *ft, __int64 clubId, ClubMemberState state, __int64) = 0;

    virtual void GetClubIdsByMemberIds(Transaction *ft, const __int64 userIds[], int userIdCount) = 0;
};

Service *CreateClubService(ServiceHubImpl *shi);

// The kinds of the club service's server notifications (defined in clubservice.cpp; ClubManagerImpl registers its
// handlers for them).
extern TransactionKind CLUB_TXN_UPDATE_CLUB_NOTIFICATION;
extern TransactionKind CLUB_TXN_REMOVE_CLUB_NOTIFICATION;
extern TransactionKind CLUB_TXN_ADD_CLUB_MEMBER_NOTIFICATION;
extern TransactionKind CLUB_TXN_UPDATE_CLUB_MEMBER_NOTIFICATION;
extern TransactionKind CLUB_TXN_REMOVE_CLUB_MEMBER_NOTIFICATION;

} // namespace Fesl

#endif // FESL_INTERNAL_CLUBSERVICE_H
