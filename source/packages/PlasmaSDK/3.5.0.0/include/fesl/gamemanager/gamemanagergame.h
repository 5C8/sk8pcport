// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerGame: the public interface of a game manager game, its data extender, its queued
/// player list and the statistics interface of a game manager connection (GameManagerConnectionInfo).

#ifndef FESL_GAMEMANAGER_GAMEMANAGERGAME_H
#define FESL_GAMEMANAGER_GAMEMANAGERGAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/theatertypes.h"
#include "fesl/gamemanager/gamemanagertypes.h"

namespace Fesl {

class AttributeMap;
class EncodingBuffer;
class GameBrowserGame;
class GameManagerConnectionInfo;
class GameManagerHostedPlayer;
class GameManagerPlayer;
class GameManagerQueuedPlayer;
class GameVoIPManager;
class Guid;
class InternetAddress;
class PlasmaUser;

/// Set on a hosted game (GameManagerHostedGame::SetDataExtender) by the title, to append its own data to the
/// game data the host encodes (EncodeExtraGameData).
class GameManagerDataExtender
{
public:
    // 0x833AAC18
    virtual ~GameManagerDataExtender()
    {
    }

    virtual void EncodeExtraGameData(EncodingBuffer &) const = 0;
};

/// The public interface of a game manager game, joined or hosted: lobby and game refs, network type and
/// flags, the players, sending to all players or the host, the connection to the host, VoIP and leaving.
class GameManagerGame
{
public:
    virtual ~GameManagerGame();

    virtual int GetLobbyRef() const = 0;

    virtual int GetGameRef() const = 0;

    virtual bool IsLAN() const = 0;

    virtual bool IsPeerToPeer() const = 0;

    virtual GameManagerNetworkType GetNetworkType() const = 0;

    virtual bool IsHostMigrationEnabled() const = 0;

    virtual bool IsRanked() const = 0;

    virtual bool IsJoinInProgressEnabled() const = 0;

    virtual bool IsJoinViaPresenceAvailable() const = 0;

    virtual bool IsSendInviteAvailable() const = 0;

    virtual bool IsGameInProgress() const = 0;

    virtual bool IsMigrating() const = 0;

    virtual GameManagerPlayer *GetHostPlayer() const = 0;

    virtual GameManagerPlayer *GetLocalPlayer() const = 0;

    virtual GameManagerPlayer *GetPlayerByIndex(unsigned int) const = 0;

    virtual GameManagerPlayer *GetPlayerByUser(PlasmaUser *) const = 0;

    virtual GameManagerPlayer *GetPlayerByUser(__int64) const = 0;

    virtual GameManagerPlayer *GetPlayerByName(const char *) const = 0;

    virtual GameManagerPlayer *GetPlayerByRef(int) const = 0;

    virtual GameManagerPlayer *GetPlayerBySlotId(int) const = 0;

    virtual unsigned int GetPlayerTypeCount(GamePlayerType) const = 0;

    virtual unsigned int GetPlayerTypeCapacity(GamePlayerType) const = 0;

    virtual unsigned int GetPlayerCount() const = 0;

    virtual unsigned int GetMaxPlayerCount() const = 0;

    virtual bool IsHosting() const = 0;

    virtual void *GetXb360SessionHandle() const = 0;

    virtual int Broadcast(const EncodingBuffer &, bool, bool) = 0;

    virtual int Broadcast(const void *, unsigned int, bool, bool) = 0;

    virtual int SendToHost(const EncodingBuffer &, bool, bool) = 0;

    virtual int SendToHost(const void *, unsigned int, bool, bool) = 0;

    virtual const GameManagerConnectionInfo *GetConnectionInfo() const = 0;

    virtual GameManagerVoipType GetVoipType() const = 0;

    virtual bool IsLocalVoipHWAvailable() const = 0;

    virtual void SetSendingVoiceEnabled(bool) = 0;

    virtual bool IsSendingVoiceEnabled() const = 0;

    virtual void LeaveGame() = 0;

    virtual const char *GetGameBrowserGameName() const = 0;
};

/// The public interface of the custom join queue of a hosted game: the queued players in queue order, their
/// sort order, and Dequeue to let the first one in.
class GameManagerQueuedPlayerList
{
    typedef bool (*SortCompareFn)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *);

public:
    // 0x833361F0
    virtual ~GameManagerQueuedPlayerList()
    {
    }

    virtual unsigned int GetPlayerCount() const = 0;

    virtual GameManagerQueuedPlayer *GetPlayerByRef(int) const = 0;

    virtual GameManagerQueuedPlayer *GetPlayerAtIndex(unsigned int) const = 0;

    virtual void SetDefaultSortCompareFunction(bool (*)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *)) = 0;

    virtual void Sort(bool (*)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *)) = 0;

    virtual void Dequeue() = 0;
};

/// Statistics of a game manager connection: ping, latency, byte and packet counts, addresses.
class GameManagerConnectionInfo
{
public:
    virtual ~GameManagerConnectionInfo();

