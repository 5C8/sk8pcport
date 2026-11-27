// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameBrowserImpl: the implementation of the GameBrowser manager (lobby and game lists,
/// game lookups and Play Now through the theater service, ping sites), and the internal listener
/// the play group manager registers with it.

#ifndef FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "gamebrowsergamelistimpl.h"
#include "gamebrowserpinger.h"
#include "fesl/gamebrowser/gamebrowser.h"
#include "fesl/gamebrowser/gamebrowserlistener.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/feslgeneral.h"

namespace Fesl {

class AttributeMap;
class GameBrowserGame;
class GameBrowserGameList;
class GameBrowserListenerInternal;
class GameBrowserLobby;
class GameBrowserLobbyImpl;
class GameManagerCreateGameParamsEx;
class LANTheaterInterceptor;
class PlayNowOptions;
class PlayNowStatusResult;
class ServiceHubImpl;
class Transaction;
class Transactor;
class TransactorImpl;
class UpnpFirewallDetector;

/// The GameBrowser implementation: lobby and game lists, game lookups and Play Now sessions through
/// the theater service (or the LAN theater interceptor), the ping site latencies of its
/// GameBrowserPinger, and its listeners. As a connection subsystem (ConnSubSystemListener) it keeps
/// the theater and LAN connection states.
class GameBrowserImpl : public GameBrowser, public HeapStore, private ConnSubSystemListener
{
public:
    /// The browser's game objects, found by lobby and game reference and created on demand.
    class GamePool
    {
        HeapLinkedList<GameBrowserGameImpl> mPool;

    public:
        GamePool();

        GameBrowserGameImpl *CreateGame();

        void DestroyGame(GameBrowserGameImpl *game);

        GameBrowserGameImpl *GetGameByRef(int lr, int gr) const;

        // 0x832C86D8
        GameBrowserGameImpl *GetOrCreateGame(int lr, int gr)
        {
            GameBrowserGameImpl *result = GetGameByRef(lr, gr);
            return (result != NULL) ? result : CreateGame();
        }
    };

    /// A pending LookupGame request: the theater transaction id, the callback that gets the game,
    /// and the key that was looked up.
    struct LookupGameTransaction
    {
        int mTID;
        Functor3<GameBrowserGameImpl *,LookupByUserKey const *,int> mCB;
        LookupByUserKey mUserInfo;

        // 0x832C8788
        int GetTID() const
        {
            return mTID;
        }
    };

private:
    Dispatcher<GameBrowserListener,8> mDispatcher;
    Dispatcher<GameBrowserListenerInternal,8> mInternalDispatcher;
    int mLastInternalError;
    ServiceHubImpl *mServiceHub;
    TheaterService *mTheaterService;
    TransactorImpl *mTheaterTransactor;
    Transactor *mTheaterTransactorExt;
    LANTheaterInterceptor *mLANTheaterInterceptor;
    GameBrowserPinger *mPinger;
    SortedArray<GameBrowserLobbyImpl> mLobbies;
    int mNextLobbyIndex;
    int mLobbyUpdateTid;
    GameBrowserImpl::GamePool mGamePool;
    HeapLinkedList<GameBrowserGameImpl> mLookupList;
    HeapLinkedList<GameBrowserImpl::LookupGameTransaction> mLookupGameTransactionList;
    bool mPlayNowSessionActive;
    PlayNowCancelReason mPlayNowCancelPendingReason;
    __int64 mPlayNowCurrentSession;
    GameBrowserGameListImpl mPlayNowResultList;
    unsigned int mPlayNowResultsListIndex;
    int mPlayNowCurrentGameDataTID;
    int mTimeout;
    UpnpFirewallDetector *mUpnpFirewallDetector;
    bool mPingDone;
    bool mLoggedIn;
    ConnSubSystemState mSubSystemState;
    int mSubSystemConnectError;
    ConnSubSystemState mLANSubSystemState;
    int mLANSubSystemConnectError;
    int mTotalActivePlayerCount;

public:
    GameBrowserImpl(ServiceHubImpl *shi);

    virtual ~GameBrowserImpl();

    static void *operator new(unsigned int, void *);

