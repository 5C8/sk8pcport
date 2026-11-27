// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net output events: the notifications the online layer sends back to the game's listeners,
/// one class per OutputEventType with the event's data.

#ifndef NET_NETOUTPUTEVENT_H
#define NET_NETOUTPUTEVENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"
#include "netinterfaces.h"
#include "NetPtr.h"
#include "EASTL/fixed_vector.h"

#include <string.h>
#include "main/flow/flowtypes.h"
namespace Fesl {

class GameBrowserGame;
class GameBrowserLobby;
class GameManagerGame;
class PersistedLoginInfo;

} // namespace Fesl

namespace Sk8 {
namespace Net {

/// What a game lookup found: the game's challenge type and key, whether it can be watched, and the
/// lookup's error (a default-constructed one has no challenge and GLE_ERROR).
struct GameDetail
{
    ChallengeType challengeType;
    unsigned __int64 challengeKey;
    bool isWatchable;
    GameLookupError lookupError;

    // 0x82C1CD40
    GameDetail()
        : challengeType(Challenge_Invalid), challengeKey(0xFFFFFFFFFFFFFFFFULL), isWatchable(false),
          lookupError(GLE_ERROR)
    {
    }
};

/// Base of the output events: the event's type, which tells the listener the class.
class OutputEvent
{
public:
    OutputEventType mType;

    // 0x82CBC5A0
    OutputEvent(OutputEventType type)
        : mType(type)
    {
    }
};

/// An achievement was granted to the user.
class OutputEvent_AchievementGranted : public OutputEvent
{
public:
    AchievementType mAchievementType;

    // 0x82CBC9F0
    OutputEvent_AchievementGranted(AchievementType type)
        : OutputEvent(OE_AchievementGranted), mAchievementType(type)
    {
    }
};

/// An achievement was taken from the user.
class OutputEvent_AchievementRemoved : public OutputEvent
{
public:
    AchievementType mAchievementType;

    // 0x82CBCA08
    OutputEvent_AchievementRemoved(AchievementType type)
        : OutputEvent(OE_AchievementRemoved), mAchievementType(type)
    {
    }
};

/// Connected to the online service, with the login the service persisted.
class OutputEvent_Connected : public OutputEvent
{
public:
    const Fesl::PersistedLoginInfo *mInfo;

    // 0x82CBC5C8
    OutputEvent_Connected(const Fesl::PersistedLoginInfo *info)
        : OutputEvent(OE_Connected), mInfo(info)
    {
    }
};

/// Disconnected from the online service, and why.
class OutputEvent_Disconnected : public OutputEvent
{
public:
    enum DisconnectError
    {
        DE_DisconnectedFromEAServer = 0,
        DE_DisconnectedFromServiceProvider = 1,
        DE_DisconnectedByUser = 2,
        DE_DisconnectedBanned = 3,
        DE_DisconnectedForcedLogoff = 4,
    };

    OutputEvent_Disconnected::DisconnectError mErrorCode;

    // 0x82CBC5E0
    OutputEvent_Disconnected(OutputEvent_Disconnected::DisconnectError errorCode)
        : OutputEvent(OE_Disconnected), mErrorCode(errorCode)
    {
    }
};

/// The account creation screen must be shown, with the terms of service to accept.
class OutputEvent_DisplayCreateAccount : public OutputEvent
{
public:
    const char *mTos;

    // 0x82CBC5B0
    OutputEvent_DisplayCreateAccount(const char *tos)
        : OutputEvent(OE_DisplayCreateAccount), mTos(tos)
    {
    }
};

/// An online operation failed: the kind of error and its code.
class OutputEvent_Error : public OutputEvent
{
public:
    OutputErrorType mErrorType;
    int mCode;

    // 0x82CBC5F8
    OutputEvent_Error(OutputErrorType errorType, int errorCode)
        : OutputEvent(OE_Error), mErrorType(errorType), mCode(errorCode)
    {
    }
};

/// The user's friends (answer to InputEvent_GetFriendList).
class OutputEvent_FriendList : public OutputEvent
{
    typedef eastl::vector<NetUserData,eastl::allocator> NetFriendDataList;
public:
    eastl::vector<NetUserData,eastl::allocator> mFriendList;

    // 0x82CD5FC0
    OutputEvent_FriendList()
        : OutputEvent(OE_FriendList)
    {
    }
};

/// What a game lookup found (answer to InputEvent_LookupGame).
class OutputEvent_GameDetail : public OutputEvent
{
public:
    GameDetail mGameInfo;

