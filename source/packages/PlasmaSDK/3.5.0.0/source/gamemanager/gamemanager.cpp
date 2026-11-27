// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerImpl: the game manager (theater game joins and hosting, queued games, DirtySDK VoIP).

#include "commudp.h"
#include "dirtynet.h"
#include "prototunnel.h"
#include "voip.h"
#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/feslgeneral.h"
#include "fesl/hubsingle.h"
#include "fesl/telemetrymanager.h"
#include "fesl/threads.h"
#include "fesl/transactor.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/gamemanager/gamemanagerdemangler.h"
#include "fesl/internal/gamemanager/gamemanagerutilimpl.h"
#include "fesl/internal/playgroupmanager/playgroupimpl.h"
#include "fesl/juice/juiceplasmaapi.h"
#include "fesl/playgroupmanager/playgroupmanager.h"

#include <stdio.h>

namespace Fesl {


/// DirtySDK VoIP event callback: forwards to the game the VoIP was started for.
// 0x83307150
void OnVoipStatusChanged(VoipRefT *pVoip, VoipCbTypeE eCbType, int iValue, void *pUserData)
{
    static_cast<GameManagerGameImpl *>(pUserData)->OnVoipStatusChanged(pVoip, eCbType, iValue);
}






/// Creates the game manager of a service hub (a GameManagerImpl).
// 0x83307190
Manager *CreateGameManager(ServiceHubImpl *shi)
{
    return new GameManagerImpl();
}

// 0x83307200
GameManager::~GameManager() {}
// 0x83307238
GameManagerImpl::GameManagerImpl() : GameManager()
{
    Clear();
    mQueuedGameList.Alloc(0, MAX_GAME_COUNT, true, false);
}
// 0x83307320
GameManagerImpl::~GameManagerImpl()
{
    Shutdown();
}
// 0x83307430
void GameManagerImpl::Shutdown()
{
    ServiceHubImpl::Instance()->RemoveIdler(this);


    while (mGameList.begin() != mGameList.end())
    {
        GameManagerHostedGameImpl *game = mGameList.front().get();
        DestroyGameInternal(game);
    }

    if (mDemangler != NULL)
    {
        delete mDemangler;
        mDemangler = NULL;
    }

    if (mGameConnectionFactory != NULL)
    {
        delete mGameConnectionFactory;
        mGameConnectionFactory = NULL;
    }

    Clear();
}
// 0x83307600
void GameManagerImpl::Clear()
{
    mLastInternalError = 0;
    mActiveGame = NULL;
    mHostedGame = NULL;
    mGameBrowser = NULL;
    mDemangler = NULL;
    mInNumberOfPackets = 0;
    mOutNumberOfPackets = 0;
    mGameConnectionFactory = NULL;
    mEchoSent = false;
    mExternalAddress.SetAddress(0);
    mExternalAddress.SetPort(0);


    mVoipRef = NULL;
    mVoipMuted = false;
    mVoipSpeaking = false;
    mVoipSendBits = 0;
    mVoipReceiveBits = 0;
    mVoipSpeakingBits = 0;
    mHeadsetConnectedBits = 0;
}

/// Starts the game manager: packet limits, connection factory, demangler, Theater notices, idling.
// 0x83307700
void GameManagerImpl::Initialize(unsigned short listenPort, GameManagerDemanglerType demanglerType, int inNumberOfPackets, int outNumberOfPackets)
{

    if (inNumberOfPackets <= 0) inNumberOfPackets = 32;
    if (outNumberOfPackets <= 0) outNumberOfPackets = 32;


    mInNumberOfPackets = inNumberOfPackets;
    mOutNumberOfPackets = outNumberOfPackets;

    mEchoService.AddListener(this);
    mGameBrowser = static_cast<GameBrowserImpl *>(HubSingle::Instance()->GetGameBrowser());

    mGameConnectionFactory = new GameManagerConnectionFactoryDirtySock();
    SetListenPort(listenPort);
    SetDemanglerType(demanglerType);


    mDemangler = CreateGameManagerDemangler();

    // The Theater's unsolicited transactions for the games.
    Transactor *theaterTransactor = ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor();
    theaterTransactor->SetAsyncCallback(THEATER_TXN_ENTER_GAME_HOST_REQUEST, this, &GameManagerImpl::OnEnterGameHostRequestNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_KICK_PLAYER, this, &GameManagerImpl::OnPlayerKickNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_GAME_RESET, this, &GameManagerImpl::OnResetGameNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_GAME_RECLAIM, this, &GameManagerImpl::OnReclaimGameNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_ENTER_GAME_NOTICE, this, &GameManagerImpl::OnEnterGameNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_QUEUE_INFO_NOTICE, this, &GameManagerImpl::OnQueueInfoNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_GAME_REMOVED, this, &GameManagerImpl::OnGameRemovedNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_HOST_ACKNOWLEDGE, this, &GameManagerImpl::OnHostAcknowledgeNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_HOST_TRANSFER_START_NOTICE, this, &GameManagerImpl::OnHostTransferStartNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_HOST_TRANSFER_FINISH_NOTICE, this, &GameManagerImpl::OnHostTransferFinishNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_RESERVATION_NOTIFY, this, &GameManagerImpl::OnReservationNotifyNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_RESERVATION_CANCELLED, this, &GameManagerImpl::OnReservationCancelledNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_QUEUE_ENTER, this, &GameManagerImpl::OnQueuedPlayerEntryNotice, NULL);
    theaterTransactor->SetAsyncCallback(THEATER_TXN_QUEUE_LEAVE, this, &GameManagerImpl::OnQueuedPlayerLeaveNotice, NULL);

    ServiceHubImpl::Instance()->AddIdler(this);

    mDispatcher.SetDebugListener(Juice::PlasmaApi::cPlasmaBase::Instance()->GetGameManagerDebugListener());
}






/// Idles every game (destroying the ones waiting for it) and the connection factory.
// 0x83307BA8
void GameManagerImpl::Idle(unsigned long curMillis)
{
    GameListType::iterator itr = mGameList.begin();
    GameListType::iterator end = mGameList.end();
    while (itr != end)
    {
        GameManagerGameImpl *game = itr->get();
        ++itr;  // step on first: destroying the game erases its node

        if (game->IsDestroyPending())
        {
            DestroyGameInternal(game);
        }
        else
        {
            game->Idle(curMillis);
        }
    }


    mGameConnectionFactory->Idle(curMillis);
}







/// Adds a game manager listener.
// 0x83307CE8
void GameManagerImpl::AddListener(GameManagerListener *listener)
{


    Threads::Instance()->Enter();
    mDispatcher.AddListener(listener);
    Threads::Instance()->Leave();
}
// 0x83307D70
void GameManagerImpl::RemoveListener(GameManagerListener *listener)
{
    Threads::Instance()->Enter();
    mDispatcher.RemoveListener(listener);
    Threads::Instance()->Leave();
}
// 0x83307DF8
int GameManagerImpl::TranslateErrorCode(int error)
{
    int result = 0;

    mLastInternalError = error;

    // The Theater's server codes (FourCCs) and the transaction errors become GAMEMANAGER_ERR_* codes;
    // other errors pass through. Game manager failures worth reporting go to telemetry first.




    if (error == GAMEMANAGER_ERR_GAME_NOT_FOUND || error == GAMEMANAGER_ERR_PLAYER_NOT_ELIGIBLE_TO_HOST || error == GAMEMANAGER_ERR_TOO_MANY_PLAYERS || error == GAMEMANAGER_ERR_JOIN_DENIED || error == GAMEMANAGER_ERR_FAILED_TO_CONNECT_TO_HOST || error == GAMEMANAGER_ERR_GAMENAME_EMPTY)
    {



        TelemetryHelperLogIntEvent('GMGR', 'ERRR', error);
    }

    switch (error)
    {
        case 'misc':
        case 'lbfl':
            result = GAMEMANAGER_ERR_SERVER;
            break;

        case 'auth':
            result = GAMEMANAGER_ERR_NOT_AUTHORIZED;
            break;

        case 'told':
        case 'prot':
        case 'nrom':
        case 'nhos':
        case 'bbra':
        case 'bpar':
        case 'ingm':
        case -100:
        case -109:
        case -103:
        case ERR_CANCELLED:
        case -105:
            result = GAMEMANAGER_ERR_SYSTEM;
            break;

        case 'band':
            result = CONN_ERR_BANNED;
            break;

        case 'jden':
            result = GAMEMANAGER_ERR_JOIN_DENIED;
            break;

        case 'bsec':
            result = GAMEMANAGER_ERR_BAD_SECRET;
            break;

        case 'long':
            result = GAMEMANAGER_ERR_TIMEOUT_TOO_LONG;
            break;

        case 'ntfn':
        case 'ngam':
            result = GAMEMANAGER_ERR_GAME_NOT_FOUND;
            break;

        default:
            result = error;
            break;
    }

    return result;
}
// 0x83308130
GameManagerHostedGameImpl *GameManagerImpl::GetGameByRefInternal(int lr, int gr)
{
    GameManagerHostedGameImpl *result = NULL;
    GameListType::iterator itr = mGameList.begin();
    GameListType::iterator end = mGameList.end();

    while (itr != end)
    {
        if (itr->get()->GetLobbyRef() == lr && itr->get()->GetGameRef() == gr)
        {
            result = itr->get();
            break;
        }

        ++itr;
    }

    return result;
}






/// Sets how peer addresses are demangled; only while there is no game.
// 0x83308260
void GameManagerImpl::SetDemanglerType(GameManagerDemanglerType demanglerType)
{
    FESL_VERIFY(mGameList.empty());
    if (mGameList.empty())
        mDemanglerType = demanglerType;
}
// 0x83308318
void GameManagerImpl::SetListenPort(unsigned short port)
{
    FESL_VERIFY(mGameList.empty());
    if (mGameList.empty() && mGameConnectionFactory != NULL)
        mGameConnectionFactory->SetListenPort(port);

    DoEcho(NULL);
}
// 0x83308400
unsigned short GameManagerImpl::GetListenPort() const
{
    return mGameConnectionFactory != NULL ? mGameConnectionFactory->GetListenPort() : (unsigned short)0;
}
// 0x83308478
const InternetAddress *GameManagerImpl::GetExternalAddress() const
{
    return &mExternalAddress;
}
// 0x833084A8
unsigned short GameManagerImpl::GetExternalPort() const
{
    return mExternalAddress.GetPort() != 0 ? mExternalAddress.GetPort() : GetListenPort();
}

/**
  \brief Would ask the echo service for the external address of a hosted game; compiled out of this
         build (an empty body on the Xenon).
*/


// 0x83308528
void GameManagerImpl::DoEcho(GameManagerHostedGameImpl *hostedGame)
{
    // Nothing on this platform.



















}
// 0x83308550
void GameManagerImpl::OnEchoResult(int err, InternetAddress *address, void *userData)
{
    mEchoSent = false;
    mGameConnectionFactory->StopRawReceiving();

    if (err == 0)
    {
        mExternalAddress = *address;
    }
}

/**
  \brief When the local user owns the current playgroup, gives the user ids of its members (who join
         games with the owner); userArray stays as it is otherwise.
*/

// 0x833085C8
void GameManagerImpl::CreatePlayGroupUserIdArray(__int64 *&userArray, unsigned int &numUsers)
{

    if (ServiceHubImpl::Instance()->GetPlayGroupManagerBase() != NULL)
    {
        PlayGroupImpl *pg = static_cast<PlayGroupImpl *>(HubSingle::Instance()->GetPlayGroupManager()->GetCurrentPlayGroup());
        if (pg != NULL && pg->IsOwner())
        {
            pg->BuildJoinGameUserIdArray(userArray, numUsers);
        }
    }
}


/// Frees an array CreatePlayGroupUserIdArray made.
// 0x833325B8
inline void GameManagerImpl::DestroyPlayGroupUserIdArray(__int64 *&userArray)
{
    if (userArray != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(userArray, ALLOCATION_TYPE_TEMPORARY_USE);
        userArray = NULL;
    }
}


/// An observer may not join a playgroup, nor any game while it is in a playgroup.
// 0x83308698
bool GameManagerImpl::ValidatePlayerTypeForGameJoin(GamePlayerType playerType, TheaterGameType gameType) const
{
    if (playerType == GAME_PLAYER_TYPE_OBSERVER)
    {

        if (gameType == THEATER_GAME_TYPE_PLAYGROUP)
        {
            Debug::Instance()->Log("Error: trying to join a playgroup as an observer.");
            return false;
        }


        if (GetLocalPlayerPlaygroupRef() != 0)
        {
            Debug::Instance()->Log("Error: trying to join a game as an observer while already a playgroup member.");
            return false;
        }
    }

    return true;
}


/// The reference of the current playgroup, or 0 when there is none.
// 0x83308768
__int64 GameManagerImpl::GetLocalPlayerPlaygroupRef() const
{
    if (ServiceHubImpl::Instance()->GetPlayGroupManagerBase() != NULL)
    {
        PlayGroup *pg = HubSingle::Instance()->GetPlayGroupManager()->GetCurrentPlayGroup();
        if (pg != NULL)
        {
            return pg->GetReference();
        }
    }
    return 0;
}


/// An observer in a playgroup is turned away before any request: a game is made only to report the
/// join as denied. Returns true when the join was denied.
// 0x83308820
bool GameManagerImpl::TryDenyJoinGame(GamePlayerType playerType)
{

    if (playerType == GAME_PLAYER_TYPE_OBSERVER && GetLocalPlayerPlaygroupRef() != 0)
    {
        GameManagerHostedGameImpl *result = new GameManagerHostedGameImpl();
        mGameList.push_back(GameListType::value_type(result));
        result->Join(this, &mDispatcher, GAMEMANAGER_ERR_JOIN_DENIED, GAMEMANAGER_ENTRY_FAILURE_OBSERVER_IN_PLAYGROUP);
        return true;
    }
    return false;
}

/**
  \brief Joins the game gr of lobby lr (with the members of the local user's playgroup when the user
         owns it) and tells the internal listeners that a public join was made.
*/















// 0x83308910
void GameManagerImpl::JoinGame(int lr, int gr, const AttributeMap *requestAttribs, GamePlayerType playerType)
{
    FESL_VERIFY(mActiveGame == NULL);
    if (mActiveGame == NULL)
    {
        // An observer in a playgroup gets its denial from TryDenyJoinGame.
        if (TryDenyJoinGame(playerType))
        {
            return;
        }

        __int64 *group = NULL;
        unsigned int groupCount = 0;
        CreatePlayGroupUserIdArray(group, groupCount);


        mActiveGame = JoinGameInternal(lr, gr, requestAttribs, group, groupCount, THEATER_GAME_TYPE_GAME, &mDispatcher, playerType);

        DestroyPlayGroupUserIdArray(group);


        GetInternalDispatcher()->Dispatch(&GameManagerListenerInternal::OnPublicJoinGameCalled);
    }
}




/// Sends the Theater's enter game request for game gr of lobby lr and makes the game that waits for it.
// 0x83308AA0
GameManagerHostedGameImpl *GameManagerImpl::JoinGameInternal(int lr, int gr, const AttributeMap *requestAttribs, __int64 group[], unsigned int groupCount, TheaterGameType gameType, Dispatcher<GameManagerListener,8> *dispatcher, GamePlayerType playerType)
{
    if (!ValidatePlayerTypeForGameJoin(playerType, gameType))
    {
        FESL_ASSERT(false && "couldn't validate playerType for JoinGame");
        return NULL;
    }

    char buf[512];
    Transaction txn(buf, sizeof(buf));



    ServiceHubImpl::Instance()->GetTheaterService()->EnterGameRequest(&txn, lr, gr, GetExternalPort(), GetListenPort(), requestAttribs, group, groupCount, playerType, GetLocalPlayerPlaygroupRef());

    return JoinGameInternalCommon(&txn, gameType, playerType, dispatcher);
}

// 0x83308C50
void GameManagerImpl::JoinGame(const char *userName, const AttributeMap *requestAttribs, GamePlayerType playerType)
{
    FESL_VERIFY(mActiveGame == NULL);
    if (mActiveGame == NULL)
    {

        if (TryDenyJoinGame(playerType))
        {
            return;
        }

        __int64 *group = NULL;
        unsigned int groupCount = 0;
        CreatePlayGroupUserIdArray(group, groupCount);


        mActiveGame = JoinGameInternal(userName, requestAttribs, group, groupCount, THEATER_GAME_TYPE_GAME, &mDispatcher, playerType);

        DestroyPlayGroupUserIdArray(group);


        GetInternalDispatcher()->Dispatch(&GameManagerListenerInternal::OnPublicJoinGameCalled);
    }
}





// 0x83308DD0
GameManagerHostedGameImpl *GameManagerImpl::JoinGameInternal(const char *username, const AttributeMap *requestAttribs, __int64 group[], unsigned int groupCount, TheaterGameType gameType, Dispatcher<GameManagerListener,8> *dispatcher, GamePlayerType playerType)
{
    if (!ValidatePlayerTypeForGameJoin(playerType, gameType))
    {
        FESL_ASSERT(false && "couldn't validate playerType for JoinGame");
        return NULL;
    }

    char buf[512];
    Transaction txn(buf, sizeof(buf));


    ServiceHubImpl::Instance()->GetTheaterService()->EnterGameRequest(&txn, username, GetExternalPort(), GetListenPort(), gameType, requestAttribs, group, groupCount, playerType, GetLocalPlayerPlaygroupRef());

    return JoinGameInternalCommon(&txn, gameType, playerType, dispatcher);
}

// 0x83308F88
void GameManagerImpl::JoinGame(__int64 id, const AttributeMap *requestAttribs, GamePlayerType playerType)
{
    FESL_VERIFY(mActiveGame == NULL);
    if (mActiveGame == NULL)
    {

        if (TryDenyJoinGame(playerType))
        {
            return;
        }

        __int64 *group = NULL;
        unsigned int groupCount = 0;
        CreatePlayGroupUserIdArray(group, groupCount);


        mActiveGame = JoinGameInternal(id, requestAttribs, group, groupCount, THEATER_GAME_TYPE_GAME, &mDispatcher, playerType);

        DestroyPlayGroupUserIdArray(group);


        GetInternalDispatcher()->Dispatch(&GameManagerListenerInternal::OnPublicJoinGameCalled);
    }
}





// 0x83309108
GameManagerHostedGameImpl *GameManagerImpl::JoinGameInternal(__int64 id, const AttributeMap *requestAttribs, __int64 group[], unsigned int groupCount, TheaterGameType gameType, Dispatcher<GameManagerListener,8> *dispatcher, GamePlayerType playerType)
{
    if (!ValidatePlayerTypeForGameJoin(playerType, gameType))
    {
        FESL_ASSERT(false && "couldn't validate playerType for JoinGame");
        return NULL;
    }

    char buf[512];
    Transaction txn(buf, sizeof(buf));


    ServiceHubImpl::Instance()->GetTheaterService()->EnterGameRequest(&txn, id, GetExternalPort(), GetListenPort(), gameType, requestAttribs, group, groupCount, playerType, GetLocalPlayerPlaygroupRef());

    return JoinGameInternalCommon(&txn, gameType, playerType, dispatcher);
}

// 0x833092C0
void GameManagerImpl::JoinGame(const unsigned __int64 &xuid, const AttributeMap *requestAttribs, GamePlayerType playerType)
{
    FESL_VERIFY(mActiveGame == NULL);
    if (mActiveGame == NULL)
    {

        if (TryDenyJoinGame(playerType))
        {
            return;
        }

        __int64 *group = NULL;
        unsigned int groupCount = 0;
        CreatePlayGroupUserIdArray(group, groupCount);


        mActiveGame = JoinGameInternal(xuid, requestAttribs, group, groupCount, THEATER_GAME_TYPE_GAME, &mDispatcher, playerType);

        DestroyPlayGroupUserIdArray(group);


        GetInternalDispatcher()->Dispatch(&GameManagerListenerInternal::OnPublicJoinGameCalled);
    }
}





// 0x83309440
GameManagerHostedGameImpl *GameManagerImpl::JoinGameInternal(const unsigned __int64 &xuid, const AttributeMap *requestAttribs, __int64 group[], unsigned int groupCount, TheaterGameType gameType, Dispatcher<GameManagerListener,8> *dispatcher, GamePlayerType playerType)
{
    if (!ValidatePlayerTypeForGameJoin(playerType, gameType))
    {
        FESL_ASSERT(false && "couldn't validate playerType for JoinGame");
        return NULL;
    }

    char buf[512];
    Transaction txn(buf, sizeof(buf));


    ServiceHubImpl::Instance()->GetTheaterService()->EnterGameRequest(&txn, xuid, GetExternalPort(), GetListenPort(), gameType, requestAttribs, group, groupCount, playerType, GetLocalPlayerPlaygroupRef());

    return JoinGameInternalCommon(&txn, gameType, playerType, dispatcher);
}

/// Makes the game that waits for the answer to the enter game request txn.
// 0x833095F8
GameManagerHostedGameImpl *GameManagerImpl::JoinGameInternalCommon(Transaction *txn, TheaterGameType gameType, GamePlayerType playerType, Dispatcher<GameManagerListener,8> *dispatcher)
{
    GameManagerHostedGameImpl *result = new GameManagerHostedGameImpl();
    mGameList.push_back(GameListType::value_type(result));
    result->Join(this, txn, gameType, playerType, dispatcher);
    return result;
}
// 0x833096D0
void GameManagerImpl::CancelJoinGame()
{
    FESL_VERIFY(mActiveGame != NULL);
    if (mActiveGame != NULL)
    {
        mActiveGame->CancelJoinGame();
    }
}





/// The extended parameters are created like the plain ones.
// 0x83309770
void GameManagerImpl::CreateGameEx(const GameManagerCreateGameParamsEx *options)
{
    CreateGame(options);
}
// 0x833097B0
void GameManagerImpl::CreateGame(const GameManagerCreateGameParams *options)
{
    if (mHostedGame == NULL)
    {
        mActiveGame = mHostedGame = CreateGameInternal(options, THEATER_GAME_TYPE_GAME, 0, &mDispatcher);


        GetInternalDispatcher()->Dispatch(&GameManagerListenerInternal::OnPublicCreateGameCalled);
    }
    else  // already hosting: a game is made only to report the error
    {
        FESL_VERIFY(false && "Error: Already Hosting a game; cannot create another one!");
        GameManagerHostedGameImpl *result = new GameManagerHostedGameImpl();
        mGameList.push_back(GameListType::value_type(result));
        result->Create(this, &mDispatcher, GAMEMANAGER_ERR_ALREADY_HOSTING_GAME);
    }
}

/// Makes a hosted game and starts creating it on the Theater.
// 0x83309940
GameManagerHostedGameImpl *GameManagerImpl::CreateGameInternal(const GameManagerCreateGameParams *options, TheaterGameType gameType, unsigned short overrideListenPortOffset, Dispatcher<GameManagerListener,8> *dispatcher)
{
    GameManagerHostedGameImpl *result = new GameManagerHostedGameImpl();
    mGameList.push_back(GameListType::value_type(result));
    result->Create(this, options, gameType, overrideListenPortOffset, dispatcher);
    return result;
}

/**
  \brief Forgets game as the active, hosted or queued game, tells its listeners it is destroyed and drops
         it from mGameList (which deletes it); then tells the internal listeners what kind of game ended.
*/

// 0x83309A18
void GameManagerImpl::DestroyGameInternal(GameManagerGameImpl *game)
{
    if (game != NULL)
    {
        bool publicGame = (game == mActiveGame);


        if (game->IsHosting() && mHostedGame == static_cast<GameManagerHostedGameImpl *>(game))
        {
            mHostedGame = NULL;
            mActiveGame = NULL;
        }
        else if (mActiveGame == game)
        {
            mActiveGame = NULL;
        }

        // A game still queued for entry leaves the queue.
        bool wasQueued = game->IsQueued();

        mQueuedGameList.Remove(game, false);

        game->DispatchDestroyListener();

        // Dropping the last reference deletes the game.
        GameListType::iterator itr = mGameList.begin();
        GameListType::iterator end = mGameList.end();
        while (itr != end)
        {
            if ((*itr)->GetLobbyRef() == game->GetLobbyRef() && (*itr)->GetGameRef() == game->GetGameRef())
            {
                mGameList.erase(itr);
                break;
            }

            ++itr;
        }

        if (publicGame)
        {
            GetInternalDispatcher()->Dispatch(&GameManagerListenerInternal::OnPublicGameDestroyComplete);
        }
        if (wasQueued)
        {
            GetInternalDispatcher()->Dispatch(&GameManagerListenerInternal::OnPublicQueuedGameDestroyComplete);
        }
    }
}






/// The active game was queued for entry: it moves to the queued games.
// 0x83309CB0
void GameManagerImpl::HandleGameQueued(GameManagerGameImpl *game)
{
    if (game == mActiveGame)
    {
        mQueuedGameList.PushTail(game);
        mActiveGame = NULL;
    }

    GetInternalDispatcher()->Dispatch(&GameManagerListenerInternal::OnPublicQueuedGame);
}
// 0x83309D28
void GameManagerImpl::HandleQueuedGameEnter(GameManagerGameImpl *game)
{
    // A queued game can be entered now: it stops being queued and becomes the active game.

    GameManagerGameImpl *queuedGame = GetQueuedGameByRefInternal(game->GetLobbyRef(), game->GetGameRef());
    if (queuedGame != NULL)
    {
        mQueuedGameList.Remove(queuedGame, true);

        GetInternalDispatcher()->Dispatch(&GameManagerListenerInternal::OnPublicQueuedGameDestroyComplete);

        // Only one game can be entered: leave the other queues.
        void *pos = mQueuedGameList.GetHeadPos();
        while (pos != NULL)
        {
            GameManagerGameImpl *otherQueuedGame = mQueuedGameList.GetNext(pos);
            otherQueuedGame->LeaveGame();
        }

        mActiveGame = game;
    }
}

// 0x83309E58
GameManagerGameImpl *GameManagerImpl::GetQueuedGameByRefInternal(int lr, int gr) const
{
    GameManagerGameImpl *result = NULL;

    void *pos = mQueuedGameList.GetHeadPos();

    while (pos != NULL)
    {
        GameManagerGameImpl *game = mQueuedGameList.GetNext(pos);
        if (game->GetLobbyRef() == lr && game->GetGameRef() == gr)
        {
            result = game;
            break;
        }
    }

    return result;
}






/// Returns the game a Theater notice is for, or NULL (logged) when it is unknown or being destroyed.
// 0x83309F50
GameManagerHostedGameImpl *GameManagerImpl::GetGameFromAsyncTheaterTxn(Transaction *txn)
{
    TheaterGameResult txnResult(txn);
    GameManagerHostedGameImpl *result = GetGameByRefInternal(txnResult.GetLobbyId(), txnResult.GetGameId());

    if (result == NULL || result->IsDestroyPending())
    {

        Debug::Instance()->Logf(256, "TID %i (LR=%i, GR=%i): Game not found in GameManager!", txn->GetId(), txnResult.GetLobbyId(), txnResult.GetGameId());


        result = NULL;
    }

    return result;
}
// 0x8330A060
void GameManagerImpl::OnEnterGameHostRequestNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleEnterGameHostRequest(txn);
    }
}
// 0x8330A0C0
void GameManagerImpl::OnPlayerKickNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandlePlayerKick(txn);
    }
}
// 0x8330A120
void GameManagerImpl::OnResetGameNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleResetGame(txn);
    }
}
// 0x8330A180
void GameManagerImpl::OnReclaimGameNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleReclaimGame(txn);
    }
}
// 0x8330A1E0
void GameManagerImpl::OnEnterGameNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleEnterGameNotice(txn);
    }
}
// 0x8330A240
void GameManagerImpl::OnQueueInfoNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleQueueNotice(txn);
    }
}
// 0x8330A2A0
void GameManagerImpl::OnGameRemovedNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleGameRemovedNotice(txn);
    }
}
// 0x8330A300
void GameManagerImpl::OnHostAcknowledgeNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleHostAcknowledgeNotice(txn);
    }
}
// 0x8330A360
void GameManagerImpl::OnHostTransferStartNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleHostTransferStartNotice(txn);
        if (mActiveGame == game)  // the hosted game when the local player became the host
        {
            mHostedGame = game->IsHosting() ? game : NULL;
        }
    }
}
// 0x8330A448
void GameManagerImpl::OnHostTransferFinishNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleHostTransferFinishNotice(txn);
    }
}