    // 0x832C7A60
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "GameBrowserImpl");
    }

    static void *operator new[](unsigned int);

    // 0x832C7AE8
    virtual void AddListener(GameBrowserListener *gbl)
    {
        mDispatcher.AddListener(gbl);
    }

    // 0x832C7B20
    virtual void RemoveListener(GameBrowserListener *gbl)
    {
        mDispatcher.RemoveListener(gbl);
    }

    // 0x832C7B58
    virtual int GetLastInternalError() const
    {
        return mLastInternalError;
    }

    virtual void DropLobbyList();

    virtual void UpdateTotalActivePlayerCount();

    virtual int GetTotalActivePlayerCount() const;

    virtual void UpdateLobbyList(bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, unsigned int minPlayers, const AttributeMap *attributes, const char *favPlayers, const char *favGames, __int64 favPlayerUIDs[], unsigned int favPlayerCount, const char *favPersistentIDs[], unsigned int favGameCount);

    virtual int GetLobbyCount() const;

    virtual GameBrowserLobby *GetLobbyByIndex(int index) const;

    virtual GameBrowserLobby *GetLobbyByRef(int lr) const;

    virtual void LookupGame(int lr, int gr);

    virtual void LookupGame(const char *name);

    virtual void LookupGame(__int64 id);

    virtual void LookupGame(const unsigned __int64 &xuid);

    virtual void DropLookedUpGames();

    // 0x832C7B88
    virtual GameBrowserGame *GetGameByRef(int lr, int gr) const
    {
        return GetGameByRefInternal(lr, gr);
    }

    virtual void StartPlayNow(PlayNowOptions *options);

    // 0x832C7BC8
    virtual void CancelPlayNow()
    {
        CancelPlayNowInternal(PLAYNOW_CANCEL_USER);
    }

    virtual GameBrowserGameList *GetPlayNowResultList();

    virtual void DropPlayNowResultList();

    virtual void RefreshPingSiteLatencies();

    // 0x832C7BF8
    virtual unsigned int GetPingSiteCount() const
    {
        return (mPinger != NULL) ? mPinger->GetPingSiteCount() : 0;
    }

    // 0x832C7C98
    virtual GameBrowserPingSite *GetPingSiteByIndex(unsigned int index) const
    {
        return (mPinger != NULL) ? mPinger->GetPingSiteByIndex(index) : NULL;
    }

    void OnConnect(Transaction *res, void *formal);

    void OnDisconnect(Transaction *res, void *formal);

    void OnLogin(Transaction *res, void *formal);

    void OnLobbyList(Transaction *res, void *formal);

    void OnLobbyData(Transaction *res, void *formal);

    void OnGameListCb(Transaction *res, void *formal);

    void OnLobbyActivePlayerCountCb(Transaction *res, void *formal);

    void OnTotalActivePlayerCountCb(Transaction *res, void *formal);

    void OnListGameData(Transaction *res, void *formal);

    void OnLookupGameData(Transaction *res, void *userData);

    void OnGameDetails(Transaction *res, void *formal);

    void OnPlayerData(Transaction *res, void *formal);

    void OnPing(Transaction *res, void *formal);

    void OnPlayNowStatus(Transaction *res, void *formal);

    void OnPlayNowDebugUpdate(Transaction *txn, void *formal);

    void LookupGameCb(GameBrowserGameImpl *game, const LookupByUserKey *info, int err);

    // 0x833AA4A8
    void AddInternalListener(GameBrowserListenerInternal *listener)
    {
        mInternalDispatcher.AddListener(listener);
    }

    // 0x833AAE00
    void RemoveInternalListener(GameBrowserListenerInternal *listener)
    {
        mInternalDispatcher.RemoveListener(listener);
    }

    int TranslateErrorCode(int error);

    // 0x832C9438
    void DestroyGame(GameBrowserGameImpl *game)
    {
        mGamePool.DestroyGame(game);
    }

    void UpdateGameList(int lobbyId, bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, int minPlayers, const AttributeMap *attributes, const char *favPlayers, const char *favGames, __int64 favPlayerUIDs[], unsigned int favPlayerCount, const char *favPersistentIDs[], unsigned int favGameCount, int maxGames, int startingGameId);

    void UpdateLobbyActivePlayerCount(int lobbyId);

    void LookupGameInternal(const unsigned __int64 &xuid, TheaterGameType type, Functor3<GameBrowserGameImpl *,LookupByUserKey const *,int> &cb);

    void LookupGameInternal(__int64 id, TheaterGameType type, Functor3<GameBrowserGameImpl *,LookupByUserKey const *,int> &cb);

    void LookupGameInternal(const char *name, TheaterGameType type, Functor3<GameBrowserGameImpl *,LookupByUserKey const *,int> &cb);

    void LookupGameInternal(int lobbyId, int gameId, Functor3<GameBrowserGameImpl *,LookupByUserKey const *,int> &cb);

    // 0x832C8370
    Dispatcher<GameBrowserListener,8> *GetDispatcher()
    {
        return &mDispatcher;
    }

    // 0x832C9920
    GameBrowserPinger *GetGameBrowserPinger()
    {
        return mPinger;
    }

    // 0x832C8200
    ServiceHubImpl *GetServiceHubImpl()
    {
        return mServiceHub;
    }

    // 0x832C7D18
    GameBrowserGameImpl *GetGameByRefInternal(int lr, int gr) const
    {
        return mGamePool.GetGameByRef(lr, gr);
    }

    virtual GameBrowserFirewallType GetFirewallType() const;

    bool IsLatencyAndFirewallInitComplete(bool);

    int EncodePingSites(Transaction *ft, const char *prefix);

    // 0x833AB038
    bool IsPlayNowActive() const
    {
        return mPlayNowSessionActive;
    }

    void CancelPlayNowInternal(PlayNowCancelReason reason);

    static void PlayNowFillOutCreateGameParams(GameManagerCreateGameParamsEx *params, int maxPlayers, const char *resetTag, const char *version, bool ranked);

    void CancelLookupGameRequest(void *fnObj);

