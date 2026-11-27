// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MessengerManagerBase: the online messenger's lists (skaters, observers, online/offline/recent
/// friends) built from network events, its per-entry menus and the kick/join/watch confirmations.

#include "messengermanager.h"

#include "netattributes.h"
#include "netchallenge.h"
#include "be/be_game.h"
#include "be/be_profile.h"
#include "fe/fe.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "net/net.h"
#include "net/NetUtil.h"

#include <string.h>

namespace Sk8 {
namespace FE {

typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;
typedef SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> > TheNetwork;

const char *MessengerManagerBase::gMenuItems[12] = {
    "ID_MESSENGER_MENU_SEND_MESSAGE",
    "ID_MESSENGER_MENU_VIEW_PROFILE",
    "ID_MESSENGER_MENU_FRIEND_INVITE",
    "ID_MESSENGER_MENU_MUTE_TOGGLE",
    "ID_MESSENGER_MENU_GAMER_CARD",
    "ID_MESSENGER_MENU_INVITE_FREESKATE",
    "ID_MESSENGER_MENU_INVITE_CHALLENGE",
    "ID_MESSENGER_MENU_KICK",
    "ID_MESSENGER_MENU_JOIN",
    "ID_MESSENGER_MENU_WATCH",
    "ID_MESSENGER_MENU_READ",
    "ID_MESSENGER_MENU_DELETE"
};
__int64 MessengerManagerBase::mCachedPeerId;

// 0x83818908
/**
  \brief Stores a race or trick progression level.
*/


void sBuddyInfo::UpdateProgression(Sk8::Net::ProgressionType type, Sk8::Net::ProgressionLevel level)
{
    switch (type)
    {
    case Sk8::Net::PT_Race:
        raceLevel = level;
        break;
    case Sk8::Net::PT_Trick:
        trickLevel = level;
        break;
    default:
        XCORE_ASSERT_MSG(false, "Invalid progression type\n");
    }
}

// 0x838189A8
/**
  \brief Sets up the groups (sizes, the skaters group expanded) with the messenger closed.
*/

MessengerManagerBase::MessengerManagerBase()
{
    mIsListInitialized = false;
    mMessengerOpen = false;

    mSkaters.Init(eSKATERS, MAX_MESSENGER_SKATERS, true);
    mObservers.Init(eOBSERVERS, MAX_MESSENGER_OBSERVERS, false);
    mOnlineFriends.Init(eONLINE_FRIENDS, MAX_MESSENGER_FRIENDS, false);
    mOfflineFriends.Init(eOFFLINE_FRIENDS, MAX_MESSENGER_FRIENDS, false);
    mRecentlyPlayed.Init(eRECENTLY_PLAYED, MAX_MESSENGER_RECENTLY_PLAYED, false);
    mAllFriends.Init(eALL_FRIENDS, MAX_MESSENGER_FRIENDS, false);

    mMenu.reserve(MAX_MENU_ITEMS);
}

// 0x83818B40




MessengerManagerBase::~MessengerManagerBase()
{
}

// 0x83818BE0
/**
  \brief Builds the list shown.
*/


void MessengerManagerBase::Initialize()
{

    UpdateMasterList();

}

// 0x83818C08
#line 107
void MessengerManagerBase::SetMessengerOpen()
{
    mMessengerOpen = true;
}

// 0x83818C20
/**
  \brief A copy of one entry of the list shown.
*/
#line 113
const sMessengerItem MessengerManagerBase::GetMessengerItem(unsigned int index)
{
    XCORE_ASSERT_MSG(index < mMasterList.size(), "MessengerManagerBase::GetMessengerItem index out of range");
    return mMasterList[index];
}

// 0x83818CB0
/**
  \brief Rebuilds the list shown: frees the group headers, then each group adds its header and (expanded) its
         entries.
*/
#line 119
void MessengerManagerBase::UpdateMasterList()
{

    mMasterList.clear();

    eastl::for_each(mHeaders.begin(), mHeaders.end(), xcore::DeleteItem());
    mHeaders.clear();




    UpdateMasterList_Messages();
    UpdateMasterList_Skaters();
    UpdateMasterList_Observers();
    UpdateMasterList_OnlineFriends();
    UpdateMasterList_OfflineFriends();
    UpdateMasterList_RecentPlayers();
}

// 0x83818DD0
#line 138
void MessengerManagerBase::UpdateMasterList_Messages()
{
    XCORE_PRINT("FE", "[Messenger] UpdateMasterList_Messages() not implemented\n");
}

// 0x83818E28
/**
  \brief Adds the skaters group: its header (name and count) and, when expanded, its entries.
*/
#line 143
void MessengerManagerBase::UpdateMasterList_Skaters()
{

    char headerNumber[MAX_MESSENGER_NAME_LENGTH];
    headerNumber[0] = '\0';
    unsigned int loc_id = 0;


    loc_id = 0x1B0EF388; // localized "(%d)" count text, string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(headerNumber, loc_id, mSkaters.GetNumEntries());
    }

    sHeaderInfo *groupheader = new (kMemCategory_FE, "sHeaderInfo", 0) sHeaderInfo(eSKATERS, "ID_MESSENGER_GROUP_NAME_SKATERS", headerNumber);
    mHeaders.push_back(groupheader);

    sMessengerItem item(mHeaders.back(), eMESSENGER_GROUP);
    mMasterList.push_back(item);

    if (mSkaters.IsExpanded())
    {
        int numBuddies = mSkaters.GetNumEntries();
        for (int i = 0; i < numBuddies; ++i)
        {
            item = sMessengerItem(mSkaters.GetBuddyPointer(i), eMESSENGER_PROFILE);
            mMasterList.push_back(item);
        }
    }
}

// 0x83818FB8
/**
  \brief Adds the observers group: its header (name and count) and, when expanded, its entries.
*/
#line 174
void MessengerManagerBase::UpdateMasterList_Observers()
{

    char headerNumber[MAX_MESSENGER_NAME_LENGTH];
    headerNumber[0] = '\0';
    unsigned int loc_id = 0;


    loc_id = 0;
    loc_id = 0x1B0EF388; // localized "(%d)" count text, string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(headerNumber, loc_id, mObservers.GetNumEntries());
    }
    sHeaderInfo *groupheader = new (kMemCategory_FE, "sHeaderInfo", 0) sHeaderInfo(eOBSERVERS, "ID_MESSENGER_GROUP_NAME_OBSERVERS", headerNumber);
    mHeaders.push_back(groupheader);

    sMessengerItem item(mHeaders.back(), eMESSENGER_GROUP);
    mMasterList.push_back(item);

    if (mObservers.IsExpanded())
    {
        int numBuddies = mObservers.GetNumEntries();
        for (int i = 0; i < numBuddies; ++i)
        {
            item = sMessengerItem(mObservers.GetBuddyPointer(i), eMESSENGER_PROFILE);
            mMasterList.push_back(item);
        }
    }

}

