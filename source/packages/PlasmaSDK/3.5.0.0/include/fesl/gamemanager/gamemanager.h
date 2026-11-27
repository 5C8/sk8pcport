// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManager, the interface of the Plasma game manager (joining, hosting and queueing for peer
/// games found through the Theater service), and GameManagerCreateGameParams(Ex), the parameters of a
/// create-game request.

#ifndef FESL_GAMEMANAGER_GAMEMANAGER_H
#define FESL_GAMEMANAGER_GAMEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/manager.h"
#include "fesl/theatertypes.h"
#include "fesl/gamemanager/gamemanagertypes.h"

namespace Fesl {

class AttributeMap;
class GameManagerCreateGameParams;
class GameManagerCreateGameParamsEx;
class GameManagerDataExtender;
class GameManagerGame;
class GameManagerHostedGame;
class GameManagerListener;
class GameManagerQueuedGame;
class Guid;
class ServiceHubImpl;

/// The game manager interface (implemented by GameManagerImpl): listeners, joining a game (by Xbox 360
/// user, user id, user name or lobby/game id), creating and hosting a game, the joined, hosted and
/// queued games, and the PS3 microphone settings.
class GameManager : public Manager
{
public:
    virtual ~GameManager();

    virtual void AddListener(GameManagerListener *) = 0;

    virtual void RemoveListener(GameManagerListener *) = 0;

    virtual int GetLastInternalError() const = 0;

    virtual unsigned short GetListenPort() const = 0;

    virtual GameManagerDemanglerType GetDemanglerType() const = 0;

    // The overloads stay in this order: the compiler puts them together in the vtable, last-declared
    // first (GameManagerImpl's vtable: xuid, user id, user name, lobby/game id).
    virtual void JoinGame(int, int, const AttributeMap *, GamePlayerType) = 0;

    virtual void JoinGame(const char *, const AttributeMap *, GamePlayerType) = 0;

    virtual void JoinGame(__int64, const AttributeMap *, GamePlayerType) = 0;

    virtual void JoinGame(const unsigned __int64 &, const AttributeMap *, GamePlayerType) = 0;

    virtual void CancelJoinGame() = 0;

    virtual void CreateGame(const GameManagerCreateGameParams *) = 0;

    virtual void CreateGameEx(const GameManagerCreateGameParamsEx *) = 0;

    virtual bool IsJoining() const = 0;

    virtual GameManagerGame *GetGame() const = 0;

    virtual GameManagerHostedGame *GetHostedGame() const = 0;

    virtual GameManagerQueuedGame *GetQueuedGameByIndex(int) const = 0;

    virtual GameManagerQueuedGame *GetQueuedGameByRef(int, int) const = 0;

    virtual int GetQueuedGameCount() const = 0;

    virtual int GetMaxNumberOfIncomingPackets() const = 0;

    virtual int GetMaxNumberOfOutgoingPackets() const = 0;

    virtual void SetRunTimePS3MicrophoneAGCLevel(int) = 0;

    virtual int GetRunTimePS3MicrophoneAGCLevel() const = 0;

    virtual void SetRunTimePS3MicrophoneBackgroundNoiseLevel(float) = 0;

    virtual float GetRunTimePS3MicrophoneBackgroundNoiseLevel() const = 0;

    virtual void SetRunTimePS3MicrophoneReverbMS(int) = 0;

    virtual int GetRunTimePS3MicrophoneReverbMS() const = 0;
};

/// Parameters of a game manager create-game request: the Theater create-game parameters (inherited
/// protected, the accessors below forward to them) plus network topology, join mode and flags, ranking,
/// join in progress / via presence, invites, voice settings and the game data extender.
class GameManagerCreateGameParams : protected TheaterCreateGameParams
{
protected:
    GameManagerNetworkType mNetworkType;
    GameManagerJoinMode mJoinMode;
    unsigned int mJoinFlags;
    bool mRanked;
    bool mJoinInProgressEnabled;
    bool mJoinViaPresenceEnabled;
    GameManagerInviteStatus mInviteStatus;
    GameManagerVoipType mVoipType;
    GameManagerDataExtender *mDataExtender;
    bool mVoipEnabledForPlayerType[2];

public:
    GameManagerCreateGameParams();

