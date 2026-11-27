// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net Xbox 360 helpers: user index and XUID lookup, Xbox Live UI (gamer card, friends, invites,
/// marketplace, achievements), per-user privilege checks and the pending game invite.

#ifndef NET_XBOX2_NETUTIL_H
#define NET_XBOX2_NETUTIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "net/netranking.h"
namespace Sk8 {
namespace Net {

int Xbox2_GetUserIndex();

unsigned __int64 GetXUIDByUserId(__int64 userId);

bool ShowPlayerReview(unsigned __int64 playerXUID);

bool ShowFriendsRequest(unsigned __int64 playerXUID);

bool ShowGamerCard(unsigned __int64 playerXUID);

bool ShowMessageCompose(unsigned __int64 *playerXUIDs, int numberOfPlayers);

bool ShowGameInvite(unsigned __int64 *playerXUIDs, int numberOfPlayers);

bool ShowMarketPlaceUI();

bool ShowAchievementsUI();

void CheckPendingGameInvite();

void ClearPendingGameInvite();

bool IsUserGuest(int userIndex);

bool CanUserPlayOnline(int userIndex);

bool CanUserViewPlayerCreatedContent(int index, bool isFriend);

bool CanUserViewGamercardForUser(int index, bool isFriend);

bool CanUserSendMsgToUser(int index, bool isFriend);

bool CanUserViewGamercardForUser(int index, __int64);

bool CanUserSendMsgToUser(int index, __int64 userId);

bool CanUserViewPlayerCreatedContent(int index, __int64);

bool CanUserViewGamercardForUser(int index, unsigned __int64 *playerXuid);

bool CanUserSendMsgToUser(int index, unsigned __int64 *playerXuid);

bool CanUserViewPlayerCreatedContent(int index, unsigned __int64 *playerXuid);

bool IsNetworkCableConnected();

bool IsPendingGameInviteCachedByBE();

void RebootTitle();

} // namespace Net
} // namespace Sk8

#endif // NET_XBOX2_NETUTIL_H