private:
    void InitialPingSiteLatencyResult(bool success);

    void ReleaseLatencyAndFirewallServices();

    void TransmitEnterGameTransaction(Transaction *);

    void SendLookupGameTransaction(Transaction *transaction, const LookupByUserKey *info, Functor3<GameBrowserGameImpl *,LookupByUserKey const *,int> &cb);

    void OnPlayNowStart(Transaction *res, void *formal);

    void OnPlayNowCancel(Transaction *res, void *ireason);

    void OnPlayNowGameData(Transaction *res, void *pnrt);

    void PlayNowLookupGameInfo(Transaction *res);

    void PlayNowCreateGame(Transaction *res, bool isProxy);

    void EndPlayNowSession();

    void GetNextPlayNowListGameData(Transaction *playNowTransaction, PlayNowStatusResult *pnResult);

    // 0x832C7D60
    virtual void OnSubSystemInit()
    {
    }

    // 0x832C7D80
    virtual void OnSubSystemSwitchActiveUserIndex(int index)
    {
    }

    // 0x832C7DA8
    virtual void OnSubSystemXb360SigninChanged()
    {
    }

    virtual void OnSubSystemConnect();

    virtual void OnSubSystemLANConnect();

    // 0x832C7DC8
    virtual void OnSubSystemDisconnect()
    {
    }

    // 0x832C7DE8
    virtual void OnSubSystemDestroy()
    {
    }

    virtual void OnSubSystemConnIdle(unsigned long curMillis);

    // The getters of the connection subsystem state. ConnSubSystemListener is a base at offset 4,
    // so in the binary's code (this = that base) the members are 4 bytes lower than in the layout.
    // 0x832C7E08
    virtual ConnSubSystemState GetSubSystemState()
    {
        return mSubSystemState;
    }

    // 0x832C7E38
    virtual int GetSubSystemError()
    {
        return mSubSystemConnectError;
    }

    // 0x832C7E68
    virtual ConnSubSystemState GetLANSubSystemState()
    {
        return mLANSubSystemState;
    }

    // 0x832C7E98
    virtual int GetLANSubSystemError()
    {
        return mLANSubSystemConnectError;
    }
};

/// The internal game browser listener (registered by the play group manager through
/// AddInternalListener): told when a Play Now session starts and ends.
class GameBrowserListenerInternal
{
public:
    // 0x833AAD98
    virtual ~GameBrowserListenerInternal()
    {
    }

    virtual void OnPlayNowSessionStarted() = 0;

    virtual void OnPlayNowSessionEnded() = 0;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERIMPL_H
