// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ClubImpl and MyClubImpl: the clubs the club manager found and the user's own clubs.

#ifndef FESL_INTERNAL_CLUBMANAGER_CLUBIMPL_H
#define FESL_INTERNAL_CLUBMANAGER_CLUBIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "clubmemberimpl.h"
#include "fesl/clubmanager/club.h"

namespace Fesl {

class ClubMember;
class ClubMembersResultItem;
class ClubResultItem;
class PlasmaUser;
class Transaction;

/// A club the club manager found (416 bytes, kept in the manager's reference-counted club pool): its id, name,
/// description, join state, access type and attributes, the user's membership state in it, and, once
/// LookupMemberInfo has fetched them, its owner and members (sorted) and the ids of its members.
class ClubImpl : public Club, public HeapStore
{
    __int64 mId;
    ClubState mJoinState;
    ClubAccess mAccessType;
    ClubMemberState mMemberState;
    char mName[64];
    char mDescription[255];
    AllocationArena mArena;
    int mRefCount;
    char **mAttributes;
    AllocationArena mAttributeArena;
    bool mValid : 1;
    bool mHasMemberInfo : 1;
    ClubMemberImpl *mOwner;
    SortedArray<ClubMemberImpl> mMemberList;
    HeapArray<__int64> mMemberIdList;
    int mNumMemberIds;

public:
    // 0x83394E90
    virtual __int64 GetId() const
    {
        return mId;
    }

    // 0x83394EC0
    virtual const char *GetName() const
    {
        return mName;
    }

    // 0x83394EF0
    virtual const char *GetDescription() const
    {
        return mDescription;
    }

    // 0x83394F20
    virtual ClubState GetJoinState() const
    {
        return mJoinState;
    }

    // 0x83394F50
    virtual ClubAccess GetAccessType() const
    {
        return mAccessType;
    }

    // 0x83394F80
    virtual void LookupMemberInfo()
    {
        LookupMemberInfoInternal(NULL);
    }

    // 0x83394FB0
    virtual bool HasMemberInfo() const
    {
        return mHasMemberInfo;
    }

    virtual void DropMemberInfo();

    // 0x83394FE8
    virtual ClubMember *GetOwner() const
    {
        return mOwner;
    }

    virtual const char *GetAttribute(const char *name) const;

    // 0x83395018
    virtual int GetMemberCount() const
    {
        return mMemberList.NumElements();
    }

    // 0x83395050
    virtual ClubMember *GetMemberByIndex(int index) const
    {
        return mMemberList.ElementAt(index);
    }

    // 0x83395090
    virtual ClubMember *GetMemberByUser(PlasmaUser *user) const
    {
        return user != NULL ? GetMemberByUser(user->GetUserId()) : NULL;
    }

    virtual ClubMember *GetMemberByUser(__int64 id) const;

    virtual void RequestMembership();

    ClubImpl();

    virtual ~ClubImpl();

    void Clear();

    // 0x8339EB00
    static void *operator new(unsigned int size, void *p)
    {
        return HeapStore::operator new(size, p);
    }

    static void *operator new(unsigned int);

    static void *operator new[](unsigned int);

    // 0x83396950
    void AddRef()
    {
        ++mRefCount;
    }

    /// Drops a reference; true when it was the last one.
    // 0x833969B8
    bool ReleaseRef()
    {
        return --mRefCount == 0;
    }

    void AddMemberRef(__int64 id);

    bool HasMember(__int64 id) const;

    void LookupMemberInfoInternal(Functor2<ClubImpl *,int> *internalCb);

    // 0x83397090
    ClubMemberState GetMemberState() const
    {
        return mMemberState;
    }

    // 0x83396DF0
    void SetMemberState(ClubMemberState state)
    {
        mMemberState = state;
    }

    // 0x83396BB8
    bool IsValid() const
    {
        return mValid;
    }

    // 0x83396988
    void SetId(__int64 clubId)
    {
        mId = clubId;
    }

    void SetData(const ClubResultItem *item);

    void LookupMemberInfoCb(Transaction *res, void *cb);

    void RequestMemberLookupCb(ClubImpl *club, int err);

    void RequestMembershipSendCb();

