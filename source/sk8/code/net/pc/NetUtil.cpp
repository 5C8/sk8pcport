// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PC online helpers (twin of net/xbox2/NetUtil.cpp; declared by net/xbox2/netutil.h, which the game includes on every
/// platform). The PC has one local, always signed-in user (port/platform/xonline.cpp) and no Xbox Guide:
///   * the Guide UIs (player review, friend request, gamer card, message compose, game invite, marketplace,
///     achievements) are not available and report failure;
///   * the privilege checks ask the XUser layer, which grants every privilege to the local user (on the console
///     they only restrict LIVE accounts);
///   * the network cable is the XNet layer's link status (no link unless SK8_NETWORK=1);
///   * XUIDs, pending game invites and the title reboot are the platform-neutral code of the Xbox version.

#include "net/xbox2/netutil.h"

#include "be/be_online.h"
#include "fe/systemhud.hpp"
#include "fesl/accountservice.h"
#include "fesl/transactor.h"
#include "main/modules/gamemodule.h"
#include "net/net.h"
#include "net/NetUtil.h"

#include <xtl.h>

namespace Sk8 {
namespace Net {

/// Timeout of the blocking XUID lookup, in milliseconds.
enum { kLookupTimeout = 10000 };

/**
  \brief The user index of the system HUD (the signed-in player).
*/
int Xbox2_GetUserIndex()
{
    return XenonSystemHudMonitor::GetUserIndex();
}

/**
  \brief The XUID of a Plasma user: from the user manager when it knows the user, else from a
         blocking account lookup.
  \param userId  The user.
  \return        The XUID, 0 when the lookup failed.
*/
unsigned __int64 GetXUIDByUserId(__int64 userId)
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
        XCORE_PRINT("Plasma", "ERROR: transaction error, can not find this User:%d\n", userId);
        return 0;
    }

    Fesl::AccountLookupUserInfoResult lookupResults(&response);
    if (static_cast<int>(lookupResults.GetUserInfoCount()) < 1)
    {
        XCORE_PRINT("Plasma", "ERROR: User:%d not found\n", userId);
        return 0;
    }

    Fesl::AccountLookupUserInfo userInfo;
    lookupResults.GetUserInfoAtIndex(0, &userInfo);
    return *userInfo.GetXUID();
}

// The Xbox Guide UIs: not available on PC.

bool ShowPlayerReview(unsigned __int64 playerXUID)
{
    XCORE_PRINT("Plasma", "ShowPlayerReview: no Guide on PC\n");
    return false;
}

bool ShowFriendsRequest(unsigned __int64 playerXUID)
{
    XCORE_PRINT("Plasma", "ShowFriendsRequest: no Guide on PC\n");
    return false;
}

bool ShowGamerCard(unsigned __int64 playerXUID)
{
    XCORE_PRINT("Plasma", "ShowGamerCard: no Guide on PC\n");
    return false;
}

bool ShowMessageCompose(unsigned __int64 *playerXUIDs, int numberOfPlayers)
{
    XCORE_PRINT("Plasma", "ShowMessageCompose: no Guide on PC\n");
    return false;
}

bool ShowGameInvite(unsigned __int64 *playerXUIDs, int numberOfPlayers)
{
    XCORE_PRINT("Plasma", "ShowGameInvite: no Guide on PC\n");
    return false;
}

bool ShowMarketPlaceUI()
{
    XCORE_PRINT("Plasma", "ShowMarketPlaceUI: no marketplace on PC\n");
    return false;
}

bool ShowAchievementsUI()
{
    XCORE_PRINT("Plasma", "ShowAchievementsUI: no Guide on PC\n");
    return false;
}

/**
  \brief Handles the pending game invite once the boot flow has completed.
*/
void CheckPendingGameInvite()
{
    if (gNetworkImpl->HasPendingGameInvite())
        gNetworkImpl->HandleGameInvite();
}

/**
  \brief Drops the pending game invite.
*/
void ClearPendingGameInvite()
{
    gNetworkImpl->ClearPendingGameInvite();
}