// 0x8330A4A8
void GameManagerImpl::OnQueuedPlayerEntryNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleQueuedPlayerEntryNotice(txn);
    }
}

// 0x8330A508
void GameManagerImpl::OnQueuedPlayerLeaveNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleQueuedPlayerLeaveNotice(txn);
    }
}

// 0x8330A568
void GameManagerImpl::OnReservationNotifyNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleReservationNotifyNotice(txn);
    }
}

// 0x8330A5C8
void GameManagerImpl::OnReservationCancelledNotice(Transaction *txn, void *)
{
    GameManagerHostedGameImpl *game = GetGameFromAsyncTheaterTxn(txn);
    if (game != NULL)
    {
        game->HandleReservationCancelledNotice(txn);
    }
}

// VoIP: at most 30 peers; VoipConnect4's mangle and game port.
enum { kVoipMaxPeers = 30, kVoipPort = 6000 };
/**
  \brief Starts DirtySDK VoIP for game (at most kVoipMaxPeers peers): event callback, network timeout,
         the local user's xuid, microphone, client id and the client-server mode.
*/
// 0x8330A628
void GameManagerImpl::StartupVoip(unsigned int maxPlayerCount, GameManagerVoipType voipType, unsigned int localClientId, GameManagerGameImpl *game)
{

    if (maxPlayerCount <= kVoipMaxPeers)
    {
        mVoipRef = VoipStartup(maxPlayerCount);
    }
    else
    {
        mVoipRef = VoipStartup(kVoipMaxPeers);

        Debug::Instance()->Logf(256, "Warning: Gamemanager voip connection connection dropped to %i\n", kVoipMaxPeers);
    }
    FESL_VERIFY(mVoipRef != NULL && "WARNING: Voip did not start correctly!");


    if (mVoipRef != NULL)
    {
        // Whether a headset is connected.



        TelemetryHelperLogEvent('HDWR', 'VOIP', VoipStatus(mVoipRef, 'hset', 0) > 0 ? "yes" : "no");


        GameManagerParametersImpl *gmParams = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams();
        VoipSetEventCallback(mVoipRef, OnVoipStatusChanged, game);
        VoipControl(mVoipRef, 'time', gmParams->GetGameNetworkTimeoutMS());

        PlasmaUser *user = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser();

        // The local user is known to VoIP by the hex digits of the xuid.
        char nameId[32];



        unsigned __int64 xuid = user->GetXuid();
        sprintf(nameId, "0000%I64x", xuid);





        VoipSetLocalUser(mVoipRef, nameId);
        VoipControl(mVoipRef, 'micr', !mVoipMuted);

        if (localClientId > 0)
            VoipControl(mVoipRef, 'clid', localClientId);

        if (voipType == GAMEMANAGER_VOIP_TYPE_CLIENT_SERVER)
            VoipControl(mVoipRef, 'serv', 1);

        // The PS3 codec exists only there.
        FrameworkParametersImpl *fwParams = ServiceHubImpl::Instance()->GetTitleParameters()->GetFrameworkParameters();
        FrameworkParameters::VoipCodecType codecType = fwParams->GetVoipCodec();

        if (codecType == FrameworkParameters::VOIP_CODEC_PS3_CELP)
        {

            FESL_VERIFY(false && "Trying to use PS3 Voip Codec on a different platform. Switching to default.");
            codecType = FrameworkParameters::VOIP_CODEC_DEFAULT;
        }
    }












}
// 0x8330A9A8
void GameManagerImpl::ShutdownVoip()
{

    if (mVoipRef != NULL)
    {
        VoipShutdown(mVoipRef);
        mVoipRef = NULL;
        mVoipSendBits = 0;
        mVoipReceiveBits = 0;
    }

}
// 0x8330AA08
void GameManagerImpl::MakeVoipConnection(const PlasmaUser *user, const Address *address, int slotId, unsigned int clientId, unsigned int sessionID)
{

    if (mVoipRef != NULL && slotId > -1)
    {
        char nameId[32];
        unsigned __int64 xuid;

        user->GetXuid(&xuid);
        sprintf(nameId, "0000%I64x", xuid);





        int result = VoipConnect4(mVoipRef, slotId, nameId, address->GetDemangledAddress()->GetAddress(), kVoipPort, kVoipPort, clientId, sessionID);
        mVoipSendBits |= 1 << slotId;
        mVoipReceiveBits |= 1 << slotId;

        FESL_ASSERT(result == slotId && "Voip connection in error!");
    }

}
// 0x8330ABA8
void GameManagerImpl::BreakVoipConnection(int voipId)
{

    if (mVoipRef != NULL && voipId > -1)
    {
        VoipDisconnect(mVoipRef, voipId);
        mVoipSendBits &= ~(1 << voipId);
        mVoipReceiveBits &= ~(1 << voipId);
    }

}
// 0x8330AC40
unsigned int RemoveBitFromMask(unsigned int uSrcMask, unsigned int index)
{
    unsigned int uHi;
    unsigned int uLo;
    unsigned int uMask;
    // Removes bit index, moving the bits above it down one.
    uMask = (1 << index) - 1;

    uLo = uSrcMask & uMask;

    uHi = (uSrcMask >> 1) & ~uMask;


    return uHi | uLo;
}
// 0x8330ACC8
void GameManagerImpl::CleanupVoipConnection(int voipId, bool fixMasks)
{

    if (mVoipRef != NULL && voipId > -1)
    {

        if (fixMasks)
        {
            mVoipSendBits = RemoveBitFromMask(mVoipSendBits, voipId);
            mVoipReceiveBits = RemoveBitFromMask(mVoipReceiveBits, voipId);
        }
    }

}