// 0x83819150
/**
  \brief Adds the online friends group: its header (name and count) and, when expanded, its entries.
*/
#line 206
void MessengerManagerBase::UpdateMasterList_OnlineFriends()
{

    char headerNumber[MAX_MESSENGER_NAME_LENGTH];
    headerNumber[0] = '\0';
    unsigned int loc_id = 0;


    loc_id = 0;
    loc_id = 0x1B0EF388; // localized "(%d)" count text, string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(headerNumber, loc_id, mOnlineFriends.GetNumEntries());
    }
    sHeaderInfo *groupheader = new (kMemCategory_FE, "sHeaderInfo", 0) sHeaderInfo(eONLINE_FRIENDS, "ID_MESSENGER_GROUP_NAME_ONLINE_FRIENDS", headerNumber);
    mHeaders.push_back(groupheader);

    sMessengerItem item(mHeaders.back(), eMESSENGER_GROUP);
    mMasterList.push_back(item);

    if (mOnlineFriends.IsExpanded())
    {
        int numBuddies = mOnlineFriends.GetNumEntries();
        for (int i = 0; i < numBuddies; ++i)
        {
            item = sMessengerItem(mOnlineFriends.GetBuddyPointer(i), eMESSENGER_PROFILE);
            mMasterList.push_back(item);
        }
    }

}

// 0x838192E8
/**
  \brief Adds the offline friends group: its header (name and count) and, when expanded, its entries.
*/
#line 238
void MessengerManagerBase::UpdateMasterList_OfflineFriends()
{

    char headerNumber[MAX_MESSENGER_NAME_LENGTH];
    headerNumber[0] = '\0';
    unsigned int loc_id = 0;


    loc_id = 0;
    loc_id = 0x1B0EF388; // localized "(%d)" count text, string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(headerNumber, loc_id, mOfflineFriends.GetNumEntries());
    }
    sHeaderInfo *groupheader = new (kMemCategory_FE, "sHeaderInfo", 0) sHeaderInfo(eOFFLINE_FRIENDS, "ID_MESSENGER_GROUP_NAME_OFFLINE_FRIENDS", headerNumber);
    mHeaders.push_back(groupheader);

    sMessengerItem item(mHeaders.back(), eMESSENGER_GROUP);
    mMasterList.push_back(item);

    if (mOfflineFriends.IsExpanded())
    {
        int numBuddies = mOfflineFriends.GetNumEntries();
        for (int i = 0; i < numBuddies; ++i)
        {
            item = sMessengerItem(mOfflineFriends.GetBuddyPointer(i), eMESSENGER_PROFILE);
            mMasterList.push_back(item);
        }
    }


}

// 0x83819480
/**
  \brief Adds the recently played group: its header (name and count) and, when expanded, its entries; players
         who are skating with us, observing or friends are left out.
*/
#line 271
void MessengerManagerBase::UpdateMasterList_RecentPlayers()
{

    int numBuddies = 0;
    int totalNumBuddies = mRecentlyPlayed.GetNumEntries();
    for (int i = 0; i < totalNumBuddies; ++i)
    {
        __int64 userId = mRecentlyPlayed.GetBuddyPointer(i)->userId;
        if (!mSkaters.IsBuddyInGroup(userId) && !mAllFriends.IsBuddyInGroup(userId) && !mObservers.IsBuddyInGroup(userId))
        {
            numBuddies++;
        }
    }
    XCORE_PRINT("FE", "UpdateMasterList_RecentPlayers: totalRecentPlayers %d, recentPlayrs:%d \n", totalNumBuddies, numBuddies);


    char headerNumber[MAX_MESSENGER_NAME_LENGTH];
    headerNumber[0] = '\0';
    unsigned int loc_id = 0;


    loc_id = 0;
    loc_id = 0x1B0EF388; // localized "(%d)" count text, string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(headerNumber, loc_id, numBuddies);
    }
    sHeaderInfo *groupheader = new (kMemCategory_FE, "sHeaderInfo", 0) sHeaderInfo(eRECENTLY_PLAYED, "ID_MESSENGER_GROUP_NAME_RECENTLY_PLAYED", headerNumber);
    mHeaders.push_back(groupheader);

    sMessengerItem item(mHeaders.back(), eMESSENGER_GROUP);
    mMasterList.push_back(item);

    if (mRecentlyPlayed.IsExpanded())
    {
        for (int i = 0; i < totalNumBuddies; ++i)
        {
            __int64 userId = mRecentlyPlayed.GetBuddyPointer(i)->userId;
            if (!mSkaters.IsBuddyInGroup(userId) && !mAllFriends.IsBuddyInGroup(userId) && !mObservers.IsBuddyInGroup(userId))
            {
                item = sMessengerItem(mRecentlyPlayed.GetBuddyPointer(i), eMESSENGER_PROFILE);
                mMasterList.push_back(item);
            }
        }
    }
}

// 0x83819758
/**
  \brief Builds the menu of a list entry (a buddy, by group, or a message).
  \param listIndex  The entry (not a group header).
  \return           The menu items.
*/
#line 319
const eastl::vector<sMenuItem,eastl::allocator> &MessengerManagerBase::GetMenuItems(int listIndex)
{
    XCORE_ASSERT_MSG(mMasterList[listIndex].mType != eMESSENGER_GROUP, "Trying to open a menu for a group header\n");

    mMenu.clear();

    if (mMasterList[listIndex].mType == eMESSENGER_PROFILE)
    {
        switch (mMasterList[listIndex].mBuddy->group)
        {
        case eSKATERS:
            GetMenuItems_Skaters(listIndex);
            break;
        case eOBSERVERS:
            GetMenuItems_Observers(listIndex);
            break;
        case eONLINE_FRIENDS:
            GetMenuItems_OnlineFriends(listIndex);
            break;
        case eOFFLINE_FRIENDS:
            GetMenuItems_OfflineFriends(listIndex);
            break;
        case eRECENTLY_PLAYED:
            GetMenuItems_RecentPlayers(listIndex);
            break;
        default:
            XCORE_ASSERT_MSG(false, "Invalid group %d\n", mMasterList[listIndex].mBuddy->group);
            break;
        }
    }
    else if (mMasterList[listIndex].mType == eMESSENGER_MESSAGE)
    {
        GetMenuItems_Messages(listIndex);
    }

    return mMenu;
}