    // 0x832C8B58
    virtual ~GameManagerCreateGameParams()
    {
    }

    GameManagerCreateGameParams &operator=(const GameManagerCreateGameParams &other);

    // 0x8333A190
    int GetLobbyRef() const
    {
        return TheaterCreateGameParams::GetLobbyRef();
    }

    // 0x833AAE60
    void SetLobbyRef(int lobbyRef)
    {
        TheaterCreateGameParams::SetLobbyRef(lobbyRef);
    }

    // 0x83334B58
    const char *GetGameName() const
    {
        return TheaterCreateGameParams::GetGameName();
    }

    // 0x832C8C30
    void SetGameName(const char *gameName)
    {
        TheaterCreateGameParams::SetGameName(gameName);
    }

    // 0x83334B88
    unsigned int GetPlayerTypeCapacity(GamePlayerType playerType) const
    {
        return TheaterCreateGameParams::GetPlayerTypeCapacity(playerType);
    }

    // 0x832C8C60
    void SetPlayerTypeCapacity(GamePlayerType playerType, unsigned int capacity)
    {
        TheaterCreateGameParams::SetPlayerTypeCapacity(playerType, capacity);
    }

    // 0x83334BC0
    unsigned int GetMaxPlayers() const
    {
        return TheaterCreateGameParams::GetMaxPlayers();
    }

    bool GetPasswordUsed() const;

    void SetPasswordUsed(bool);

    // 0x833AB490
    const AttributeMap *GetAttributes() const
    {
        return TheaterCreateGameParams::GetAttributes();
    }

    // 0x832C8A88
    AttributeMap *GetAttributes()
    {
        return TheaterCreateGameParams::GetAttributes();
    }

    // 0x833AB4C0
    const __int64 *GetReserveIds() const
    {
        return TheaterCreateGameParams::GetReserveIds();
    }

    // 0x833AB4F0
    unsigned int GetReserveCount() const
    {
        return TheaterCreateGameParams::GetReserveCount();
    }

    // 0x832C8AB8
    void SetReserveIds(const __int64 *const reserveIDs, unsigned int reserveCount)
    {
        TheaterCreateGameParams::SetReserveIds(reserveIDs, reserveCount);
    }

    int GetReserveTimeout() const;

    // 0x832C8C98
    void SetReserveTimeout(int reserveTimeout)
    {
        TheaterCreateGameParams::SetReserveTimeout(reserveTimeout);
    }

    // 0x83334BF0
    GameManagerJoinMode GetJoinMode() const
    {
        return mJoinMode;
    }

    // 0x833AAE90
    void SetJoinMode(GameManagerJoinMode mode)
    {
        mJoinMode = mode;
    }

    // 0x83334C20
    unsigned int GetJoinFlags() const
    {
        return mJoinFlags;
    }

    // 0x833AAEC0
    void SetJoinFlags(unsigned int flags)
    {
        mJoinFlags = flags;
    }

    // 0x83334C50
    GameManagerNetworkType GetNetworkType() const
    {
        return mNetworkType;
    }

    // 0x833AAEF0
    void SetNetworkType(GameManagerNetworkType type)
    {
        mNetworkType = type;
    }

    // 0x83334C80
    bool IsRanked() const
    {
        return mRanked;
    }

    // 0x832C8CC8
    void SetRanked(bool ranked)
    {
        mRanked = ranked;
    }

    // 0x83334CB0
    bool IsJoinInProgressEnabled() const
    {
        return mJoinInProgressEnabled;
    }

    // 0x83333B50
    void SetJoinInProgressEnabled(bool enabled)
    {
        mJoinInProgressEnabled = enabled;
    }

