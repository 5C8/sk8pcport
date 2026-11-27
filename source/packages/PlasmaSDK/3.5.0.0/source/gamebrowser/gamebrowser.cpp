// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameBrowserImpl: the game browser (lobby and game lists, game lookups, ping sites, Play Now).

#include "fesl/gamebrowser/playnowoptions.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/ariesconn.h"
#include "fesl/internal/communicator/plasmausermanagerimpl.h"
#include "fesl/internal/gamebrowser/gamebrowserlobbyimpl.h"
#include "fesl/internal/gamebrowser/upnpimpl.h"
#include "fesl/internal/gamemanager/lantheaterinterceptor.h"
#include "fesl/internal/playgroupmanager/playgroupimpl.h"
#include "fesl/internal/playnowservice.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/juice/juiceplasmaapi.h"
#include "fesl/playgroupmanager/playgroupmanager.h"
#include "fesl/telemetrymanager.h"
#include "fesl/version.h"

#include <string.h>
#include <xonline.h>
#include <xtl.h>

namespace Fesl {

// The Fesl error codes this file reports (no header names them).
enum
{
    kErrorForcedOff = -208,             // the server forced this client off (Theater 'band', a Theater Disconnect)
    kErrorLANConnectFailed = -211,      // the LAN subsystem could not start
    kErrorPingSitesFailed = -230,       // the first latency measurement of the ping sites failed
    kErrorGameNotFound = -303,          // Theater 'ngam' and 'ntfn' (the game reports it as "Game Not Found")
    kErrorTheaterMisc = -601,           // Theater 'misc'
    kErrorTheaterRequestFailed = -602   // the other Theater request errors and transport errors -100..-109
};

// How long the Play Now service's transactions may take, in milliseconds.
enum { kPlayNowTimeoutMillis = 10000 };

/// Creates the game browser manager of a service hub (a GameBrowserImpl).
// 0x832B25B8
Manager *CreateGameBrowser(ServiceHubImpl *shi)
{
    return new GameBrowserImpl(shi);
}

/// Destroys the game browser interface.
// 0x832B2628
GameBrowser::~GameBrowser()
{
}

/// Creates the game browser of a service hub: takes the Theater service and its transactor, registers for
/// the Theater's unsolicited transactions and joins the connection's subsystems.
// 0x832B2660
GameBrowserImpl::GameBrowserImpl(ServiceHubImpl *shi)
{
    mLastInternalError = 0;
    mServiceHub = shi;
    mTheaterService = shi->GetTheaterService();
    mTheaterTransactorExt = mTheaterService->GetTransactor();
    mTheaterTransactor = (TransactorImpl *)mTheaterTransactorExt;
    mLANTheaterInterceptor = NULL;
    mPinger = NULL;
    mUpnpFirewallDetector = NULL;
    mNextLobbyIndex = 0;
    mLobbyUpdateTid = 0;
    mPlayNowSessionActive = false;
    mPlayNowCancelPendingReason = PLAYNOW_CANCEL_NULL;
    mPlayNowCurrentSession = -1;
    mPlayNowCurrentGameDataTID = -1;
    mLoggedIn = false;
    mTotalActivePlayerCount = 0;
    // The Theater's requests time out after 10 seconds.
    mTimeout = 10000;

    // Lookup transactions are copied into the list; looked-up games are referenced.
    mLookupGameTransactionList.Alloc(0, 1, false, false);

    // Grows by 4.
    mLookupList.Alloc(0, 4, true, false);

    // The Theater sends these without a request (lobby and game lists, details, server pings).
    mTheaterTransactorExt->SetAsyncCallback(THEATER_TXN_LOBBY_DATA, this, &GameBrowserImpl::OnLobbyData, NULL);
    mTheaterTransactorExt->SetAsyncCallback(THEATER_TXN_GET_GAME_DATA, this, &GameBrowserImpl::OnListGameData, NULL);
    mTheaterTransactorExt->SetAsyncCallback(THEATER_TXN_GAME_DETAILS, this, &GameBrowserImpl::OnGameDetails, NULL);
    mTheaterTransactorExt->SetAsyncCallback(THEATER_TXN_PLAYER_DATA, this, &GameBrowserImpl::OnPlayerData, NULL);
    mTheaterTransactorExt->SetAsyncCallback(THEATER_TXN_PING, this, &GameBrowserImpl::OnPing, NULL);
    mTheaterTransactorExt->SetAsyncCallback(THEATER_TXN_DISCONNECT, this, &GameBrowserImpl::OnDisconnect, NULL);

    mSubSystemConnectError = 0;
    mSubSystemState = SUBSYSTEM_STATE_PREINIT;
    mLANSubSystemConnectError = 0;
    // mSubSystemState again (as the binary does); mLANSubSystemState is not set here.
    mSubSystemState = SUBSYSTEM_STATE_PREINIT;

    mPingDone = false;

    ConnectionImpl::Instance()->AddSubSystemListener(this);
}

/// Leaves the connection's subsystems and frees the LAN theater interceptor, the pinger, the firewall
/// detector, the lobbies and the looked-up games.
// 0x832B2A20
GameBrowserImpl::~GameBrowserImpl()
{
    ConnectionImpl::Instance()->RemoveSubSystemListener(this);

    if (mLANTheaterInterceptor != NULL)
    {
        delete mLANTheaterInterceptor;
        mLANTheaterInterceptor = NULL;
    }

    ReleaseLatencyAndFirewallServices();

    // Release the lobby list and the games looked up.
    DropLobbyList();
    DropLookedUpGames();

    mTheaterTransactor = NULL;
    mTheaterService = NULL;
    mServiceHub = NULL;
}

/// Shuts down and frees the ping site pinger and the UPnP firewall detector.
// 0x832B2BE8
void GameBrowserImpl::ReleaseLatencyAndFirewallServices()
{
    if (mPinger != NULL)
    {
        mPinger->Shutdown();
        delete mPinger;
        mPinger = NULL;
        mPingDone = false;
    }

    if (mUpnpFirewallDetector != NULL)
    {
        delete mUpnpFirewallDetector;
        mUpnpFirewallDetector = NULL;
    }
}

/// Runs the UPnP firewall detection; the subsystem is connected once the Theater login, the firewall
/// detection and the first ping site measurement are all done.
// 0x832B2D00
void GameBrowserImpl::OnSubSystemConnIdle(unsigned long curMillis)
{
    bool upnpFirewallDetectionFinished = (mUpnpFirewallDetector == NULL) ||
        (mUpnpFirewallDetector != NULL && mUpnpFirewallDetector->IsOpenFirewallPortFinished());
    if (!upnpFirewallDetectionFinished)
    {
        mUpnpFirewallDetector->Idle(curMillis);
    }

    if (mLoggedIn && upnpFirewallDetectionFinished && mPingDone)
    {
        mSubSystemState = SUBSYSTEM_STATE_CONNECTED;
    }
}

/// Measures the latencies of the ping sites again (when there is a pinger).
// 0x832B2DE0
void GameBrowserImpl::RefreshPingSiteLatencies()
{
    if (mPinger != NULL)
    {
        mPinger->RefreshPingSiteLatencies();
    }
}

/**
  \brief Adds the ping sites' latencies to ft as one string "<name>:<ms>|<name>:<ms>..." under the
         key "<prefix>{ping}".
  \return  The number of properties added (0 or 1).
*/
// 0x832B2E20
int GameBrowserImpl::EncodePingSites(Transaction *ft, const char *prefix)
{
    if (mPinger == NULL)
    {
        // No ping sites without a pinger.
        return 0;
    }

    unsigned int sitecount = mPinger->GetPingSiteCount();
    int numProperties = 0;

    if (sitecount > 0)
    {
        char name[128];
        sprintf(name, "%s{ping}", prefix);

        int pos = 0;
        char value[1024];

        for (unsigned int index = 0; index < sitecount; index++)
        {
            GameBrowserPingSiteImpl *site = mPinger->GetPingSiteByIndex(index);
            pos += sprintf(&value[pos], "%s:%d", site->GetName(), site->GetLatency());

            if (index + 1 < sitecount)
            {
                pos += sprintf(&value[pos], "|");
            }
        }

        ft->AddString(name, value);
        numProperties++;
    }

    return numProperties;
}

/// Translates a Theater or transport error (0 for success) into the Fesl error code the listeners get,
/// and remembers it as the last internal error. Play Now errors 15002 and 15003 and games not found
/// are reported to telemetry.
/// Returns the Fesl error code.
// 0x832B2FF0
int GameBrowserImpl::TranslateErrorCode(int error)
{
    int result = 0;

    mLastInternalError = error;

    if (error == 15003 || error == 15002)
    {
        TelemetryHelperLogIntEvent('PNOW', 'ERRR', error);
    }

    switch (error)
    {
        case 'misc':
            result = kErrorTheaterMisc;
            break;

        case -109:
        case -105:
        case kTransactionErrorCancelled:
        case -103:
        case -100:
        case 'auth':
        case 'bpar':
        case 'nrom':
        case 'prot':
        case 'told':
            result = kErrorTheaterRequestFailed;
            break;

        case 'band':
            result = kErrorForcedOff;
            break;

        case 'ngam':
        case 'ntfn':
            result = kErrorGameNotFound;
            TelemetryHelperLogIntEvent('BRWR', 'ENVZ', kErrorGameNotFound);
            break;

        default:
            result = error;
            break;
    }

    return result;
}

/**
  \brief Starts the LAN subsystem: taps the LAN theater interceptor into the Theater transactor,
         creates the local user from the LAN name when there is none, and starts the game manager
         when the connection is not ready yet. Without a LAN name (and no local user) or when the
         interceptor cannot start, the LAN subsystem fails with kErrorLANConnectFailed.
*/
// 0x832B3228
void GameBrowserImpl::OnSubSystemLANConnect()
{
    GameManagerParametersImpl *gameParams = GetServiceHubImpl()->GetTitleParameters()->GetGameManagerParams();
    const char *lanName = ConnectionImpl::Instance()->GetLANName();
    int broadcastPort = gameParams->GetLANBroadcastPort();

    // A LAN user needs a name, unless there is already a local user (logged in online, or made by an
    // earlier LAN connect).
    if (lanName == NULL || (strlen(lanName) == 0 && ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser() == NULL))
    {
        FESL_VERIFY(false && "LAN name cannot be empty!!");
        mLANSubSystemState = SUBSYSTEM_STATE_ERROR;
        mLANSubSystemConnectError = kErrorLANConnectFailed;
        return;
    }

    // The LAN theater interceptor answers the Theater transactions on the LAN: it taps the Theater
    // transactor, so the game browser and the game manager find and host LAN games through the same
    // Theater service, and broadcasts on the LAN broadcast port.
    mLANTheaterInterceptor = new LANTheaterInterceptor(mTheaterService);
    if (!mLANTheaterInterceptor->Tap(mTheaterTransactor, broadcastPort))
    {
        mLANSubSystemState = SUBSYSTEM_STATE_ERROR;
        mLANSubSystemConnectError = kErrorLANConnectFailed;
        return;
    }

    if (ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser() == NULL)
    {
        // Without an online login, the local user is the LAN user.
        static_cast<PlasmaUserManagerImpl *>(ServiceHubImpl::Instance()->GetPlasmaUserManager())->CreateUser(PLASMA_USER_SOURCE_LOCAL, lanName, mLANTheaterInterceptor->GetLANId());
    }

    // Online, OnLogin starts the game manager.
    if (ConnectionImpl::Instance()->GetStatus() != CONNECTION_READY)
    {
        int networkQueueIncomingLength;
        int networkQueueOutgoingLength;
        gameParams->GetGameNetworkQueueLength(networkQueueIncomingLength, networkQueueOutgoingLength);

        GameManagerImpl *gmimpl = static_cast<GameManagerImpl *>(GetServiceHubImpl()->GetGameManager());

        gmimpl->Initialize(gameParams->GetGameListenPort(), gameParams->GetDemanglerType(), networkQueueIncomingLength, networkQueueOutgoingLength);
    }

    mLANSubSystemState = SUBSYSTEM_STATE_CONNECTED;
}

/**
  \brief Starts the online subsystem: creates the ping site pinger (whose first measurement
         InitialPingSiteLatencyResult gets, unless the latency check is deactivated) and connects
         to the Theater with the client string and version, the platform (the dedicated server
         type's when there is one) and the locale; OnConnect gets the answer.
*/
// 0x832B3570
void GameBrowserImpl::OnSubSystemConnect()
{
    mSubSystemState = SUBSYSTEM_STATE_INIT;

    // ReleaseLatencyAndFirewallServices frees both. This build makes no UPnP firewall detector:
    // mUpnpFirewallDetector stays NULL, which OnSubSystemConnIdle takes as the detection being
    // finished.
    FESL_VERIFY(mPinger == NULL);
    FESL_VERIFY(mUpnpFirewallDetector == NULL);

    mPinger = new GameBrowserPinger(this);
    Functor1<bool> fn;
    if (!ConnectionImpl::Instance()->GetConnectionParameters()->IsLatencyCheckDeactivated())
    {
        mPingDone = false;
        MakeFunctor(fn, this, &GameBrowserImpl::InitialPingSiteLatencyResult);
    }
    else
    {
        // Nothing to wait for.
        mPingDone = true;
        fn.Clear();
    }
    mPinger->Initialize(&fn);

    mLoggedIn = false;
    Transaction ft;

    const ConnectionImpl *connImpl = static_cast<const ConnectionImpl *>(HubSingle::ConnInstance());
    const char *locale = connImpl->GetConnectionParameters()->GetLocale();
    const char *clientString = mServiceHub->GetTitleParameters()->GetServerInfo()->GetClientString();
    const char *clientVersion = mServiceHub->GetTitleParameters()->GetTitleInfo()->GetClientVersion();

    // Dedicated servers log in to the Theater with their own platform.
    const char *platform = mServiceHub->GetPlatform();
    switch (mServiceHub->GetTitleParameters()->GetGameManagerParams()->GetXb360DedicatedServerType())
    {
        case GameManagerParameters::XB360_DEDICATED_SERVER_TYPE_SG:
            platform = "EA";
            break;
        case GameManagerParameters::XB360_DEDICATED_SERVER_TYPE_XLSP:
            platform = "xlsp";
            break;
    }

    mTheaterService->Connect(&ft, clientString, clientVersion, platform, locale, PlasmaVersion::GetVersionStr());
    mTheaterTransactorExt->Nonblock(&ft, this, &GameBrowserImpl::OnConnect, NULL, mTimeout);

    mDispatcher.SetDebugListener(Juice::PlasmaApi::cPlasmaBase::Instance()->GetGameBrowserDebugListener());
}

/// Handles the Theater's answer to Connect: sets the activity timeout and logs in with the MAC address, the
/// SKU and the login key (OnLogin); an error (the first one only) fails the subsystem.
// 0x832B3930
void GameBrowserImpl::OnConnect(Transaction *res, void *)
{
    if (res->IsInError())
    {
        if (mSubSystemConnectError == 0)
        {
            mSubSystemState = SUBSYSTEM_STATE_ERROR;
            mSubSystemConnectError = res->GetErrorCode();
        }
    }
    else
    {
        ServiceHubImpl::Instance()->GetTheaterConn()->UseActivityTimeout(res->GetUInt("activityTimeoutSecs", 0) * 1000);

        const char *lkey = ConnectionImpl::Instance()->GetLkey();
        const char *sku = mServiceHub->GetTitleParameters()->GetTitleInfo()->GetSKU();
        const char *mac = mServiceHub->GetMacAddr();
        Transaction ft;
        mTheaterService->Login(&ft, NULL, mac, sku, lkey, "");
        mTheaterTransactorExt->Nonblock(&ft, this, &GameBrowserImpl::OnLogin, NULL, mTimeout);
    }
}

/// Handles the Theater's answer to Login: starts the game manager and counts the Theater as logged in
/// (OnSubSystemConnIdle); an error (the first one only) fails the subsystem.
// 0x832B3B08
void GameBrowserImpl::OnLogin(Transaction *res, void *)
{
    if (res->IsInError())
    {
        if (mSubSystemConnectError == 0)
        {
            mSubSystemState = SUBSYSTEM_STATE_ERROR;
            mSubSystemConnectError = res->GetErrorCode();
        }
    }
    else
    {
        GameManagerParametersImpl *gameParams = GetServiceHubImpl()->GetTitleParameters()->GetGameManagerParams();
        int networkQueueIncomingLength;
        int networkQueueOutgoingLength;
        gameParams->GetGameNetworkQueueLength(networkQueueIncomingLength, networkQueueOutgoingLength);

        GameManagerImpl *gmimpl = GetServiceHubImpl()->GetGameManagerImpl();

        gmimpl->Initialize(gameParams->GetGameListenPort(), gameParams->GetDemanglerType(), networkQueueIncomingLength, networkQueueOutgoingLength);

        mLoggedIn = true;
    }
}

/// Gets the result of the first ping site measurement: a failure fails the subsystem.
// 0x832B3C58
void GameBrowserImpl::InitialPingSiteLatencyResult(bool success)
{
    if (!success)
    {
        mSubSystemConnectError = kErrorPingSitesFailed;
        mSubSystemState = SUBSYSTEM_STATE_ERROR;
    }

    mPingDone = true;
}

/// Handles the Theater's Disconnect: disconnects from Plasma.
// 0x832B3CB0
void GameBrowserImpl::OnDisconnect(Transaction *, void *)
{
    ConnectionImpl::Instance()->Disconnect(kErrorForcedOff, ConnError_ConnLost, GOODBYE_CLIENT_NORMAL, "Forced off by Theater.");
}

/// Answers the Theater's Ping with a Ping.
// 0x832B3D00
void GameBrowserImpl::OnPing(Transaction *, void *)
{
    Transaction ft;

    mTheaterService->Ping(&ft);
    mTheaterTransactor->Respond(&ft);
}

/// Asks the Theater for the lobby list (OnLobbyList, then OnLobbyData for each lobby) with the filters and
/// the favorite players and games: names, and favPlayerCount user ids and favGameCount persistent ids
/// that go to the Theater as ';'-separated lists.
// 0x832B3DB0
void GameBrowserImpl::UpdateLobbyList(bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, unsigned int minPlayers, const AttributeMap *attributes, const char *favPlayers, const char *favGames, __int64 favPlayerUIDs[], unsigned int favPlayerCount, const char *favPersistentIDs[], unsigned int favGameCount)
{
    DropLobbyList();

    Transaction ft;

    char favPersistentIDStr[256];
    char favPlayerUIDStr[256];
    favPlayerUIDStr[0] = favPersistentIDStr[0] = '\0';

    // The ids go to the Theater as ';'-separated lists.
    Utilities::BuildDelimitedString(favPlayerUIDs, favPlayerCount, favPlayerUIDStr, sizeof(favPlayerUIDStr), ';');
    Utilities::BuildDelimitedGameString(favPersistentIDs, favGameCount, favPersistentIDStr, sizeof(favPersistentIDStr), ';');

    mTheaterService->GetLobbyList(&ft, favoritesOnly, notFull, notPrivate, notClosed, minPlayers, attributes, favPlayers, favGames, favPlayerUIDStr, favPersistentIDStr);
    mTheaterTransactorExt->Nonblock(&ft, this, &GameBrowserImpl::OnLobbyList, NULL, mTimeout);
}

/// Handles the Theater's answer to the lobby list request: makes room for the lobbies that follow
/// (OnLobbyData); with an error or no lobbies, tells the listeners (OnLobbyList).
// 0x832B3F18
void GameBrowserImpl::OnLobbyList(Transaction *res, void *)
{
    if (res->IsInError())
    {
        int err = res->GetErrorCode();

        GetDispatcher()->Dispatch(&GameBrowserListener::OnLobbyList, TranslateErrorCode(err));
    }
    else
    {
        TheaterGetLobbyListResult gllr(res);
        int numLobbies = gllr.GetLobbyCount();
        if (numLobbies != 0)
        {
            mLobbies.Allocate(numLobbies);
            mNextLobbyIndex = 0;
            mLobbyUpdateTid = res->GetId();
        }
        else
        {
            GetDispatcher()->Dispatch(&GameBrowserListener::OnLobbyList, TranslateErrorCode(0));
        }
    }
}

/// Fills the next lobby of the lobby list (lobbies of an older request are ignored); after the last one,
/// tells the listeners (OnLobbyList).
// 0x832B4050
void GameBrowserImpl::OnLobbyData(Transaction *res, void *)
{
    if (res->IsInError())
        return;

    if (res->GetId() != mLobbyUpdateTid)
        return;

    TheaterLobbyDataResult ldr(res);
    int index = mNextLobbyIndex++;
    GameBrowserLobbyImpl *lobby = mLobbies.ElementAt(index);
    lobby->SetData(&ldr, this);

    if (mNextLobbyIndex >= mLobbies.NumElements())
    {
        GetDispatcher()->Dispatch(&GameBrowserListener::OnLobbyList, TranslateErrorCode(0));
    }
}

/// Returns the number of lobbies received so far.
// 0x832B4180
int GameBrowserImpl::GetLobbyCount() const
{
    return mNextLobbyIndex;
}

/// Returns a lobby of the lobby list, or NULL when the index is out of range.
// 0x832B41B0
GameBrowserLobby *GameBrowserImpl::GetLobbyByIndex(int index) const
{
    return mLobbies.ElementAt(index);
}

/// Finds a lobby of the lobby list by reference (NULL when there is no such lobby).
// 0x832B41F0
GameBrowserLobby *GameBrowserImpl::GetLobbyByRef(int lr) const
{
    return mLobbies.Find(lr);
}

/// Frees the lobby list.
// 0x832B4230
void GameBrowserImpl::DropLobbyList()
{
    mLobbies.Clear();
    mNextLobbyIndex = 0;
    mLobbyUpdateTid = 0;
}

/// Asks the Theater for a lobby's game list (OnGameListCb, then OnListGameData for each game) with the
/// filters, the favorite players and games as UpdateLobbyList, and up to maxGames games from
/// startingGameId on.
// 0x832B4278
void GameBrowserImpl::UpdateGameList(int lobbyId, bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, int minPlayers, const AttributeMap *attributes, const char *favPlayers, const char *favGames, __int64 favPlayerUIDs[], unsigned int favPlayerCount, const char *favPersistentIDs[], unsigned int favGameCount, int maxGames, int startingGameId)
{
    Transaction ft;

    char favPersistentIDStr[256];
    char favPlayerUIDStr[256];
    favPlayerUIDStr[0] = favPersistentIDStr[0] = '\0';

    // The ids go to the Theater as ';'-separated lists.
    Utilities::BuildDelimitedString(favPlayerUIDs, favPlayerCount, favPlayerUIDStr, sizeof(favPlayerUIDStr), ';');
    Utilities::BuildDelimitedGameString(favPersistentIDs, favGameCount, favPersistentIDStr, sizeof(favPersistentIDStr), ';');

    mTheaterService->GetGameList(&ft, lobbyId, THEATER_GAME_TYPE_GAME, favoritesOnly, notFull, notPrivate, notClosed, minPlayers, attributes, favPlayers, favGames, startingGameId, maxGames, favPlayerUIDStr, favPersistentIDStr);
    mTheaterTransactorExt->Nonblock(&ft, this, &GameBrowserImpl::OnGameListCb, NULL, mTimeout);
}

/// Handles the Theater's answer to a game list request: makes room in the lobby for the games that
/// follow (OnListGameData); with an error or no games, tells the listeners (OnGameList).
// 0x832B43E8
void GameBrowserImpl::OnGameListCb(Transaction *res, void *)
{
    TheaterGetGameListResult gglr(res);

    int lr = gglr.GetLobbyId();

    if (res->IsInError())
    {
        GetDispatcher()->Dispatch(&GameBrowserListener::OnGameList, static_cast<GameBrowserLobby *>(NULL), TranslateErrorCode(res->GetErrorCode()));
    }
    else
    {
        GameBrowserLobbyImpl *gli = static_cast<GameBrowserLobbyImpl *>(GetLobbyByRef(lr));
        if (gli != NULL)
        {
            gli->SetGameList(&gglr, res->GetId());
        }

        if (gglr.GetGameDataCount() == 0)
        {
            // An empty list is complete now: no game data follows.
            TelemetryHelperLogEvent('BRWR', 'ENVZ', NULL);

            GetDispatcher()->Dispatch(&GameBrowserListener::OnGameList, static_cast<GameBrowserLobby *>(gli), TranslateErrorCode(0));
        }
    }
}

/// Asks the Theater for the number of players in a lobby (OnLobbyActivePlayerCountCb).
// 0x832B4540
void GameBrowserImpl::UpdateLobbyActivePlayerCount(int lobbyId)
{
    Transaction ft;

    mTheaterService->GetActivePlayerCountInLobby(&ft, lobbyId);
    mTheaterTransactorExt->Nonblock(&ft, this, &GameBrowserImpl::OnLobbyActivePlayerCountCb, NULL, mTimeout);
}

/// Handles the Theater's answer to a lobby's player count request: sets the lobby's count and tells the
/// listeners (OnLobbyActivePlayerCount).
// 0x832B4600
void GameBrowserImpl::OnLobbyActivePlayerCountCb(Transaction *res, void *)
{
    TheaterGetActivePlayerCountInLobbyResult lres(res);

    if (res->IsInError())
    {
        GetDispatcher()->Dispatch(&GameBrowserListener::OnLobbyActivePlayerCount, static_cast<GameBrowserLobby *>(NULL), TranslateErrorCode(res->GetErrorCode()));
    }
    else
    {
        int lr = lres.GetLobbyId();
        GameBrowserLobbyImpl *gli = static_cast<GameBrowserLobbyImpl *>(GetLobbyByRef(lr));
        if (gli != NULL)
        {
            gli->SetActivePlayerCount(&lres);
        }

        GetDispatcher()->Dispatch(&GameBrowserListener::OnLobbyActivePlayerCount, static_cast<GameBrowserLobby *>(gli), TranslateErrorCode(0));
    }
}

/// Asks the Theater for the number of players in all lobbies (OnTotalActivePlayerCountCb).
// 0x832B4728
void GameBrowserImpl::UpdateTotalActivePlayerCount()
{
    Transaction ft;

    // Lobby -1: all lobbies.
    mTheaterService->GetActivePlayerCountInLobby(&ft, -1);
    mTheaterTransactorExt->Nonblock(&ft, this, &GameBrowserImpl::OnTotalActivePlayerCountCb, NULL, mTimeout);
}

/// Returns the number of players in all lobbies (UpdateTotalActivePlayerCount).
// 0x832B47E8
int GameBrowserImpl::GetTotalActivePlayerCount() const
{
    return mTotalActivePlayerCount;
}

/// Handles the Theater's answer to the total player count request: sets the count (0 on error) and
/// tells the listeners (OnTotalActivePlayerCount).
// 0x832B4818
void GameBrowserImpl::OnTotalActivePlayerCountCb(Transaction *res, void *)
{
    TheaterGetActivePlayerCountInLobbyResult lres(res);

    if (res->IsInError())
    {
        mTotalActivePlayerCount = 0;

        GetDispatcher()->Dispatch(&GameBrowserListener::OnTotalActivePlayerCount, 0, TranslateErrorCode(res->GetErrorCode()));
    }
    else
    {
        mTotalActivePlayerCount = lres.GetCount();

        GetDispatcher()->Dispatch(&GameBrowserListener::OnTotalActivePlayerCount, lres.GetCount(), TranslateErrorCode(0));
    }
}

/**
  \brief Creates the empty game pool (grows by 32 games).
*/
// 0x832B4918
GameBrowserImpl::GamePool::GamePool()
{
    mPool.Alloc(0, 32, false, false);
}

/// Adds a new, empty game to the pool and returns it.
// 0x832B4968
GameBrowserGameImpl *GameBrowserImpl::GamePool::CreateGame()
{
    return mPool.PushTail(NULL);
}

/// Removes a game from the pool and destroys it.
// 0x832B49A0
void GameBrowserImpl::GamePool::DestroyGame(GameBrowserGameImpl *game)
{
    mPool.Remove(game, true);
}

/// Finds a game of the pool by its lobby and game references (NULL when the pool has no such game).
// 0x832B49D8
GameBrowserGameImpl *GameBrowserImpl::GamePool::GetGameByRef(int lr, int gr) const
{
    GameBrowserGameImpl *result = NULL;

    void *pos = mPool.GetHeadPos();
    while (pos != NULL)
    {
        GameBrowserGameImpl *game = mPool.GetNext(pos);
        if (game->GetLobbyRef() == lr && game->GetGameRef() == gr)
        {
            result = game;
            break;
        }
    }

    return result;
}

/**
  \brief Looks a game up by its lobby and game references (LookupGameCb).
  \param lr  The lobby reference.
  \param gr  The game reference.
*/
// 0x832B4AC8
void GameBrowserImpl::LookupGame(int lr, int gr)
{
    Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> cb;
    MakeFunctor(cb, this, &GameBrowserImpl::LookupGameCb);
    LookupGameInternal(lr, gr, cb);
}

/**
  \brief Asks the Theater for a game's data by its lobby and game ids; cb gets the game.
  \param lobbyId  The lobby id.
  \param gameId   The game id.
  \param cb       The callback.
*/
// 0x832B4B60
void GameBrowserImpl::LookupGameInternal(int lobbyId, int gameId, Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> &cb)
{
    Transaction ft;
    mTheaterService->GetGameData(&ft, lobbyId, gameId);

    SendLookupGameTransaction(&ft, NULL, cb);
}

/**
  \brief Looks a game up by its host's user name (LookupGameCb).
  \param name  The user name.
*/
// 0x832B4C08
void GameBrowserImpl::LookupGame(const char *name)
{
    Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> cb;
    MakeFunctor(cb, this, &GameBrowserImpl::LookupGameCb);
    LookupGameInternal(name, THEATER_GAME_TYPE_GAME, cb);
}

/**
  \brief Asks the Theater for the data of a game a user is in, by user name; cb gets the game.
  \param name  The user name.
  \param type  The game type.
  \param cb    The callback.
*/
// 0x832B4C98
void GameBrowserImpl::LookupGameInternal(const char *name, TheaterGameType type, Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> &cb)
{
    Transaction ft;
    mTheaterService->GetGameData(&ft, name, type);

    LookupByUserKey info(name, 0, 0);
    SendLookupGameTransaction(&ft, &info, cb);
}

/**
  \brief Looks a game up by its host's user id (LookupGameCb).
  \param id  The user id.
*/
// 0x832B4D58
void GameBrowserImpl::LookupGame(__int64 id)
{
    Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> cb;
    MakeFunctor(cb, this, &GameBrowserImpl::LookupGameCb);
    LookupGameInternal(id, THEATER_GAME_TYPE_GAME, cb);
}

/**
  \brief Asks the Theater for the data of a game a user is in, by user id; cb gets the game.
  \param id    The user id.
  \param type  The game type.
  \param cb    The callback.
*/
// 0x832B4DE8
void GameBrowserImpl::LookupGameInternal(__int64 id, TheaterGameType type, Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> &cb)
{
    Transaction ft;
    mTheaterService->GetGameData(&ft, id, type);

    LookupByUserKey info(NULL, id, 0);
    SendLookupGameTransaction(&ft, &info, cb);
}

/**
  \brief Looks a game up by its host's Xbox user id (LookupGameCb).
  \param xuid  The Xbox user id.
*/
// 0x832B4EA8
void GameBrowserImpl::LookupGame(const unsigned __int64 &xuid)
{
    Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> cb;
    MakeFunctor(cb, this, &GameBrowserImpl::LookupGameCb);
    LookupGameInternal(xuid, THEATER_GAME_TYPE_GAME, cb);
}

/**
  \brief Asks the Theater for the data of a game a user is in, by Xbox user id; cb gets the game.
  \param xuid  The Xbox user id.
  \param type  The game type.
  \param cb    The callback.
*/
// 0x832B4F38
void GameBrowserImpl::LookupGameInternal(const unsigned __int64 &xuid, TheaterGameType type, Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> &cb)
{
    Transaction ft;
    mTheaterService->GetGameData(&ft, xuid, type);

    LookupByUserKey info(NULL, 0, xuid);
    SendLookupGameTransaction(&ft, &info, cb);
}

/**
  \brief Sends a game lookup (OnLookupGameData) and remembers its transaction id, callback and key
         until the game's data, details and players have come.
  \param transaction  The lookup transaction.
  \param info         The key looked up (NULL for a lookup by lobby and game).
  \param cb           The callback that gets the game.
*/
// 0x832B4FF8
void GameBrowserImpl::SendLookupGameTransaction(Transaction *transaction, const LookupByUserKey *info, Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> &cb)
{
    mTheaterTransactorExt->Nonblock(transaction, this, &GameBrowserImpl::OnLookupGameData, NULL, mTimeout);

    LookupGameTransaction *tracker = mLookupGameTransactionList.PushTail(NULL);
    tracker->mTID = transaction->GetId();
    tracker->mCB = cb;
    if (info != NULL)
        tracker->mUserInfo = *info;
}

/**
  \brief Cancels the pending game lookup whose callback calls an object.
  \param fnObj  The callback's object.
*/
// 0x832B5110
void GameBrowserImpl::CancelLookupGameRequest(void *fnObj)
{
    void *pos = mLookupGameTransactionList.GetHeadPos();
    while (pos != NULL)
    {
        LookupGameTransaction *tracker = mLookupGameTransactionList.GetNext(pos);
        if (tracker->mCB.IsValid() && tracker->mCB.GetObject() == fnObj)
        {
            mTheaterTransactorExt->Cancel(tracker->mTID);
            mLookupGameTransactionList.Remove(tracker, true);
            break;
        }
    }
}

/**
  \brief Gets a game lookup's result: keeps a found game in the looked-up games and tells the
         listeners (OnLookupGameComplete).
  \param game  The game, or NULL.
  \param info  The key looked up.
  \param err   The Theater error code (0 on success).
*/
// 0x832B5200
void GameBrowserImpl::LookupGameCb(GameBrowserGameImpl *game, const LookupByUserKey *info, int err)
{
    if (err == 0 && game != NULL)
    {
        mLookupList.PushTail(game);
        game->AddRef();
    }

    GetDispatcher()->Dispatch(&GameBrowserListener::OnLookupGameComplete, static_cast<GameBrowserGame *>(game), info, TranslateErrorCode(err));
}

/**
  \brief Releases the games looked up (LookupGame).
*/
// 0x832B5290
void GameBrowserImpl::DropLookedUpGames()
{
    void *pos = mLookupList.GetHeadPos();
    while (pos != NULL)
    {
        GameBrowserGameImpl *game = mLookupList.GetNext(pos);
        game->RemoveRef();
    }
    mLookupList.RemoveAll();
}

/**
  \brief Handles a game of a lobby's game list: fills the game, adds it to its lobby and tells the
         listeners (OnGameData); after the lobby's last game, OnGameList.
  \param res  The Theater's game data.
*/
// 0x832B5320
void GameBrowserImpl::OnListGameData(Transaction *res, void *)
{
    TheaterGetGameDataResult ggdr(res);
    int lr;
    int gr;
    bool complete = false;

    lr = ggdr.GetLobbyId();
    gr = ggdr.GetGameId();

    GameBrowserGameImpl *game = mGamePool.GetOrCreateGame(lr, gr);

    game->SetData(&ggdr, this, false, 0);

    GameBrowserLobbyImpl *gli = static_cast<GameBrowserLobbyImpl *>(GetLobbyByRef(lr));
    if (gli != NULL)
    {
        complete = gli->AddGame(game);
    }

    GetDispatcher()->Dispatch(&GameBrowserListener::OnGameData, static_cast<GameBrowserGame *>(game), TranslateErrorCode(0));

    if (complete)
    {
        GetDispatcher()->Dispatch(&GameBrowserListener::OnGameList, static_cast<GameBrowserLobby *>(gli), TranslateErrorCode(0));
    }
}

/**
  \brief Handles the game data of a game lookup: fills the game, whose details and players follow
         (OnGameDetails, OnPlayerData). On error tells the listeners (OnGameData) and the lookup's
         callback, and forgets the lookup.
  \param res       The Theater's game data.
  \param userData  Unused.
*/
// 0x832B5480
void GameBrowserImpl::OnLookupGameData(Transaction *res, void *userData)
{
    TheaterGetGameDataResult ggdr(res);

    int lr = ggdr.GetLobbyId();
    int gr = ggdr.GetGameId();

    if (res->IsInError())
    {
        GetDispatcher()->Dispatch(&GameBrowserListener::OnGameData, static_cast<GameBrowserGame *>(NULL), TranslateErrorCode(res->GetErrorCode()));

        LookupGameTransaction *tracker = mLookupGameTransactionList.GetByKey(res->GetId(), &LookupGameTransaction::GetTID);
        if (tracker != NULL)
        {
            if (tracker->mCB.IsValid())
                tracker->mCB(NULL, &tracker->mUserInfo, res->GetErrorCode());

            mLookupGameTransactionList.Remove(tracker, true);
        }

        return;
    }

    GameBrowserGameImpl *game = mGamePool.GetOrCreateGame(lr, gr);

    // The players' data follows with this transaction id.
    game->SetData(&ggdr, this, true, res->GetId());
}

/**
  \brief Handles a game's details: sets them on the game. A game without participants is complete
         now (no player data follows): the pending lookup's callback gets it.
  \param res  The Theater's game details.
*/
// 0x832B5628
void GameBrowserImpl::OnGameDetails(Transaction *res, void *)
{
    TheaterGameDetailsResult ggdr(res);

    int lr = ggdr.GetLobbyId();
    int gr = ggdr.GetGameId();

    if (res->IsInError())
        return;

    GameBrowserGameImpl *game = GetGameByRefInternal(lr, gr);
    if (game != NULL)
    {
        game->SetDetails(&ggdr);

        if (game->GetPlayerTypeCount(GAME_PLAYER_TYPE_PARTICIPANT) == 0)
        {
            LookupGameTransaction *tracker = mLookupGameTransactionList.GetByKey(res->GetId(), &LookupGameTransaction::GetTID);
            if (tracker != NULL)
            {
                if (tracker->mCB.IsValid())
                    tracker->mCB(game, &tracker->mUserInfo, res->GetErrorCode());

                mLookupGameTransactionList.Remove(tracker, true);
            }
        }
    }
}

/**
  \brief Handles a player of a game: adds the player to the game; with the game's last player the
         pending lookup's callback gets the game.
  \param res  The Theater's player data.
*/
// 0x832B57A8
void GameBrowserImpl::OnPlayerData(Transaction *res, void *)
{
    TheaterPlayerDataResult pdr(res);
    int lr;
    int gr;
    int pr;
    bool complete = false;

    lr = pdr.GetLobbyId();
    gr = pdr.GetGameId();
    pr = pdr.GetPlayerId();

    if (res->IsInError())
        return;

    GameBrowserGameImpl *game = GetGameByRefInternal(lr, gr);
    if (game != NULL)
    {
        complete = game->SetPlayerData(&pdr, res->GetId());
    }

    if (complete)
    {
        LookupGameTransaction *tracker = mLookupGameTransactionList.GetByKey(res->GetId(), &LookupGameTransaction::GetTID);
        if (tracker != NULL)
        {
            if (tracker->mCB.IsValid())
                tracker->mCB(game, &tracker->mUserInfo, res->GetErrorCode());

            mLookupGameTransactionList.Remove(tracker, true);
        }
    }
}

/**
  \brief Returns this host's firewall type, from Xbox Live's NAT type.
  \return  The firewall type (FIREWALL_TYPE_UNKNOWN for an unknown NAT type).
*/
// 0x832B5930
GameBrowserFirewallType GameBrowserImpl::GetFirewallType() const
{
    // Xbox Live's NAT type: open, moderate or strict.
    XONLINE_NAT_TYPE natType = XOnlineGetNatType();
    switch (natType)
    {
        case XONLINE_NAT_OPEN:
            return FIREWALL_TYPE_OPEN;
        case XONLINE_NAT_MODERATE:
            return FIREWALL_TYPE_SIMPLE;
        case XONLINE_NAT_STRICT:
            return FIREWALL_TYPE_STRICT;
        default:
            FESL_VERIFY(false && "Unknown NAT Type.");
            return FIREWALL_TYPE_UNKNOWN;
    }
}

} // namespace Fesl