// 0x83819968
/**
  \brief Menu of a skater in our session: friend invite (not yet a friend), message, profile (offline only),
         join (when we observe) or mute, kick (host of a private game) and gamer card.
*/
#line 357
void MessengerManagerBase::GetMenuItems_Skaters(int listIndex)
{
    if (!mAllFriends.IsBuddyInGroup(mMasterList[listIndex].mBuddy->name.c_str()))
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_FriendInvite, gMenuItems[eMENU_ITEM_FriendInvite]));
    }
    mMenu.push_back(sMenuItem(eMENU_ITEM_SendMessage, gMenuItems[eMENU_ITEM_SendMessage]));


    if (!Sk8::Net::IsInOnlineGame())
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_ViewProfile, gMenuItems[eMENU_ITEM_ViewProfile]));
    }

    if (Sk8::Net::IsLocalPlayerObserver())
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_Join, gMenuItems[eMENU_ITEM_Join]));
    }
    else
    {
        ShowMenuItem_Mute();
    }

    if (Sk8::Net::IsHost() && Sk8::Net::IsLocalPlayerInPrivateGame())
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_Kick, gMenuItems[eMENU_ITEM_Kick]));
    }

    ShowMenuItem_GamerTag();
}

// 0x83819BF0
/**
  \brief Adds the game invite item that fits the current game (free skate or challenge): only the host may
         invite to a private game, and observers never.
*/
#line 388
void MessengerManagerBase::AddInviteToGameMenuItem()
{
    if (Sk8::Net::IsPlayerObserver(Sk8::Net::GetLocalPeerID()))
    {

        return;
    }

    if (Sk8::Net::IsLocalPlayerInPrivateGame())
    {
        if (Sk8::Net::IsHost())
        {
            if (GetCurrentGameType() == eMESSENGER_FREE_SKATE)
            {
                mMenu.push_back(sMenuItem(eMENU_ITEM_InviteFreeskate, gMenuItems[eMENU_ITEM_InviteFreeskate]));
            }
            else if (GetCurrentGameType() == eMESSENGER_UNRANKED_CHALLENGE)
            {
                mMenu.push_back(sMenuItem(eMENU_ITEM_InviteChallenge, gMenuItems[eMENU_ITEM_InviteChallenge]));
            }
        }
    }
    else
    {
        if (GetCurrentGameType() == eMESSENGER_FREE_SKATE)
        {
            mMenu.push_back(sMenuItem(eMENU_ITEM_InviteFreeskate, gMenuItems[eMENU_ITEM_InviteFreeskate]));
        }
        else if (GetCurrentGameType() == eMESSENGER_UNRANKED_CHALLENGE)
        {
            mMenu.push_back(sMenuItem(eMENU_ITEM_InviteChallenge, gMenuItems[eMENU_ITEM_InviteChallenge]));
        }
    }

}

// 0x83819DF8
/**
  \brief Menu of an observer: friend invite (not yet a friend), game invite, message, profile (offline only)
         and gamer card.
*/
#line 424
void MessengerManagerBase::GetMenuItems_Observers(int listIndex)
{
    if (!mAllFriends.IsBuddyInGroup(mMasterList[listIndex].mBuddy->name.c_str()))
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_FriendInvite, gMenuItems[eMENU_ITEM_FriendInvite]));
    }

    AddInviteToGameMenuItem();

    mMenu.push_back(sMenuItem(eMENU_ITEM_SendMessage, gMenuItems[eMENU_ITEM_SendMessage]));

    if (!Sk8::Net::IsInOnlineGame())
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_ViewProfile, gMenuItems[eMENU_ITEM_ViewProfile]));
    }

    ShowMenuItem_GamerTag();
}

// 0x83819F90
/**
  \brief Menu of an online friend: game invite, message, profile (offline only), join (joinable), watch
         (watchable) and gamer card.
*/
#line 443
void MessengerManagerBase::GetMenuItems_OnlineFriends(int listIndex)
{
    AddInviteToGameMenuItem();

    mMenu.push_back(sMenuItem(eMENU_ITEM_SendMessage, gMenuItems[eMENU_ITEM_SendMessage]));

    if (!Sk8::Net::IsInOnlineGame())
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_ViewProfile, gMenuItems[eMENU_ITEM_ViewProfile]));
    }

    if (mMasterList[listIndex].mBuddy->isJoinable)
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_Join, gMenuItems[eMENU_ITEM_Join]));
    }

    if (mIsWatchable)
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_Watch, gMenuItems[eMENU_ITEM_Watch]));
    }

    ShowMenuItem_GamerTag();
}

// 0x8381A178
/**
  \brief Menu of an offline friend: message, profile (offline only) and gamer card.
*/
#line 467
void MessengerManagerBase::GetMenuItems_OfflineFriends(int listIndex)
{
    mMenu.push_back(sMenuItem(eMENU_ITEM_SendMessage, gMenuItems[eMENU_ITEM_SendMessage]));

    if (!Sk8::Net::IsInOnlineGame())
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_ViewProfile, gMenuItems[eMENU_ITEM_ViewProfile]));
    }

    ShowMenuItem_GamerTag();
}

// 0x8381A278
/**
  \brief Menu of a recent player: game invite, friend invite (not yet a friend), message, profile (offline
         only), watch (watchable) and gamer card.
*/
#line 479
void MessengerManagerBase::GetMenuItems_RecentPlayers(int listIndex)
{
    AddInviteToGameMenuItem();

    if (!mAllFriends.IsBuddyInGroup(mMasterList[listIndex].mBuddy->name.c_str()))
    {

        mMenu.push_back(sMenuItem(eMENU_ITEM_FriendInvite, gMenuItems[eMENU_ITEM_FriendInvite]));
    }
    mMenu.push_back(sMenuItem(eMENU_ITEM_SendMessage, gMenuItems[eMENU_ITEM_SendMessage]));

    if (!Sk8::Net::IsInOnlineGame())
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_ViewProfile, gMenuItems[eMENU_ITEM_ViewProfile]));
    }

    if (mIsWatchable)
    {
        mMenu.push_back(sMenuItem(eMENU_ITEM_Watch, gMenuItems[eMENU_ITEM_Watch]));
    }

    ShowMenuItem_GamerTag();
}

// 0x8381A478
#line 503
void MessengerManagerBase::GetMenuItems_Messages(int listIndex)
{
    XCORE_PRINT("FE", "[Messenger] GetMenuItems_Messages() not implemented\n");
}

// 0x8381A4D0
#line 508
void MessengerManagerBase::ShowMenuItem_GamerTag()
{
    XCORE_PRINT("FE", "[Messenger] ShowMenuItem_GamerTag() not implemented\n");
}

// 0x8381A528
#line 513
void MessengerManagerBase::ShowMenuItem_Mute()
{
    XCORE_PRINT("FE", "[Messenger] ShowMenuItem_Mute() not implemented\n");
}