    // 0x83334CE0
    bool IsJoinViaPresenceEnabled() const
    {
        return mJoinViaPresenceEnabled;
    }

    // 0x83333B80
    void SetJoinViaPresenceEnabled(bool enabled)
    {
        mJoinViaPresenceEnabled = enabled;
    }

    // 0x83334D10
    GameManagerInviteStatus GetInviteStatus() const
    {
        return mInviteStatus;
    }

    // 0x83333BB0
    void SetInviteStatus(GameManagerInviteStatus status)
    {
        mInviteStatus = status;
    }

    // 0x83334D40
    GameManagerVoipType GetVoipType() const
    {
        return mVoipType;
    }

    // 0x83334D70
    void SetVoipType(GameManagerVoipType voipType)
    {
        mVoipType = voipType;
    }

    void SetVoipForPlayerType(GamePlayerType, bool);

    bool IsVoipEnabledForPlayerType(GamePlayerType) const;

    // 0x83334DA0
    bool IsHostMigrationEnabled() const
    {
        return TheaterCreateGameParams::IsHostMigrationEnabled();
    }

    // 0x83334DD0
    void SetHostMigrationEnabled(bool enabled)
    {
        TheaterCreateGameParams::SetHostMigrationEnabled(enabled);
    }

    GameManagerHostMigrationOrder GetHostMigrationOrder() const;

    void SetHostMigrationOrder(GameManagerHostMigrationOrder);

    // 0x83334E00
    unsigned int GetQueueLength() const
    {
        return TheaterCreateGameParams::GetQueueLength();
    }

    void SetQueueLength(unsigned int);

    // 0x83339B60
    const char *GetGameProtocolVersion() const
    {
        return TheaterCreateGameParams::GetGameProtocolVersion();
    }

    // 0x832C8AF0
    void SetGameProtocolVersion(const char *version)
    {
        TheaterCreateGameParams::SetGameProtocolVersion(version);
    }

    // 0x83334E30
    GameManagerDataExtender *GetDataExtender()
    {
        return mDataExtender;
    }

    void SetDataExtender(GameManagerDataExtender *);

    // 0x83334E60
    bool IsCustomQueuingEnabled() const
    {
        return TheaterCreateGameParams::IsCustomQueuingEnabled();
    }

    void SetCustomQueuingEnabled(bool);
};

/// Create-game parameters with the extended Theater settings: host seat reservation, persistent id,
/// secret, server ports and ids (SG, XLSP) and the reset ticket.
class GameManagerCreateGameParamsEx : public GameManagerCreateGameParams
{
public:
    GameManagerCreateGameParamsEx();

    // 0x832C8B20
    virtual ~GameManagerCreateGameParamsEx()
    {
    }

    bool GetReserveHostStatus() const;

    // 0x832C8CF8
    void SetReserveHostStatus(bool reserveHost)
    {
        TheaterCreateGameParams::SetReserveHostStatus(reserveHost);
    }

    const Guid *GetPersistentId() const;

    void SetPersistentId(const Guid &);

    const char *GetSecret() const;

    void SetSecret(const char *);

    int GetSgPort() const;

    void SetSgPort(int);

    const char *GetServiceId() const;

    void SetServiceId(const char *);

    int GetXLSPPort() const;

    void SetXLSPPort(int);

    const char *GetXLSPName() const;

    void SetXLSPName(const char *);

    // 0x833AB520
    const char *GetResetTicket() const
    {
        return TheaterCreateGameParams::GetResetTicket();
    }

    // 0x832C8D28
    void SetResetTicket(const char *resetTicket)
    {
        TheaterCreateGameParams::SetResetTicket(resetTicket);
    }
};

Manager *CreateGameManager(ServiceHubImpl *shi);

unsigned int RemoveBitFromMask(unsigned int uSrcMask, unsigned int index);

} // namespace Fesl

#endif // FESL_GAMEMANAGER_GAMEMANAGER_H
