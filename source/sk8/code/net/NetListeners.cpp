// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's Plasma (Fesl) listeners: connection, game browser, game manager, messenger, association and achievement callbacks as Sk8::Net output events.

#include "netlisteners.h"

#include "net.h"
#include "netachievements.h"
#include "netchallenge.h"
#include "netprogression.h"
#include "netversion.h"
#include "NetUtil.h"
#include "fe/systemhud.hpp"
#include "fesl/error.h"
#include "fesl/achievementmanager/achievementaward.h"
#include "fesl/achievementmanager/achievementlevel.h"
#include "fesl/achievementmanager/achievementlist.h"
#include "fesl/achievementmanager/achievementmanager.h"
#include "fesl/gamebrowser/gamebrowser.h"
#include "fesl/gamebrowser/gamebrowsergamelist.h"
#include "fesl/gamebrowser/gamebrowserlobby.h"
#include "net/xbox2/netutil.h"
#include "scaffold/attrib/attribsysutils.h"
#include <string.h>

namespace Sk8 {
namespace Net {
enum { kSignInErrorUnderage = 252, kSignInErrorCreateAccount = 253 };    // OE_ERROR_SIGN_IN_ERROR codes of OnConnectionCreateAccountError
enum { kMaxLookupUsers = 100, kMaxLookupResults = 200 };                // owners and results of one progression lookup

// The functions that print or assert sit on the binary's lines (__LINE__); #line keeps the original
// file's numbering after this file's longer include list.
#line 22
// 0x82CBFAA0
void DefConnectionListener::OnConnectionReady(const Fesl::PersistedLoginInfo *persistedLoginInfo)
{
    mBroadcaster->BroadcastEvent(OutputEvent_Connected(persistedLoginInfo), NULL);
}

// 0x82CD6F30
void DefConnectionListener::OnConnectionProfileSelected()
{
    if (IsUserGuest(XenonSystemHudMonitor::GetUserIndex()))
    {


        XCORE_PRINT("Plasma", "===>OnConnectionProfileSelected, user can not play online\n");
        mBroadcaster->BroadcastEvent(OutputEvent_Error(OE_ERROR_CONNECTION_FAILED, CE_ServiceProvider_NotValidProfile), NULL);
    }
    else
    {
        Fesl::HubSingle::ConnInstance()->ProfileSelectedHandlingFinished();
    }
}

/**
  \brief Connecting failed: reports the reason as a ConnectionError.
  \param err  The Fesl connection error.
*/
// 0x82CBFAF8
void DefConnectionListener::OnConnectionFail(int err)









{
    XCORE_PRINT("Plasma", "INFO: OnConnectionFail (%d)\n", err);

    ConnectionError error;
    switch (err)
    {
        // (The PS3 "no network connection" error is reported as a busy service.)
        case Fesl::CONN_ERR_PS3_NO_NETWORK_CONNECTION:
        case Fesl::CONN_ERR_XBL_SERVICE_BUSY:
            error = CE_ServiceProvider_Busy;
            break;

        case Fesl::CONN_ERR_PS3NP_NO_VALID_PROFILE:
        case Fesl::CONN_ERR_XBL_NO_VALID_PROFILE:
            error = CE_ServiceProvider_NotValidProfile;
            break;

        case Fesl::CONN_ERR_PS3NP_NOT_AVAILABLE:
        case Fesl::CONN_ERR_XBL_NOT_AVAILABLE:
            error = CE_ServiceProvider_NotAvailable;
            break;

        case Fesl::CONN_ERR_XBL_UPDATE_REQUIRED:
            error = CE_ServiceProvider_UpdateRequired;
            break;

        case Fesl::CONN_ERR_CONNECT_FAILED:
            error = CE_ConectionFailed;
            break;

        default:
            error = CE_Unknown;
            break;
    }

    mBroadcaster->BroadcastEvent(OutputEvent_Error(OE_ERROR_CONNECTION_FAILED, error), NULL);
}

// 0x82CBFD48
void DefConnectionListener::OnConnectionLoginAccountError(int err)






{
    XCORE_PRINT("Plasma", "INFO: OnConnectionLoginAccountError");
    mBroadcaster->BroadcastEvent(OutputEvent_Error(OE_ERROR_SIGN_IN_ERROR, err), NULL);
}

// 0x82D03450
void DefConnectionListener::OnConnectionCreateAccountError(int err, int numValidationErrors, const Fesl::NameValuePair<int> *validationErrors)
{
    XCORE_PRINT("Plasma", "INFO: OnConnectionLoginAccountError");
    if (err == Fesl::ACCOUNT_ERR_INVALID_BIRTHDATE)
    {
        XCORE_PRINT("Plasma", "ERROR: User's age is less than the minimum age required (13 or more in some countries)\n");
        mBroadcaster->BroadcastEvent(OutputEvent_Error(OE_ERROR_SIGN_IN_ERROR, kSignInErrorUnderage), NULL);
    }
    else
    {
        XCORE_PRINT("Plasma", "ERROR: generic create account error: %d)\n", err);
        mBroadcaster->BroadcastEvent(OutputEvent_Error(OE_ERROR_SIGN_IN_ERROR, kSignInErrorCreateAccount), NULL);
    }

    // No account: drop the connection.
    InputEvent_Disconnect disconnectEvent;
    SingletonHolder<Network, DynamicMemorySingletonTypeTraits<Network> >::Get().PostEvent(disconnectEvent);
}

// 0x82CBFDF8
void DefConnectionListener::OnConnectionDisconnect()
{
    XCORE_PRINT("Plasma", "INFO: OnConnectionDisconnect");
    mBroadcaster->BroadcastEvent(OutputEvent_Disconnected(OutputEvent_Disconnected::DE_DisconnectedByUser), NULL);
}

/** \brief The connection was lost: reports why as a DisconnectError. */
// 0x82CBFE98
void DefConnectionListener::OnConnectionLost(int err)
{
    XCORE_PRINT("Plasma", "INFO: OnConnectionLost => reason: %d\n", err);

    OutputEvent_Disconnected::DisconnectError error;
    switch (err)
    {
        case Fesl::CONN_ERR_PS3NP_NOT_AVAILABLE:
        case Fesl::CONN_ERR_XBL_NOT_AVAILABLE:
            error = OutputEvent_Disconnected::DE_DisconnectedFromServiceProvider;
            break;

        case Fesl::CONN_ERR_BANNED:
            error = OutputEvent_Disconnected::DE_DisconnectedBanned;
            break;

        case Fesl::CONN_ERR_SERVER_FORCED_LOGOFF:
            error = OutputEvent_Disconnected::DE_DisconnectedForcedLogoff;
            break;

        default:
            error = OutputEvent_Disconnected::DE_DisconnectedFromEAServer;
            break;
    }

    mBroadcaster->BroadcastEvent(OutputEvent_Disconnected(error), NULL);
}

// 0x82CC00B0
void DefConnectionListener::OnConnectionDisplayCreateAccount(const char *tosText, const Fesl::CreateAccountCountryList *countryList)
{
    mBroadcaster->BroadcastEvent(OutputEvent_DisplayCreateAccount(tosText), NULL);
}

// 0x82CC0108
void DefConnectionListener::OnPS3ConnectionNpBasicEvent(int event, int retCode, unsigned int reqId)
{
}

// 0x82CC0110
void DefConnectionListener::OnPS3ConnectionNpBasicEventData(int event, const SceNpUserInfo *userInfo, void *data, unsigned int dataSize)
{
}

/**
  \brief The lobby list arrived: broadcasts the lobbies (or the error).
  \param err  Fesl::ERR_OK or the error.
*/
// 0x82CF6B10
void DefGameBrowserListener::OnLobbyList(int err)












{
    if (err == Fesl::ERR_OK)
    {
        OutputEvent_LobbyList lobbylist;
        Fesl::GameBrowser *gameBrowser = Fesl::HubSingle::Instance()->GetGameBrowser();
        const int lobbyCount = gameBrowser->GetLobbyCount();
        for (int i = 0; i < lobbyCount; ++i)
        {
            Fesl::GameBrowserLobby *lobby = gameBrowser->GetLobbyByIndex(i);
            XCORE_ASSERT(lobby);
            lobbylist.mLobbyList.push_back(lobby);
        }

        mBroadcaster->BroadcastEvent(lobbylist, NULL);
    }
    else
    {
        OutputEvent_Error error(OE_ERROR_ONLOBBYLIST, err);
        mBroadcaster->BroadcastEvent(error, NULL);
    }
}

/**
  \brief A game lookup finished: broadcasts the game's challenge type and key and whether it can be
         watched, or why the lookup failed.
  \param game  The game found (NULL when not found).
  \param userInfo  The lookup's user key (unused).
  \param err   Fesl::ERR_OK or the error.
*/
// 0x82CC0118
void DefGameBrowserListener::OnLookupGameComplete(Fesl::GameBrowserGame *game, const Fesl::LookupByUserKey *userInfo, int err)

















{
    XCORE_PRINT("Plasma", "INFO: DefGameBrowserListener::OnLookupGameComplete, err=%d\n", err);
    GameDetail gameInfo;

    if (err == Fesl::GAMEBROWSER_ERR_GAME_NOT_FOUND)
    {

        XCORE_PRINT("Plasma", "ERROR: DefGameBrowserListener::OnLookupGameComplete, Game Not Found!\n");
        gameInfo.lookupError = GLE_GAME_NOT_FOUND;
    }
    else if (err != Fesl::ERR_OK || game == NULL)
    {
        XCORE_PRINT("Plasma", "ERROR: DefGameBrowserListener::OnLookupGameComplete, game is NULL\n");
        gameInfo.lookupError = GLE_ERROR;
    }
    else
    {
        if (game->GetAttribute(GetAttributeName(Attribute_ChallengeType)) != NULL)
            gameInfo.challengeType = GetChallengeType(game->GetAttribute(GetAttributeName(Attribute_ChallengeType)));

        if (game->GetAttribute(GetAttributeName(Attribute_ChallengeKey)) != NULL)
            AttribSysUtils::StringToKey(game->GetAttribute(GetAttributeName(Attribute_ChallengeKey)), gameInfo.challengeKey);

        if (game->GetAttribute(GetAttributeName(Attribute_AcceptObservers)) != NULL &&
            rw::core::stdc::StringCompare(game->GetAttribute(GetAttributeName(Attribute_AcceptObservers)), "true") == 0)
        {
            gameInfo.isWatchable = true;
        }

        gameInfo.lookupError = GLE_NO_ERROR;
    }

    mBroadcaster->BroadcastEvent(OutputEvent_GameDetail(gameInfo), NULL);
}

/** \brief A lobby's game list arrived: broadcasts the games (or the error). */
// 0x82CF6CF8
void DefGameBrowserListener::OnGameList(Fesl::GameBrowserLobby *lobby, int err)


{
    if (err == Fesl::ERR_OK && lobby != NULL)
    {
        OutputEvent_GameList gamelist;
        Fesl::GameBrowserGameList *gameList = lobby->GetGameList();
        const int gameCount = gameList->GetGameCount();
        for (int i = 0; i < gameCount; ++i)
        {
            Fesl::GameBrowserGame *game = gameList->GetGameByIndex(i);
            XCORE_ASSERT(game);
            gamelist.mGameList.push_back(game);
        }
        mBroadcaster->BroadcastEvent(gamelist, NULL);
    }
    else
    {
        OutputEvent_Error error(OE_ERROR_ONGAMELIST, err);
        mBroadcaster->BroadcastEvent(error, NULL);
    }
}

/** \brief Joining a game finished: on success turns voice on (with voice hardware) and broadcasts the game, flagged for upload when it runs this game's file server protocol version. */
// 0x82CC03D8
void DefGameManagerListener::OnGameJoined(Fesl::GameManagerGame *game, int err, int denialReason, const Fesl::DecodingBuffer *buf)
{
    if (err == Fesl::ERR_OK)
    {
        XCORE_SPAM("INFO: DefGameBrowserListener::OnGameJoined\n");

        bool uploadGame = false;
        Fesl::GameBrowserGame *browserGame = GetGameBrowser()->GetGameByRef(game->GetLobbyRef(), game->GetGameRef());
        if (browserGame != NULL)
            uploadGame = strcmp(browserGame->GetGameProtocolVersion(), GetFileServerProtocolVersion()) == 0;

        if (game->IsLocalVoipHWAvailable())
            game->SetSendingVoiceEnabled(true);

        OutputEvent_GameJoined event(game, uploadGame);
        mBroadcaster->BroadcastEvent(event, NULL);
    }
    else
    {
        OutputEvent_GameJoinFailed event(err, denialReason);
        mBroadcaster->BroadcastEvent(event, NULL);
    }
}

/** \brief Queued for a full game. (Both the position and the queue size are read with GetQueuePosition, as shipped.) */
// 0x82CC05A0
void DefGameManagerListener::OnGameQueued(Fesl::GameManagerQueuedGame *game)




{
    OutputEvent_GameQueued event(game->GetQueuePosition(), game->GetQueuePosition());
    mBroadcaster->BroadcastEvent(event, NULL);
}

// 0x82CC0638
void DefGameManagerListener::OnQueuePositionUpdated(Fesl::GameManagerQueuedGame *game)

{
    OutputEvent_GameQueuePositionUpdate event(game->GetQueuePosition(), game->GetQueuePosition());
    mBroadcaster->BroadcastEvent(event, NULL);
}

// 0x82CC06D0
void DefGameManagerListener::OnLeaveQueuedGameComplete(Fesl::GameManagerQueuedGame *game)

{
    OutputEvent_GameQueuedLeft event;
    mBroadcaster->BroadcastEvent(event, NULL);
}

/** \brief This machine created a game: broadcasts it as joined (no upload). */
// 0x82CC0720
void DefGameManagerListener::OnGameCreated(Fesl::GameManagerHostedGame *game, int err)
{
    if (err == Fesl::ERR_OK)
    {
        Fesl::GameManager *gm = Fesl::HubSingle::Instance()->GetGameManager();
        XCORE_ASSERT(gm->GetGame());

        OutputEvent_GameJoined event(gm->GetGame(), false);
        mBroadcaster->BroadcastEvent(event, NULL);
    }
}

// 0x82CC0820
void DefGameManagerListener::OnLeaveGameComplete()
{
    XCORE_PRINT("Plasma", "INFO: OnLeaveGameComplete \n");
    OutputEvent_GameLeft event(OutputEvent_GameLeft::LGR_Leave_Game_Completed);
    mBroadcaster->BroadcastEvent(event, NULL);
}

// 0x82CC08C0
void DefGameManagerListener::OnGameDisconnected(int reason)

{
    XCORE_PRINT("Plasma", "INFO: OnGameDisconnected -> reason:%d\n", reason);
    OutputEvent_GameLeft event(OutputEvent_GameLeft::LGR_Lost_Connection);
    mBroadcaster->BroadcastEvent(event, NULL);
}

// 0x82CC0968
void DefGameManagerListener::OnGameDestroyed()

{
    XCORE_PRINT("Plasma", "INFO: OnGameDestroyed \n");
    OutputEvent_GameLeft event(OutputEvent_GameLeft::LGR_Game_Destroyed);
    mBroadcaster->BroadcastEvent(event, NULL);
}

// 0x82CD7030
void DefGameManagerListener::OnPlayerJoin(Fesl::GameManagerPlayer *player)

{
    NetUserData thePlayer;
    PopulateNetFriendData(thePlayer, player);
    mBroadcaster->BroadcastEvent(OutputEvent_PlayerJoin(thePlayer, player->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_OBSERVER), NULL);
    XCORE_SPAM("INFO:: DefGameManagerListener::OnPlayerJoin id:%d, name:%s \n", thePlayer.userId, thePlayer.name);
}

// 0x82CD7140
void DefGameManagerListener::OnPlayerLeave(Fesl::GameManagerPlayer *player, int reason)

{
    NetUserData thePlayer;
    PopulateNetFriendData(thePlayer, player);
    mBroadcaster->BroadcastEvent(OutputEvent_PlayerLeave(thePlayer, reason), NULL);

    XCORE_SPAM("INFO:: DefGameManagerListener::OnPlayerLeave id:%d, name:%s \n", thePlayer.userId, thePlayer.name);
}

// 0x82CC0A08
void DefGameManagerListener::OnSpeakingStatusChanged(Fesl::GameManagerPlayer *player, Fesl::GameManagerSpeakerStatus status)
{
}

// 0x82CC0A10
void DefGameManagerListener::OnGameStart(int err)













{
    if (err != Fesl::ERR_OK)
        mBroadcaster->BroadcastEvent(OutputEvent_Error(OE_ERROR_ONGAMESTART, err), NULL);
    else
        mBroadcaster->BroadcastEvent(OutputEvent_GameStart(), NULL);
}

/** \brief A user's presence changed: broadcasts the user's data with the presence. */
// 0x82CCDB90
void DefMessengerListener::OnUserPresenceUpdate(Fesl::PlasmaUser *from)




{

    XCORE_ASSERT(from != NULL);
    if (from != NULL)
    {
        NetUserData data;
        PopulateNetFriendData(data, from);
        GetPresence(from, data);
        mBroadcaster->BroadcastEvent(OutputEvent_OnUserPresenceUpdated(data), NULL);
    }
}

/** \brief A friend was added: broadcasts the friend's data with the presence. */
// 0x82CCDCA8
void DefMessengerListener::OnAddFriend(Fesl::CommFriend *player, int err)


























{
    NetUserData data;
    if (player != NULL)
    {
        data.index = 0;
        PopulateNetFriendData(data, player->GetUser());
        GetPresence(player->GetUser(), data);
        mBroadcaster->BroadcastEvent(OutputEvent_OnFriendAdded(data), NULL);
    }
    else
    {
        XCORE_SPAM("ERROR: OutputEvent_OnFriendAdded event, the user is NULL\n");
    }
}

/** \brief A friend was removed: broadcasts the friend's data with the presence. */
// 0x82CCDDF8
void DefMessengerListener::OnRemoveFriend(Fesl::CommFriend *player, int err)
{
    NetUserData data;
    if (player != NULL)
    {
        data.index = 0;
        PopulateNetFriendData(data, player->GetUser());
        GetPresence(player->GetUser(), data);
        mBroadcaster->BroadcastEvent(OutputEvent_OnFriendRemoved(data), NULL);
    }
    else
    {
        XCORE_SPAM("ERROR: OutputEvent_OnFriendRemoved event, the user is NULL\n");
    }
}

// 0x82CC0A90
void DefAssociationManagerListener::OnListLoaded(const Fesl::AssociationList *list, int err)





























{
    XCORE_PRINT("Plasma", "INFO: DefAssociationManagerListener::OnListLoaded err:%d\n", err);
    mBroadcaster->BroadcastEvent(OutputEvent_RecentSkatersListUpdated(OutputEvent_RecentSkatersListUpdated::AET_Loaded, err), NULL);
}

// 0x82CC0B40
void DefAssociationManagerListener::OnAssociationsDeleted(const Fesl::AssociationList *list, const Fesl::AssociationListOutcomeCollection *outcomes, int err)

{
    XCORE_PRINT("Plasma", "INFO: DefAssociationManagerListener::OnAssociationsDeleted err:%d\n", err);
    mBroadcaster->BroadcastEvent(OutputEvent_RecentSkatersListUpdated(OutputEvent_RecentSkatersListUpdated::AET_Deleted, err), NULL);
}

// 0x82CC0BF8
void DefAssociationManagerListener::OnAssociationsAdded(const Fesl::AssociationList *list, const Fesl::AssociationListOutcomeCollection *outcomes, int err)

{
    XCORE_PRINT("Plasma", "INFO: DefAssociationManagerListener::OnAssociationsAdded err:%d\n", err);
    mBroadcaster->BroadcastEvent(OutputEvent_RecentSkatersListUpdated(OutputEvent_RecentSkatersListUpdated::AET_Added, err), NULL);
}

/**
  \brief A progression sequence changed: re-evaluates the achievements of its progression type and
         broadcasts the new level.
  \param seq          The sequence.
  \param broadcaster  Where to send the event.
*/
// 0x82D04AA8
void UpdateSequence(Fesl::AchievementLevelSequence *seq, IEventBroadcaster *broadcaster)
{
    const ProgressionType type = GetProgressionType(seq->GetId());
    if (type != PT_Invalid)
    {
        EvaluateAchievements(type);
        broadcaster->BroadcastEvent(OutputEvent_ProgressionLevelChange(type, GetMyProgression(type)), NULL);
    }
}

// 0x82CD7228
void DefAchievementManagerListener::ClearLookups()
{
    mInLookup = false;
    mUsers.clear();
}

/** \brief Queues users whose progression to look up; starts a lookup unless one is running. */
// 0x82D002B0
void DefAchievementManagerListener::DoLookup(const __int64 *users, unsigned int count)
{
    eastl::copy(users, users + count, eastl::back_inserter(mUsers));
    if (!mInLookup && !mUsers.empty())
        DoLookupInternal();
}

/** \brief Looks up the progression sequences of every queued user (OnLookUpSequencesComplete gets the result). */
// 0x82CD7248
void DefAchievementManagerListener::DoLookupInternal()

{
    XCORE_ASSERT(!mInLookup && !mUsers.empty());

    Fesl::AchievementManager *achievementManager = Fesl::HubSingle::Instance()->GetAchievementManager();
    if (achievementManager != NULL)
    {
        const char *groupIds[PT_Count];
        for (int type = 0; type < PT_Count; ++type)
            groupIds[type] = GetProgressionId((ProgressionType)type);

        Fesl::Owner owners[kMaxLookupUsers];
        const unsigned int ownerCount = mUsers.size();
        for (unsigned int i = 0; i < ownerCount; ++i)
            owners[i] = Fesl::Owner(mUsers[i], Fesl::kOwnerTypeUser);

        mUsers.clear();
        mInLookup = true;
        achievementManager->LookUpSequencesById(owners, ownerCount, groupIds, PT_Count);
    }
    else
    {
        mUsers.clear();
        mInLookup = false;
    }
}

// 0x82D04B58
void DefAchievementManagerListener::OnPromote(Fesl::AchievementLevelSequence *seq, int err)
{
    UpdateSequence(seq, mBroadcaster);
}

// 0x82D04B70
void DefAchievementManagerListener::OnDemote(Fesl::AchievementLevelSequence *seq, int err)
{
    UpdateSequence(seq, mBroadcaster);
}

// 0x82CC0CB0
void DefAchievementManagerListener::OnLookUpSequenceHistoryComplete(Fesl::AchievementLevelSequence *seq, int err)
{
}

// 0x82CC0CB8
void DefAchievementManagerListener::OnLookUpAwardHistoryComplete(Fesl::AchievementAward *award, int err)
{
}

// 0x82CCDF48
void DefAchievementManagerListener::OnGrant(Fesl::AchievementAward *award, int err)













{
    const AchievementType type = GetAchievementType(award->GetAwardId());
    XCORE_ASSERT(type != AT_Invalid);
    if (type != AT_Invalid)
    {
        XCORE_SPAM("Achievement %s unlocked!\n", GetAchievementDisplayName(type));
        mBroadcaster->BroadcastEvent(OutputEvent_AchievementGranted(type), NULL);
    }
}

// 0x82CCE058
void DefAchievementManagerListener::OnRemove(Fesl::AchievementAward *award, int err)

{
    const AchievementType type = GetAchievementType(award->GetAwardId());
    XCORE_ASSERT(type != AT_Invalid);
    if (type != AT_Invalid)
        mBroadcaster->BroadcastEvent(OutputEvent_AchievementRemoved(type), NULL);
}

// 0x82CC0CC0
void DefAchievementManagerListener::OnLookUpAwardGroupHistoryComplete(Fesl::AchievementAwardGroup *group, int err)
{
}

// 0x82CC0CC8
void DefAchievementManagerListener::OnLookUpAwardsComplete(int err)
{
}

/**
  \brief The progression lookup finished: broadcasts each looked-up user's progression level, then
         starts the next lookup if users were queued meanwhile.
*/
// 0x82CD7448
void DefAchievementManagerListener::OnLookUpSequencesComplete(int err)


{
    ProgressionLookupResult results[kMaxLookupResults];
    unsigned int count = 0;

    Fesl::AchievementManager *achievementManager = Fesl::HubSingle::Instance()->GetAchievementManager();
    if (achievementManager != NULL)
    {
        Fesl::AchievementLevelSequenceList *sequences = achievementManager->GetSequenceList();
        for (int i = 0; i < sequences->GetCount(); ++i)
        {
            Fesl::AchievementLevelSequence *seq = sequences->GetByIndex(i);
            const ProgressionType type = GetProgressionType(seq->GetId());
            if (type != PT_Invalid)
            {
                XCORE_ASSERT(count < xLENGTHOF(results));
                results[count].userId = seq->GetOwner()->GetId();
                results[count].progressionType = type;

                // Sequence level -1 (none) is PL_Unknown, level 0 PL_Amateur, ...
                const int level = seq->GetCurrentLevel();
                results[count].progressionLevel = (ProgressionLevel)((level != -1) ? level + 1 : PL_Unknown);
                ++count;
            }
        }

        achievementManager->DropSequenceList();
    }

    mInLookup = false;
    mBroadcaster->BroadcastEvent(OutputEvent_ProgressionLookup(results, count), NULL);

    if (!mUsers.empty())
        DoLookupInternal();
}

// 0x82CC0CD0
void DefAchievementManagerListener::OnAwardsGranted(Fesl::AchievementAwardList *awardsGranted, int err, Fesl::AwardErrorMap *map)
{
}

// 0x82CC0CD8
void DefAchievementManagerListener::OnAwardsRemoved(Fesl::AchievementAwardList *awardsRemoved, int err, Fesl::AwardErrorMap *map)
{
}

/** \brief Sequences were promoted: updates each one (UpdateSequence). */
// 0x82D04B88
void DefAchievementManagerListener::OnPromoteInSequenceComplete(Fesl::AchievementLevelSequenceList *seqList, int err, Fesl::SequenceErrorMap *map)
{
    for (int i = 0; i < seqList->GetCount(); ++i)
        UpdateSequence(seqList->GetByIndex(i), mBroadcaster);
}

/** \brief Sequences were demoted: updates each one (UpdateSequence). */
// 0x82D04C98
void DefAchievementManagerListener::OnDemoteInSequenceComplete(Fesl::AchievementLevelSequenceList *seqList, int err, Fesl::SequenceErrorMap *map)
{
    for (int i = 0; i < seqList->GetCount(); ++i)
        UpdateSequence(seqList->GetByIndex(i), mBroadcaster);
}

} // namespace Net
} // namespace Sk8
