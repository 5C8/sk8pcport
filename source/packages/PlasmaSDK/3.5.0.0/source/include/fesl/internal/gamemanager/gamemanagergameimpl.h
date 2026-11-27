// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerGameImpl and GameManagerHostedGameImpl: a game manager game as joined, and as hosted
/// by this console.

#ifndef FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERGAMEIMPL_H
#define FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERGAMEIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "gamemanagerplayerimpl.h"
#include "gamemanagerqueuedplayerlistimpl.h"
#include "fesl/callback.h"
#include "fesl/communicator/commlistener.h"
#include "fesl/gamemanager/gamemanager.h"
#include "fesl/gamemanager/gamemanagergame.h"
#include "fesl/gamemanager/gamemanagerlistener.h"
#include "fesl/internal/gamemanager/voipgroupimpl.h"
#include "voip.h"

namespace Fesl {

class Address;
class AttributeMap;
class CommBlockedUser;
class CommFriend;
class CommLocalUser;
class CommRecentPlayer;
class DecodingBuffer;
class EncodingBuffer;
class GameBrowserGame;
class GameBrowserGameImpl;
class GameManagerImpl;
class GameManagerPlayer;
class GameManagerQueuedPlayerListImpl;
class LookupByUserKey;
class PlasmaUser;
class StringMapAttributeMapBase;
class Transaction;

/// Lobby ref of a LAN game (LAN games have no theater lobby).
enum { kLANLobbyRef = -2 };

/// A game manager game this console takes part in (2360 bytes): joined (Join, the theater's enter-game
/// transaction, the host's hello and roster) or, as the base of GameManagerHostedGameImpl, hosted. Keeps the
/// players, the host link, the Xbox 360 session, the system packet handlers (mPacketCallbacks, by packet
/// type), the system messages to resend (BackupMessage) and the pending destroy request (SetDestroyFlag,
/// DispatchDestroyListener). As a GameManagerQueuedGame it is the game of the join queue this console waits
/// in. Listens to the communicator privately (only the blocked-user callbacks do something).
class GameManagerGameImpl : public GameManagerGame, public GameManagerQueuedGame, public HeapStore, private CommListener
{
public:
    /// What the pending destroy request (SetDestroyFlag) of the game does.
    enum DestroyFlag
    {
        NONE = 0,
        DESTROY = 1,
        LEAVE = 2,
        DISCONNECT = 3,
        JOIN = 4,
        CREATE = 5,
        CANCEL = 6,
    };

    typedef plasma_eastl::vector<GameManagerPlayerImpl *,plasma_eastl::allocator> PlayerObjectList;
    typedef plasma_eastl::vector_map<int,bool,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,bool>,plasma_eastl::allocator> > ReservationList;




    virtual int GetLobbyRef() const { return mLobbyRef; }  // 0x833328E0
    virtual int GetGameRef() const { return mGameRef; }  // 0x83332910

    virtual bool IsLAN() const { return mLobbyRef == kLANLobbyRef; }  // 0x83332940

    virtual bool IsPeerToPeer() const { return mNetworkType != GAMEMANAGER_CLIENT_SERVER; }  // 0x83332980
    virtual GameManagerNetworkType GetNetworkType() const { return mNetworkType; }  // 0x833329C0

    virtual bool IsRanked() const { return mRanked; }  // 0x833329F0
    virtual bool IsJoinInProgressEnabled() const { return mJoinInProgress; }  // 0x83332A20
    virtual bool IsJoinViaPresenceAvailable() const;
    virtual bool IsSendInviteAvailable() const;
    virtual bool IsGameInProgress() const { return mInProgress; }  // 0x83332A50
    virtual bool IsHostMigrationEnabled() const { return mHostMigrationEnabled; }  // 0x83332A80
    virtual bool IsMigrating() const {  // 0x83332AB0
        return mGameState == GAMEMANAGER_GAME_STATE_MIGRATING || mGameState == GAMEMANAGER_GAME_STATE_MIGRATING_INIT;
    }


    virtual GameManagerPlayer *GetHostPlayer() const { return mHostPlayer; }  // 0x83332B20
    virtual GameManagerPlayer *GetLocalPlayer() const { return mLocalPlayer; }  // 0x83332B50
    virtual bool IsHosting() const { return mIsHosting; }  // 0x83332B80




    virtual GameManagerPlayer *GetPlayerByIndex(unsigned int index) const { return mActiveList.Get(index); }  // 0x83332BB0