// 0x8381A580
/**
  \brief Expands or collapses a group, then rebuilds the list and tells the front end.
*/
#line 518
void MessengerManagerBase::ToggleExpand(int groupIndex)
{
    switch (groupIndex)
    {
    case eSKATERS:
        mSkaters.ToggleExpandCollapse();
        break;
    case eOBSERVERS:
        mObservers.ToggleExpandCollapse();
        break;
    case eONLINE_FRIENDS:
        mOnlineFriends.ToggleExpandCollapse();
        break;
    case eOFFLINE_FRIENDS:
        mOfflineFriends.ToggleExpandCollapse();
        break;
    case eRECENTLY_PLAYED:
        mRecentlyPlayed.ToggleExpandCollapse();
        break;
    case eMESSAGES:
        ToggleExpand_Messages();
        break;

    default:
        XCORE_ASSERT_MSG(false, "Invalid messenger group %d\n", groupIndex);
    }
    UpdateMasterList();
    UpdateAS();
}

// 0x8381A6A0
#line 548
void MessengerManagerBase::ToggleExpand_Messages()
{
    XCORE_PRINT("FE", "[Messenger] ToggleExpand_Messages() not implemented\n");
}

// 0x8381A6F8
/**
  \brief Tells the front end's messenger to refresh, while it is open.
*/
#line 553
void MessengerManagerBase::UpdateAS()
{
    if (mMessengerOpen)
    {
        AptIntegration &aptInt = TheAptIntegration::Instance();
        aptInt.CallFunction(eASCall_UpdateMessenger, true, NULL, NULL, 0);
    }
}

// 0x8381A750
/**
  \brief Tells the front end's messenger to close its menu, while it is open.
*/
#line 562
void MessengerManagerBase::CloseMenu()
{
    if (mMessengerOpen)
    {
        AptIntegration &aptInt = TheAptIntegration::Instance();
        aptInt.CallFunction(eASCall_CloseMessengerMenu, true, NULL, NULL, 0);
    }
}