// The keys and values of the Play Now service's result transactions (the attributes of a
// PlayNowStatusResult).

// The games of a result: their number, and for each game its lobby id, game id and fit under
// "props.{games}.<index>.lid", ".gid" and ".fit".
static const char *GBPN_GAME_COUNT_KEY = "props.{games}.[]";
static const char *GBPN_GAME_LIST_KEY = "props.{games}";
static const char *GBPN_GAME_LIST_LID_KEY = "lid";
static const char *GBPN_GAME_LIST_GID_KEY = "gid";
static const char *GBPN_GAME_LIST_FIT_KEY = "fit";

// The games' average fit, and the result type with its values.
static const char *GBPN_RESULT_AVG_FIT = "avgFit";
static const char *GBPN_RESULT_KEY = "resultType";
static const char *GBPN_RESULT_NO_MATCH = "NOMATCH";
static const char *GBPN_RESULT_NO_SERVER = "NOSERVER";
static const char *GBPN_RESULT_JOIN = "JOIN";
static const char *GBPN_RESULT_LIST = "LIST";
static const char *GBPN_RESULT_CREATE = "CREATE";
static const char *GBPN_RESULT_CREATE_PROXY = "CREATE_PROXY";

// The custom attributes passed to the listeners: the keys "props.{A-<name>}".
static const char *GBPN_ATTRIBUTES_PREFIX = "props.{A-";
static const char *GBPN_ATTRIBUTES_POSTFIX = "}";

