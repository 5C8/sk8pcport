// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Types of the Fesl communicator (friends and messaging): PlasmaUser sources and pending request states.

#ifndef FESL_COMMUNICATOR_COMMUNICATORTYPES_H
#define FESL_COMMUNICATOR_COMMUNICATORTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Whether a communicator (friends/messaging) request is still pending.
enum CommPendingStatus
{
    COMMUNICATOR_NOT_PENDING = 0,
    COMMUNICATOR_PENDING_SENT = 1,
    COMMUNICATOR_PENDING_RECEIVED = 2,
};

/// Where a PlasmaUser object came from (local user, friends/blocked/recent players, search, club members...).
enum PlasmaUserSource
{
    PLASMA_USER_SOURCE_LOCAL = 0,
    PLASMA_USER_SOURCE_COMM_FRIENDS = 1,
    PLASMA_USER_SOURCE_COMM_BLOCKS = 2,
    PLASMA_USER_SOURCE_COMM_RECENT_PLAYERS = 3,
    PLASMA_USER_SOURCE_FOUND_USERS = 4,
    PLASMA_USER_SOURCE_MY_CLUB_MEMBERS = 5,
    PLASMA_USER_SOURCE_MY_CLUB_PENDING_MEMBERS = 6,
    PLASMA_USER_SOURCE_OTHER_CLUB_MEMBERS = 7,
    PLASMA_USER_SOURCE_GAME_MANAGER_PLAYER = 8,
    PLASMA_USER_SOURCE_PLAYGROUP_MEMBER = 9,
    PLASMA_USER_SOURCE_LOOKUP = 10,
    PLASMA_USER_SOURCE_ASSOCIATION_LIST = 11,
    PLASMA_USER_SOURCE_LOCAL_MASTER = 12,
    PLASMA_USER_SOURCE_MAX = 13,
};

} // namespace Fesl

#endif // FESL_COMMUNICATOR_COMMUNICATORTYPES_H
