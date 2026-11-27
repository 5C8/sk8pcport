// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayGroupImpl: a play group, implemented over a hosted game manager game.

#ifndef FESL_INTERNAL_PLAYGROUPMANAGER_PLAYGROUPIMPL_H
#define FESL_INTERNAL_PLAYGROUPMANAGER_PLAYGROUPIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/internal/gamebrowser/gamebrowserimpl.h"
#include "fesl/internal/gamemanager/gamemanagerimpl.h"
#include "fesl/internal/playgroupmanager/playgroupmemberimpl.h"
#include "fesl/playgroupmanager/playgroup.h"

#include <winsockx.h>

namespace Fesl {

class AttributeMap;
class DecodingBuffer;
class EncodingBuffer;
class GameManagerCreateGameParamsEx;
class GameManagerGameImpl;
class GameManagerHostedGameImpl;
class GameManagerPlayer;
class GameManagerPlayerImpl;
class GameManagerQueuedPlayer;
class PlasmaUser;
class PlayGroupMember;
class PlayGroupManagerImpl;
class PlayGroupMemberImpl;

/// A play group: players (PlayGroupMemberImpl, in mMemberMap) that stay together across games. Implemented over
/// a game manager hosted game (mGame) whose host is the group's owner: messages, voice and the member count go
/// through that game; the group's state (current game, attributes, presence session id) travels in the game's
/// extra data (EncodeExtraGameData) and in packets between the members. Also follows the local user's public
/// games (PublicGameManagerTracker) and keeps the group's Xbox 360 presence session.
class PlayGroupImpl : public PlayGroup, public HeapStore, public GameManagerListener, public GameManagerDataExtender, public GameManagerListenerInternal, public GameBrowserListenerInternal
{
public:
    /// Listens to the local user's public (non play group) games and tells the group which game the user is in
    /// (SendGameChange); all other game events are ignored.
    class PublicGameManagerTracker : public GameManagerListener
    {
        PlayGroupImpl *mPlayGroup;

    public:
        PublicGameManagerTracker();

        virtual ~PublicGameManagerTracker();

        void Init(PlayGroupImpl *playgroup);

        void EnableTracking(bool enabled);

        virtual void OnGameCreated(GameManagerHostedGame *game, int err);

        virtual void OnGameQueued(GameManagerQueuedGame *game);

        virtual void OnLeaveQueuedGameComplete(GameManagerQueuedGame *game);

        virtual void OnQueuedGameDestroyed(GameManagerQueuedGame *game);

        virtual void OnGameJoined(GameManagerGame *game, int err, int denialReason, const DecodingBuffer *buf);

        virtual void OnLeaveGameComplete();

        virtual void OnGameDisconnected(int reason);

        virtual void OnGameDestroyed();

        // 0x833AB098
        virtual void OnHostMigrationStart(int errCode)
        {
        }

        // 0x833AB0C0
        virtual void OnHostMigrationFinish()
        {
        }

        // 0x833AB0E0
        virtual void OnPlayerRequestedEntry(const char *name, __int64 id, int ref, const AttributeMap *requestAttribs, const __int64 *group, unsigned int groupSize, __int64 playGroupRef)
        {
        }

        // 0x833AB120
        virtual void OnPlayerJoin(GameManagerPlayer *player)
        {
        }

        // 0x833AB148
        virtual void OnPlayerLeave(GameManagerPlayer *player, int reason)
        {
        }

        // 0x833AB170
        virtual void OnReceive(int from, const char *data, unsigned int dataSize, bool unsafe)
        {
        }

        // 0x833AB1A0
        virtual void OnGameStart(int err)
        {
        }

        // 0x833AB1C8
        virtual void OnGameEnd()
        {
        }

        // 0x833AB1E8
        virtual void OnGameInterrupted()
        {
        }

        // 0x833AB208
        virtual void OnReserveSeatsComplete(int err)
        {
        }

        // 0x833AB230
        virtual void OnClearReservationsComplete(int err)
        {
        }