// The number of available servers of a list result (OnPlayNowListGames).
static const char *GBPN_AVAILABLE_SERVER_COUNT_KEY = "props.{availableServerCount}";

namespace Fesl {

/**
  \brief Starts a Play Now session (automatic matchmaking) with the Play Now service: the session's
         status updates come to OnPlayNowStatus, its debug messages to OnPlayNowDebugUpdate and the
         answer to OnPlayNowStart. Only one session can be active; the results of the last session
         are dropped. The play group manager is told the session started
         (GameBrowserListenerInternal::OnPlayNowSessionStarted).
  \param options  The Play Now options.
*/
// 0x832B5A10
void GameBrowserImpl::StartPlayNow(PlayNowOptions *options)
{
    AllocNamePusher tempMemPusher("GameBrowserImpl::StartPlayNow");

    // One session at a time.
    if (mPlayNowSessionActive)
    {
        FESL_VERIFY(false && "Cannot start a PlayNow session while another is active!");
        return;
    }

    // The results of the last session go.
    DropPlayNowResultList();

    mPlayNowSessionActive = true;
    mPlayNowCancelPendingReason = PLAYNOW_CANCEL_NULL;
    mPlayNowCurrentSession = -1;
    mPlayNowCurrentGameDataTID = -1;

    // The service reports the session's status updates and debug messages through these.
    Functor2<Transaction *, void *> statusFunctor;
    MakeFunctor(statusFunctor, this, &GameBrowserImpl::OnPlayNowStatus);

    Functor2<Transaction *, void *> debugUpdateFunctor;
    MakeFunctor(debugUpdateFunctor, this, &GameBrowserImpl::OnPlayNowDebugUpdate);

    // The play group manager learns of the session.
    mInternalDispatcher.Dispatch(&GameBrowserListenerInternal::OnPlayNowSessionStarted);

    // The service answers the start through OnPlayNowStart.
    Transaction ft;
    mServiceHub->GetPlayNowService()->Start(&ft, options, mServiceHub->GetDefaultDomainPartition(), statusFunctor, debugUpdateFunctor);

    if (ft.GetErrorCode() == -100)
    {
        FESL_VERIFY(false && "Error: Couldn't create PlayNow transaction; underlying txn buffer was too small...");
    }
    else
    {
        mServiceHub->GetPlayNowService()->GetTransactor()->Nonblock(&ft, this, &GameBrowserImpl::OnPlayNowStart, NULL, kPlayNowTimeoutMillis);
    }
}

/// Handles the Play Now service's answer to the start: keeps the session id and tells the listeners
/// (OnPlayNowStarted); a cancel asked for meanwhile is sent now. On error the session ends and the
/// listeners get the error.
// 0x832B5CF0
void GameBrowserImpl::OnPlayNowStart(Transaction *res, void *)
{
    if (res->IsInError())
    {
        EndPlayNowSession();

        GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowStarted, TranslateErrorCode(res->GetErrorCode()));
    }
    else
    {
        PlayNowStartResult result(res);
        mPlayNowCurrentSession = result.GetSessionId();

        GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowStarted, TranslateErrorCode(0));