/// Whether slot voipId (or, for -1, the local user) is speaking.
// 0x8330AD48
bool GameManagerImpl::IsVoipSpeaking(int voipId) const
{

    if (voipId > -1)
        // A remote slot.
        return (mVoipSpeakingBits & (1 << voipId)) != 0;
    else
    {
        // The local user.



        return mVoipSpeaking;
    }








}
// 0x8330ADB8
void GameManagerImpl::UpdateVoiceAllowed(int voipId, bool enableSend, bool enableReceive)
{

    if (mVoipRef != NULL && voipId > -1)
    {
        if (enableSend)
        {
            mVoipSendBits |= 1 << voipId;
        }
        else
        {
            mVoipSendBits &= ~(1 << voipId);
        }
        VoipMicrophone(mVoipRef, mVoipMuted ? 0 : mVoipSendBits);

        if (enableReceive)
        {
            mVoipReceiveBits |= 1 << voipId;
        }
        else
        {
            mVoipReceiveBits &= ~(1 << voipId);
        }
        VoipSpeaker(mVoipRef, mVoipReceiveBits);
    }

}
// 0x8330AF00
bool GameManagerImpl::IsVoipLocalHWAvailable() const
{
    bool result = false;


    if (mVoipRef != NULL)
    {
        // The bit of the active user's controller port.
        result = (mHeadsetConnectedBits & (1 << HubSingle::ConnInstance()->GetActiveUserIndex())) > 0;
    }





    return result;
}
// 0x8330AFA8
void GameManagerImpl::SetVoipMuted(bool muted)
{

    if (mVoipRef != NULL && muted != mVoipMuted)
    {
        mVoipMuted = muted;
        if (mVoipMuted)
        {

            VoipMicrophone(mVoipRef, 0);
            VoipControl(mVoipRef, 'micr', 0);
        }
        else
        {

            VoipMicrophone(mVoipRef, mVoipSendBits);
            VoipControl(mVoipRef, 'micr', 1);
        }
    }

}
// 0x8330B068
void GameManagerImpl::UpdateVoipLocalUserIndex()
{

    if (mVoipRef != NULL)
    {
        VoipControl(mVoipRef, 'port', HubSingle::ConnInstance()->GetActiveUserIndex());
    }

}