        // 0x833AB258
        virtual void OnGameReset(const AttributeMap *attributes, const __int64 *reservations, unsigned int reservationCount, const char *resetTicket, int maxPlayers)
        {
        }

        // 0x833AB290
        virtual void OnGameReclaim()
        {
        }

        // 0x833AB2B0
        virtual void OnQueuePositionUpdated(GameManagerQueuedGame *game)
        {
        }

        // 0x833AB2D8
        virtual void OnSpeakingStatusChanged(GameManagerPlayer *player, GameManagerSpeakerStatus status)
        {
        }

        // 0x833AB300
        virtual void OnQueuedPlayerEntry(const GameManagerQueuedPlayer *player, const AttributeMap *requestAttributes, __int64 usersInGroup[], unsigned int numPlayersInGroup, __int64 playGroupRef)
        {
        }

        // 0x833AB338
        virtual void OnQueuedPlayerExit(const GameManagerQueuedPlayer *player)
        {
        }

        // 0x833AB360
        virtual void OnAvailableSlotCountUpdate(int numAvailableSlots)
        {
        }

        // 0x833AB388
        virtual void OnQueuedKickResult(const GameManagerQueuedPlayer *player, int err)
        {
        }

        // 0x833AB3B0
        virtual void OnDequeueResult(const GameManagerQueuedPlayer *player, int err)
        {
        }

    private:
        void SendGameChange(int lr, int gr);
    };

    /// Why the play group is pending destruction (SetDestroyFlag; the destroy listener is dispatched from Idle).
    enum DestroyFlag
    {
        NONE = 0,
        CREATE = 1,
        JOIN = 2,
        KICK = 3,
        LEAVE = 4,
        DESTROY = 5,
    };

    typedef plasma_eastl::vector_map<int,PlayGroupMemberImpl *,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,PlayGroupMemberImpl *>,plasma_eastl::allocator> > MemberListType;
private:
    static const unsigned int MAX_ATTRIBUTE_COUNT = 16;
    static const unsigned int MAX_ATTRIBUTE_KEY_LENGTH = 128;
    static const unsigned int MAX_ATTRIBUTE_VALUE_LENGTH = 128;
    PlayGroupManagerImpl *mManager;
    PlayGroupMemberImpl *mOwner;
    PlayGroupMemberImpl *mLocalMember;
    GameManagerHostedGameImpl *mGame;
    PlayGroupImpl::PublicGameManagerTracker mTracker;
    PlayGroupJoinMode mJoinMode;
    unsigned int mJoinModeFlags;
    PlayGroupJoinMode mJoinModeTransition;
    unsigned int mCreateFlags;
    int mCurrentGameLobbyRef;
    int mCurrentGameGameRef;
    plasma_eastl::vector_map<int,PlayGroupMemberImpl *,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,PlayGroupMemberImpl *>,plasma_eastl::allocator> > mMemberMap;
    StringMapAttributeMap<128,128> mAttributeMap;
    Dispatcher<GameManagerListener,8> mInternalGameDispatcher;
    Xb360Session mXb360Session;
    XNKID mXb360PresenceSessionId;
    PlayGroupImpl::DestroyFlag mDestroyFlag;
    int mDestroyErr;
    int mDestroyReason;
    __int64 mPlayGroupRef;
    int mQueuedGameRefCount;

public:
    virtual __int64 GetReference() const;

    // 0x833AA4E0
    virtual bool IsOwner() const
    {
        return !mGame->IsMigrating() && mGame->IsHosting();
    }

    // 0x833AA590
    virtual PlayGroupMember *GetOwner() const
    {
        return mOwner;
    }

    // 0x833AA5C0
    virtual PlayGroupMember *GetLocalMember() const
    {
        return mLocalMember;
    }

    // 0x833AA5F0
    virtual unsigned int GetMemberCount() const
    {
        return mGame->GetPlayerCount();
    }

    // 0x833AA640
    virtual unsigned int GetMaxMemberCount() const
    {
        return mGame->GetMaxPlayerCount();
    }

    virtual PlayGroupMember *GetMemberAtIndex(unsigned int index);

    virtual PlayGroupMember *GetMemberByUser(__int64 id);

