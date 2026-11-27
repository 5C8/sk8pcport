// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameManagerListener: callbacks of the game manager.

#ifndef FESL_GAMEMANAGER_GAMEMANAGERLISTENER_H
#define FESL_GAMEMANAGER_GAMEMANAGERLISTENER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/gamemanager/gamemanagertypes.h"

namespace Fesl {

class AttributeMap;
class DecodingBuffer;
class GameManagerGame;
class GameManagerHostedGame;
class GameManagerPlayer;
class GameManagerQueuedGame;
class GameManagerQueuedPlayer;

/// Callbacks of the game manager (registered with GameManager::AddListener, dispatched to up to 8 listeners):
/// results of joining, queueing for, creating and leaving a game, players joining and leaving, game packets, game
/// start/end/reset/reclaim, host migration, seat reservations, speaking status, and the queued players of a hosted
/// game (entry, exit, kick and dequeue results, available slot count).
class GameManagerListener
{
public:
    // 0x82CBDD48
    virtual ~GameManagerListener()
    {
    }

    virtual void OnGameJoined(GameManagerGame *game, int err, int denialReason, const DecodingBuffer *buf) = 0;

    virtual void OnGameQueued(GameManagerQueuedGame *game) = 0;

    virtual void OnQueuePositionUpdated(GameManagerQueuedGame *game) = 0;

    virtual void OnLeaveQueuedGameComplete(GameManagerQueuedGame *game) = 0;

    virtual void OnQueuedGameDestroyed(GameManagerQueuedGame *game) = 0;

    virtual void OnPlayerJoin(GameManagerPlayer *player) = 0;

    virtual void OnPlayerLeave(GameManagerPlayer *player, int reason) = 0;

    virtual void OnReceive(int from, const char *data, unsigned int dataSize, bool unsafe) = 0;

    virtual void OnLeaveGameComplete() = 0;

    virtual void OnGameDisconnected(int reason) = 0;

    virtual void OnGameInterrupted() = 0;

    virtual void OnGameCreated(GameManagerHostedGame *game, int err) = 0;

    virtual void OnGameDestroyed() = 0;

    virtual void OnGameStart(int err) = 0;

    virtual void OnGameEnd() = 0;

    virtual void OnPlayerRequestedEntry(const char *name, __int64 id, int ref, const AttributeMap *requestAttribs, const __int64 *group, unsigned int groupSize, __int64 playGroupRef) = 0;

    virtual void OnHostMigrationStart(int errCode) = 0;

    virtual void OnHostMigrationFinish() = 0;

    virtual void OnReserveSeatsComplete(int err) = 0;

    virtual void OnClearReservationsComplete(int err) = 0;

    virtual void OnGameReset(const AttributeMap *attributes, const __int64 *reservations, unsigned int reservationCount, const char *resetTicket, int maxPlayers) = 0;

    virtual void OnGameReclaim() = 0;

    virtual void OnSpeakingStatusChanged(GameManagerPlayer *player, GameManagerSpeakerStatus status) = 0;

    virtual void OnQueuedPlayerEntry(const GameManagerQueuedPlayer *player, const AttributeMap *requestAttributes, __int64 *usersInGroup, unsigned int numPlayersInGroup, __int64 playGroupRef) = 0;

    virtual void OnQueuedPlayerExit(const GameManagerQueuedPlayer *player) = 0;

    virtual void OnAvailableSlotCountUpdate(int numAvailableSlots) = 0;

    virtual void OnQueuedKickResult(const GameManagerQueuedPlayer *player, int err) = 0;

    virtual void OnDequeueResult(const GameManagerQueuedPlayer *player, int err) = 0;
};

} // namespace Fesl

#endif // FESL_GAMEMANAGER_GAMEMANAGERLISTENER_H