// The PS3 microphone settings are only kept in the game manager parameters here.










// 0x8330B0E0
void GameManagerImpl::SetRunTimePS3MicrophoneAGCLevel(int agcLevel)
{
    GameManagerParametersImpl *gmParams = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams();
    gmParams->SetPS3MicrophoneAGCLevel(agcLevel);












}



// 0x8330B158
int GameManagerImpl::GetRunTimePS3MicrophoneAGCLevel() const
{
    return HubSingle::Instance()->GetTitleParameters()->GetGameManagerParams()->GetPS3MicrophoneAGCLevel();
}




// 0x8330B1F0
void GameManagerImpl::SetRunTimePS3MicrophoneBackgroundNoiseLevel(float noiseLevel)
{
    GameManagerParametersImpl *gmParams = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams();
    gmParams->SetPS3MicrophoneBackgroundNoiseLevel(noiseLevel);













}



// 0x8330B268
float GameManagerImpl::GetRunTimePS3MicrophoneBackgroundNoiseLevel() const
{
    return HubSingle::Instance()->GetTitleParameters()->GetGameManagerParams()->GetPS3MicrophoneBackgroundNoiseLevel();
}




// 0x8330B300
void GameManagerImpl::SetRunTimePS3MicrophoneReverbMS(int ms)
{
    GameManagerParametersImpl *gmParams = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams();
    gmParams->SetPS3MicrophoneReverbMS(ms);











}