    virtual GameManagerPlayer *GetPlayerByUser(PlasmaUser *user) const { return user != NULL ? GetPlayerByUser(user->GetUserId()) : NULL; }  // 0x83332BF0
    virtual GameManagerPlayer *GetPlayerByUser(__int64 id) const;
    virtual GameManagerPlayer *GetPlayerByName(const char *username) const;
    virtual GameManagerPlayer *GetPlayerByRef(int ref) const;
    virtual GameManagerPlayer *GetPlayerBySlotId(int slotId) const { return GetPlayerBySlotIdInternal(slotId); }  // 0x83332C80
    virtual unsigned int GetPlayerTypeCount(GamePlayerType playerType) const;
    virtual unsigned int GetPlayerTypeCapacity(GamePlayerType playerType) const;


    virtual unsigned int GetPlayerCount() const { return mActiveList.GetSize(); }  // 0x83332CB8
    virtual unsigned int GetMaxPlayerCount() const;
    virtual void *GetXb360SessionHandle() const;



    virtual int Broadcast(const EncodingBuffer &buf, bool reliable, bool encrypted) { return BroadcastInternal(buf, reliable, false, encrypted); }  // 0x83332CF0

    virtual int Broadcast(const void *buf, unsigned int bufSize, bool reliable, bool encrypted) { return BroadcastInternal(buf, bufSize, reliable, false, encrypted); }  // 0x83332D50

    virtual int SendToHost(const EncodingBuffer &buf, bool reliable, bool encrypted) { return SendToHostInternal(buf, reliable, false, encrypted); }  // 0x83332DB8

    virtual int SendToHost(const void *buf, unsigned int bufSize, bool reliable, bool encrypted) { return SendToHostInternal(buf, bufSize, reliable, false, encrypted); }  // 0x83332E18


    virtual const GameManagerConnectionInfo *GetConnectionInfo() const { return mHostLink != NULL ? mHostLink->GetConnectionInfo() : NULL; }  // 0x83332E80

    virtual GameManagerVoipType GetVoipType() const { return mGameVoipEnabled ? mVoipType : GAMEMANAGER_VOIP_TYPE_DISABLED; }  // 0x83332EF8
    virtual bool IsLocalVoipHWAvailable() const;
    virtual void SetSendingVoiceEnabled(bool send);
    virtual bool IsSendingVoiceEnabled() const;
    virtual void LeaveGame();
    virtual GameBrowserGame *GetGameBrowserGame() const;



    virtual int GetQueuePosition() const { return mQueuePosition; }  // 0x83332F58
    virtual int GetQueueSize() const { return mQueueSize; }  // 0x83332F88
    virtual const char *GetGameBrowserGameName() const;

    GameManagerGameImpl();

    virtual ~GameManagerGameImpl();

    void Clear();

    // 0x83342E78, 0x83332550 (both on one line in the original)
    static void *operator new(unsigned int size, void *p) { return HeapStore::operator new(size, p); } static void *operator new(unsigned int size) { return HeapStore::newObject(size, "GameManagerGameImpl"); }
    static void *operator new[](unsigned int);
    virtual void Idle(unsigned long curMillis);

    // 0x83331E98: queued counts as joining only until the queued game has been looked up (LookupQueuedGameCb).

    bool IsJoining() const {
        // Waiting for the theater's answer, for the host's allow, or connecting; or in the queue
        // before the queued game is known.

        return mGameState == GAMEMANAGER_GAME_STATE_WAITING_FOR_ENTRY_RESPONSE || mGameState == GAMEMANAGER_GAME_STATE_WAITING_FOR_ALLOW || mGameState == GAMEMANAGER_GAME_STATE_CONNECTING || (IsQueued() && mQueuedGameBrowserGame == NULL);
    }
    bool IsQueued() const { return mGameState == GAMEMANAGER_GAME_STATE_QUEUED; }  // 0x83331F40
    bool IsCreating() const;
    bool IsActive() const { return mGameState == GAMEMANAGER_GAME_STATE_ACTIVE; }  // 0x83332028
    bool IsGameHost() const;





    bool IsDestroyPending() const { return mDestroyFlag != NONE; }  // 0x83332510
    void DispatchDestroyListener();


    GameManagerImpl *GetGameManager() const { return mGameManager; }  // 0x83335AC0
    unsigned int GetPlayerCountInternal() const { return mPlayerList.GetSize(); }  // 0x83339B90