// 0x8381A7A8
/**
  \brief Carries out a menu choice on a list entry (its user id is kept for the confirmation callbacks).
  \param listIndex  The list entry.
  \param menuIndex  The chosen item of mMenu.
*/
#line 572
void MessengerManagerBase::HandleMenuButtons(int listIndex, int menuIndex)
{

    mCachedPeerId = mMasterList[listIndex].mBuddy->userId;
    Sk8::Net::PlatformData *platData = &mMasterList[listIndex].mBuddy->platformData;
    switch (mMenu[menuIndex].menuId)
    {
    case eMENU_ITEM_FriendInvite:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Sending Friend Invite to %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        SendFriendRequest(*platData);
        break;
    case eMENU_ITEM_InviteFreeskate:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Sending Freeskate Game Invite to %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        SendGameInvite(platData, mMasterList[listIndex].mBuddy->name.c_str());
        break;
    case eMENU_ITEM_InviteChallenge:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Sending Freeskate Game Invite to %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        SendGameInvite(platData, mMasterList[listIndex].mBuddy->name.c_str());
        break;
    case eMENU_ITEM_SendMessage:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Sending Message to %s\n", mMasterList[listIndex].mBuddy->name.c_str());



        SendTextMessage(platData);
        break;
    case eMENU_ITEM_GamerCard:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Viewing Gamer card of %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        ViewGamerTag(*platData);
        break;
    case eMENU_ITEM_Watch:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Watch %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        WatchConfirm(mMasterList[listIndex].mBuddy->name.c_str());
        break;
    case eMENU_ITEM_Join:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Join %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        JoinConfirm(mMasterList[listIndex].mBuddy->name.c_str());
        break;
    case eMENU_ITEM_Kick:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Kick %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        KickConfirm(mMasterList[listIndex].mBuddy->name.c_str());
        break;
    case eMENU_ITEM_Read:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Read message from %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        ReadMessage(listIndex);
        break;
    case eMENU_ITEM_Delete:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Delete message from %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        DeleteMessage(listIndex);
        break;
    case eMENU_ITEM_ViewProfile:
        XCORE_PRINT("FE", "[Messenger] Menu selected: View Profile of %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        ViewProfile(mMasterList[listIndex].mBuddy->userId, mMasterList[listIndex].mBuddy->name.c_str());
        break;
    case eMENU_ITEM_MuteToggle: // (the binary prints the view-profile text here too)
        XCORE_PRINT("FE", "[Messenger] Menu selected: View Profile of %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        ToggleMute(mMasterList[listIndex].mBuddy->userId);
        break;
    default:
        XCORE_PRINT("FE", "[Messenger] Menu selected: Undefined action to %s\n", mMasterList[listIndex].mBuddy->name.c_str());
        break;
    }
}

// 0x8381AF18
/**
  \brief Stores a peer's new progression level in the first group entry with that user id (skaters, observers,
         online friends, offline friends, then recent players).
*/
#line 636
void MessengerManagerBase::UpdateOnlineProgression(__int64 peerId, Sk8::Net::ProgressionType progType, Sk8::Net::ProgressionLevel progLevel)
{




    unsigned int numEntries = mSkaters.GetNumEntries();
    for (unsigned int i = 0; i < numEntries; ++i)
    {
        sBuddyInfo &updatedInfo = mSkaters.GetBuddy(i);
        if (updatedInfo.userId == peerId)
        {
            updatedInfo.UpdateProgression(progType, progLevel);
            return;
        }
    }


    numEntries = mObservers.GetNumEntries();
    for (unsigned int i = 0; i < numEntries; ++i)
    {
        sBuddyInfo &updatedInfo = mObservers.GetBuddy(i);
        if (updatedInfo.userId == peerId)
        {
            updatedInfo.UpdateProgression(progType, progLevel);
            return;
        }
    }


    numEntries = mOnlineFriends.GetNumEntries();
    for (unsigned int i = 0; i < numEntries; ++i)
    {
        sBuddyInfo &updatedInfo = mOnlineFriends.GetBuddy(i);
        if (updatedInfo.userId == peerId)
        {
            updatedInfo.UpdateProgression(progType, progLevel);
            return;
        }
    }

    numEntries = mOfflineFriends.GetNumEntries();
    for (unsigned int i = 0; i < numEntries; ++i)
    {
        sBuddyInfo &updatedInfo = mOfflineFriends.GetBuddy(i);
        if (updatedInfo.userId == peerId)
        {
            updatedInfo.UpdateProgression(progType, progLevel);
            return;
        }
    }


    numEntries = mRecentlyPlayed.GetNumEntries();
    for (unsigned int i = 0; i < numEntries; ++i)
    {
        sBuddyInfo &updatedInfo = mRecentlyPlayed.GetBuddy(i);
        if (updatedInfo.userId == peerId)
        {
            updatedInfo.UpdateProgression(progType, progLevel);
            return;
        }
    }
}

// 0x8381B1A0
/**
  \brief Replaces the recently played group with the given players, then rebuilds the list and tells the front
         end.
*/
#line 701
void MessengerManagerBase::UpdateRecentPlayers(Sk8::Net::NetUserData *userList, int numEntries)
{
    XCORE_PRINT("FE", "UpdateRecentPlayers numEntries:%d\n", numEntries);
    mRecentlyPlayed.Clear();
    for (int i = 0; i < numEntries; ++i)
    {
        const Sk8::Net::NetUserData &data = userList[i];
        XCORE_PRINT("FE", "recent player index: %d, name: %s, isOnline:%d, isPlayingSkate:%d, presence:%s \n", data.index, data.name, data.isOnline, data.isPlayingSkate, data.richPresence);

        sBuddyInfo buddy(data.userId, eRECENTLY_PLAYED, data.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, data.richPresence, data.platformData, data.isJoinable, false);
        mRecentlyPlayed.AddBuddy(buddy);
    }
    UpdateMasterList();
    UpdateAS();
}

// 0x8381B338
/**
  \brief The kind of game we are in: single player, or online free skate, unranked or ranked challenge.
*/
#line 717
eMessengerGameType MessengerManagerBase::GetCurrentGameType()
{
    eMessengerGameType gameType;
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    if (gameBackEnd->GetIsNetworkGame())
    {

        bool ranked = Sk8::Net::GetAttributeValueBool(Sk8::Net::Attribute_IsRanked);
        if (ranked)
        {
            gameType = eMESSENGER_RANKED_CHALLENGE;
        }
        else
        {
            gameType = eMESSENGER_UNRANKED_CHALLENGE;
        }

        Sk8::Net::ChallengeType challengeType = Sk8::Net::GetChallengeType(Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_ChallengeType));

        if (challengeType == Sk8::Net::Challenge_OnlineFreeSkate)
        {
            gameType = eMESSENGER_FREE_SKATE;
        }
    }
    else
    {
        gameType = eMESSENGER_SINGLE_PLAYER;
    }

    return gameType;
}

// 0x8381B3D8
/**
  \brief Adds a skater to our session's skaters and takes them out of the observers and friend groups.
*/
#line 749
void MessengerManagerBase::AddSkater(sBuddyInfo mySkater)
{
    mSkaters.AddBuddy(mySkater);




    unsigned int skater = mObservers.FindBuddy(mySkater.name.c_str());
    if (skater < mObservers.GetNumEntries())
    {
        mObservers.RemoveBuddy(skater);
        mObservers.Sort(SortBuddyByName());
    }
    skater = mOnlineFriends.FindBuddy(mySkater.name.c_str());
    if (skater < mOnlineFriends.GetNumEntries())
    {
        mOnlineFriends.RemoveBuddy(skater);
        mOnlineFriends.Sort(SortBuddyByName());
    }
    skater = mOfflineFriends.FindBuddy(mySkater.name.c_str());
    if (skater < mOfflineFriends.GetNumEntries())
    {
        mOfflineFriends.RemoveBuddy(skater);
        mOfflineFriends.Sort(SortBuddyByName());
    }






}

// 0x8381B558
/**
  \brief Adds an observer of our session and takes them out of the skaters and friend groups.
*/
#line 782
void MessengerManagerBase::AddObserver(sBuddyInfo mySkater)
{
    mObservers.AddBuddy(mySkater);




    unsigned int skater = mSkaters.FindBuddy(mySkater.name.c_str());
    if (skater < mSkaters.GetNumEntries())
    {
        mSkaters.RemoveBuddy(skater);
        mSkaters.Sort(SortBuddyByName());
    }
    skater = mOnlineFriends.FindBuddy(mySkater.name.c_str());
    if (skater < mOnlineFriends.GetNumEntries())
    {
        mOnlineFriends.RemoveBuddy(skater);
        mOnlineFriends.Sort(SortBuddyByName());
    }
    skater = mOfflineFriends.FindBuddy(mySkater.name.c_str());
    if (skater < mOfflineFriends.GetNumEntries())
    {
        mOfflineFriends.RemoveBuddy(skater);
        mOfflineFriends.Sort(SortBuddyByName());
    }






}

// 0x8381B6D8
void MessengerManagerBase::SendFriendRequest(Sk8::Net::PlatformData platData)
{
    XCORE_PRINT("FE", "[Messenger] SendFriendRequest() not implemented\n");
}

// 0x8381B748
#line 821
void MessengerManagerBase::SendGameInvite(Sk8::Net::PlatformData *platData, const char *userName)
{
    XCORE_PRINT("FE", "[Messenger] SendGameInvite() not implemented\n");
}

// 0x8381B7A8
#line 826
void MessengerManagerBase::SendTextMessage(Sk8::Net::PlatformData *platData)
{
    XCORE_PRINT("FE", "[Messenger] SendTextMessage() not implemented\n");
}

// 0x8381B800
#line 831
void MessengerManagerBase::ViewGamerTag(Sk8::Net::PlatformData platData)
{
    XCORE_PRINT("FE", "[Messenger] ViewGamerTag() not implemented\n");
}

// 0x8381B870
#line 836
void MessengerManagerBase::ToggleMute(__int64 peerID)
{
    XCORE_PRINT("FE", "[Messenger] ToggleMute() not implemented\n");
}

// 0x8381B8C8
/**
  \brief Asks the flow to show a user's profile.
*/
#line 841
void MessengerManagerBase::ViewProfile(__int64 userId, const char *userName)
{

    Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
    Sk8::Flow::StateMessage_FE_ViewProfile *message = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_FE_ViewProfile;
    message->mUserId = userId;
    rw::core::stdc::StringnCopy(message->mProfileName, userName, MAX_MESSENGER_NAME_LENGTH);
    manager.SendMessage(message);
}

// 0x8381B998
/**
  \brief Asks whether to kick a skater (the answer goes to KickConfirmCallback).
*/

void MessengerManagerBase::KickConfirm(const char *name)
{
    char valText[MAX_CONFIRMATION_TEXT_LENGTH];
    valText[0] = '\0';
    unsigned int loc_id = 0;

    loc_id = 0xDF8E6C22; // string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valText, loc_id, name);
    }

    FrontEndManager &fe = TheFrontEndManager::Get();
    fe.OpenPopup(eSk8FEPopup_Messenger_Kick_Confirm, valText, KickConfirmCallback, NULL);
}

// 0x8381BA20
/**
  \brief Asks whether to join a friend's game (the career variant when a single player game without autosave
         would lose progress; the answer goes to JoinConfirmCallback).
*/
#line 872
void MessengerManagerBase::JoinConfirm(const char *name)
{
    char valText[MAX_CONFIRMATION_TEXT_LENGTH];
    valText[0] = '\0';
    unsigned int loc_id = 0;

    loc_id = 0x447C0810; // string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valText, loc_id, name);
    }

    FrontEndManager &fe = TheFrontEndManager::Get();

    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    if (gameBackEnd->GetGameMode() == Sk8::BE::CommonBackEnd::GM_SinglePlayer && !profileBackEnd->GetAutoSave())
    {
        fe.OpenPopup(eSk8FEPopup_Messenger_Join_ConfirmCareer, valText, JoinConfirmCallback, NULL);
    }
    else
    {
        fe.OpenPopup(eSk8FEPopup_Messenger_Join_Confirm, valText, JoinConfirmCallback, NULL);
    }
}