    // 0x82CBC9A0
    OutputEvent_GameDetail(GameDetail gameInfo)
        : OutputEvent(OE_GameDetail), mGameInfo(gameInfo)
    {
    }
};

/// Joining a game failed: the error and the reason codes.
class OutputEvent_GameJoinFailed : public OutputEvent
{
public:
    int mError;
    int mReason;

    // 0x82CBC638
    OutputEvent_GameJoinFailed(int err, int reason)
        : OutputEvent(OE_GameJoinFailed), mError(err), mReason(reason)
    {
    }
};

/// Joined a game (the game manager's game object), and whether the game is to be uploaded.
class OutputEvent_GameJoined : public OutputEvent
{
public:
    Fesl::GameManagerGame *mGame;
    bool mUploadGame;

    // 0x82CBC618
    OutputEvent_GameJoined(Fesl::GameManagerGame *game, bool uploadGame)
        : OutputEvent(OE_GameJoined), mGame(game), mUploadGame(uploadGame)
    {
    }
};

/// Left the game, and why.
class OutputEvent_GameLeft : public OutputEvent
{
public:
    enum LeaveGameReason
    {
        LGR_Lost_Connection = 0,
        LGR_Game_Destroyed = 1,
        LGR_Leave_Game_Completed = 2,
    };

    OutputEvent_GameLeft::LeaveGameReason mReason;

    // 0x82CBC698
    OutputEvent_GameLeft(OutputEvent_GameLeft::LeaveGameReason reason)
        : OutputEvent(OE_GameLeft), mReason(reason)
    {
    }
};

/// The games a game search found (room for 4 in place; more are allocated).
class OutputEvent_GameList : public OutputEvent
{
    typedef eastl::fixed_vector<Fesl::GameBrowserGame *,4,1,eastl::allocator> GameList;
public:
    eastl::fixed_vector<Fesl::GameBrowserGame *,4,1,eastl::allocator> mGameList;

    // 0x82CE5368
    OutputEvent_GameList()
        : OutputEvent(OE_GameList)
    {
    }
};

/// The user's place in a full game's join queue changed.
class OutputEvent_GameQueuePositionUpdate : public OutputEvent
{
public:
    int mPosition;
    int mQueueSize;

    // 0x82CBC678
    OutputEvent_GameQueuePositionUpdate(int position, int queueSize)
        : OutputEvent(OE_GameQueuePositionUpdate), mPosition(position), mQueueSize(queueSize)
    {
    }
};

/// The game to join was full: the user waits in its join queue, at this position.
class OutputEvent_GameQueued : public OutputEvent
{
public:
    int mPosition;
    int mQueueSize;

    // 0x82CBC658
    OutputEvent_GameQueued(int position, int queueSize)
        : OutputEvent(OE_GameQueued), mPosition(position), mQueueSize(queueSize)
    {
    }
};

/// The user left a game's join queue.
class OutputEvent_GameQueuedLeft : public OutputEvent
{
public:
    // 0x82CBC6B0
    OutputEvent_GameQueuedLeft()
        : OutputEvent(OE_GameQueuedLeft)
    {
    }
};

/// The game started.
class OutputEvent_GameStart : public OutputEvent
{
public:
    // 0x82CBC7D0
    OutputEvent_GameStart()
        : OutputEvent(OE_GameStart)
    {
    }
};

/// The lobbies the game browser found (room for 4 in place; more are allocated).
class OutputEvent_LobbyList : public OutputEvent
{
    typedef eastl::fixed_vector<Fesl::GameBrowserLobby *,4,1,eastl::allocator> LobbyList;
public:
    eastl::fixed_vector<Fesl::GameBrowserLobby *,4,1,eastl::allocator> mLobbyList;

    // 0x82CE5320
    OutputEvent_LobbyList()
        : OutputEvent(OE_LobbyList)
    {
    }
};

/// A user became the user's friend.
class OutputEvent_OnFriendAdded : public OutputEvent
{
public:
    NetUserData mUserData;

    // 0x82CBC858
    OutputEvent_OnFriendAdded(NetUserData userData)
        : OutputEvent(OE_OnFriendAdded), mUserData(userData)
    {
    }
};

/// A user is no longer the user's friend.
class OutputEvent_OnFriendRemoved : public OutputEvent
{
public:
    NetUserData mUserData;

    // 0x82CBC8D0
    OutputEvent_OnFriendRemoved(NetUserData userData)
        : OutputEvent(OE_OnFriendRemoved), mUserData(userData)
    {
    }
};

/// An online transaction was canceled.
class OutputEvent_OnTransactionCanceled : public OutputEvent
{
public:
    Ptr<ITransaction> mTransaction;

    OutputEvent_OnTransactionCanceled(const Ptr<ITransaction> &transaction);
};

/// A transaction completed; the event holds a reference to it.
class OutputEvent_OnTransactionComplete : public OutputEvent
{
public:
    Ptr<ITransaction> mTransaction;