        if (mPlayNowCancelPendingReason != PLAYNOW_CANCEL_NULL)
        {
            CancelPlayNowInternal(mPlayNowCancelPendingReason);
            mPlayNowCancelPendingReason = PLAYNOW_CANCEL_NULL;
        }
    }
}

/// Cancels the active Play Now session (OnPlayNowCancel gets the reason): while it looks up a result
/// game, the lookup is cancelled; once the service started it, the service cancels it; before that, the
/// cancel waits for OnPlayNowStart.
// 0x832B5E20
void GameBrowserImpl::CancelPlayNowInternal(PlayNowCancelReason reason)
{
    if (mPlayNowSessionActive)
    {
        if (mPlayNowCurrentSession > -1)
        {
            if (mPlayNowCurrentGameDataTID > -1)
            {
                mTheaterTransactor->Cancel(mPlayNowCurrentGameDataTID);
                mPlayNowCurrentGameDataTID = -1;
                mTheaterTransactor->QueueError(0, this, &GameBrowserImpl::OnPlayNowCancel, (void *)reason);
            }
            else
            {
                Transaction ft;
                mServiceHub->GetPlayNowService()->Cancel(&ft, mPlayNowCurrentSession, mServiceHub->GetDefaultDomainPartition());
                mServiceHub->GetPlayNowService()->GetTransactor()->Nonblock(&ft, this, &GameBrowserImpl::OnPlayNowCancel, (void *)reason, kPlayNowTimeoutMillis);
                mPlayNowCurrentSession = -1;
            }
        }
        else
        {
            // The service has not answered the start yet, so there is no session id to cancel:
            // OnPlayNowStart cancels with this reason once the answer comes (the session is
            // cancelled right after it starts).
            mPlayNowCancelPendingReason = reason;
        }
    }
    else
    {
        FESL_VERIFY(false && "Cannot cancel a session if PlayNow is not Active!");
    }
}