/**
  \brief Whether a user is a guest (or not signed in).
*/
bool IsUserGuest(int userIndex)
{
    XUSER_SIGNIN_INFO signinInfo;
    if (XUserGetSigninInfo(eastl::max_alt(0, userIndex), 0, &signinInfo) == ERROR_SUCCESS)
        return (signinInfo.dwInfoFlags & XUSER_INFO_FLAG_GUEST) != 0;

    return true;
}

/**
  \brief Whether a user may play online (true when the privilege cannot be read).
*/
bool CanUserPlayOnline(int userIndex)
{
    if (userIndex >= 0)
    {
        BOOL result;
        DWORD error = XUserCheckPrivilege(userIndex, XPRIVILEGE_MULTIPLAYER_SESSIONS, &result);
        if (error == ERROR_SUCCESS)
            return result != FALSE;

        XCORE_PRINT("Plasma", "ERROR: CanUserPlayOnline error:%d\n", error);
    }

    return true;
}

/**
  \brief Whether the signed-in users may see player created content (the friend flag is not used).
*/
bool CanUserViewPlayerCreatedContent(int index, bool isFriend)
{
    BOOL result;
    DWORD error = XUserCheckPrivilege(XUSER_INDEX_ANY, XPRIVILEGE_USER_CREATED_CONTENT, &result);
    if (error == ERROR_SUCCESS)
        return result != FALSE;

    XCORE_PRINT("Plasma", "ERROR: CanUserViewPlayerCreatedContent error:%d\n", error);
    return true;
}

/**
  \brief Whether the signed-in users may view gamer cards (the friend flag is not used).
*/
bool CanUserViewGamercardForUser(int index, bool isFriend)
{
    BOOL result;
    DWORD error = XUserCheckPrivilege(XUSER_INDEX_ANY, XPRIVILEGE_PROFILE_VIEWING, &result);
    if (error == ERROR_SUCCESS)
        return result != FALSE;

    XCORE_PRINT("Plasma", "ERROR: CanUserViewGamercardForUser error:%d\n", error);
    return true;
}

/**
  \brief Whether the signed-in users may communicate (the friend flag is not used).
*/
bool CanUserSendMsgToUser(int index, bool isFriend)
{
    BOOL result;
    DWORD error = XUserCheckPrivilege(XUSER_INDEX_ANY, XPRIVILEGE_COMMUNICATIONS, &result);
    if (error == ERROR_SUCCESS)
        return result != FALSE;

    XCORE_PRINT("Plasma", "ERROR: CanUserSendMsgToUser error:%d\n", error);
    return true;
}

bool CanUserViewGamercardForUser(int index, __int64 userId)
{
    if (GetLocalPeerID() == userId)
        return true;

    return CanUserViewGamercardForUser(index, IsUserAFriend(userId));
}

bool CanUserSendMsgToUser(int index, __int64 userId)
{
    return CanUserSendMsgToUser(index, IsUserAFriend(userId));
}

bool CanUserViewPlayerCreatedContent(int index, __int64 userId)
{
    if (GetLocalPeerID() == userId)
        return true;

    return CanUserViewPlayerCreatedContent(index, IsUserAFriend(userId));
}

// The XUID forms: there are no Xbox LIVE friends on PC (XUserAreUsersFriends answers FALSE).

bool CanUserViewGamercardForUser(int index, unsigned __int64 *playerXuid)
{
    XUID xuid;
    if (XUserGetXUID(index, &xuid) != ERROR_SUCCESS || xuid == *playerXuid)
        return true;

    return CanUserViewGamercardForUser(index, false);
}

bool CanUserSendMsgToUser(int index, unsigned __int64 *playerXuid)
{
    return CanUserSendMsgToUser(index, false);
}

bool CanUserViewPlayerCreatedContent(int index, unsigned __int64 *playerXuid)
{
    XUID xuid;
    if (XUserGetXUID(index, &xuid) != ERROR_SUCCESS || xuid == *playerXuid)
        return true;

    return CanUserViewPlayerCreatedContent(index, false);
}

/**
  \brief Whether the network link is up (the XNet layer: off unless the PC build reports a network).
*/
bool IsNetworkCableConnected()
{
    return (XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE) != 0;
}

/**
  \brief Whether the online back end holds a game invite for the signed-in user of its index.
*/
bool IsPendingGameInviteCachedByBE()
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
void RebootTitle()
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
