// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Types of the Fesl club manager: club access and state, member roles and membership states.

#ifndef FESL_CLUBTYPES_H
#define FESL_CLUBTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Who may join a club: anyone (public) or only invited and approved players (private).
enum ClubAccess
{
    CLUB_ACCESS_NULL = 0,
    CLUB_ACCESS_PUBLIC = 1,
    CLUB_ACCESS_PRIVATE = 2,
};

/// Role of a member in a club.
enum ClubMemberRole
{
    CLUB_ROLE_NULL = 0,
    CLUB_ROLE_MEMBER = 1,
    CLUB_ROLE_DIRECTOR = 2,
    CLUB_ROLE_OWNER = 3,
};

/// Membership state of a club member (active, join requested, pending, approved, blocked).
enum ClubMemberState
{
    CLUB_MEMBER_STATE_NULL = 0,
    CLUB_MEMBER_STATE_ACTIVE = 1,
    CLUB_MEMBER_STATE_REQUESTED = 2,
    CLUB_MEMBER_STATE_PENDING = 3,
    CLUB_MEMBER_STATE_APPROVED = 4,
    CLUB_MEMBER_STATE_BLOCKED = 5,
};

/// Whether a club is open or closed.
enum ClubState
{
    CLUB_STATE_NULL = 0,
    CLUB_STATE_OPEN = 1,
    CLUB_STATE_CLOSED = 2,
};

// Club service limits (Skate 1 PDB S_CONSTANTs; their header is not known, placed with the club types).
const int CLUB_KEY_MAX = 64;
const int CLUB_NAME_MAX = 64;
const int CLUB_VALUE_MAX = 255;
const int CLUB_DATE_MAX = 32;
const int CLUB_ID_MAX = 16;
const int CLUB_DESCRIPTION_MAX = 255;
const int CLUB_KIND = 'club';                   // Transaction kind of the club service.
const unsigned int CLUB_MAX_TXN_NAME_LEN = 32;  // Size of a "TXN" name buffer.

} // namespace Fesl

#endif // FESL_CLUBTYPES_H
