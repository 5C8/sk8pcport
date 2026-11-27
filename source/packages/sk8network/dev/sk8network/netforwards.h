// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Small types and constants of the online layer shared by its headers: the invalid peer id, game
/// invites and the platform identity of a user.

#ifndef NETFORWARDS_H
#define NETFORWARDS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/ps3types.h"  // SceNpId (PlatformData)

namespace Sk8 {
namespace Net {

/// The peer id no online peer has (unset player slots, failed lookups).
const __int64 INVALID_PEERID = -1;

/// An invitation to an online game: the user it involves (id, name, local user index, XUID) and the
/// name of the invited user. Reset clears it.
class GameInvite
{
public:
    __int64 mUserId;
    char mUserName[32];
    int mUserIndex;
    unsigned __int64 mXUID;
    char mToUserName[32];

    // 0x82BE9AD8
    GameInvite()
        : mUserId(-1), mUserIndex(-1), mXUID(0)
    {
    }

    // 0x82C1D398
    void Reset()
    {
        mUserId = -1;
        mUserName[0] = '\0';
        mUserIndex = -1;
        mXUID = 0;
        mToUserName[0] = '\0';
    }
};

/// The platform identity of an online user: Xbox 360 XUID or PS3 NP id (sharing storage), whether
/// it is set, and the user id.
struct PlatformData
{
    union
    {
        unsigned __int64 xuid;
        SceNpId sceNpId;
    };
    bool isValid;
    __int64 userId;

    // 0x82C1D378
    PlatformData()
        : isValid(false), userId(-1)
    {
    }
};

} // namespace Net
} // namespace Sk8

#endif // NETFORWARDS_H
