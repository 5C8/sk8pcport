// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xbox 360 online helpers: XUIDs of users, the system UI (player review, friend request, gamer
/// card, messages, invites, marketplace, achievements), privileges, the pending game invite and the
/// title reboot.

#include "netutil.h"

#include "be/be_online.h"
#include "fe/systemhud.hpp"
#include "fesl/accountservice.h"
#include "fesl/transactor.h"
#include "main/modules/gamemodule.h"
#include "net/net.h"
#include "net/NetUtil.h"

#include <xbox.h>
#include <xtl.h>

namespace Sk8 {
namespace Net {

/// Timeout of the blocking XUID lookup, in milliseconds.
enum { kLookupTimeout = 10000 };

// (Each function body starts on its line of the original file (#line), so the prints report the
// binary's lines.)

/**
  \brief The user index of the system HUD (the signed-in player).
*/
// 0x82CC2470
int Xbox2_GetUserIndex()
#line 24
{
    return XenonSystemHudMonitor::GetUserIndex();
}

/**
  \brief The XUID of a Plasma user: from the user manager when it knows the user, else from a
         blocking account lookup.
  \param userId  The user.
  \return        The XUID, 0 when the lookup failed.
*/
// 0x82CC2488
unsigned __int64 GetXUIDByUserId(__int64 userId)
#line 48
{
    if (IsConnected() && Fesl::HubSingle::Instance()->GetPlasmaUserManager() != NULL && GetUserManager()->GetById(userId) != NULL)
        return GetUserManager()->GetById(userId)->GetXuid();

    Fesl::Transaction request;
    Fesl::Transaction response;
    __int64 userIds[] = { userId };
    GetAccountService()->LookupUserInfo(&request, userIds, 1, NULL, 0, NULL, 0);
    GetAccountService()->GetTransactor()->Block(&request, &response, kLookupTimeout);

    if (response.IsInError())
    {
#line 63
        XCORE_PRINT("Plasma", "ERROR: transaction error, can not find this User:%d\n", userId);
        return 0;
    }

    Fesl::AccountLookupUserInfoResult lookupResults(&response);
    if (static_cast<int>(lookupResults.GetUserInfoCount()) < 1)
    {
#line 72
        XCORE_PRINT("Plasma", "ERROR: User:%d not found\n", userId);
        return 0;
    }

    Fesl::AccountLookupUserInfo userInfo;
    lookupResults.GetUserInfoAtIndex(0, &userInfo);
    return *userInfo.GetXUID();
}

/**
  \brief Opens the player review UI.
*/
// 0x82CC27D0
bool ShowPlayerReview(unsigned __int64 playerXUID)
#line 87
{
    return XShowPlayerReviewUI(XenonSystemHudMonitor::GetUserIndex(), playerXUID) == ERROR_SUCCESS;
}

/**
  \brief Opens the friend request UI.
*/
// 0x82CC2820
bool ShowFriendsRequest(unsigned __int64 playerXUID)
#line 98
{
    XCORE_PRINT("Plasma", "ShowFriendsRequest XUID:%d\n", playerXUID);
    bool isSuccess = XShowFriendRequestUI(XenonSystemHudMonitor::GetUserIndex(), playerXUID) == ERROR_SUCCESS;
#line 104
    XCORE_PRINT("Plasma", "ShowFriendsRequest isSuccess:%d\n", isSuccess);
    return isSuccess;
}

/**
  \brief Opens the gamer card UI.
*/
// 0x82CC28F8
bool ShowGamerCard(unsigned __int64 playerXUID)
#line 111
{
    XCORE_PRINT("Plasma", "ShowGamerCard XUID:%d\n", playerXUID);
    return XShowGamerCardUI(XenonSystemHudMonitor::GetUserIndex(), playerXUID) == ERROR_SUCCESS;
}

/**
  \brief Opens the message compose UI for the players.
*/
// 0x82CC2990
bool ShowMessageCompose(unsigned __int64 *playerXUIDs, int numberOfPlayers)
#line 123
{
    return XShowMessageComposeUI(XenonSystemHudMonitor::GetUserIndex(), playerXUIDs, numberOfPlayers, NULL) == ERROR_SUCCESS;
}

/**
  \brief Opens the game invite UI for the players.
*/
// 0x82CC29F0
bool ShowGameInvite(unsigned __int64 *playerXUIDs, int numberOfPlayers)
#line 134
{
    return XShowGameInviteUI(XenonSystemHudMonitor::GetUserIndex(), playerXUIDs, numberOfPlayers, NULL) == ERROR_SUCCESS;
}

/**
  \brief Opens the marketplace content list (every category).
*/
// 0x82CC2A50
bool ShowMarketPlaceUI()
#line 145
{
    return XShowMarketplaceUI(XenonSystemHudMonitor::GetUserIndex(), XSHOWMARKETPLACEUI_ENTRYPOINT_CONTENTLIST, 0, 0xFFFFFFFF) == ERROR_SUCCESS;
}

/**
  \brief Opens the achievements UI.
*/
// 0x82CC2AA8
bool ShowAchievementsUI()
#line 156
{
    return XShowAchievementsUI(XenonSystemHudMonitor::GetUserIndex()) == ERROR_SUCCESS;
}

/**
  \brief Handles the pending game invite once the boot flow has completed.
*/
// 0x82CECBD8
void CheckPendingGameInvite()
#line 169
{
    if (gNetworkImpl->HasPendingGameInvite())
        gNetworkImpl->HandleGameInvite();
}

/**
  \brief Drops the pending game invite.
*/
// 0x82CC2AF0
void ClearPendingGameInvite()
#line 179
{
    gNetworkImpl->ClearPendingGameInvite();
}

/**
  \brief Whether a user is a guest (or not signed in).
*/
// 0x82CCFA28
bool IsUserGuest(int userIndex)
#line 184
{
    XUSER_SIGNIN_INFO signinInfo;
    if (XUserGetSigninInfo(eastl::max_alt(0, userIndex), 0, &signinInfo) == ERROR_SUCCESS)
        return (signinInfo.dwInfoFlags & XUSER_INFO_FLAG_GUEST) != 0;

    return true;
}

/**
  \brief Whether a user may play online (true when the privilege cannot be read).
*/
// 0x82CC2B28
bool CanUserPlayOnline(int userIndex)
#line 204
{
    if (userIndex >= 0)
    {
        BOOL result;
        DWORD error = XUserCheckPrivilege(userIndex, XPRIVILEGE_MULTIPLAYER_SESSIONS, &result);
        if (error == ERROR_SUCCESS)
            return result != FALSE;

#line 230
        XCORE_PRINT("Plasma", "ERROR: CanUserPlayOnline error:%d\n", error);
    }

    return true;
}

/**
  \brief Whether the signed-in users may see player created content (true when the privilege
         cannot be read; the friend flag is not used).
*/
// 0x82CC2BD8
bool CanUserViewPlayerCreatedContent(int index, bool isFriend)
#line 236
{
    BOOL result;
    DWORD error = XUserCheckPrivilege(XUSER_INDEX_ANY, XPRIVILEGE_USER_CREATED_CONTENT, &result);
    if (error == ERROR_SUCCESS)
        return result != FALSE;

#line 272
    XCORE_PRINT("Plasma", "ERROR: CanUserViewPlayerCreatedContent error:%d\n", error);
    return true;
}

/**
  \brief Whether the signed-in users may view gamer cards (true when the privilege cannot be
         read; the friend flag is not used).
*/
// 0x82CC2C80
bool CanUserViewGamercardForUser(int index, bool isFriend)
#line 278
{
    BOOL result;
    DWORD error = XUserCheckPrivilege(XUSER_INDEX_ANY, XPRIVILEGE_PROFILE_VIEWING, &result);
    if (error == ERROR_SUCCESS)
        return result != FALSE;

#line 314
    XCORE_PRINT("Plasma", "ERROR: CanUserViewGamercardForUser error:%d\n", error);
    return true;
}

/**
  \brief Whether the signed-in users may communicate (true when the privilege cannot be read; the
         friend flag is not used).
*/
// 0x82CC2D28
bool CanUserSendMsgToUser(int index, bool isFriend)
#line 320
{
    BOOL result;
    DWORD error = XUserCheckPrivilege(XUSER_INDEX_ANY, XPRIVILEGE_COMMUNICATIONS, &result);
    if (error == ERROR_SUCCESS)
        return result != FALSE;

    // (the message names CanUserViewGamercardForUser, as in the binary)
#line 356
    XCORE_PRINT("Plasma", "ERROR: CanUserViewGamercardForUser error:%d\n", error);
    return true;
}

/**
  \brief Whether a user may view a Plasma user's gamer card (always their own).
*/
// 0x82CC2DD0
bool CanUserViewGamercardForUser(int index, __int64 userId)
#line 363
{
    if (GetLocalPeerID() == userId)
        return true;

    return CanUserViewGamercardForUser(index, IsUserAFriend(userId));
}

/**
  \brief Whether a user may send messages to a Plasma user.
*/
// 0x82CC2E70
bool CanUserSendMsgToUser(int index, __int64 userId)
#line 375
{
    return CanUserSendMsgToUser(index, IsUserAFriend(userId));
}

/**
  \brief Whether a user may see a Plasma user's created content (always their own).
*/
// 0x82CC2EC0
bool CanUserViewPlayerCreatedContent(int index, __int64 userId)
#line 380
{
    if (GetLocalPeerID() == userId)
        return true;

    return CanUserViewPlayerCreatedContent(index, IsUserAFriend(userId));
}

/**
  \brief Whether a user may view the gamer card of an XUID (always their own, or when the user's
         XUID cannot be read).
*/
// 0x82CC2F60
bool CanUserViewGamercardForUser(int index, unsigned __int64 *playerXuid)
#line 392
{
    XUID xuid;
    if (XUserGetXUID(index, &xuid) != ERROR_SUCCESS || xuid == *playerXuid)
        return true;

    BOOL isFriend;
    XUserAreUsersFriends(index, playerXuid, 1, &isFriend, NULL);
    return CanUserViewGamercardForUser(index, isFriend != FALSE);
}

/**
  \brief Whether a user may send messages to an XUID.
*/
// 0x82CC3010
bool CanUserSendMsgToUser(int index, unsigned __int64 *playerXuid)
#line 417
{
    BOOL isFriend;
    XUserAreUsersFriends(index, playerXuid, 1, &isFriend, NULL);
    return CanUserSendMsgToUser(index, isFriend != FALSE);
}

/**
  \brief Whether a user may see the created content of an XUID (always their own, or when the
         user's XUID cannot be read).
*/
// 0x82CC3078
bool CanUserViewPlayerCreatedContent(int index, unsigned __int64 *playerXuid)
#line 426
{
    XUID xuid;
    if (XUserGetXUID(index, &xuid) != ERROR_SUCCESS || xuid == *playerXuid)
        return true;

    BOOL isFriend;
    XUserAreUsersFriends(index, playerXuid, 1, &isFriend, NULL);
    return CanUserViewPlayerCreatedContent(index, isFriend != FALSE);
}

/**
  \brief Whether the Ethernet link is up.
*/
// 0x82CC3128
bool IsNetworkCableConnected()
#line 452
{
    return (XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE) != 0;
}

/**
  \brief Whether the online back end holds a game invite for the signed-in user of its index.
*/
// 0x82CC3158
bool IsPendingGameInviteCachedByBE()
#line 457
{
    BE::OnlineBackEnd *online = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
    if (online->mGameInvite.mUserIndex != -1)
    {
        char userName[32];
        XUserGetName(online->mGameInvite.mUserIndex, userName, sizeof(userName));
        if (rw::core::stdc::StringCompare(userName, online->mGameInvite.mToUserName) == 0 && online->mGameInvite.mXUID != 0)
            return true;
    }

    return false;
}

/**
  \brief Reboots the title, with the pending game invite (the network's, else the back end's).
*/
// 0x82CC31E8
void RebootTitle()
#line 489
{
    BE::OnlineBackEnd *online = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));

    if (gNetworkImpl->GetGameInvite()->mUserIndex != -1)
        SK8App->RebootTitle(gNetworkImpl->GetGameInvite());
    else if (online->mGameInvite.mUserIndex != -1)
        SK8App->RebootTitle(&online->mGameInvite);
    else
        SK8App->RebootTitle(NULL);
}

} // namespace Net
} // namespace Sk8