// 0x8381BB00
/**
  \brief Asks whether to watch a friend's game (the answer goes to WatchConfirmCallback).
*/
#line 898
void MessengerManagerBase::WatchConfirm(const char *name)
{
    char valText[MAX_CONFIRMATION_TEXT_LENGTH];
    valText[0] = '\0';
    unsigned int loc_id = 0;

    loc_id = 0x84376257; // string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valText, loc_id, name);
    }

    FrontEndManager &fe = TheFrontEndManager::Get();
    fe.OpenPopup(eSk8FEPopup_Messenger_Watch_Confirm, valText, WatchConfirmCallback, NULL);
}

// 0x8381BB88
/**
  \brief Answer of the kick confirmation: yes (button 0) asks the flow to kick the cached peer.
*/

void MessengerManagerBase::KickConfirmCallback(int screenId, int buttonIndex, void *pObject)
{
    if (buttonIndex == 0)
    {

        XCORE_PRINT("FE", "[Messenger] Kick confirmation - yes selected\n");
        Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
        Sk8::Flow::StateMessage_KickPlayer *kickplayer = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_KickPlayer;

        kickplayer->mPeerId = mCachedPeerId;
        manager.SendMessage(kickplayer);
    }
    else
    {
        XCORE_PRINT("FE", "[Messenger] Kick confirmation - no selected\n");
    }
}

// 0x8381BCB8
/**
  \brief Answer of the join confirmation: joins the cached peer's game as a participant. In a single player game
         without autosave the popup offers save (button 0) or no save (button 1).
*/
#line 937
void MessengerManagerBase::JoinConfirmCallback(int screenId, int buttonIndex, void *pObject)
{

    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    if (gameBackEnd->GetGameMode() == Sk8::BE::CommonBackEnd::GM_SinglePlayer && !profileBackEnd->GetAutoSave())
    {
        if (buttonIndex == 0)
        {

            XCORE_PRINT("FE", "[Messenger] Join confirmation - Save selected\n");
            Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_MessengerJoinGame *joinplayer = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_MessengerJoinGame(true, mCachedPeerId, true);
            manager.SendMessage(joinplayer);
        }
        else if (buttonIndex == 1)
        {

            XCORE_PRINT("FE", "[Messenger] Join confirmation - No Save selected\n");
            Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_MessengerJoinGame *joinplayer = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_MessengerJoinGame(false, mCachedPeerId, true);
            manager.SendMessage(joinplayer);
        }
        else
        {
            XCORE_PRINT("FE", "[Messenger] Join confirmation - no selected\n");
        }
    }
    else
    {
        if (buttonIndex == 0)
        {

            XCORE_PRINT("FE", "[Messenger] Join confirmation - yes selected\n");
            Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_MessengerJoinGame *joinplayer = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_MessengerJoinGame(false, mCachedPeerId, true);
            manager.SendMessage(joinplayer);
        }
        else
        {
            XCORE_PRINT("FE", "[Messenger] Join confirmation - no selected\n");
        }
    }
}

// 0x8381C000
/**
  \brief Answer of the watch confirmation: joins the cached peer's game as an observer. In a single player game
         without autosave the popup offers save (button 0) or no save (button 1).
*/
#line 982
void MessengerManagerBase::WatchConfirmCallback(int screenId, int buttonIndex, void *pObject)
{
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    if (gameBackEnd->GetGameMode() == Sk8::BE::CommonBackEnd::GM_SinglePlayer && !profileBackEnd->GetAutoSave())
    {
        if (buttonIndex == 0)
        {

            XCORE_PRINT("FE", "[Messenger] Watch confirmation - Save selected\n");
            Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_MessengerJoinGame *joinplayer = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_MessengerJoinGame(true, mCachedPeerId, false);
            manager.SendMessage(joinplayer);
        }
        else if (buttonIndex == 1)
        {

            XCORE_PRINT("FE", "[Messenger] Watch confirmation - No Save selected\n");
            Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_MessengerJoinGame *joinplayer = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_MessengerJoinGame(false, mCachedPeerId, false);
            manager.SendMessage(joinplayer);
        }
        else
        {
            XCORE_PRINT("FE", "[Messenger] Watch confirmation - no selected\n");
        }
    }
    else
    {
        if (buttonIndex == 0)
        {

            XCORE_PRINT("FE", "[Messenger] Watch confirmation - yes selected\n");
            Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
            Sk8::Flow::StateMessage_MessengerJoinGame *joinplayer = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_MessengerJoinGame(false, mCachedPeerId, false);
            manager.SendMessage(joinplayer);
        }
        else
        {
            XCORE_PRINT("FE", "[Messenger] Watch confirmation - no selected\n");
        }
    }
}

// 0x8381C348
void MessengerManagerBase::ReadMessage(int messageIndex)
{
    XCORE_PRINT("FE", "[Messenger] ReadMessage() not implemented\n");
}

// 0x8381C3A0
#line 1032
void MessengerManagerBase::DeleteMessage(int messageIndex)
{
    XCORE_PRINT("FE", "[Messenger] ReadMessage() not implemented\n");
}

// 0x8381C3F8
#line 1037
void MessengerManagerBase::HandleGameInviteReceived(const __int64 userId, const char *userName, bool showChyron)
{
    XCORE_PRINT("FE", "[Messenger] HandleGameInviteReceived() not implemented\n");
}

// 0x8381C458
/**
  \brief Would write a buddy's online status into presenceString; does nothing in this build (callers pass the
         buffer on uninitialized).
*/
#line 1042
void MessengerManagerBase::HandleOnlineStatus(char *presenceString, unsigned int charCount, const Sk8::Net::NetUserData &data)
{











































}

// 0x8381C470
/**
  \brief Fills the friend groups from the friend list, once: online or offline friends plus all friends.
*/
#line 1089
void MessengerManagerBase::HandleFriendListEvent(const Sk8::Net::OutputEvent_FriendList &myFriendListEvent)
{
    if (mAllFriends.GetNumEntries() != 0)
    {
            // The friend list was received already.


        return;
    }

    int count = myFriendListEvent.mFriendList.size();
    XCORE_PRINT("FE", "Friends list received. Total %d friends\n", count);

    for (int i = 0; i < count; ++i)
    {
        const Sk8::Net::NetUserData &data = myFriendListEvent.mFriendList[i];
        char presenceString[MAX_MESSENGER_PRESENCE_LENGTH];
        HandleOnlineStatus(presenceString, MAX_MESSENGER_PRESENCE_LENGTH, data);

        XCORE_PRINT("FE", "friend index: %d, name: %s, peerId:%d, isOnline:%d, isPlayingSkate:%d, presence:%s \n", data.index, data.name, data.userId, data.isOnline, data.isPlayingSkate, presenceString);

        if (data.isOnline)
        {
            sBuddyInfo buddy(data.userId, eONLINE_FRIENDS, data.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, presenceString, data.platformData, data.isJoinable, false);
            mOnlineFriends.AddBuddy(buddy);

        }
        else
        {
            sBuddyInfo buddy(data.userId, eOFFLINE_FRIENDS, data.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, presenceString, data.platformData, data.isJoinable, false);
            mOfflineFriends.AddBuddy(buddy);

        }

        sBuddyInfo buddy(data.userId, eALL_FRIENDS, data.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, presenceString, data.platformData, data.isJoinable, false);

        mAllFriends.AddBuddy(buddy);
    }






    mOnlineFriends.Sort(SortBuddyByName());
    mOfflineFriends.Sort(SortBuddyByName());

    UpdateMasterList();
    mIsListInitialized = true;

}