    GameManagerPlayerImpl *GetPlayerByIndexInternal(int index) const { return mPlayerList.Get(index); }  // 0x83334068
    GameManagerPlayerImpl *GetPlayerByRefInternal(int ref) const;
    GameManagerPlayerImpl *GetPlayerBySlotIdInternal(int slotId) const;
    GameManagerPlayerImpl *GetPlayerByNameInternal(const char *username) const;
    GameManagerPlayerImpl *GetPlayerByUserInternal(__int64 id) const;
    GameManagerPlayerImpl *GetPlayerByXuidInternal(unsigned __int64 &xuid) const;
    GameManagerPlayerImpl *GetHostPlayerInternal() const;


    GameManagerPlayerImpl *GetLocalPlayerInternal() const {  // 0x833AAFA0
        return mLocalPlayer;
    }

    GameManagerConnection *GetHostConnection() const { return mHostLink; }  // 0x83333700
    unsigned short GetExternalPort() const;
    unsigned short GetListenPort() const;


    GameManagerGameState GetGameState() const { return mGameState; }  // 0x833320E0
    void SetGameState(GameManagerGameState state);


    GameManagerVoipType GetVoipTypeInternal() const { return mVoipType; }  // 0x83335B60
    bool IsVoipEnabledForPlayerType(GamePlayerType type) const {  // 0x83333FE8
        return mVoipType != GAMEMANAGER_VOIP_TYPE_DISABLED && mVoipEnabledForPlayerType[type];
    }
    const HeapLinkedList<GameManagerPlayerImpl> *GetPlayerList();



    Xb360Session *GetXb360Session() { return &mXb360Session; }  // 0x83333A10
    void MakeConnId(int ref, char *buf, unsigned int bufSize);






    bool GetAllowUnsafeDeliveries() const { return mAllowUnsafeDeliveries; }  // 0x83333AF0

    void EnableGamePresenceUpdates(bool enable);
    void Join(GameManagerImpl *gameManager, Dispatcher<GameManagerListener,8> *dispatcher, int errCode, int denialReason);
    void Join(GameManagerImpl *gameManager, Transaction *enterGameTransaction, TheaterGameType type, GamePlayerType playerType, Dispatcher<GameManagerListener,8> *dispatcher);
    void EnterGameCb(Transaction *res, void *formal);
    void LookupQueuedGameCb(GameBrowserGameImpl *game, const LookupByUserKey *formal, int err);
    void HandleQueueNotice(Transaction *res);
    void HandleEnterGameNotice(Transaction *res);
    void MakeHostConnection(Address *hostAddress);
    void CancelJoinGame();
    void HandleGameRemovedNotice(Transaction *res);
    void HandleHostTransferStartNotice(Transaction *txn);
    void SwitchToHostMigrationMode();
    void HandleHostTransferFinishNotice(Transaction *txn);
    virtual int BroadcastInternal(const EncodingBuffer &buf, bool reliable, bool system, bool encrypted);
    virtual int BroadcastInternal(const void *buf, unsigned int bufSize, bool reliable, bool system, bool encrypted);
    virtual int BroadcastInternalReliable(const EncodingBuffer &buf, bool system, GameManagerPlayerImpl *unreliablePlayer, bool encrypted);
    virtual int SendToHostInternal(const EncodingBuffer &buf, bool reliable, bool system, bool encrypted);
    virtual int SendToHostInternal(const void *buf, unsigned int bufSize, bool reliable, bool system, bool encrypted);
    void BackupMessage(unsigned int size, const char *data, int player);

















    bool UsesCommunicator() const { return mCommunicatorAvailable && mLobbyRef != kLANLobbyRef; }  // 0x833337C0

    void StopVoip(bool shutdownVoipSystem);

    void RestartVoip();

    unsigned int GetMaxVoipPlayerCount() const;

    void OnVoipStatusChanged(VoipRefT *pVoip, VoipCbTypeE eCbType, int iValue);

    virtual void SetPacketHandler(int packetType, void (*fp)(int, GameManagerPlayerImpl *, const DecodingBuffer &));

    virtual void SetPacketHandler(int packetType, Functor3<int,GameManagerPlayerImpl *,DecodingBuffer const &> &functor);

    virtual void ClearPacketHandler(int packetType);

    void HandleIncomingPacket(const GameManagerConnectionPacket *pkt);





    TheaterGameType GetGameType() {  // 0x83339A68
        return mGameType;
    }


    const char *GetEncryptionKey() {  // 0x83335AF0
        return mEKEY;
    }

