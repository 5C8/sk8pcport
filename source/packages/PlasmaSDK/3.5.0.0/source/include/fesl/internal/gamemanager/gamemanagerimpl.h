// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerImpl: the implementation of the game manager, and its Plasma-internal listener.

#ifndef FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERIMPL_H
#define FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "echoservice.h"
#include "gamemanagergameimpl.h"
#include "eastl/shared_ptr.h"

namespace Fesl {

class AttributeMap;
class GameBrowserImpl;
class GameManagerDemangler;
class GameManagerGame;
class PlasmaUser;
class Transaction;

/// Plasma-internal listener of the game manager (implemented by PlayGroupImpl): told when the public
/// CreateGame/JoinGame calls are made and when an active or queued game has been destroyed.
class GameManagerListenerInternal
{
public:














    virtual ~GameManagerListenerInternal() {}  // 0x833AACD8

    virtual void OnPublicCreateGameCalled() = 0;
    virtual void OnPublicJoinGameCalled() = 0;
    virtual void OnPublicGameDestroyComplete() = 0;
    virtual void OnPublicQueuedGame() = 0;
    virtual void OnPublicQueuedGameDestroyComplete() = 0;
};

/// The game manager (700 bytes): joins and creates games through the theater and keeps the active game,
/// the hosted game and the games queued for entry; learns the external address of a hosted game through
/// the echo service, demangles peer addresses, and runs the DirtySDK VoIP of the game's players. Events
/// go to the public listeners (mDispatcher) and the Plasma-internal ones (mInternalDispatcher). The data
/// members are at the end of the class.
class GameManagerImpl : public GameManager, public HeapStore, public Idler, public EchoServiceListener
{
public:
    virtual void AddListener(GameManagerListener *listener);

    virtual void RemoveListener(GameManagerListener *listener);




    virtual int GetLastInternalError() const { return mLastInternalError; }  // 0x83331DD0

    virtual unsigned short GetListenPort() const;
    virtual GameManagerDemanglerType GetDemanglerType() const { return mDemanglerType; }  // 0x83331E00

    virtual void JoinGame(int lr, int gr, const AttributeMap *requestAttribs, GamePlayerType playerType);
    virtual void JoinGame(const char *userName, const AttributeMap *requestAttribs, GamePlayerType playerType);
    virtual void JoinGame(__int64 id, const AttributeMap *requestAttribs, GamePlayerType playerType);
    virtual void JoinGame(const unsigned __int64 &xuid, const AttributeMap *requestAttribs, GamePlayerType playerType);

    virtual void CancelJoinGame();

    virtual void CreateGame(const GameManagerCreateGameParams *options);

    virtual void CreateGameEx(const GameManagerCreateGameParamsEx *options);
    virtual bool IsJoining() const { return mActiveGame != NULL ? mActiveGame->IsJoining() : false; }  // 0x83331E30

    // 0x83331F80: only a game that is in progress or migrating to a new host counts as the current game.
    virtual GameManagerGame *GetGame() const {
        return (mActiveGame != NULL && (mActiveGame->IsActive() || mActiveGame->IsMigrating())) ? mActiveGame : NULL; }

    // 0x83332068
    virtual GameManagerHostedGame *GetHostedGame() const {
        return (mHostedGame != NULL && mHostedGame->GetGameState() == GAMEMANAGER_GAME_STATE_ACTIVE) ? mHostedGame : NULL; }


    virtual GameManagerQueuedGame *GetQueuedGameByIndex(int index) const { return mQueuedGameList.Get(index); }  // 0x83332110


    virtual GameManagerQueuedGame *GetQueuedGameByRef(int lr, int gr) const { return GetQueuedGameByRefInternal(lr, gr); }  // 0x83332188

    virtual int GetQueuedGameCount() const { return mQueuedGameList.GetSize(); }  // 0x83332208


    virtual int GetMaxNumberOfIncomingPackets() const { return mInNumberOfPackets; }  // 0x83332240


    virtual int GetMaxNumberOfOutgoingPackets() const { return mOutNumberOfPackets; }  // 0x83332270

    GameManagerImpl();

    virtual ~GameManagerImpl();

    void Initialize(unsigned short listenPort, GameManagerDemanglerType demanglerType, int inNumberOfPackets, int outNumberOfPackets);

    virtual void Idle(unsigned long curMillis);






























