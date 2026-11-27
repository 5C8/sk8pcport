// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net input events: the requests the game posts to the online layer (Network::PostEvent), one
/// class per InputEventType with the request's parameters.

#ifndef NET_NETINPUTEVENT_H
#define NET_NETINPUTEVENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"
#include "netforwards.h"
#include "netinterfaces.h"
#include "NetPtr.h"
#include "EASTL/algorithm.h"
#include "EASTL/fixed_string.h"
#include "EASTL/vector.h"
#include "fesl/associationmanager/associationlisttype.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"   // operator new (MemCategoryID, name, flags), kMemCategory_Online

#include <string.h>
#include "singletons/thenetworkingcore.h"
namespace xcore {

class MemCategoryID;

} // namespace xcore

/// Name of the Plasma association list that holds the recent skaters (each including file has its own
/// copy, as in the binary).
static const char *RECENT_SKATER_PLAYER_LIST_NAME = "recent_players";

namespace Sk8 {
namespace Net {

/// Most players a game invite or a message can be sent to at once.
enum
{
    MAX_NUMBER_OF_INVITABLE_PLAYERS = 8
};

/// Base of the input events: the request's type, which tells the receiver the class.
class InputEvent
{
public:
    InputEventType mType;

    // 0x82C1CA00
    InputEvent(InputEventType type)
        : mType(type)
    {
    }
};

/// Adds players (at most MAX_NUM_RECENT_SKATERS of them) to the recent skaters list.
class InputEvent_AddRecentPlayersToList : public InputEvent
{
public:
    __int64 mUserIds[MAX_NUM_RECENT_SKATERS];
    int mNumberOfPlayers;

    // 0x82C5F7D8
    InputEvent_AddRecentPlayersToList(__int64 userIds[], int numberOfPlayers)
        : InputEvent(IE_AddRecentPlayersToList)
    {
        mNumberOfPlayers = eastl::min_alt(numberOfPlayers, (int)MAX_NUM_RECENT_SKATERS);
        eastl::copy(userIds, userIds + mNumberOfPlayers, mUserIds);
    }
};

/// Cancels a Play Now search.
class InputEvent_CancelPlayNow : public InputEvent
{
public:
    // 0x82C1CC08
    InputEvent_CancelPlayNow()
        : InputEvent(IE_CancelPlayNow)
    {
    }
};

/// Connects to the online service (silently: without the sign-in user interface).
class InputEvent_Connect : public InputEvent
{
public:
    bool mSilent;

    // 0x82C1CA30
    InputEvent_Connect(bool silent)
        : InputEvent(IE_Connect), mSilent(silent)
    {
    }
};

/// Creates an online account, with the user's e-mail choices (EA and third-party offers).
class InputEvent_CreateAccount : public InputEvent
{
public:
    bool mAllowEAEmail;
    bool mAllow3rdEmail;

    // 0x82C1CA10
    InputEvent_CreateAccount(bool allowEAEmail, bool allow3rdEmail)
        : InputEvent(IE_CreateAccount), mAllowEAEmail(allowEAEmail), mAllow3rdEmail(allow3rdEmail)
    {
    }
};

/// Empties the recent skaters list.
class InputEvent_DeleteAllRecentPlayers : public InputEvent
{
public:
    // 0x82C1CD18
    InputEvent_DeleteAllRecentPlayers()
        : InputEvent(IE_DeleteAllRecentPlayers)
    {
    }
};

/// Disconnects from the online service.
class InputEvent_Disconnect : public InputEvent
{
public:
    // 0x82C1CA48
    InputEvent_Disconnect()
        : InputEvent(IE_Disconnect)
    {
    }
};

/// Lists the online games, optionally only those with a game attribute of a value, full ones or not.
class InputEvent_EnumGames : public InputEvent
{
public:
    bool mAllowFull;
    char mAttributeKey[MAX_ATTRIBUTE_NAME_SIZE];
    char mAttributeValue[MAX_ATTRIBUTE_VALUE_SIZE];

    // 0x82C1CA58
    InputEvent_EnumGames(bool allowFull, const char *gameAttributeKey, const char *gameAttributeValue)
        : InputEvent(IE_EnumGames), mAllowFull(allowFull)
    {
        if (gameAttributeKey != NULL)
            rw::core::stdc::StringnCopy(mAttributeKey, gameAttributeKey, MAX_ATTRIBUTE_NAME_SIZE);
        else
            mAttributeKey[0] = '\0';

        if (gameAttributeValue != NULL)
            rw::core::stdc::StringnCopy(mAttributeValue, gameAttributeValue, MAX_ATTRIBUTE_VALUE_SIZE);
        else
            mAttributeValue[0] = '\0';
    }
};

/// Gets the friend list.
class InputEvent_GetFriendList : public InputEvent
{
public:
    // 0x82C1CB98
    InputEvent_GetFriendList()
        : InputEvent(IE_GetFriendList)
    {
    }
};

/// Gets the recent skaters list: owns the Plasma association list type it is read into.
class InputEvent_GetRecentSkatersList : public InputEvent
{
public:
    Fesl::AssociationListType *mAssociationListType;