// 0x8381C780
/**
  \brief A new friend: added to all friends, and to online or offline friends unless they skate with us.
*/
#line 1140
void MessengerManagerBase::HandleFriendAddedEvent(const Sk8::Net::NetUserData &data)
{
    char presenceString[MAX_MESSENGER_PRESENCE_LENGTH];
    HandleOnlineStatus(presenceString, MAX_MESSENGER_PRESENCE_LENGTH, data);
    sBuddyInfo buddy(data.userId, eALL_FRIENDS, data.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, presenceString, data.platformData, data.isJoinable, false);
    mAllFriends.AddBuddy(buddy);


    if (!mSkaters.IsBuddyInGroup(data.name) && !mObservers.IsBuddyInGroup(data.name))
    {
        if (data.isOnline)
        {
            sBuddyInfo newbuddy(data.userId, eONLINE_FRIENDS, data.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, presenceString, data.platformData, data.isJoinable, false);
            mOnlineFriends.AddBuddy(newbuddy);
        }
        else
        {
            sBuddyInfo newbuddy(data.userId, eOFFLINE_FRIENDS, data.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, presenceString, data.platformData, data.isJoinable, false);
            mOfflineFriends.AddBuddy(newbuddy);
        }
    }

    UpdateMasterList();
    UpdateAS();
}

// 0x8381C980
/**
  \brief A friend removed: taken out of all friends and of online and offline friends.
*/
#line 1166
void MessengerManagerBase::HandleFriendRemovedEvent(const Sk8::Net::NetUserData &data)
{
    unsigned int buddy = mAllFriends.FindBuddy(data.name);
    if (buddy >= mAllFriends.GetNumEntries())
    {

        return;
    }
    mAllFriends.RemoveBuddy(buddy);


    buddy = mOnlineFriends.FindBuddy(data.name);
    if (buddy < mOnlineFriends.GetNumEntries())
    {
        mOnlineFriends.RemoveBuddy(buddy);
    }
    buddy = mOfflineFriends.FindBuddy(data.name);
    if (buddy < mOfflineFriends.GetNumEntries())
    {
        mOfflineFriends.RemoveBuddy(buddy);
    }

    UpdateMasterList();
    UpdateAS();
}

// 0x8381CA78
/**
  \brief A friend's presence changed (once the friend list is in): moves them between online and offline friends,
         or updates their presence text and joinability in every group that has them.
*/
#line 1192
void MessengerManagerBase::HandlePresenceUpdatedEvent(const Sk8::Net::NetUserData &data)
{


    if (mIsListInitialized)
    {
        char presenceString[MAX_MESSENGER_PRESENCE_LENGTH];
        HandleOnlineStatus(presenceString, MAX_MESSENGER_PRESENCE_LENGTH, data);

        XCORE_PRINT("FE", "friend index: %d, name: %s, isOnline:%d, isPlayingSkate:%d, presence:%s \n", data.index, data.name, data.isOnline, data.isPlayingSkate, presenceString);



        if (data.isOnline)
        {
            unsigned int myBuddy = mOfflineFriends.FindBuddy(data.name);
            if (myBuddy < mOfflineFriends.GetNumEntries())
            {
                XCORE_PRINT("FE", "Moving Buddy from Offline Friends to Online Friends\n");

                sBuddyInfo newInfo = mOfflineFriends.GetBuddy(myBuddy);
                newInfo.group = eONLINE_FRIENDS;
                newInfo.richPresence = presenceString;
                newInfo.isJoinable = data.isJoinable;
                mOnlineFriends.AddBuddy(newInfo);
                mOfflineFriends.RemoveBuddy(myBuddy);

                mOnlineFriends.Sort(SortBuddyByName());
                mOfflineFriends.Sort(SortBuddyByName());
            }
            else
            {

                if (mOnlineFriends.IsBuddyInGroup(data.name))
                {
                    XCORE_PRINT("FE", "Updating Online Friends' presence string\n");

                    myBuddy = mOnlineFriends.FindBuddy(data.name);
                    sBuddyInfo &updatedInfo = mOnlineFriends.GetBuddy(myBuddy);
                    updatedInfo.richPresence = presenceString;
                    updatedInfo.isJoinable = data.isJoinable;
                }
                else
                {

                    myBuddy = mSkaters.FindBuddy(data.name);
                    if (myBuddy < mSkaters.GetNumEntries())
                    {
                        XCORE_PRINT("FE", "Updating Skaters' presence string\n");
                        sBuddyInfo &updatedInfo = mSkaters.GetBuddy(myBuddy);
                        updatedInfo.richPresence = presenceString;
                        updatedInfo.isJoinable = data.isJoinable;
                    }
                    myBuddy = mObservers.FindBuddy(data.name);
                    if (myBuddy < mObservers.GetNumEntries())
                    {
                        XCORE_PRINT("FE", "Updating Observers' presence string\n");
                        sBuddyInfo &updatedInfo = mObservers.GetBuddy(myBuddy);
                        updatedInfo.richPresence = presenceString;
                        updatedInfo.isJoinable = data.isJoinable;
                    }


                    myBuddy = mRecentlyPlayed.FindBuddy(data.name);
                    if (myBuddy < mRecentlyPlayed.GetNumEntries())
                    {
                        XCORE_PRINT("FE", "Updating Recent Players' presence string\n");
                        sBuddyInfo &updatedInfo = mRecentlyPlayed.GetBuddy(myBuddy);
                        updatedInfo.richPresence = presenceString;
                        updatedInfo.isJoinable = data.isJoinable;
                    }
                }
            }
        }

        else
        {

            unsigned int myBuddy = mOnlineFriends.FindBuddy(data.name);
            if (myBuddy < mOnlineFriends.GetNumEntries())
            {
                XCORE_PRINT("FE", "Moving Buddy from Online Friends to Offline Friends\n");
                sBuddyInfo newInfo = mOnlineFriends.GetBuddy(myBuddy);
                newInfo.group = eOFFLINE_FRIENDS;
                newInfo.richPresence = presenceString;
                newInfo.isJoinable = data.isJoinable;
                mOfflineFriends.AddBuddy(newInfo);
                mOnlineFriends.RemoveBuddy(myBuddy);
                mOnlineFriends.Sort(SortBuddyByName());
                mOfflineFriends.Sort(SortBuddyByName());
            }
        }


        UpdateMasterList();
        UpdateAS();
    }
}

