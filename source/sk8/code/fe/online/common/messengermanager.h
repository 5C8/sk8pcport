// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MessengerManagerBase, the online messenger: friend, skater, observer and recent player lists, their menus and messages.

#ifndef FE_ONLINE_COMMON_MESSENGERMANAGER_H
#define FE_ONLINE_COMMON_MESSENGERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "messengergroup.h"

namespace Sk8 {
namespace Net {

struct NetUserData;
class OutputEvent_FriendList;
class OutputEvent_PlayersSkatingWith;

} // namespace Net

namespace FE {

/// The online messenger behind the messenger screen: keeps the groups of skaters, observers, online, offline and
/// recently played friends from the network events, flattens them into mMasterList for the list and builds
/// each entry's menu (join, kick, watch, invite, mute, gamer tag, profile).
class MessengerManagerBase
{
protected:
    eastl::vector<sMenuItem,eastl::allocator> mMenu;
    static const char *gMenuItems[12];
    eastl::vector<sHeaderInfo *,eastl::allocator> mHeaders;
    eastl::vector<sMessengerItem,eastl::allocator> mMasterList;
    MessengerGroup mSkaters;
    MessengerGroup mObservers;
    MessengerGroup mOnlineFriends;
    MessengerGroup mOfflineFriends;
    MessengerGroup mRecentlyPlayed;
private:
    MessengerGroup mAllFriends;
    bool mMessengerOpen;
    bool mIsListInitialized;
    bool mMenuOpen;
    bool mIsWatchable;
    static __int64 mCachedPeerId;

public:
    MessengerManagerBase();

    virtual ~MessengerManagerBase();

    unsigned int GetNumListEntries() const
    {
        return mMasterList.size();
    }

    const sMessengerItem GetMessengerItem(unsigned int index);

    void ToggleExpand(int groupIndex);

    void Initialize();

    void SetMessengerOpen();

    void SetMessengerClosed()
    {
        mMessengerOpen = false;
    }

    const eastl::vector<sMenuItem,eastl::allocator> &GetMenuItems(int listIndex);

    void HandleMenuButtons(int listIndex, int menuIndex);

    void UpdateRecentPlayers(Sk8::Net::NetUserData *userList, int numEntries);

    void CloseMessenger();

    void RequestRefreshWatchable(int listIndex);

    void SetWatchable();

    void HandleFriendListEvent(const Sk8::Net::OutputEvent_FriendList &myFriendListEvent);

    void HandleFriendAddedEvent(const Sk8::Net::NetUserData &data);

    void HandleFriendRemovedEvent(const Sk8::Net::NetUserData &data);

    void HandlePresenceUpdatedEvent(const Sk8::Net::NetUserData &data);

    void HandlePlayersSkatingWithEvent(const Sk8::Net::OutputEvent_PlayersSkatingWith &skatersListEvent);

    void HandlePlayerJoinEvent(const Sk8::Net::NetUserData &data);

    void HandlePlayerLeaveEvent(const Sk8::Net::NetUserData &data);

    void HandleGameInviteReceived(const __int64 userId, const char *userName, bool showChyron);

    void HandleDisconnectedEvent();

    void UpdateOnlineProgression(__int64 peerId, Sk8::Net::ProgressionType progType, Sk8::Net::ProgressionLevel progLevel);

    virtual void ClearMessengerLists();

    virtual void DeleteCurrentMessage()
    {
    }

    void UpdateMasterList();

    bool GetMenuOpenState() const
    {
        return mMenuOpen;
    }

    void SetMenuOpenState(bool menuOpen)
    {
        mMenuOpen = menuOpen;
    }

    int GetNumOnlineFriends();

    virtual int GetNumMessages();

    virtual sMessageInfo GetCurrentMessage()
    {
        return sMessageInfo();
    }

protected:
    void UpdateAS();

    void CloseMenu();

    virtual void JoinConfirm(const char *name);

private:
    void KickConfirm(const char *name);

    void WatchConfirm(const char *name);

    static void KickConfirmCallback(int screenId, int buttonIndex, void *pObject);

    static void JoinConfirmCallback(int screenId, int buttonIndex, void *pObject);

    static void WatchConfirmCallback(int screenId, int buttonIndex, void *pObject);

    virtual void ReadMessage(int messageIndex);

    virtual void DeleteMessage(int messageIndex);

    virtual void ToggleMute(__int64 peerID);

    eMessengerGameType GetCurrentGameType();

    void AddSkater(sBuddyInfo mySkater);

    void AddObserver(sBuddyInfo mySkater);

    void HandleOnlineStatus(char *presenceString, unsigned int charCount, const Sk8::Net::NetUserData &data);

    void AddInviteToGameMenuItem();

    virtual void SendFriendRequest(Sk8::Net::PlatformData platData);

    virtual void SendGameInvite(Sk8::Net::PlatformData *platData, const char *userName);

    virtual void SendTextMessage(Sk8::Net::PlatformData *platData);

    virtual void ViewGamerTag(Sk8::Net::PlatformData platData);

    virtual void ViewProfile(__int64 userId, const char *userName);

    virtual void UpdateMasterList_Messages();

    virtual void UpdateMasterList_Skaters();

    virtual void UpdateMasterList_Observers();

    virtual void UpdateMasterList_OnlineFriends();

    virtual void UpdateMasterList_OfflineFriends();

    virtual void UpdateMasterList_RecentPlayers();

    virtual void GetMenuItems_Messages(int listIndex);

    virtual void GetMenuItems_Skaters(int listIndex);

    virtual void GetMenuItems_Observers(int listIndex);

    virtual void GetMenuItems_OnlineFriends(int listIndex);

    virtual void GetMenuItems_OfflineFriends(int listIndex);

    virtual void GetMenuItems_RecentPlayers(int listIndex);

    virtual void ShowMenuItem_GamerTag();

    virtual void ShowMenuItem_Mute();

    virtual void ToggleExpand_Messages();
};

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_COMMON_MESSENGERMANAGER_H