    void AddInternalListener(GameManagerListenerInternal *listener) { mInternalDispatcher.AddListener(listener); }  // 0x833AAFD0
    void RemoveInternalListener(GameManagerListenerInternal *listener) { mInternalDispatcher.RemoveListener(listener); }  // 0x833AADC8

    int TranslateErrorCode(int error);

    unsigned short GetExternalPort() const;

    const InternetAddress *GetExternalAddress() const;

    void DoEcho(GameManagerHostedGameImpl *hostedGame);

    virtual void OnEchoResult(int err, InternetAddress *address, void *userData);

    GameManagerHostedGameImpl *JoinGameInternal(int lr, int gr, const AttributeMap *requestAttribs, __int64 group[], unsigned int groupCount, TheaterGameType gameType, Dispatcher<GameManagerListener,8> *dispatcher, GamePlayerType playerType);

    GameManagerHostedGameImpl *JoinGameInternal(const char *username, const AttributeMap *requestAttribs, __int64 group[], unsigned int groupCount, TheaterGameType gameType, Dispatcher<GameManagerListener,8> *dispatcher, GamePlayerType playerType);

    GameManagerHostedGameImpl *JoinGameInternal(__int64 id, const AttributeMap *requestAttribs, __int64 group[], unsigned int groupCount, TheaterGameType gameType, Dispatcher<GameManagerListener,8> *dispatcher, GamePlayerType playerType);

    GameManagerHostedGameImpl *JoinGameInternal(const unsigned __int64 &xuid, const AttributeMap *requestAttribs, __int64 group[], unsigned int groupCount, TheaterGameType gameType, Dispatcher<GameManagerListener,8> *dispatcher, GamePlayerType playerType);

    GameManagerHostedGameImpl *CreateGameInternal(const GameManagerCreateGameParams *options, TheaterGameType gameType, unsigned short overrideListenPortOffset, Dispatcher<GameManagerListener,8> *dispatcher);









    GameManagerConnectionFactory *GetGameConnectionFactory() { return mGameConnectionFactory; }  // 0x83333B20
    GameManagerDemangler *GetGameManagerDemangler() const { return mDemangler; }  // 0x83337428

    GameManagerHostedGameImpl *GetGameByRefInternal(int lr, int gr);

    void HandleGameQueued(GameManagerGameImpl *game);

    void HandleQueuedGameEnter(GameManagerGameImpl *game);

    GameManagerGameImpl *GetQueuedGameByRefInternal(int lr, int gr) const;

    void DestroyGameInternal(GameManagerGameImpl *game);

    void StartupVoip(unsigned int maxPlayerCount, GameManagerVoipType voipType, unsigned int localClientId, GameManagerGameImpl *game);

    void ShutdownVoip();

    virtual void UpdateVoipLocalUserIndex();

    void MakeVoipConnection(const PlasmaUser *user, const Address *address, int slotId, unsigned int clientId, unsigned int sessionID);

    void BreakVoipConnection(int voipId);

    void CleanupVoipConnection(int voipId, bool fixMasks);

    void UpdateVoiceAllowed(int voipId, bool enableSend, bool enableReceive);

    bool IsVoipSpeaking(int voipId) const;

    bool IsVoipLocalHWAvailable() const;

    void SetVoipMuted(bool muted);
































































    bool GetVoipMuted() const { return mVoipMuted; }  // 0x83333FB8

    unsigned int GetVoipSpeakingBits() { return mVoipSpeakingBits; }  // 0x833340A8
    const void SetVoipSpeakingBits(unsigned int bits) { mVoipSpeakingBits = bits; }  // 0x833340D8
    unsigned int GetHeadsetConnectedBits();
    const void SetHeadsetConnectedBits(unsigned int bits) { mHeadsetConnectedBits = bits; }  // 0x83334108
    bool GetVoipSpeaking() { return mVoipSpeaking; }  // 0x83334138
    const void SetVoipSpeaking(bool speaking) { mVoipSpeaking = speaking; }  // 0x83334168

    VoipRefT *GetVoipRef();

    virtual void SetRunTimePS3MicrophoneAGCLevel(int agcLevel);

    virtual int GetRunTimePS3MicrophoneAGCLevel() const;

    virtual void SetRunTimePS3MicrophoneBackgroundNoiseLevel(float noiseLevel);

    virtual float GetRunTimePS3MicrophoneBackgroundNoiseLevel() const;