/**
  \brief Handles the end of a Play Now cancel: frees the results, ends the session and tells the
         listeners (OnPlayNowCancelled). Error 15002 (the session is already gone) counts as
         success.
  \param res      The service's answer.
  \param ireason  The cancel reason.
*/
// 0x832B6068
void GameBrowserImpl::OnPlayNowCancel(Transaction *res, void *ireason)
{
    PlayNowCancelReason reason = (PlayNowCancelReason)(int)ireason;

    int err = (res->GetErrorCode() != 15002) ? res->GetErrorCode() : 0;

    DropPlayNowResultList();
    mPlayNowCurrentGameDataTID = -1;

    EndPlayNowSession();

    GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowCancelled, TranslateErrorCode(err), reason, static_cast<const AttributeMap *>(NULL));
}

/**
  \brief Logs a debug message of the Play Now service and passes it to the listeners
         (OnPlayNowDebugMessage).
  \param txn  The service's debug update.
*/
// 0x832B6138
void GameBrowserImpl::OnPlayNowDebugUpdate(Transaction *txn, void *)
{
    PlayNowUpdateResult result(txn);

    plasma_eastl::fixed_string<char, 512> msg("\n\tPlayNowDebugMessage: ");
    msg.append(result.GetDebugMessage());
    msg.append("\n\n");
    Debug::Instance()->Log(msg.c_str());

    GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowDebugMessage, result.GetDebugMessage());
}