    // 0x82C1CC18
    InputEvent_GetRecentSkatersList()
        : InputEvent(IE_GetRecentSkatersList)
    {
        mAssociationListType = new (kMemCategory_Online, "Fesl::AssociationListType", EA::Allocator::MEM_PERM)
            Fesl::AssociationListType(RECENT_SKATER_PLAYER_LIST_NAME, 0);
    }

    // 0x82C1CCB0
    ~InputEvent_GetRecentSkatersList()
    {
        delete mAssociationListType;
        mAssociationListType = NULL;
    }
};

/// Gets the players the user is skating with.
class InputEvent_GetSkatingWith : public InputEvent
{
public:
    // 0x82C1CBA8
    InputEvent_GetSkatingWith()
        : InputEvent(IE_GetSkatingWith)
    {
    }
};

/// Grants an achievement to the user.
class InputEvent_GrantAchievement : public InputEvent
{
public:
    AchievementType mAchievementType;

    // 0x82C1CD28
    InputEvent_GrantAchievement(AchievementType type)
        : InputEvent(IE_GrantAchievement), mAchievementType(type)
    {
    }
};

/// Joins an online game (lobby and game ids) as a participant or a spectator.
class InputEvent_JoinGame : public InputEvent
{
public:
    int mLobby;
    int mGame;
    bool mIsParticipant;

    // 0x82C1CAF8
    InputEvent_JoinGame(int lobby, int game, bool isParticipant)
        : InputEvent(IE_JoinGame), mLobby(lobby), mGame(game), mIsParticipant(isParticipant)
    {
    }
};

/// Joins the online game of a game invite.
class InputEvent_JoinGame_GameInvite : public InputEvent
{
public:
    GameInvite mGameInvite;

    // 0x82C1CB38
    InputEvent_JoinGame_GameInvite(const GameInvite &gameInvite)
        : InputEvent(IE_JoinGame_GameInvite), mGameInvite(gameInvite)
    {
    }
};

/// Joins the online game a user is in, as a participant or a spectator.
class InputEvent_JoinGame_UserId : public InputEvent
{
public:
    __int64 mUserId;
    bool mIsParticipant;

    // 0x82C1CB18
    InputEvent_JoinGame_UserId(__int64 userId, bool isParticipant)
        : InputEvent(IE_JoinGame_UserId), mUserId(userId), mIsParticipant(isParticipant)
    {
    }
};

/// Leaves the online game.
class InputEvent_LeaveGame : public InputEvent
{
public:
    // 0x82C1CB88
    InputEvent_LeaveGame()
        : InputEvent(IE_LeaveGame)
    {
    }
};

/// Looks up the online game a user is in.
class InputEvent_LookupGame : public InputEvent
{
public:
    __int64 mUserId;

    // 0x8383A120
    InputEvent_LookupGame(__int64 userId)
        : InputEvent(IE_LookupGame), mUserId(userId)
    {
    }
};

/// Looks up the progression of users (fewer than MAX_STATS_NUM_USERS).
class InputEvent_LookupProgression : public InputEvent
{
public:
    __int64 mUserIds[MAX_STATS_NUM_USERS];
    unsigned int mCount;

    // 0x82C5F8D8 (the #line puts the assert on its original line, 570)
    InputEvent_LookupProgression(__int64 *users, unsigned int count)
        : InputEvent(IE_LookupProgression), mCount(count)
#line 569
    {
        XCORE_ASSERT(count < Net::MAX_STATS_NUM_USERS);
        eastl::copy(users, users + count, mUserIds);
    }
};

/// Starts a Play Now search (quick match: create or find a game, or find a server) with the given
/// protocol, filters and preferences.
class InputEvent_PlayNow : public InputEvent
{
public:
    const char *mProcotol;
    PlayNowType mPlayNowType;
    eastl::vector<Ptr<IPlayNowFilter>,eastl::allocator> mPlayNowFilters;
    eastl::vector<Ptr<IPlayNowIntegerPreference>,eastl::allocator> mPlayNowIntegerPrefs;
    eastl::vector<Ptr<IPlayNowStringPreference>,eastl::allocator> mPlayNowStringPrefs;
    int mMaxPlayers;