    void BroadcastPlayGroupChangeToPlayers(int pref, __int64 playerPlayGroupRef);

protected:

    Dispatcher<GameManagerListener,8> *GetDispatcher() { return mDispatcher; }  // 0x83333830

    void OnConnectionEstablished(int err);

    void OnConnectionLost(int err);

    void OnConnectionWarning();

    void OnHostHelloReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnHostRosterElemReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnRelayMessageReceived(int type, GameManagerPlayerImpl *formal, const DecodingBuffer &buf);

    void OnHostPropertyChangeReceived(int type, GameManagerPlayerImpl *hostPlayer, const DecodingBuffer &buf);

    void OnPlayerJoinReceived(int type, GameManagerPlayerImpl *formal, const DecodingBuffer &buf);

    void OnPlayerJoinQueryReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnPlayerJoinFullMeshReceived(int type, GameManagerPlayerImpl *formal, const DecodingBuffer &buf);

    void OnPlayerLeftReceived(int type, GameManagerPlayerImpl *formal, const DecodingBuffer &buf);

    void OnStartGameRequestReceived(int type, GameManagerPlayerImpl *hostPlayer, const DecodingBuffer &buf);

    void OnStartGameReceived(int type, GameManagerPlayerImpl *hostPlayer, const DecodingBuffer &buf);

    void OnEndGameReceived(int type, GameManagerPlayerImpl *hostPlayer, const DecodingBuffer &buf);

    void OnVoipEnabledChangePacketReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnVoipReceiverChangePacketReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnHostMigrationCompleteReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnJoinCompleteReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnPlayerPlayGroupChangeReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    bool CheckDecodingError(bool usePlayer, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void DecodePlayerTypeInfo(const DecodingBuffer &buf);

    virtual void IncrementPlayerTypeCount(GamePlayerType playerType);

    virtual void DecrementPlayerTypeCount(GamePlayerType playerType);

    GameManagerPlayerImpl *AddPlayerFromBuffer(const DecodingBuffer &buf);

    void MakePlayerActive(GameManagerPlayerImpl *player);

    void CleanupPlayerVoip(GameManagerPlayerImpl *player);

    void HostTransferLeaveGame(GameManagerPlayer *newHostPlayer);

    void SendVoipEnabledChangePacket();

    virtual void OnBlockUser(CommBlockedUser *user, int err);

    virtual void OnUnblockUser(CommBlockedUser *user, int err);

    virtual void OnSetBlockType(CommBlockedUser *user, int err);

    void FakeLocalDisconnectPacket();

    void UpdateGamePresenceSettings(bool leavingGame);

    void SetDestroyFlag(GameManagerGameImpl::DestroyFlag flag, int err, int reason);









    GameManagerGameImpl::DestroyFlag GetDestroyFlag() const { return mDestroyFlag; }  // 0x83333CF8
    int GetDestroyError() const { return mDestroyError; }  // 0x83333D88
    int GetDestroyReason() const { return mDestroyReason; }  // 0x83333DB8

    bool CheckUserIdAllowed(__int64 id);

    unsigned int GetXb360SessionMaxPlayers(unsigned int queueLength) const;

private:
    void ProcessIncomingSystemPackets();

    void CreateFakeSession();

    void SendHelloMessage(int err);

    void SessionModifyCb(int err);

    void SessionStartCb(int err);

    void SessionEndCb(int err);

    void SessionRegisterCb(int err);

    void HostLostCb(Transaction *res, void *formal);

    void ProcessBackedupMessages();

    void SendPlayerPlayGroupChangeToPlayers(bool hostRelay, int pref, __int64 playerPlayGroupRef);

    void DoConnectionLost();

protected:
    GameManagerImpl *mGameManager;
    Dispatcher<GameManagerListener,8> *mDispatcher;
    GameManagerGameState mGameState;
    bool mIsHosting;
    char mGameName[128];
    TheaterGameType mGameType;
    GameManagerNetworkType mNetworkType;
    unsigned short mOverrideListenPortOffset;
    bool mEnableGamePresenceUpdates;
    GameManagerJoinMode mCurrentJoinMode;
    unsigned int mCurrentJoinFlags;
    bool mRanked;
    bool mJoinInProgress;
    bool mJoinViaPresence;
    GameManagerInviteStatus mInviteStatus;
    bool mInProgress;
    bool mHostMigrationEnabled;
    int mLobbyRef;
    int mGameRef;
    int mLocalPlayerRef;
    __int64 mHostUserId;
    char mEntryTicket[128];
    char mEKEY[17];
    GameManagerConnection *mHostLink;
    bool mFirstConnectionMade;
    bool mAllowUnsafeDeliveries;
    GameManagerPlayerImpl *mHostPlayer;
    int mLastHostPlayerRef;
    GameManagerPlayerImpl *mLocalPlayer;
    HeapLinkedList<GameManagerPlayerImpl> mPlayerList;
    HeapLinkedList<GameManagerPlayerImpl> mActiveList;
    plasma_eastl::vector<GameManagerPlayerImpl *,plasma_eastl::allocator> mPlayerSlotList;
    plasma_eastl::vector<GameManagerPlayerImpl *,plasma_eastl::allocator> mVoipSlotList;
    unsigned int mPlayerTypeCapacity[2];
    unsigned int mPlayerTypeCount[2];
    bool mVoipEnabledForPlayerType[2];
    plasma_eastl::vector_map<int,bool,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,bool>,plasma_eastl::allocator> > *mReservationList;
    GameManagerGameImpl::DestroyFlag mDestroyFlag;
    int mDestroyError;
    int mDestroyReason;
    unsigned int mRosterElemCount;
    unsigned int mRosterElemSize;
    GameManagerDataExtender *mDataExtender;
    GameManagerVoipType mVoipType;
    bool mGameVoipEnabled;
    bool mLastHWVoipEnabled;
    GamePlayerType mLocalPlayerType;
    Xb360Session mXb360Session;
    void *mXb360NotificationListener;

public:
    /// A received system packet kept in mIncomingSystemQueue until ProcessIncomingSystemPackets handles it:
    /// the sending player's ref and the packet data.
    struct IncomingSystemPacket
    {
        int mRef;
        char mData[1200];
        unsigned int mSize;
    };

    /// A system message that failed to send, kept for resending: its size, its data (copied into a
    /// BackupMessageDataHeapT) and the player ref it goes to (-1: the host).
    struct BackupMessageT
    {
        unsigned int mSize;
        char *mData;
        int mPlayer;












































































































        BackupMessageT(unsigned int size, char *data, int player) : mSize(size), mData(data), mPlayer(player) {}  // 0x83333670
    };

    /// A 1200-byte block the data of backed-up messages is copied into; mUsed bytes are taken.
    struct BackupMessageDataHeapT
    {
        char mHeap[1200];
        unsigned int mUsed;

        BackupMessageDataHeapT() : mUsed(0) {}  // 0x8334FF38
    };

private:
    bool mCommunicatorAvailable;
    GameBrowserGameImpl *mQueuedGameBrowserGame;
    int mQueuePosition;
    int mQueueSize;
    HeapLinkedList<GameManagerGameImpl::IncomingSystemPacket> mIncomingSystemQueue;
    Functor3<int,GameManagerPlayerImpl *,DecodingBuffer const &> mPacketCallbacks[29];
    plasma_eastl::fixed_list<GameManagerGameImpl::BackupMessageT,32,1> mMessageBackupList;
    plasma_eastl::list<GameManagerGameImpl::BackupMessageDataHeapT,plasma_eastl::allocator> mMessageBackupPool;
    static const unsigned long CONN_LOST_SIGNAL_DELAY_MS = 1500;
    unsigned long mDelayConnLostSignalTime;
    bool mDelayConnLost;

    // The communicator callbacks a game does not need.
    virtual void OnAddFriend(CommFriend *added, int err) {}  // 0x83332FB8
    virtual void OnRemoveFriend(CommFriend *removed, int err) {}  // 0x83332FE0
    virtual void OnPendingFriendResponse(CommFriend *from, bool response) {}  // 0x83333008
    virtual void OnPendingFriendResponseSent(CommFriend *to, bool response, int err) {}  // 0x83333030
    virtual void OnUserPresenceUpdate(PlasmaUser *from) {}  // 0x83333060
    virtual void OnReceivingPresenceSet(PlasmaUser *changed, int err) {}  // 0x83333088
    virtual void OnLocalPresenceUpdated(CommLocalUser *user, int err) {}  // 0x833330B0
    virtual void OnAddRecentPlayer(CommRecentPlayer *user, int err) {}  // 0x833330D8
    virtual void OnRemoveRecentPlayer(CommRecentPlayer *user, int err) {}  // 0x83333100
    virtual void OnMessageSent(PlasmaUser *to, CommTextMessage *msg, int err) {}  // 0x83333128
    virtual void OnMessageBroadcasted(int err, int errCount, PlasmaUser *users[], int *errCodes) {}  // 0x83333158
    virtual void OnChatMessageReceived(CommTextMessage *msg) {}  // 0x83333188
    virtual void OnAppMessageReceived(const char *sender, const char *msg) {}  // 0x833331B0
    virtual void OnGameInviteSent(PlasmaUser *to, int err) {}  // 0x833331D8
    virtual void OnGameInviteCancelled(PlasmaUser *to, int err) {}  // 0x83333200
    virtual void OnGameInviteReceived(PlasmaUser *from) {}  // 0x83333228
    virtual void OnGameInviteRevoked(PlasmaUser *from) {}  // 0x83333250
    virtual void OnGameInviteResponse(PlasmaUser *from, bool response) {}  // 0x83333278
    virtual void OnGameInviteResponseSent(PlasmaUser *to, bool response, int err) {}  // 0x833332A0
    virtual void OnFindUserResult(CommUserList *foundUsers, int err) {}  // 0x833332D0
    virtual void OnAdminGag(CommLocalUser *user, bool isGagged) {}  // 0x833332F8
    virtual void OnSystemMessage(CommTextMessage *message) {}  // 0x83333320
    virtual void OnEmailForwardingChanged(CommLocalUser *user, int err) {}  // 0x83333348

public:
    // 0x83347CD0: <GameManagerGameImpl>
    // 0x83348970: <GameManagerHostedGameImpl>
    // 0x833AD030: <PlayGroupImpl>
    template <class T>

    void SetPacketHandler(int packetType, T *obj, void (T::*mfp)(int, GameManagerPlayerImpl *, const DecodingBuffer &)) {
        Functor3<int, GameManagerPlayerImpl *, const DecodingBuffer &> functor;
        MakeFunctor(functor, obj, mfp);
        SetPacketHandler(packetType, functor);
    }
};
/// The game manager game hosted by this console: a GameManagerGameImpl plus the host side (create parameters, a
/// GameManagerHostedPlayerImpl per player, the published attributes, seats, VoIP manager, custom join queue).
class GameManagerHostedGameImpl : public GameManagerHostedGame, public GameManagerGameImpl
{
public:
    virtual int GetLobbyRef() const { return mLobbyRef; }  // 0x833342C0
    virtual int GetGameRef() const { return mGameRef; }  // 0x833342F0