// 0x8330B378
int GameManagerImpl::GetRunTimePS3MicrophoneReverbMS() const
{
    return HubSingle::Instance()->GetTitleParameters()->GetGameManagerParams()->GetPS3MicrophoneReverbMS();
}
// 0x8330B410
GameManagerHostedGameImpl *GameManagerImpl::GetHostedGameImplByIndex(unsigned int index)
{
    GameManagerHostedGameImpl *result = NULL;
    GameListType::iterator itr = mGameList.begin();
    GameListType::iterator end = mGameList.end();

    unsigned int pos = 0;
    while (itr != end)
    {
        if (pos == index)
        {
            result = itr->get();
            break;
        }

        pos++;
        ++itr;
    }

    return result;
}
// 0x8330B4F8
unsigned int GameManagerImpl::GetHostedGameImplCount() const
{
    return mGameList.size();
}



/// The playgroup of player uid changed: the active game tells its players.
// 0x8330B530
void GameManagerImpl::BroadcastPlayGroupChange(__int64 uid, __int64 playerPlayGroupRef)
{
    if (mActiveGame != NULL)
    {
        GameManagerPlayer *player = mActiveGame->GetPlayerByUser(uid);
        if (player != NULL)
        {
            mActiveGame->BroadcastPlayGroupChangeToPlayers(player->GetPlayerRef(), playerPlayGroupRef);
        }
    }
}