    // 0x82CCD648
    OutputEvent_OnTransactionComplete(const Ptr<ITransaction> &transData)
        : OutputEvent(OE_OnTransactionCompleted), mTransaction(transData)
    {
    }
};

/// A user's online presence changed.
class OutputEvent_OnUserPresenceUpdated : public OutputEvent
{
public:
    NetUserData mUserData;

    // 0x82CBC7E0
    OutputEvent_OnUserPresenceUpdated(NetUserData fromUser)
        : OutputEvent(OE_OnUserPresenceUpdated), mUserData(fromUser)
    {
    }
};

/// Play Now found a game to join: the result, the lobby and the game.
class OutputEvent_PlayNowJoinGame : public OutputEvent
{
public:
    PlayNowResult mResult;
    int mLobby;
    int mGameRef;

    // 0x82CBC960
    OutputEvent_PlayNowJoinGame(PlayNowResult result, int lobby, int game)
        : OutputEvent(OE_PlayNowJoinGame), mResult(result), mLobby(lobby), mGameRef(game)
    {
    }
};

/// A Play Now search ended with this result.
class OutputEvent_PlayNowResult : public OutputEvent
{
public:
    PlayNowResult mResult;

    // 0x82CBC948
    OutputEvent_PlayNowResult(PlayNowResult result)
        : OutputEvent(OE_PlayNowResult), mResult(result)
    {
    }
};

/// A player joined the game, as a skater or as an observer.
class OutputEvent_PlayerJoin : public OutputEvent
{
public:
    NetUserData mPlayer;
    bool mIsObserver;

    // 0x82CBC6C0
    OutputEvent_PlayerJoin(NetUserData player, bool isObserver)
        : OutputEvent(OE_PlayerJoin), mPlayer(player), mIsObserver(isObserver)
    {
    }
};

/// A player left the game, and why.
class OutputEvent_PlayerLeave : public OutputEvent
{
public:
    NetUserData mPlayer;
    int mReason;

    // 0x82CBC748
    OutputEvent_PlayerLeave(NetUserData player, int reason)
        : OutputEvent(OE_PlayerLeave), mPlayer(player), mReason(reason)
    {
    }
};

/// The players the user is skating with (answer to InputEvent_GetSkatingWith).
class OutputEvent_PlayersSkatingWith : public OutputEvent
{
    typedef eastl::vector<NetUserData,eastl::allocator> NetFriendDataList;
public:
    eastl::vector<NetUserData,eastl::allocator> mPlayerList;

    // 0x82CD5FF8
    OutputEvent_PlayersSkatingWith()
        : OutputEvent(OE_PlayersSkatingWith)
    {
    }
};

/// The user reached a new level in one of the progressions.
class OutputEvent_ProgressionLevelChange : public OutputEvent
{
public:
    ProgressionType mProgressionType;
    ProgressionLevel mProgressionLevel;

    // 0x82CBCA20
    OutputEvent_ProgressionLevelChange(ProgressionType type, ProgressionLevel level)
        : OutputEvent(OE_ProgressionLevelChange), mProgressionType(type), mProgressionLevel(level)
    {
    }
};

/// The results of a progression lookup (answer to InputEvent_LookupProgression).
class OutputEvent_ProgressionLookup : public OutputEvent
{
public:
    const ProgressionLookupResult *mResults;
    unsigned int mCount;

    // 0x82CBCA40
    OutputEvent_ProgressionLookup(const ProgressionLookupResult *results, unsigned int count)
        : OutputEvent(OE_ProgressionLookup), mResults(results), mCount(count)
    {
    }
};

/// The recent skaters list was loaded, deleted or added to, with the operation's error code.
class OutputEvent_RecentSkatersListUpdated : public OutputEvent
{
public:
    enum AssociationEventType
    {
        AET_Loaded = 0,
        AET_Deleted = 1,
        AET_Added = 2,
    };

    OutputEvent_RecentSkatersListUpdated::AssociationEventType mAssociationEventType;
    int mErrorCode;

    // 0x82CBC980
    OutputEvent_RecentSkatersListUpdated(OutputEvent_RecentSkatersListUpdated::AssociationEventType aType, int err)
        : OutputEvent(OE_RecentSkatersListUpdated), mAssociationEventType(aType), mErrorCode(err)
    {
    }
};

/// The list of players of the game changed.
class OutputEvent_UpdatePlayersList : public OutputEvent
{
public:
    OutputEvent_UpdatePlayersList();
};

} // namespace Net
} // namespace Sk8

#endif // NET_NETOUTPUTEVENT_H