    virtual PlayGroupMember *GetMemberByUser(PlasmaUser *user);

    virtual PlayGroupMember *GetMemberByName(const char *name);

    // 0x833AA690
    virtual AttributeMap *GetAttributes()
    {
        return &mAttributeMap;
    }

    virtual PlayGroupJoinMode GetJoinMode() const;

    virtual unsigned int GetJoinModeFlags() const;

    virtual bool IsInGame() const;

    virtual void GetCurrentGameInfo(int &lr, int &gr) const;

    virtual void BroadcastChatMessage(const char *message, bool encrypted) const;

    // 0x833AA6C0
    virtual void BroadcastMessage(EncodingBuffer &buf, bool encrypted) const
    {
        mGame->Broadcast(buf, true, encrypted);
    }

    // 0x833AA718
    virtual void BroadcastMessage(const void *buf, unsigned int bufSize, bool encrypted) const
    {
        mGame->Broadcast(buf, bufSize, true, encrypted);
    }

    virtual void LeavePlayGroup();

    // 0x833AA778
    virtual bool IsLocalVoipHWAvailable() const
    {
        return mGame->IsLocalVoipHWAvailable();
    }

    // 0x833AA7C8
    virtual void SetSendingVoiceEnabled(bool send)
    {
        mGame->SetSendingVoiceEnabled(send);
    }

    // 0x833AA818
    virtual bool IsSendingVoiceEnabled() const
    {
        return mGame->IsSendingVoiceEnabled();
    }

    virtual void AllowMemberEntry(__int64 id, bool allow, int denyReason);

    virtual void UpdatePlayGroup();

    virtual void DestroyPlayGroup();

    virtual void SetJoinMode(PlayGroupJoinMode joinMode, unsigned int joinModeFlags);

    PlayGroupImpl();

    virtual ~PlayGroupImpl();

    void Clear();

    static void *operator new(unsigned int, void *);

