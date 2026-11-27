// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Club: the interface of a club the club manager found (id, name, description, join state, access, attributes
/// and members).

#ifndef FESL_CLUBMANAGER_CLUB_H
#define FESL_CLUBMANAGER_CLUB_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/clubtypes.h"

namespace Fesl {

class ClubMember;
class PlasmaUser;

/// Interface of a club (4 bytes, vtable only; implemented by ClubImpl): its data, a membership request, and the
/// members, which LookupMemberInfo fetches and DropMemberInfo releases.
class Club
{
public:
    virtual ~Club();

    virtual __int64 GetId() const = 0;

    virtual const char *GetName() const = 0;

    virtual const char *GetDescription() const = 0;

    virtual ClubState GetJoinState() const = 0;

    virtual ClubAccess GetAccessType() const = 0;

    virtual const char *GetAttribute(const char *name) const = 0;

    virtual void RequestMembership() = 0;

    virtual void LookupMemberInfo() = 0;

    virtual bool HasMemberInfo() const = 0;

    virtual void DropMemberInfo() = 0;

    virtual int GetMemberCount() const = 0;

    virtual ClubMember *GetMemberByIndex(int index) const = 0;

    virtual ClubMember *GetMemberByUser(PlasmaUser *user) const = 0;

    virtual ClubMember *GetMemberByUser(__int64 id) const = 0;
};

} // namespace Fesl

namespace Fesl {

class Club;
class MyClubMember;
class PendingClubMember;
class PlasmaUser;

/// An invitation to join a club: the club, whether it is approved, who sent it, and the answer to it.
class ClubInvite
{
public:
    virtual ~ClubInvite();

    virtual Club *GetClub() const = 0;

    virtual bool IsApproved() const = 0;

    virtual PlasmaUser *GetSender() const = 0;

    virtual void RespondToMembershipInvitation(bool) = 0;

};

/// The local user's request to join a club, which can be cancelled.
class ClubRequest
{
public:
    virtual ~ClubRequest();

    virtual Club *GetClub() const = 0;

    virtual void CancelMembershipRequest() = 0;

};

/// A club of the local user: name, description, join state, access type, owner and attributes, its
/// members and pending members; members are invited and removed, and the user can leave it.
class MyClub
{
public:
    virtual ~MyClub();

    virtual __int64 GetId() const = 0;

    virtual const char *GetName() const = 0;

    virtual void SetName(const char *) = 0;

    virtual const char *GetDescription() const = 0;

    virtual void SetDescription(const char *) = 0;

    virtual ClubState GetJoinState() const = 0;

    virtual void SetJoinState(ClubState) = 0;

    virtual ClubAccess GetAccessType() const = 0;

    virtual void SetAccessType(ClubAccess) = 0;

    virtual MyClubMember *GetOwner() const = 0;

    virtual void SetOwner(MyClubMember *) = 0;

    virtual const char *GetAttribute(const char *) const = 0;

    virtual void SetAttribute(const char *, const char *) = 0;

    virtual void Update() = 0;

    virtual MyClubMember *GetLocalMyClubMember() const = 0;

    virtual int GetMemberCount() const = 0;

    virtual MyClubMember *GetMemberByIndex(int) const = 0;

    virtual MyClubMember *GetMemberByUser(PlasmaUser *) const = 0;

    virtual MyClubMember *GetMemberByUser(__int64) const = 0;

    virtual int GetPendingMemberCount() const = 0;

    virtual PendingClubMember *GetPendingMemberByIndex(int) const = 0;

    virtual void InviteMember(PlasmaUser *) = 0;

    virtual void RemoveMember(MyClubMember *) = 0;

    virtual void LeaveClub() = 0;

};

} // namespace Fesl

#endif // FESL_CLUBMANAGER_CLUB_H
