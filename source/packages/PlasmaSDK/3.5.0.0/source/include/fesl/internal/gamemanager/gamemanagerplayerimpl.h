// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerPlayerImpl and its hosted and queued forms: the players of a game manager game.

#ifndef FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERPLAYERIMPL_H
#define FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERPLAYERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/internal/gamemanager/gamemanagerutilimpl.h"
#include "fesl/gamemanager/encodable.h"
#include "fesl/gamemanager/gamemanagergame.h"
#include "fesl/gamemanager/voipgroup.h"
#include "fesl/internal/gamemanager/gamemanagerdemangler.h"
#include "fesl/internal/gamemanager/xb360session.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/ariesudp.h"
#include "fesl/internal/heapstore.h"
#include "fesl/address.h"
#include "fesl/gamemanager/gamemanagerplayer.h"
#include "fesl/internal/attributemapimpl.h"
#include "fesl/internal/communicator/plasmauserimpl.h"
#include "eastl/vector_map.h"

#include <winsockx.h>

namespace Fesl {

class Address;
class AttributeMap;
class DecodingBuffer;
class EncodingBuffer;
class GameManagerGameImpl;
class GameManagerHostedGameImpl;
class GameManagerHostedPlayerImpl;
class GameManagerQueuedPlayerListImpl;
class PlasmaUser;
class PlasmaUserImpl;
class StringMapAttributeMapBase;
class Transaction;
class TransactorImpl;

/// A player of a game manager game, local or remote (64 bytes): its player ref, game slot and VoIP slot,
/// Plasma user and play group, the peer link (GameManagerConnection) to that player's console with the peer
/// address it connects to, and the player state. Encodable (ToBuffer/FromBuffer; one Init builds the player
/// from a DecodingBuffer). On the hosting console it is paired with a GameManagerHostedPlayerImpl.
class GameManagerPlayerImpl : public GameManagerPlayer, public HeapStore, public Encodable
{
    GameManagerGameImpl *mGame;
    GameManagerHostedPlayerImpl *mHostedPlayer;
    int mPlayerRef;
    int mSlotId;
    int mVoipSlotId;
    PlasmaUserImpl *mUser;
    __int64 mPlayGroupRef;
    GameManagerConnection *mPeerLink;
    GameManagerPlayerState mPlayerState;
    Address *mPeerAddress;
    GamePlayerType mPlayerType;
    bool mConnect;
    bool mVoipSendToEnabled;
    bool mVoipMuted;
    bool mVoipHWEnabled;

public:
    // 0x83335680
    virtual GameManagerHostedPlayer *GetHostedPlayer() const
    {
        // GameManagerHostedPlayerImpl is only defined below this class; GameManagerHostedPlayer is its
        // first base (offset 0), so the pointer converts unchanged.
        return (GameManagerHostedPlayer *)mHostedPlayer;
    }

    // 0x833356B0
    virtual PlasmaUser *GetUser() const
    {
        return mUser;
    }

    // 0x833356E0
    virtual const char *GetName() const
    {
        return mUser->GetUsername();
    }

    // 0x83335728
    virtual __int64 GetUserId() const
    {
        return mUser->GetUserId();
    }

    // 0x83335770
    virtual int GetPlayerRef() const
    {
        return mPlayerRef;
    }

    // 0x833357A0
    virtual int GetSlotId() const
    {
        return mSlotId;
    }

    // 0x833357D0
    virtual __int64 GetPlayGroupReference() const
    {
        return mPlayGroupRef;
    }

    // 0x83335800
    virtual GamePlayerType GetPlayerType() const
    {
        return mPlayerType;
    }

    void SetPlayerType(GamePlayerType playerType);

    virtual bool IsHost() const;

    virtual bool IsLocalPlayer() const;

    // 0x83335830
    virtual int SendTo(const EncodingBuffer &buf, bool reliable, bool encrypted)
    {
        return SendToInternal(buf, reliable, false, encrypted);
    }

    // 0x83335890
    virtual int SendTo(const void *buf, unsigned int bufSize, bool reliable, bool encrypted)
    {
        return SendToInternal(buf, bufSize, reliable, false, encrypted);
    }

    // 0x833358F8
    virtual bool HasDirectConnection() const
    {
        return mPeerLink != NULL;
    }