    virtual bool IsRanked() const { return mRanked; }  // 0x83334320
    virtual void SetRanked(bool ranked) { mRanked = ranked; }  // 0x83334350

    virtual bool IsJoinInProgressEnabled() const { return mJoinInProgress; }  // 0x83334380
    virtual void SetJoinInProgressEnabled(bool enabled);

    virtual bool IsJoinViaPresenceEnabled() const { return mJoinViaPresence; }  // 0x833343B0
    virtual void SetJoinViaPresenceEnabled(bool enabled);

    virtual bool IsCustomQueuingEnabled() const {  // 0x833343E0
        return mQueuedPlayerList != NULL;
    }

    virtual GameManagerInviteStatus GetInviteStatus() const { return mInviteStatus; }  // 0x83334420
    virtual void SetInviteStatus(GameManagerInviteStatus inviteStatus);

    virtual bool IsGameInProgress() const { return mInProgress; }  // 0x83334450


    virtual void SetDataExtender(GameManagerDataExtender *extender) { mDataExtender = extender; }  // 0x83334480
    virtual GameManagerDataExtender *GetDataExtender() { return mDataExtender; }  // 0x833344B0

    virtual GameManagerHostedPlayer *GetHostPlayer() {  // 0x833344E0
        return GameManagerGameImpl::GetHostPlayer()->GetHostedPlayer();
    }
    virtual GameManagerHostedPlayer *GetLocalPlayer() {  // 0x83334540
        return GameManagerGameImpl::GetLocalPlayer() != NULL ? GameManagerGameImpl::GetLocalPlayer()->GetHostedPlayer() : NULL;
    }
    virtual GameManagerHostedPlayer *GetHostedPlayerByRef(int ref) const;



    virtual GameManagerHostedPlayer *GetHostedPlayerByIndex(unsigned int index) const { return GetPlayerByIndex(index)->GetHostedPlayer(); }  // 0x833345C8


    virtual unsigned int GetHostedPlayerCount() const { return GetPlayerCount(); }  // 0x83334640