// 0x8381CFA8
/**
  \brief The players of our session: participants become skaters, observers observers.
*/
#line 1291
void MessengerManagerBase::HandlePlayersSkatingWithEvent(const Sk8::Net::OutputEvent_PlayersSkatingWith &skatersListEvent)
{
    int count = skatersListEvent.mPlayerList.size();
    XCORE_PRINT("FE", "Skaters list received. Total %d Skaters\n", count);

    for (int i = 0; i < count; ++i)
    {
        const Sk8::Net::NetUserData &skater = skatersListEvent.mPlayerList[i];
        XCORE_SPAM("skater index: %d, name: %s, isOnline:%d, isPlayingSkate:%d, presence:%s, inGameStatus:%d \n", skater.index, skater.name, skater.isOnline, skater.isPlayingSkate, skater.richPresence, skater.userInGameStatus);


        switch (skater.userInGameStatus)
        {
        case Sk8::Net::UIGS_Participant:
            {
                if (!mSkaters.IsBuddyInGroup(skater.name))
                {
                    sBuddyInfo buddy(skater.userId, eSKATERS, skater.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, skater.richPresence, skater.platformData, skater.isJoinable, false);
                    AddSkater(buddy);
                }
            }
            break;
        case Sk8::Net::UIGS_Observer:
            {
                if (!mObservers.IsBuddyInGroup(skater.name))
                {
                    sBuddyInfo buddy(skater.userId, eOBSERVERS, skater.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, skater.richPresence, skater.platformData, skater.isJoinable, false);
                    AddObserver(buddy);
                }
            }
            break;
        default:
            XCORE_ASSERT_MSG(false, "Invalid user in game status");
            break;
        }
    }

    UpdateMasterList();
    UpdateAS();
}

// 0x8381D270
/**
  \brief A player joined our session: as a skater or an observer.
*/
#line 1332
void MessengerManagerBase::HandlePlayerJoinEvent(const Sk8::Net::NetUserData &data)
{
    XCORE_SPAM("skater index: %d, name: %s, isOnline:%d, isPlayingSkate:%d, presence:%s \n", data.index, data.name, data.isOnline, data.isPlayingSkate, data.richPresence);


    switch (data.userInGameStatus)
    {
    case Sk8::Net::UIGS_Participant:
        {
            if (!mSkaters.IsBuddyInGroup(data.name))
            {
                sBuddyInfo buddy(data.userId, eSKATERS, data.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, data.richPresence, data.platformData, data.isJoinable, false);
                AddSkater(buddy);
            }
        }
        break;
    case Sk8::Net::UIGS_Observer:
        {
            if (!mObservers.IsBuddyInGroup(data.name))
            {
                sBuddyInfo buddy(data.userId, eOBSERVERS, data.name, Sk8::Net::PL_Unknown, Sk8::Net::PL_Unknown, data.richPresence, data.platformData, data.isJoinable, false);
                AddObserver(buddy);
            }
        }
        break;
    }





    UpdateMasterList();
    UpdateAS();
}

// 0x8381D480
/**
  \brief A player left our session: taken out of skaters or observers and, when a friend, put back into online
         or offline friends.
*/
#line 1367
void MessengerManagerBase::HandlePlayerLeaveEvent(const Sk8::Net::NetUserData &data)
{
    unsigned int skaterBuddy = mSkaters.FindBuddy(data.name);
    unsigned int observerBuddy = mObservers.FindBuddy(data.name);
    sBuddyInfo newInfo;

    if (skaterBuddy < mSkaters.GetNumEntries())
    {

        XCORE_PRINT("FE", "========== INFO: %s is in the Skaters group! ==========\n", data.name);
        newInfo = mSkaters.GetBuddy(skaterBuddy);
        mSkaters.RemoveBuddy(skaterBuddy);
    }
    else if (observerBuddy < mObservers.GetNumEntries())
    {

        XCORE_PRINT("FE", "========== Info: %s is in the Observers group! ==========\n", data.name);
        newInfo = mObservers.GetBuddy(observerBuddy);
        mObservers.RemoveBuddy(observerBuddy);
    }
    else
    {

        return;
    }


    unsigned int buddy = mAllFriends.FindBuddy(data.name);
    if (buddy < mAllFriends.GetNumEntries())
    {
        if (data.isOnline)
        {
            newInfo.group = eONLINE_FRIENDS;
            mOnlineFriends.AddBuddy(newInfo);
        }
        else
        {
            newInfo.group = eOFFLINE_FRIENDS;
            mOfflineFriends.AddBuddy(newInfo);
        }
    }

    UpdateMasterList();
    UpdateAS();
}

// 0x8381D688
/**
  \brief Empties every group but the recent players.
*/
#line 1413
void MessengerManagerBase::ClearMessengerLists()
{

    mSkaters.Clear();
    mObservers.Clear();
    mOnlineFriends.Clear();
    mOfflineFriends.Clear();
    mAllFriends.Clear();



}

// 0x8381D6E8
/**
  \brief Lost the connection: empties the groups and closes the messenger.
*/
#line 1426
void MessengerManagerBase::HandleDisconnectedEvent()
{
    ClearMessengerLists();
    UpdateMasterList();
    CloseMessenger();
}

// 0x8381D730
/**
  \brief Tells the front end to close the messenger, while it is open.
*/
#line 1433
void MessengerManagerBase::CloseMessenger()
{
    if (mMessengerOpen)
    {
        AptIntegration &aptInt = TheAptIntegration::Instance();
        aptInt.CallFunction(eASCall_CloseMessenger, true, NULL, NULL, 0);
    }
}

// 0x8381D788
#line 1442
int MessengerManagerBase::GetNumOnlineFriends()
{
    return mOnlineFriends.GetNumEntries();
}

// 0x8381D7B8
#line 1447
int MessengerManagerBase::GetNumMessages()
{
    return 0;
}

// 0x8381D7C8
/**
  \brief Asks the network whether a buddy's game can be watched (the answer comes back through SetWatchable).
*/
#line 1452
void MessengerManagerBase::RequestRefreshWatchable(int listIndex)
{

    mIsWatchable = false;


    if (mMasterList[listIndex].mType == eMESSENGER_PROFILE)
    {

        __int64 userId = mMasterList[listIndex].mBuddy->userId;


        TheNetwork::Get().PostEvent(Sk8::Net::InputEvent_LookupGame(userId));
    }
}

// 0x8381D858
#line 1468
void MessengerManagerBase::SetWatchable()
{
    mIsWatchable = true;
    UpdateAS();
}

} // namespace FE
} // namespace Sk8