    // 0x83335938
    virtual const GameManagerConnectionInfo *GetConnectionInfo() const
    {
        return HasDirectConnection() ? mPeerLink->GetConnectionInfo() : NULL;
    }

    virtual void Mute(bool mute);

    virtual void EnableVoiceSending(bool enable);

    virtual bool IsVoiceSendingEnabled() const;

    virtual GameManagerSpeakerStatus GetSpeakingStatus() const;

    virtual void Xb360WriteTrueSkillStat(int teamId, int relativeScore);

    virtual const XNADDR *GetXb360XnAddr() const;

    GameManagerPlayerImpl();

    virtual ~GameManagerPlayerImpl();

    void Clear();

    // 0x83342978
    static void *operator new(unsigned int size, void *p)
    {
        return HeapStore::operator new(size, p);
    }

    static void *operator new(unsigned int);

    static void *operator new[](unsigned int);

    void Init(GameManagerGameImpl *game, int slotId, int voipSlotId, const TheaterEnterGameHostRequestResult *request);

    void Init(GameManagerGameImpl *game, int pr, const DecodingBuffer &buf);

    void EstablishPeerLink(bool server);

    void FixupHostPeerLink();

    void ShutdownPeerLink();

    virtual void Idle(unsigned long curMillis);

    // 0x833336D0
    GameManagerConnection *GetPeerLink()
    {
        return mPeerLink;
    }

    // 0x83335198
    Address *GetPeerAddress()
    {
        return mPeerAddress;
    }

    GameManagerHostedPlayerImpl *GetPlayerInternal();

    // 0x833351C8
    GameManagerHostedPlayerImpl *GetHostedPlayerInternal() const
    {
        return mHostedPlayer;
    }

    // 0x83335138
    void SetHostedPlayer(GameManagerHostedPlayerImpl *player)
    {
        mHostedPlayer = player;
    }

    // 0x83333C68
    void SetPlayerState(GameManagerPlayerState state)
    {
        mPlayerState = state;
    }

    // 0x83333730
    GameManagerPlayerState GetPlayerState() const
    {
        return mPlayerState;
    }

    // 0x83333F88
    void SetPlayGroupReference(__int64 ref)
    {
        mPlayGroupRef = ref;
    }

    void MakeVoipConnection(unsigned int clientId);

    void SetMuteFlag(bool muted);

    // 0x83333760
    void SetVoipHWEnabled(bool enabled)
    {
        mVoipHWEnabled = enabled;
    }

    // 0x83335B90
    bool IsVoipHWEnabled() const
    {
        return mVoipHWEnabled;
    }

    // 0x83333C38
    int GetVoipSlotId() const
    {
        return mVoipSlotId;
    }

    // 0x83333C98
    void SetVoipSlotId(int id)
    {
        mVoipSlotId = id;
    }

    virtual int SendToInternal(const EncodingBuffer &buf, bool reliable, bool system, bool encrypted);

    virtual int SendToInternal(const void *buf, unsigned int bufSize, bool reliable, bool system, bool encrypted);

    void OnConnectionEstablished(int err);

    void OnConnectionWarning();

    void OnConnectionLost(int err);

    virtual int ToBuffer(EncodingBuffer &buf) const;

    virtual int FromBuffer(const DecodingBuffer &buf);

    // 0x833351F8
    void CreatePeerAddress(const Address *address)
    {
        mPeerAddress = address->Clone();
    }

    void CreatePeerAddress(const DecodingBuffer &buf);

    void AddPlayerToRecentPlayers();
};

/// The hosting console's record of a player in a game it hosts (180 bytes): the player, its host
/// migration order, its attributes, the state of its connection to each other player (by player ref), its
/// join ticket, and the join query count and timeout. Update sends changed attributes and migration order
/// of a joined player to the theater (UpdatePlayerData).
class GameManagerHostedPlayerImpl : public GameManagerHostedPlayer, public HeapStore
{
    typedef plasma_eastl::vector_map<int,enum GameManagerConnectionState,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,enum GameManagerConnectionState>,plasma_eastl::allocator> > ConnectionMapType;
    GameManagerHostedGameImpl *mGame;
    GameManagerPlayerImpl *mPlayer;
    int mHostMigrationOrder;
    bool mHostMigrationOrderChanged;
    StringMapAttributeMapBase *mAttributeMap;
    plasma_eastl::vector_map<int,enum GameManagerConnectionState,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,enum GameManagerConnectionState>,plasma_eastl::allocator> > mConnectionMap;
    char mTicket[128];
    int mJoinQueryCount;
    unsigned long mJoinQueryTimeout;

public:
    // 0x83335C40
    virtual GameManagerPlayer *GetPlayer() const
    {
        return mPlayer;
    }