    virtual void SetRunTimePS3MicrophoneReverbMS(int ms);

    virtual int GetRunTimePS3MicrophoneReverbMS() const;

    GameManagerHostedGameImpl *GetHostedGameImplByIndex(unsigned int index);

    unsigned int GetHostedGameImplCount() const;

    void BroadcastPlayGroupChange(__int64 uid, __int64 playerPlayGroupRef);

    static void *operator new(unsigned int, void *);





    static void *operator new(unsigned int size) { return HeapStore::newObject(size, "GameManagerImpl"); }  // 0x83331D48

    static void *operator new[](unsigned int);

private:
    void Clear();
    void Shutdown();
    void SetListenPort(unsigned short port);
    void SetDemanglerType(GameManagerDemanglerType demanglerType);
    void CreatePlayGroupUserIdArray(__int64 *&userArray, unsigned int &numUsers);
    void DestroyPlayGroupUserIdArray(__int64 *&userArray);
    bool ValidatePlayerTypeForGameJoin(GamePlayerType playerType, TheaterGameType gameType) const;
    __int64 GetLocalPlayerPlaygroupRef() const;
    bool TryDenyJoinGame(GamePlayerType playerType);

    void OnEnterGameHostRequestNotice(Transaction *txn, void *formal);
    void OnPlayerKickNotice(Transaction *txn, void *formal);
    void OnResetGameNotice(Transaction *txn, void *formal);
    void OnReclaimGameNotice(Transaction *txn, void *formal);
    void OnEnterGameNotice(Transaction *txn, void *formal);
    void OnQueueInfoNotice(Transaction *txn, void *formal);
    void OnGameRemovedNotice(Transaction *txn, void *formal);
    void OnHostAcknowledgeNotice(Transaction *txn, void *formal);
    void OnHostTransferStartNotice(Transaction *txn, void *formal);
    void OnHostTransferFinishNotice(Transaction *txn, void *formal);
    void OnQueuedPlayerEntryNotice(Transaction *txn, void *formal);
    void OnQueuedPlayerLeaveNotice(Transaction *txn, void *formal);
    void OnReservationNotifyNotice(Transaction *txn, void *formal);
    void OnReservationCancelledNotice(Transaction *txn, void *formal);

    GameManagerHostedGameImpl *JoinGameInternalCommon(Transaction *txn, TheaterGameType gameType, GamePlayerType playerType, Dispatcher<GameManagerListener,8> *dispatcher);

    GameManagerHostedGameImpl *GetGameFromAsyncTheaterTxn(Transaction *txn);



    Dispatcher<GameManagerListenerInternal,8> *GetInternalDispatcher() { return &mInternalDispatcher; }  // 0x83332588

    typedef plasma_eastl::fixed_list<plasma_eastl::shared_ptr<GameManagerHostedGameImpl,plasma_eastl::allocator,plasma_eastl::smart_ptr_deleter<GameManagerHostedGameImpl> >,4,1> GameListType;
    Dispatcher<GameManagerListener,8> mDispatcher;
    Dispatcher<GameManagerListenerInternal,8> mInternalDispatcher;
    int mLastInternalError;
    GameBrowserImpl *mGameBrowser;
    GameManagerConnectionFactory *mGameConnectionFactory;
    EchoService mEchoService;
    InternetAddress mExternalAddress;
    bool mEchoSent;
    GameManagerDemanglerType mDemanglerType;
    GameManagerDemangler *mDemangler;
    int mInNumberOfPackets;
    int mOutNumberOfPackets;
    GameManagerGameImpl *mActiveGame;
    GameManagerHostedGameImpl *mHostedGame;
    HeapLinkedList<GameManagerGameImpl> mQueuedGameList;
    static const unsigned int MAX_GAME_COUNT = 4;
    plasma_eastl::fixed_list<plasma_eastl::shared_ptr<GameManagerHostedGameImpl,plasma_eastl::allocator,plasma_eastl::smart_ptr_deleter<GameManagerHostedGameImpl> >,4,1> mGameList;
    VoipRefT *mVoipRef;
    unsigned int mVoipSendBits;
    unsigned int mVoipReceiveBits;
    unsigned int mVoipSpeakingBits;
    unsigned int mHeadsetConnectedBits;
    bool mVoipSpeaking;
    bool mVoipMuted;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERIMPL_H
