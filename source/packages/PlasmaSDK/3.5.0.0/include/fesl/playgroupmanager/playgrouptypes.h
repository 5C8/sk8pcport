// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Types of the Fesl play group manager: create flags, join modes and flags, denial and remove reasons.

#ifndef FESL_PLAYGROUPMANAGER_PLAYGROUPTYPES_H
#define FESL_PLAYGROUPMANAGER_PLAYGROUPTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Bit flags of a play group creation: no voice chat, no Xbox 360 Guide (party) integration.
enum PlayGroupCreateFlags
{
    PLAYGROUP_CREATE_DISABLE_VOIP = 1,
    PLAYGROUP_CREATE_DISABLE_XB360_GUIDE = 2,
};

/// Why a request to join a play group was denied (values from FIRST_USER_REASON on are the title's own).
enum PlayGroupDenyReason
{
    PLAYGROUP_ENTRY_FAILURE_FULL = 0,
    PLAYGROUP_ENTRY_FAILURE_RESERVED = 1,
    PLAYGROUP_ENTRY_FAILURE_CLOSED = 2,
    PLAYGROUP_ENTRY_FAILURE_TIMEOUT = 3,
    PLAYGROUP_ENTRY_FAILURE_WAIT = 4,
    PLAYGROUP_ENTRY_FAILURE_FIRST_USER_REASON = 5,
};

/// How a play group admits joining players.
enum PlayGroupJoinMode
{
    PLAYGROUP_JOIN_MODE_INVITE_ONLY = 1024,
    PLAYGROUP_JOIN_MODE_CLOSED = 0,
    PLAYGROUP_JOIN_MODE_OPEN = 1,
    PLAYGROUP_JOIN_MODE_WAIT = 2,
    PLAYGROUP_JOIN_MODE_AUTO = 3,
    PLAYGROUP_JOIN_MODE_CUSTOM = 4,
};

/// Bit flags naming who may join a play group in the restricted join modes.
enum PlayGroupJoinModeFlags
{
    PLAYGROUP_JOIN_FLAG_FRIENDS = 1,
    PLAYGROUP_JOIN_FLAG_RECENT_PLAYERS = 2,
    PLAYGROUP_JOIN_FLAG_CLUB = 4,
    PLAYGROUP_JOIN_FLAG_EXTENDED_FRIENDS = 8,
    PLAYGROUP_JOIN_FLAG_EXTENDED_RECENT_PLAYERS = 16,
    PLAYGROUP_JOIN_FLAG_EXTENDED_CLUB = 32,
};

/// Why a member left a play group (values from FIRST_USER_REASON on are the title's own).
enum PlayGroupRemoveReason
{
    PLAYGROUP_REMOVE_DISCONNECTED = 0,
    PLAYGROUP_REMOVE_KICKED = 1,
    PLAYGROUP_REMOVE_FIRST_USER_REASON = 2,
};

} // namespace Fesl

#endif // FESL_PLAYGROUPMANAGER_PLAYGROUPTYPES_H
