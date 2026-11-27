// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xbox 360 types of Fesl: award grant contexts and the Xbox LIVE session operations and states.

#ifndef FESL_XBOXTYPES_H
#define FESL_XBOXTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Context of an Xbox 360 grant (one award or a bulk grant; owner connected to EA or not).
enum Xb360GrantContext
{
    SINGLE_GRANT_OWNER_NOT_CONNECTED_TO_EA = 0,
    SINGLE_GRANT_OWNER_CONNECTED_TO_EA = 1,
    BULK_GRANT_OWNER_NOT_CONNECTED_TO_EA = 2,
    BULK_GRANT_OWNER_CONNECTED_TO_EA = 3,
};

/// Xbox LIVE session operation a set of session parameters is for.
enum Xb360SessionParameterType
{
    XB360_CREATE_SESSION = 0,
    XB360_JOIN_SESSION = 1,
    XB360_START_SESSION = 2,
    XB360_ADD_PLAYER = 3,
    XB360_REMOVE_PLAYER = 4,
    XB360_MODIFY_SESSION = 5,
    XB360_END_SESSION = 6,
    XB360_ARBITRATION_REGISTER = 7,
};

/// State of an Xbox LIVE session: idle, waiting for an asynchronous session operation, or failed.
enum Xb360SessionState
{
    XB360_SESSION_STATE_NONE = 0,
    XB360_SESSION_STATE_IDLE = 1,
    XB360_SESSION_STATE_CREATE_WAIT = 2,
    XB360_SESSION_STATE_CREATE_JOIN_WAIT = 3,
    XB360_SESSION_STATE_JOIN_SEARCH_WAIT = 4,
    XB360_SESSION_STATE_JOIN_CREATE_WAIT = 5,
    XB360_SESSION_STATE_JOIN_JOIN_WAIT = 6,
    XB360_SESSION_STATE_ADD_WAIT = 7,
    XB360_SESSION_STATE_REMOVE_WAIT = 8,
    XB360_SESSION_STATE_START_WAIT = 9,
    XB360_SESSION_STATE_END_WAIT = 10,
    XB360_SESSION_STATE_MODIFY_WAIT = 11,
    XB360_SESSION_STATE_ARBITRATION_REGISTER_WAIT = 12,
    XB360_SESSION_STATE_FAIL = 13,
};

} // namespace Fesl

#endif // FESL_XBOXTYPES_H