    // Players in the game that are not active yet.
    virtual unsigned int GetJoiningPlayerCount() const { return mPlayerList.GetSize() - mActiveList.GetSize(); }  // 0x83334688


    virtual unsigned int GetTotalPlayerCount() const { return mPlayerList.GetSize(); }  // 0x833346D8


    virtual unsigned int GetPlayerTypeCount(GamePlayerType playerType) const { return GameManagerGameImpl::GetPlayerTypeCount(playerType); }  // 0x83334710


    virtual unsigned int GetPlayerTypeCapacity(GamePlayerType playerType) const { return GameManagerGameImpl::GetPlayerTypeCapacity(playerType); }  // 0x83334750
    virtual void SetPlayerTypeCapacity(GamePlayerType playerType, unsigned int capacity);


    virtual unsigned int GetMaxHostedPlayerCount() const { return GetMaxPlayerCount(); }  // 0x83334790
    virtual unsigned int GetAvailablePlayerSlotCount() const;
    virtual void AllowPlayerEntry(int ref, bool allow, int reason);
    virtual void ReservePlayerSeats(const __int64 players[], unsigned int playerCount, int seconds);
    virtual void ClearSeatReservations();
    virtual int SetGameBrowserAttribute(const char *name, const char *value);
    virtual const char *GetGameBrowserAttribute(const char *name) const;




    virtual AttributeMap *GetGameBrowserAttributes() { return mBasicAttributeMap; }  // 0x833347D8
    virtual int SetGameBrowserDetailedAttribute(const char *name, const char *value);
    virtual const char *GetGameBrowserDetailedAttribute(const char *name) const;
    virtual AttributeMap *GetGameBrowserDetailedAttributes() { return mDetailedAttributeMap; }  // 0x83334808

    virtual void SetGameBrowserGameName(const char *gameName);

    virtual const char *GetGameBrowserGameName() const;

    virtual void SetJoinMode(GameManagerJoinMode mode);






    virtual GameManagerJoinMode GetJoinMode() const { return mCurrentJoinMode; }  // 0x83334838
    virtual void SetJoinFlags(unsigned int flags);
    virtual unsigned int GetJoinFlags() const { return mCurrentJoinFlags; }  // 0x83334868

    virtual const Guid *GetPersistentId() const { return &mPersistentId; }  // 0x83334898
    virtual const char *GetSecret() const { return mSecret; }  // 0x833348C8

    virtual void PublishGameBrowserInfo();
    virtual void GameResetComplete();
    virtual void StartGame();
    virtual void EndGame();
    virtual void DestroyGame();
    virtual void LeaveGame(int newHostPlayerRef);



    virtual GameManagerQueuedPlayerList *GetQueuedPlayerList() {  // 0x833348F8
        return mQueuedPlayerList;
    }

    GameManagerHostedGameImpl();

    virtual ~GameManagerHostedGameImpl();

    void Clear();

    void Create(GameManagerImpl *gameManager, Dispatcher<GameManagerListener,8> *dispatcher, int destroyErrorCode);

    void Create(GameManagerImpl *gameManager, const GameManagerCreateGameParams *createParams, TheaterGameType type, unsigned short overrideListenPortOffset, Dispatcher<GameManagerListener,8> *dispatcher);

    virtual void Idle(unsigned long curMillis);



    HeapLinkedList<GameManagerHostedPlayerImpl> *GetHostedPlayerList() { return &mHostedPlayerList; }  // 0x83335E50
    const GameManagerCreateGameParams *GetCreateParams() const { return &mCreateGameParams; }  // 0x83339A98
    TheaterJoinMode GetTheaterJoinMode() const;

    virtual GameVoIPManager *GetVoIPManager() { return mVoipManager; }  // 0x83334928
    virtual GameVoIPManagerImpl *GetVoIPManagerInternal() { return mVoipManager; }  // 0x83334958

    void SendHostPlayerEntered(const TheaterEnterGameNoticeResult *egnr);

    void HandleEnterGameHostRequest(Transaction *txn);

    void HandlePlayerKick(Transaction *txn);

    void HandleReclaimGame(Transaction *txn);

    void HandleResetGame(Transaction *txn);

    void TransferHost(GameManagerPlayer *targetPlayer, bool keepHostAlive);

    void TransferHostCb(Transaction *res, void *formal);

    void HandleHostAcknowledgeNotice(Transaction *txn);

    void HandleHostTransferStartNoticeHost(Transaction *txn);

    void HandleHostTransferFinishNoticeHost(Transaction *txn);