/**
  \brief Handles a status update of the current Play Now session. An error logs the server's reason
         and cancels (PLAYNOW_CANCEL_INTERNAL_ERROR). Completion ends the search: no match or no
         server cancels, a game to join or a list looks the games up (PlayNowLookupGameInfo), a
         game to create goes to PlayNowCreateGame; anything else is passed on (OnPlayNowStatus).
         While active, the play group's owner creates the game for its group when told to.
  \param res  The service's status update.
*/
// 0x832B6240
void GameBrowserImpl::OnPlayNowStatus(Transaction *res, void *)
{
    AllocNamePusher tempMemPusher("GameBrowserImpl::OnPlayNowStatus");

    PlayNowStatusResult result(res);

    if (result.GetSessionId() != mPlayNowCurrentSession)
        return;

    switch (result.GetSessionState())
    {
        case PLAYNOW_SESSION_STATE_ERROR:
        {
            DropPlayNowResultList();

            const char *reasonStringKey = "props.{reasonString}";
            int reasonStrLen = res->GetStringLength(reasonStringKey);
            if (reasonStrLen > 0)
            {
                int reasonBufSize = reasonStrLen + 1;

                char *reasonStr = (char *)AllocatorImpl::InternalInstance()->Alloc(reasonBufSize, ALLOCATION_TYPE_TEMPORARY_USE);
                res->GetString(reasonStringKey, reasonStr, reasonBufSize);
                Debug::Instance()->Log("\nPlayNow Server's Error ReasonString: ");
                Debug::Instance()->Log(reasonStr);
                Debug::Instance()->Log("\n\n");
                AllocatorImpl::InternalInstance()->Free(reasonStr, ALLOCATION_TYPE_TEMPORARY_USE);
            }

            EndPlayNowSession();

            GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowCancelled, TranslateErrorCode(0), PLAYNOW_CANCEL_INTERNAL_ERROR, static_cast<const AttributeMap *>(NULL));
            break;
        }

        case PLAYNOW_SESSION_STATE_CANCELLED:
            // OnPlayNowCancel reports the cancel.
            break;

        case PLAYNOW_SESSION_STATE_COMPLETE:
        {
            DropPlayNowResultList();
            mPlayNowCurrentSession = -1;

            char resultType[128];
            if (result.GetAttributes()->GetString(GBPN_RESULT_KEY, resultType, sizeof(resultType)))
            {
                if (strcmp(resultType, GBPN_RESULT_NO_MATCH) == 0)
                {
                    EndPlayNowSession();

                    TransactionAttributeMap attributes(res, GBPN_ATTRIBUTES_PREFIX, GBPN_ATTRIBUTES_POSTFIX);
                    GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowCancelled, TranslateErrorCode(0), PLAYNOW_CANCEL_NO_MATCH, static_cast<const AttributeMap *>(&attributes));
                }
                else if (strcmp(resultType, GBPN_RESULT_NO_SERVER) == 0)
                {
                    EndPlayNowSession();

                    TransactionAttributeMap attributes(res, GBPN_ATTRIBUTES_PREFIX, GBPN_ATTRIBUTES_POSTFIX);
                    GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowCancelled, TranslateErrorCode(0), PLAYNOW_CANCEL_NO_SERVER, static_cast<const AttributeMap *>(&attributes));
                }
                else if (strcmp(resultType, GBPN_RESULT_JOIN) == 0 || strcmp(resultType, GBPN_RESULT_LIST) == 0)
                {
                    PlayNowLookupGameInfo(res);
                }
                else if (strcmp(resultType, GBPN_RESULT_CREATE) == 0)
                {
                    PlayNowCreateGame(res, false);
                }
                else
                {
                    TransactionAttributeMap attributes(res, GBPN_ATTRIBUTES_PREFIX, GBPN_ATTRIBUTES_POSTFIX);
                    GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowStatus, static_cast<const AttributeMap *>(&attributes));
                }
            }
            break;
        }

        case PLAYNOW_SESSION_STATE_ACTIVE:
        {
            char resultType[128];
            if (result.GetAttributes()->GetString(GBPN_RESULT_KEY, resultType, sizeof(resultType)) && strcmp(resultType, GBPN_RESULT_CREATE_PROXY) == 0)
            {
                // The service picked this host to create the game for its play group.
                PlayGroup *group = NULL;
                if (ServiceHubImpl::Instance()->GetPlayGroupManagerBase() != NULL)
                    group = ServiceHubImpl::Instance()->GetPlayGroupManager()->GetCurrentPlayGroup();
                if (group != NULL && group->GetLocalMember()->IsOwner())
                {
                    PlayNowCreateGame(res, true);
                }
            }
            else
            {
                TransactionAttributeMap attributes(res, GBPN_ATTRIBUTES_PREFIX, GBPN_ATTRIBUTES_POSTFIX);
                GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowStatus, static_cast<const AttributeMap *>(&attributes));
            }
            break;
        }

        default:
        {
            TransactionAttributeMap attributes(res, GBPN_ATTRIBUTES_PREFIX, GBPN_ATTRIBUTES_POSTFIX);
            GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowStatus, static_cast<const AttributeMap *>(&attributes));
            break;
        }
    }
}