    // 0x833AB7E8
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "PlayGroupImpl");
    }

    static void *operator new[](unsigned int);

    void Idle(unsigned long curMillis);

    // 0x833AB428
    GameManagerGameImpl *GetGameInternal()
    {
        return mGame;
    }

    void SetCurrentGameInfo(int lr, int gr);

    virtual void Create(PlayGroupManagerImpl *manager, PlayGroupJoinMode joinMode, unsigned int joinModeFlags, unsigned int playGroupSize, const AttributeMap *attribs, unsigned int creationFlags);

    void Join(PlayGroupManagerImpl *manager, unsigned __int64 xuid, const AttributeMap *requestAttribs);

    void Join(PlayGroupManagerImpl *manager, const char *userName, const AttributeMap *requestAttribs);

    void Join(PlayGroupManagerImpl *manager, __int64 user, const AttributeMap *requestAttribs);

    void Join(PlayGroupManagerImpl *manager, const PlasmaUser *user, const AttributeMap *requestAttribs);

    void JoinCommon(PlayGroupManagerImpl *manager);

    void CancelJoin();

    // 0x833AAF20
    bool IsVoipDisabled() const
    {
        return (mCreateFlags & PLAYGROUP_CREATE_DISABLE_VOIP) != 0;
    }

    // 0x833AB580
    bool IsXb360GuideDisabled() const
    {
        return (mCreateFlags & PLAYGROUP_CREATE_DISABLE_XB360_GUIDE) != 0;
    }

    virtual void EncodeExtraGameData(EncodingBuffer &buf) const;

    virtual void DecodeExtraGameData(const DecodingBuffer &buf);

    void BuildJoinGameUserIdArray(__int64 *&array, unsigned int &arrayCount) const;

    void HandleCreateGameProxy(__int64 hostId, const GameManagerCreateGameParamsEx *createGameParams, const AttributeMap *playNowAttribs);

    virtual void OnGameCreated(GameManagerHostedGame *internalGame, int err);

    virtual void OnGameJoined(GameManagerGame *internalGame, int err, int denialReason, const DecodingBuffer *buf);

    virtual void OnPlayerRequestedEntry(const char *name, __int64 id, int ref, const AttributeMap *requestAttribs, const __int64 *group, unsigned int groupSize, __int64 playGroupRef);

    virtual void OnPlayerJoin(GameManagerPlayer *player);

    virtual void OnPlayerLeave(GameManagerPlayer *player, int reason);

    virtual void OnReceive(int from, const char *data, unsigned int dataSize, bool unsafe);

    virtual void OnLeaveGameComplete();

    virtual void OnGameDisconnected(int reason);

    virtual void OnGameDestroyed();

    virtual void OnHostMigrationStart(int errCode);

    virtual void OnHostMigrationFinish();

    virtual void OnSpeakingStatusChanged(GameManagerPlayer *player, GameManagerSpeakerStatus status);

    // 0x833AA868
    virtual void OnGameStart(int err)
    {
    }

    // 0x833AA890
    virtual void OnGameEnd()
    {
    }

    // 0x833AA8B0
    virtual void OnGameInterrupted()
    {
    }

    // 0x833AA8D0
    virtual void OnReserveSeatsComplete(int err)
    {
    }

    // 0x833AA8F8
    virtual void OnClearReservationsComplete(int err)
    {
    }

    // 0x833AA920
    virtual void OnGameReset(const AttributeMap *attributes, const __int64 *reservations, unsigned int reservationCount, const char *resetTicket, int maxPlayers)
    {
    }

    // 0x833AA958
    virtual void OnGameReclaim()
    {
    }

    // 0x833AA978
    virtual void OnGameQueued(GameManagerQueuedGame *game)
    {
    }

    // 0x833AA9A0
    virtual void OnQueuePositionUpdated(GameManagerQueuedGame *game)
    {
    }

    // 0x833AA9C8
    virtual void OnLeaveQueuedGameComplete(GameManagerQueuedGame *game)
    {
    }

    // 0x833AA9F0
    virtual void OnQueuedGameDestroyed(GameManagerQueuedGame *game)
    {
    }

    // 0x833AAA18
    virtual void OnQueuedPlayerEntry(const GameManagerQueuedPlayer *player, const AttributeMap *requestAttributes, __int64 usersInGroup[], unsigned int numPlayersInGroup, __int64 playGroupRef)
    {
    }

    // 0x833AAA50
    virtual void OnQueuedPlayerExit(const GameManagerQueuedPlayer *player)
    {
    }

    // 0x833AAA78
    virtual void OnAvailableSlotCountUpdate(int numAvailableSlots)
    {
    }

    // 0x833AAAA0
    virtual void OnQueuedKickResult(const GameManagerQueuedPlayer *player, int err)
    {
    }

    // 0x833AAAC8
    virtual void OnDequeueResult(const GameManagerQueuedPlayer *player, int err)
    {
    }

    virtual void OnPublicCreateGameCalled();

    virtual void OnPublicJoinGameCalled();

    virtual void OnPublicGameDestroyComplete();

    virtual void OnPublicQueuedGame();

    virtual void OnPublicQueuedGameDestroyComplete();

    virtual void OnPlayNowSessionStarted();

    virtual void OnPlayNowSessionEnded();

    void DispatchDestroyListener();

    // 0x833AB748
    bool IsDestroyPending() const
    {
        return mDestroyFlag != NONE;
    }

private:
    void RegisterPacketHandlers();

    void OnGameChangeReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnAttributeChangeReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void OnChatReceived(int type, GameManagerPlayerImpl *sender, const DecodingBuffer &buf);

    void OnCreateGameProxyReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void EncodeAttributes(EncodingBuffer &buf, bool forceAll) const;

    void DecodeAttributes(const DecodingBuffer &buf);

    void EnableXb360PresenceSession(bool enable);

    void OnXb360PresenceSessionEnabledCb(int err);

    void OnXb360PresenceSessionChangeReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf);

    void SetDestroyFlag(PlayGroupImpl::DestroyFlag flag, int err, int reason);
};

} // namespace Fesl

#endif // FESL_INTERNAL_PLAYGROUPMANAGER_PLAYGROUPIMPL_H