    // 0x82C4D048
    InputEvent_PlayNow(const char *proc, PlayNowType type)
        : InputEvent(IE_PlayNow), mProcotol(proc), mPlayNowType(type)
    {
    }
};

/// Request to remove an achievement from the user.
class InputEvent_RemoveAchievement : public InputEvent
{
public:
    AchievementType mAchievementType;

    InputEvent_RemoveAchievement(AchievementType type);
};

/// Removes players (at most MAX_NUM_RECENT_SKATERS of them) from the recent skaters list.
class InputEvent_RemoveRecentPlayersFromList : public InputEvent
{
public:
    __int64 mUserIds[MAX_NUM_RECENT_SKATERS];
    int mNumberOfPlayers;

    // 0x82C5F858
    InputEvent_RemoveRecentPlayersFromList(__int64 userIds[], int numberOfPlayers)
        : InputEvent(IE_RemoveRecentPlayersFromList)
    {
        mNumberOfPlayers = eastl::min_alt(numberOfPlayers, (int)MAX_NUM_RECENT_SKATERS);
        eastl::copy(userIds, userIds + mNumberOfPlayers, mUserIds);
    }
};

/// Request to turn voice chat with a user on or off.
class InputEvent_SetVoiceEnable : public InputEvent
{
public:
    __int64 mUserId;
    bool mIsEnable;

    InputEvent_SetVoiceEnable(__int64 userId, bool isEnable);
};

/// Shows the platform's friend request interface for a user, with a localized message body.
class InputEvent_ShowFriendsRequest : public InputEvent
{
public:
    PlatformData mPlatFormData;
    eastl::fixed_string<char,128,0,eastl::allocator> mLocalizedBody;

    // 0x8383A438
    InputEvent_ShowFriendsRequest(const PlatformData &platformData, const char *localizedBody)
        : InputEvent(IE_ShowFriendsRequest), mPlatFormData(platformData), mLocalizedBody(localizedBody)
    {
    }
};

/// Shows the platform's game invite interface for up to MAX_NUMBER_OF_INVITABLE_PLAYERS users.
class InputEvent_ShowGameInvite : public InputEvent
{
public:
    PlatformData mPlatFormData[MAX_NUMBER_OF_INVITABLE_PLAYERS];
    int mNumberOfPlayers;

    // 0x8383A4F8 (the #line puts the assert on its original line, 360)
    InputEvent_ShowGameInvite(PlatformData platformDataList[], int numberOfPlayers)
        : InputEvent(IE_ShowGameInvite), mNumberOfPlayers(numberOfPlayers)
#line 359
    {
        XCORE_ASSERT(mNumberOfPlayers <= MAX_NUMBER_OF_INVITABLE_PLAYERS);
        eastl::copy(platformDataList, platformDataList + numberOfPlayers, mPlatFormData);
    }
};

/// Shows the platform's gamer card of a user.
class InputEvent_ShowGamerCard : public InputEvent
{
public:
    PlatformData mPlatFormData;

    // 0x82C1CBB8
    InputEvent_ShowGamerCard(const PlatformData &platformData)
        : InputEvent(IE_ShowGamerCard), mPlatFormData(platformData)
    {
    }
};

/// Shows the platform's message interface for up to MAX_NUMBER_OF_INVITABLE_PLAYERS users.
class InputEvent_ShowMessageCompose : public InputEvent
{
public:
    PlatformData mPlatFormData[MAX_NUMBER_OF_INVITABLE_PLAYERS];
    int mNumberOfPlayers;

    // 0x8383A5A8 (the #line puts the assert on its original line, 342)
    InputEvent_ShowMessageCompose(PlatformData platformDataList[], int numberOfPlayers)
        : InputEvent(IE_ShowMessageCompose), mNumberOfPlayers(numberOfPlayers)
#line 341
    {
        XCORE_ASSERT(mNumberOfPlayers <= MAX_NUMBER_OF_INVITABLE_PLAYERS);
        eastl::copy(platformDataList, platformDataList + numberOfPlayers, mPlatFormData);
    }
};

/// Request to show the platform's player review screen for a user.
class InputEvent_ShowPlayerReview : public InputEvent
{
public:
    PlatformData mPlatFormData;

    InputEvent_ShowPlayerReview(const PlatformData &platformData);
};

/// Request to start the online game.
class InputEvent_StartGame : public InputEvent
{
public:
    InputEvent_StartGame();
};

} // namespace Net
} // namespace Sk8

#endif // NET_NETINPUTEVENT_H