/**
  \brief Looks up the games of a Play Now result (to join or to list): fills the result list with
         them one by one (GetNextPlayNowListGameData, OnPlayNowGameData), from a copy of the
         result transaction. Without games the session ends and the listeners get the number of
         available servers (OnPlayNowListGames).
  \param res  The service's status update with the result.
*/
// 0x832B68A0
void GameBrowserImpl::PlayNowLookupGameInfo(Transaction *res)
{
    AllocNamePusher tempMemPusher("GameBrowserImpl::PlayNowLookupGameInfo");

    PlayNowStatusResult result(res);
    const TransactionAttributeMap *map = static_cast<const TransactionAttributeMap *>(result.GetAttributes());

    int gameCount = map->GetIntInternal(GBPN_GAME_COUNT_KEY, 0, true);
    if (gameCount > 0)
    {
        mPlayNowResultList.Allocate(gameCount);

        // The lookups outlive res: keep a copy of the transaction and its buffer (OnPlayNowGameData frees them).
        Transaction *playNowTransaction = (Transaction *)AllocatorImpl::InternalInstance()->Alloc(sizeof(Transaction), ALLOCATION_TYPE_DEFAULT);
        memcpy(playNowTransaction, res, sizeof(Transaction));
        char *buf = (char *)AllocatorImpl::InternalInstance()->Alloc(res->GetSize(), ALLOCATION_TYPE_DEFAULT);
        res->GetCopyOfBuffer(buf, res->GetSize());
        playNowTransaction->SetBuffer(buf);

        mPlayNowResultsListIndex = 0;
        GetNextPlayNowListGameData(playNowTransaction, &result);
    }
    else
    {
        EndPlayNowSession();
        int resettableServerCount = result.GetAttributes()->GetInt(GBPN_AVAILABLE_SERVER_COUNT_KEY, 0);

        TelemetryHelperLogEvent('PNOW', 'EVNZ', NULL);

        GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowListGames, resettableServerCount, static_cast<const AttributeMap *>(NULL));
    }
}

/**
  \brief Asks the Theater for the data of the next game of a Play Now result (OnPlayNowGameData).
  \param playNowTransaction  The copy of the result transaction.
  \param pnResult            The result.
*/
// 0x832B6AA8
void GameBrowserImpl::GetNextPlayNowListGameData(Transaction *playNowTransaction, PlayNowStatusResult *pnResult)
{
    char tempKey[64];

    sprintf(tempKey, "%s.%i.%s", GBPN_GAME_LIST_KEY, mPlayNowResultsListIndex, GBPN_GAME_LIST_LID_KEY);
    int lid = static_cast<const TransactionAttributeMap *>(pnResult->GetAttributes())->GetIntInternal(tempKey, 0, true);
    sprintf(tempKey, "%s.%i.%s", GBPN_GAME_LIST_KEY, mPlayNowResultsListIndex, GBPN_GAME_LIST_GID_KEY);
    int gid = static_cast<const TransactionAttributeMap *>(pnResult->GetAttributes())->GetIntInternal(tempKey, 0, true);

    Transaction ft;
    mTheaterService->GetGameData(&ft, lid, gid);
    mTheaterService->GetTransactor()->Nonblock(&ft, this, &GameBrowserImpl::OnPlayNowGameData, playNowTransaction, kPlayNowTimeoutMillis);

    // CancelPlayNowInternal cancels this lookup.
    mPlayNowCurrentGameDataTID = ft.GetId();
    mPlayNowResultsListIndex++;
}