    virtual unsigned int GetPing() const = 0;

    virtual unsigned int GetAvgLatency() const = 0;

    virtual unsigned int GetBytesReceived() const = 0;

    virtual unsigned int GetBytesSent() const = 0;

    virtual unsigned int GetBytesPerSecond() const = 0;

    virtual unsigned int GetNumPacketsSent() const = 0;

    virtual unsigned int GetNumPacketsReceived() const = 0;

    virtual unsigned int GetNumPacketsLost() const = 0;

    virtual const InternetAddress *GetRemoteAddress() const = 0;

    virtual const InternetAddress *GetLocalAddress() const = 0;
};

/// A game hosted or joined through the game manager: players and capacities, game browser
/// attributes, join settings, VoIP and the game lifecycle (start, end, destroy, leave).
class GameManagerHostedGame
{
public:
    virtual ~GameManagerHostedGame();

    virtual int GetLobbyRef() const = 0;

    virtual int GetGameRef() const = 0;

    virtual bool IsRanked() const = 0;

    virtual void SetRanked(bool) = 0;

    virtual bool IsJoinInProgressEnabled() const = 0;

    virtual void SetJoinInProgressEnabled(bool) = 0;

    virtual bool IsJoinViaPresenceEnabled() const = 0;

    virtual bool IsCustomQueuingEnabled() const = 0;

    virtual void SetJoinViaPresenceEnabled(bool) = 0;

    virtual GameManagerInviteStatus GetInviteStatus() const = 0;

    virtual void SetInviteStatus(GameManagerInviteStatus) = 0;

    virtual bool IsGameInProgress() const = 0;

    virtual GameManagerHostedPlayer *GetHostPlayer() = 0;

    virtual GameManagerHostedPlayer *GetLocalPlayer() = 0;

    virtual unsigned int GetHostedPlayerCount() const = 0;

    virtual unsigned int GetJoiningPlayerCount() const = 0;

    virtual unsigned int GetTotalPlayerCount() const = 0;

    virtual unsigned int GetMaxHostedPlayerCount() const = 0;

    virtual unsigned int GetPlayerTypeCount(GamePlayerType) const = 0;

    virtual unsigned int GetPlayerTypeCapacity(GamePlayerType) const = 0;

    virtual void SetPlayerTypeCapacity(GamePlayerType, unsigned int) = 0;

    virtual GameManagerHostedPlayer *GetHostedPlayerByIndex(unsigned int) const = 0;

    virtual GameManagerHostedPlayer *GetHostedPlayerByRef(int) const = 0;

    virtual void AllowPlayerEntry(int, bool, int) = 0;

    virtual void ReservePlayerSeats(const __int64 *, unsigned int, int) = 0;

    virtual void ClearSeatReservations() = 0;

    virtual int SetGameBrowserAttribute(const char *, const char *) = 0;

    virtual const char *GetGameBrowserAttribute(const char *) const = 0;

    virtual AttributeMap *GetGameBrowserAttributes() = 0;

    virtual int SetGameBrowserDetailedAttribute(const char *, const char *) = 0;

    virtual const char *GetGameBrowserDetailedAttribute(const char *) const = 0;

    virtual AttributeMap *GetGameBrowserDetailedAttributes() = 0;

    virtual void SetJoinMode(GameManagerJoinMode) = 0;

    virtual GameManagerJoinMode GetJoinMode() const = 0;

    virtual void SetJoinFlags(unsigned int) = 0;

    virtual unsigned int GetJoinFlags() const = 0;

    virtual const Guid *GetPersistentId() const = 0;

    virtual const char *GetSecret() const = 0;

    virtual void PublishGameBrowserInfo() = 0;

    virtual void GameResetComplete() = 0;

    virtual void StartGame() = 0;

    virtual void EndGame() = 0;

    virtual void DestroyGame() = 0;

    virtual void LeaveGame(int) = 0;

    virtual void SetGameBrowserGameName(const char *) = 0;

    virtual const char *GetGameBrowserGameName() const = 0;

    virtual void SetDataExtender(GameManagerDataExtender *) = 0;

    virtual GameManagerDataExtender *GetDataExtender() = 0;

    virtual GameVoIPManager *GetVoIPManager() = 0;

    virtual GameManagerQueuedPlayerList *GetQueuedPlayerList() = 0;

    virtual unsigned int GetAvailablePlayerSlotCount() const = 0;
};

/// A game the local player is queued to join: queue position and size.
class GameManagerQueuedGame
{
public:
    virtual ~GameManagerQueuedGame();

    virtual GameBrowserGame *GetGameBrowserGame() const = 0;

    virtual int GetQueuePosition() const = 0;

    virtual int GetQueueSize() const = 0;

    virtual void LeaveGame() = 0;
};

} // namespace Fesl

#endif // FESL_GAMEMANAGER_GAMEMANAGERGAME_H