    void RemovePlayerFromGame(GameManagerPlayerImpl *player, int reason, bool broadcastRemoval);

    void SendHostPropertyChangePacket();

    void HandleReservationNotifyNotice(Transaction *txn);

    void HandleReservationCancelledNotice(Transaction *txn);

    void HandleQueuedPlayerEntryNotice(Transaction *txn);

    void HandleQueuedPlayerLeaveNotice(Transaction *txn);

    GameManagerHostedPlayerImpl *GetHostPlayerInternal() const;

    GameManagerHostedPlayerImpl *GetLocalPlayerInternal() const;

protected:
    void MakePlayerActive(GameManagerPlayerImpl *player);

private:
    void DestroyBasicAttributeMap();

    void DestroyDetailAttributeMap();

    void SetPersistentId(const Guid &persistentId);

    void SetSecret(const char *secret);

    void OnReserveSeats(Transaction *res, void *formal);

    void OnSetReservedSeats(Transaction *res, void *txn);

    void OnClearSeats(Transaction *res, void *formal);

    void OnHelloReceived(int type, GameManagerPlayerImpl *player, const DecodingBuffer &buf);

    void OnRosterAckReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnPlayerJoinQueryResultReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnGoodbyeReceived(int type, GameManagerPlayerImpl *player, const DecodingBuffer &buf);

    void OnConnectionChangeReceived(int type, GameManagerPlayerImpl *player, const DecodingBuffer &buf);

    void OnRelayRequestReceived(int type, GameManagerPlayerImpl *player, const DecodingBuffer &buf);

    void OnStartGameReadyReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void CreateGameEnterGameCb(Transaction *res, void *formal);

    void RemoveUnmanagedGameCb(Transaction *res, void *formal);

    void HostPlayerEnteredCb(Transaction *res, void *formal);

    void HostPlayerEnteredRemoveGameCb(Transaction *res, void *formal);

    void RemoveGameCb(Transaction *txn, void *formal);

    void EnterGameHostResponseCb(Transaction *txn, void *player);

    void PlayerEnteredCb(Transaction *res, void *formal);

    void SendRosterToPlayer(GameManagerPlayerImpl *player);

    void AllowPlayerEntryInternal(GameManagerPlayerImpl *player, bool allow, int reason);

    bool TryPreemptiveDenyJoinGame(GameManagerPlayerImpl *player);

    bool TryPreemptiveDenyJoinGame(const TheaterEnterGameHostRequestResult *eghr);

    int GetPreemptiveDenyReason(GamePlayerType playerType, const char *playerName, int playerRef, bool playerAlreadyJoining);

    void CheckRegisteredUserCount(unsigned long curMillis);

    void DoXb360SessionStart();

    void UpdateTheaterJoinMode();

    int AssignPlayerSlot(GameManagerPlayerImpl *playerToAssign);

    int AssignVoipSlot(GamePlayerType playerType, GameManagerPlayerImpl *playerToAssign);

    void UpdateTheaterPlayerTypeInfo();

    void UpdateJoinQueries(unsigned long curMillis);

    void EncodePlayerTypeInfo(SystemPacketEncoder &encoder);

    void UpdateJoiningPlayers();

    int IsMeshReady(GameManagerHostedPlayerImpl *player);

    void OnCreateGameCb(Transaction *res, void *formal);

    void FinishCreatingGame();

    void SessionCreateCb(int err);

    void SessionStartCb(int err);

    void SessionEndCb(int err);

    void SessionRegisterCb(int err);

    void HostMigrationSessionCreateCb(int err);

    void CheckHostMigrationJoinCount(unsigned long curMillis);

    void FinishHostMigration();

    GameManagerCreateGameParams mCreateGameParams;
    HeapLinkedList<GameManagerHostedPlayerImpl> mHostedPlayerList;
    StringMapAttributeMapBase *mBasicAttributeMap;
    StringMapAttributeMapBase *mDetailedAttributeMap;
    bool mReserveHost;
    char mResetTicket[128];
    Guid mPersistentId;
    char mSecret[128];
    unsigned long mHostMigrationFinishTime;
    unsigned int mJoiningObserverCount;
    short mQueueLength;
    unsigned int mLastAvailablePlayerSlotCount;
    unsigned long mRegisterStartTime;
    int mRegisterCount;
    GameVoIPManagerImpl *mVoipManager;
    bool mGameNameDirty;
    GameManagerQueuedPlayerListImpl *mQueuedPlayerList;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERGAMEIMPL_H