/**
  \brief Handles the data of a game of a Play Now result: adds the game, with its fit, to the result
         list and looks the next game up. After the last game: a join result joins the first game
         (OnPlayNowJoinGame) or, when not all games came, cancels with no server; a list result
         reports the games (OnPlayNowListGames). Then frees the copy of the result transaction.
  \param res   The Theater's game data.
  \param pnrt  The copy of the result transaction.
*/
// 0x832B6C60
void GameBrowserImpl::OnPlayNowGameData(Transaction *res, void *pnrt)
{
    // The lookup was cancelled (CancelPlayNowInternal).
    if (mPlayNowCurrentGameDataTID == -1)
        return;
    mPlayNowCurrentGameDataTID = -1;

    Transaction *playNowTransaction = (Transaction *)pnrt;
    PlayNowStatusResult pnResult(playNowTransaction);

    float fit = pnResult.GetAttributes()->GetFloat(GBPN_RESULT_AVG_FIT, 0.0f);

    if (!res->IsInError())
    {
        TheaterGetGameDataResult result(res);
        int lr = result.GetLobbyId();
        int gr = result.GetGameId();
        GameBrowserGameImpl *gbgi = mGamePool.GetOrCreateGame(lr, gr);
        gbgi->SetData(&result, this, true, res->GetId());

        // Without an average fit, each game has its own.
        if (fit == 0.0f)
        {
            char tempKey[64];
            sprintf(tempKey, "%s.%i.%s", GBPN_GAME_LIST_KEY, mPlayNowResultList.GetGameCount(), GBPN_GAME_LIST_FIT_KEY);
            fit = static_cast<const TransactionAttributeMap *>(pnResult.GetAttributes())->GetFloatInternal(tempKey, 0.0f, true);
        }

        gbgi->SetPlayNowFit(fit);
        mPlayNowResultList.AddGame(gbgi);
    }
    else
    {
        // The lookup was cancelled; the cancel ends the session.
        if (res->GetErrorCode() == kTransactionErrorCancelled)
        {
            DropPlayNowResultList();
            AllocatorImpl::InternalInstance()->Free(playNowTransaction->GetBuffer(), ALLOCATION_TYPE_DEFAULT);
            AllocatorImpl::InternalInstance()->Free(playNowTransaction, ALLOCATION_TYPE_DEFAULT);
            return;
        }
    }

    int gameCount = mPlayNowResultList.GetAllocatedCount();
    if (mPlayNowResultsListIndex < (unsigned int)gameCount)
    {
        GetNextPlayNowListGameData(playNowTransaction, &pnResult);
        return;
    }

    char resultType[128];
    pnResult.GetAttributes()->GetString(GBPN_RESULT_KEY, resultType, sizeof(resultType));
    if (strcmp(resultType, GBPN_RESULT_JOIN) == 0)
    {
        if (mPlayNowResultList.IsFull())
        {
            EndPlayNowSession();
            GameBrowserGame *game = mPlayNowResultList.GetGameByIndex(0);
            TransactionAttributeMap attributes(playNowTransaction, GBPN_ATTRIBUTES_PREFIX, GBPN_ATTRIBUTES_POSTFIX);

            GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowJoinGame, game->GetLobbyRef(), game->GetGameRef(), static_cast<const AttributeMap *>(&attributes), fit);
        }
        else
        {
            EndPlayNowSession();

            GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowCancelled, TranslateErrorCode(0), PLAYNOW_CANCEL_NO_SERVER, static_cast<const AttributeMap *>(NULL));
        }
    }
    else
    {
        EndPlayNowSession();
        TransactionAttributeMap attributes(playNowTransaction, GBPN_ATTRIBUTES_PREFIX, GBPN_ATTRIBUTES_POSTFIX);
        int resettableServerCount = playNowTransaction->GetInt(GBPN_AVAILABLE_SERVER_COUNT_KEY, 0);

        if (mPlayNowResultList.GetGameCount() == 0)
        {
            TelemetryHelperLogEvent('PNOW', 'EVNZ', NULL);
        }
        else
        {
            float maxFit = 0.0f;
            for (int i = 0; i < mPlayNowResultList.GetGameCount(); i++)
            {
                if (mPlayNowResultList.GetByIndexInternal(i)->GetPlayNowFit() > maxFit)
                    maxFit = mPlayNowResultList.GetByIndexInternal(i)->GetPlayNowFit();
            }

            TelemetryHelperLogFloatEvent('PNOW', 'FITC', maxFit);
        }

        GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowListGames, resettableServerCount, static_cast<const AttributeMap *>(&attributes));
    }

    AllocatorImpl::InternalInstance()->Free(playNowTransaction->GetBuffer(), ALLOCATION_TYPE_DEFAULT);
    AllocatorImpl::InternalInstance()->Free(playNowTransaction, ALLOCATION_TYPE_DEFAULT);
}

/**
  \brief Handles a Play Now result that asks to create a game: fills the create-game parameters
         (size, reset tag, reserved players, game attributes; the "version" attribute is the game
         protocol version, a "U-" prefix is dropped from attribute names). For a proxy the play
         group creates the game for the new host; otherwise the session ends and the listeners
         create it (OnPlayNowCreateGame).
  \param res      The service's status update with the result.
  \param isProxy  Whether this host creates the game for its play group.
*/
// 0x832B7278
void GameBrowserImpl::PlayNowCreateGame(Transaction *res, bool isProxy)
{
    AllocNamePusher tempMemPusher("GameBrowserImpl::PlayNowCreateGame");

    PlayNowStatusResult result(res);
    const TransactionAttributeMap *map = static_cast<const TransactionAttributeMap *>(result.GetAttributes());

    int maxPlayers = map->GetInt("maxGameSize", 0);
    char resetTag[128];
    map->GetString("resetTag", resetTag, sizeof(resetTag));

    bool ranked = false;

    GameManagerCreateGameParamsEx newGameParams;
    PlayNowFillOutCreateGameParams(&newGameParams, maxPlayers, resetTag, "", ranked);

    // The players to reserve slots for.
    char tmpKey[128];
    int reservationCount = map->GetIntInternal("props.{reservation}.[]", 0, true);
    __int64 *reserveIds = NULL;
    if (reservationCount > 0)
    {
        reserveIds = (__int64 *)AllocatorImpl::InternalInstance()->Alloc(reservationCount * sizeof(__int64), ALLOCATION_TYPE_DEFAULT);
        for (int i = 0; i < reservationCount; i++)
        {
            sprintf(tmpKey, "props.{reservation}.%d.id", i);
            reserveIds[i] = map->GetInt64Internal(tmpKey, 0, true);
        }
    }

    newGameParams.SetReserveIds(reserveIds, reservationCount);

    const char *attribPrefix = "props.{attrib}";
    sprintf(tmpKey, "%s.[]", attribPrefix);
    unsigned int numGameAttribs = map->GetIntInternal(tmpKey, 0, true);
    AttributeMap *paramMap = newGameParams.GetAttributes();
    if (numGameAttribs > 0)
    {
        char attrName[64];
        char attrValue[64];

        for (unsigned int i = 0; i < numGameAttribs; i++)
        {
            attrName[0] = '\0';
            attrValue[0] = '\0';

            sprintf(tmpKey, "%s.%d.name", attribPrefix, i);
            map->GetStringInternal(tmpKey, attrName, sizeof(attrName), true);

            sprintf(tmpKey, "%s.%d.value", attribPrefix, i);
            map->GetStringInternal(tmpKey, attrValue, sizeof(attrValue), true);

            if (strcmp("version", attrName) == 0)
            {
                newGameParams.SetGameProtocolVersion(attrValue);
            }
            else
            {
                if (attrName[0] == 'U' && attrName[1] == '-')
                {
                    memmove(attrName, attrName + 2, strlen(attrName) - 1);
                }
                paramMap->SetString(attrName, attrValue);
            }
        }
    }

    float fit = map->GetFloat(GBPN_RESULT_AVG_FIT, 0.0f);

    TransactionAttributeMap playNowAttributes(res, GBPN_ATTRIBUTES_PREFIX, GBPN_ATTRIBUTES_POSTFIX);
    if (isProxy)
    {
        __int64 hostId = map->GetInt64("newHostId", 0);
        PlayGroupImpl *group = NULL;
        if (ServiceHubImpl::Instance()->GetPlayGroupManagerBase() != NULL)
            group = static_cast<PlayGroupImpl *>(ServiceHubImpl::Instance()->GetPlayGroupManager()->GetCurrentPlayGroup());
        if (group != NULL)
        {
            group->HandleCreateGameProxy(hostId, &newGameParams, &playNowAttributes);
        }
    }
    else
    {
        EndPlayNowSession();

        GetDispatcher()->Dispatch(&GameBrowserListener::OnPlayNowCreateGame, static_cast<const GameManagerCreateGameParamsEx *>(&newGameParams), static_cast<const AttributeMap *>(&playNowAttributes), fit);
    }

    AllocatorImpl::InternalInstance()->Free(reserveIds, ALLOCATION_TYPE_DEFAULT);
}

/**
  \brief Fills the create-game parameters of a Play Now game: this host reserved as the host, the
         local user's name as the game name, maxPlayers participants, a 120 s reservation timeout.
  \param params      The parameters.
  \param maxPlayers  The number of participants.
  \param resetTag    The reset ticket.
  \param version     The game protocol version.
  \param ranked      Whether the game is ranked.
*/
// 0x832B7738
void GameBrowserImpl::PlayNowFillOutCreateGameParams(GameManagerCreateGameParamsEx *params, int maxPlayers, const char *resetTag, const char *version, bool ranked)
{
    params->SetReserveHostStatus(true);
    params->SetGameProtocolVersion(version);
    params->SetGameName(ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUsername());
    params->SetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT, maxPlayers);
    params->SetReserveTimeout(120);
    params->SetResetTicket(resetTag);
    params->SetRanked(ranked);
}

/// Returns the games of the last Play Now result.
// 0x832B7830
GameBrowserGameList *GameBrowserImpl::GetPlayNowResultList()
{
    return &mPlayNowResultList;
}

/**
  \brief Frees the games of the last Play Now result.
*/
// 0x832B7860
void GameBrowserImpl::DropPlayNowResultList()
{
    mPlayNowResultList.Clear();
    mPlayNowResultsListIndex = 0;
}

/**
  \brief Ends the Play Now session and tells the internal listeners (OnPlayNowSessionEnded).
*/
// 0x832B7898
void GameBrowserImpl::EndPlayNowSession()
{
    mPlayNowSessionActive = false;
    mPlayNowCurrentSession = -1;
    mInternalDispatcher.Dispatch(&GameBrowserListenerInternal::OnPlayNowSessionEnded);
}

} // namespace Fesl
