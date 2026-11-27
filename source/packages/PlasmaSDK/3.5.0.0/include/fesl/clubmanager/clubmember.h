// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ClubMember: a member of a Fesl club.

#ifndef FESL_CLUBMANAGER_CLUBMEMBER_H
#define FESL_CLUBMANAGER_CLUBMEMBER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/clubtypes.h"
#include "fesl/communicator/commuser.h"

namespace Fesl {

class Club;
class PlasmaUser;

/// Interface of a member of a Fesl club: the club, the user, the member's role and its attributes.
class ClubMember
{
public:
    virtual ~ClubMember();

    virtual Club *GetClub() const = 0;

    virtual PlasmaUser *GetUser() const = 0;

    virtual ClubMemberRole GetRole() const = 0;

    virtual const char *GetAttribute(const char *) const = 0;
};

} // namespace Fesl

namespace Fesl {

class PlasmaUser;

/// A member of one of the local user's clubs: a communicator user (game invites, messages,
/// presence) with a role and attributes in the club.
class MyClubMember : public CommGameInviteUser, public CommMessageUser, public CommPresenceUser
{
public:
    virtual ~MyClubMember();

    virtual MyClub *GetClub() const = 0;

    virtual PlasmaUser *GetUser() const = 0;

    virtual ClubMemberRole GetRole() const = 0;

    virtual void SetRole(ClubMemberRole) = 0;

    virtual const char *GetAttribute(const char *) const = 0;

    virtual void SetAttribute(const char *, const char *) = 0;

    virtual void Update() = 0;

};

/// Someone waiting to get into one of the local user's clubs (invited, invited pending approval, or
/// asking to join), let in or turned away with AllowEntry.
class PendingClubMember
{
public:
    enum ClubPendingType
    {
        CLUB_PENDING_NULL = 0,
        CLUB_PENDING_INVITE_NEEDS_APPROVAL = 1,
        CLUB_PENDING_INVITED = 2,
        CLUB_PENDING_REQUESTED_ENTRY = 3,
    };

    virtual ~PendingClubMember();

    virtual MyClub *GetClub() const = 0;

    virtual PlasmaUser *GetUser() const = 0;

    virtual PendingClubMember::ClubPendingType GetPendingType() const = 0;

    virtual void AllowEntry(bool) = 0;

};

} // namespace Fesl

#endif // FESL_CLUBMANAGER_CLUBMEMBER_H