    virtual int SetAttribute(const char *key, const char *value);

    virtual const char *GetAttribute(const char *key) const;

    // 0x83335C70
    virtual AttributeMap *GetAttributes()
    {
        return mAttributeMap;
    }

    // 0x83335CA0
    virtual int GetHostMigrationOrder() const
    {
        return mHostMigrationOrder;
    }

    virtual void SetHostMigrationOrder(int order);

    // 0x83335CD0
    virtual int GetJoinQueryCount() const
    {
        return mJoinQueryCount;
    }

    // 0x83335D00
    virtual void SetJoinQueryCount(int count)
    {
        mJoinQueryCount = count;
    }

    // 0x83335D30
    virtual unsigned long GetJoinQueryTimeout() const
    {
        return mJoinQueryTimeout;
    }

    // 0x83335D60
    virtual void SetJoinQueryTimeout(unsigned long time)
    {
        mJoinQueryTimeout = time;
    }

    virtual void Kick(int reason);

    virtual void TransferHost();

    GameManagerHostedPlayerImpl();

    virtual ~GameManagerHostedPlayerImpl();

    void Clear();

    void Init(GameManagerHostedGameImpl *game, GameManagerPlayerImpl *player, const char *ticket);

    // 0x83339B30
    GameManagerPlayerImpl *GetPlayerInternal() const
    {
        return mPlayer;
    }

    // 0x83334FA0
    int GetPlayerRef() const
    {
        return mPlayer->GetPlayerRef();
    }

    // 0x83335240
    const char *GetTicket()
    {
        return mTicket;
    }

    bool IsUpdateRequired() const;

    void Update(TheaterService *theaterService, TransactorImpl *theaterTransactor, Transaction *ft);

    GameManagerConnectionState GetConnectionState(int ref) const;

    void HandleConnectionLost(GameManagerPlayerImpl *player);

    void HandleConnectionEstablished(GameManagerPlayerImpl *player);
};

/// A player waiting in the join queue of a game (48 bytes): user id, player id, play group, Plasma user,
/// the time it entered the queue and its position (set by the list's SortedPriorityQueue).
class GameManagerQueuedPlayerImpl : public GameManagerQueuedPlayer, public HeapStore
{
    GameManagerQueuedPlayerListImpl *mListImpl;
    __int64 mUID;
    int mPID;
    __int64 mPlayGroupRef;
    unsigned int mQueueEntryTimeInMS;
    unsigned int mQueuePosition;
    PlasmaUserImpl *mUserImpl;

public:
    // 0x83335E80
    virtual int GetPlayerRef() const
    {
        return mPID;
    }

    // 0x83335EB0
    virtual __int64 GetUserId() const
    {
        return mUID;
    }

    // 0x83335EE0
    virtual unsigned int GetPosition() const
    {
        return mQueuePosition;
    }

    virtual unsigned int GetTimeInQueueInMS() const;

    // 0x83335F10
    virtual __int64 GetPlayGroupReference() const
    {
        return mPlayGroupRef;
    }

    // 0x83335F40
    virtual const char *GetName() const
    {
        return mUserImpl->GetUsername();
    }

    // 0x83335F88
    virtual PlasmaUser *GetUser() const
    {
        return mUserImpl;
    }

    virtual void Kick(int denialReason);

    GameManagerQueuedPlayerImpl(GameManagerQueuedPlayerListImpl *list, __int64 uid, int pid, __int64 playGroupId, const char *userName, unsigned int entryTimeInMS);

    virtual ~GameManagerQueuedPlayerImpl();

    // 0x833364E0
    void SetPosition(unsigned int pos)
    {
        mQueuePosition = pos;
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERPLAYERIMPL_H