    void RequestMembershipCb(Transaction *res, void *data);
};

/// One of the user's own clubs (792 bytes). The editable data (name, description, join state, access type, owner,
/// attributes) is kept twice: the getters return set 0, the setters change set 1, which Update sends to the server
/// (CopyDataSet copies one set into the other). Also keeps the user's own member entry, the members and the pending
/// members (invited users and membership requests).
class MyClubImpl : public MyClub, public HeapStore
{
    __int64 mId;
    char mName[2][64];
    char mDescription[2][255];
    ClubState mJoinState[2];
    ClubAccess mAccessType[2];
    MyClubMemberImpl *mOwner[2];
    HeapArray<char [255]> mAttributes[2];
    MyClubMemberImpl *mLocalMyClubMember;
    HeapLinkedList<MyClubMemberImpl> mMemberList;
    HeapLinkedList<PendingClubMemberImpl> mPendingMemberList;

public:
    // 0x83395770
    virtual __int64 GetId() const
    {
        return mId;
    }

    // 0x833957A0
    virtual const char *GetName() const
    {
        return mName[0];
    }

    virtual void SetName(const char *name);

    // 0x833957D0
    virtual const char *GetDescription() const
    {
        return mDescription[0];
    }

    virtual void SetDescription(const char *description);

    // 0x83395800
    virtual ClubState GetJoinState() const
    {
        return mJoinState[0];
    }

    virtual void SetJoinState(ClubState state);

    // 0x83395830
    virtual ClubAccess GetAccessType() const
    {
        return mAccessType[0];
    }

    virtual void SetAccessType(ClubAccess access);

    virtual const char *GetAttribute(const char *name) const;

    virtual void SetAttribute(const char *name, const char *value);

    // 0x83395860
    virtual MyClubMember *GetOwner() const
    {
        return mOwner[0];
    }

    virtual void SetOwner(MyClubMember *member);

    virtual void Update();

    // 0x83395890
    virtual MyClubMember *GetLocalMyClubMember() const
    {
        return mLocalMyClubMember;
    }

    // 0x833958C0
    virtual int GetMemberCount() const
    {
        return mMemberList.GetSize();
    }

    // 0x833958F8
    virtual MyClubMember *GetMemberByIndex(int index) const
    {
        return mMemberList.Get(index);
    }

    // 0x83395938
    virtual MyClubMember *GetMemberByUser(PlasmaUser *user) const
    {
        return user != NULL ? GetMemberByUser(user->GetUserId()) : NULL;
    }

    virtual MyClubMember *GetMemberByUser(__int64 id) const;

    // 0x833959C8
    virtual int GetPendingMemberCount() const
    {
        return mPendingMemberList.GetSize();
    }

    // 0x83395A00
    virtual PendingClubMember *GetPendingMemberByIndex(int index) const
    {
        return mPendingMemberList.Get(index);
    }

    virtual void InviteMember(PlasmaUser *user);

    virtual void RemoveMember(MyClubMember *member);

    virtual void LeaveClub();

    MyClubImpl();

    virtual ~MyClubImpl();

    void Clear();

    void CopyDataSet(int toIndex, int fromIndex);

    void SyncInternal(Functor1<int> *cb);

    // 0x83396C80
    void SetId(__int64 id)
    {
        mId = id;
    }

    void SetData(__int64 id, const char *name, const char *desc, ClubAccess access, ClubState state, const NameValuePair<char const *> *attribs, unsigned int attribCount, PlasmaUser *owner);

    void SetData(const ClubResultItem *item);

    void SetOwnerImmediate(MyClubMemberImpl *member);

    void AddFromGetMembersResult(const ClubMembersResultItem *result, bool dispatch);

    void UpdateFromGetMembersResult(const ClubMembersResultItem *result);

    void HandleRemoveNotification(__int64 id);

    void ActivateMember(PendingClubMemberImpl *member);

    // 0x83397D48
    void RemovePendingMemberImmediate(PendingClubMemberImpl *member, bool destroy)
    {
        mPendingMemberList.Remove(member, destroy);
    }

    void SyncCb(Transaction *res, void *cb);

    void UpdateCb(Transaction *res, void *);

    void InviteMemberSendCb(PendingClubMemberImpl *member);

    void InviteMemberCb(Transaction *res, void *data);

    void RemoveMemberCb(Transaction *res, void *data);

    void LeaveClubCb(Transaction *res, void *data);
};

} // namespace Fesl

#endif // FESL_INTERNAL_CLUBMANAGER_CLUBIMPL_H