/// Default creation parameters: reserved host, client-server, open, invites enabled, no VoIP; VoIP
/// enabled for participants only.
// 0x8330B5E0
GameManagerCreateGameParams::GameManagerCreateGameParams() : TheaterCreateGameParams()
{
    SetReserveHostStatus(true);
    mNetworkType = GAMEMANAGER_CLIENT_SERVER;
    mRanked = false;
    mJoinInProgressEnabled = true;
    mJoinViaPresenceEnabled = true;
    mInviteStatus = GAMEMANAGER_INVITE_STATUS_ENABLED;
    mVoipType = GAMEMANAGER_VOIP_TYPE_DISABLED;
    mJoinMode = GAMEMANAGER_JOIN_MODE_OPEN;
    mJoinFlags = 0;
    mDataExtender = NULL;

    mVoipEnabledForPlayerType[GAME_PLAYER_TYPE_PARTICIPANT] = true;
    mVoipEnabledForPlayerType[GAME_PLAYER_TYPE_OBSERVER] = false;
}
// 0x8330B6B8
GameManagerCreateGameParams &GameManagerCreateGameParams::operator=(const GameManagerCreateGameParams &other)
{
    TheaterCreateGameParams::operator=(other);
    mNetworkType = other.mNetworkType;
    mJoinInProgressEnabled = other.mJoinInProgressEnabled;
    mJoinViaPresenceEnabled = other.mJoinViaPresenceEnabled;
    mRanked = other.mRanked;
    mInviteStatus = other.mInviteStatus;
    mVoipType = other.mVoipType;
    mJoinMode = other.mJoinMode;
    mJoinFlags = other.mJoinFlags;
    mDataExtender = other.mDataExtender;

    for (int i = 0; i < GAME_PLAYER_TYPE_COUNT; i++)
        mVoipEnabledForPlayerType[i] = other.IsVoipEnabledForPlayerType((GamePlayerType)i);

    return *this;
}
// 0x8330B7D8
void GameManagerCreateGameParams::SetVoipForPlayerType(GamePlayerType playerType, bool enable)
{
    FESL_ASSERT(playerType < GAME_PLAYER_TYPE_COUNT);
    mVoipEnabledForPlayerType[playerType] = enable;
}
// 0x8330B878
bool GameManagerCreateGameParams::IsVoipEnabledForPlayerType(GamePlayerType playerType) const
{
    FESL_ASSERT(playerType < GAME_PLAYER_TYPE_COUNT);
    return mVoipEnabledForPlayerType[playerType];
}

// 0x8330B918
GameManagerCreateGameParamsEx::GameManagerCreateGameParamsEx() : GameManagerCreateGameParams()
{
}

} // namespace Fesl
