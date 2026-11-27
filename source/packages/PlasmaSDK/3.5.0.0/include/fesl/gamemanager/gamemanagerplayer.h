// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerPlayer and GameManagerQueuedPlayer: the interfaces of a player in a game
/// manager game and of a player waiting in a game's queue.

#ifndef FESL_GAMEMANAGER_GAMEMANAGERPLAYER_H
#define FESL_GAMEMANAGER_GAMEMANAGERPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/theatertypes.h"
#include "fesl/gamemanager/gamemanagertypes.h"

#include <xtl.h>        // winsockx.h needs the Xbox 360 system headers first.
#include <winsockx.h>

namespace Fesl {

class AttributeMap;
class EncodingBuffer;
class GameManagerConnectionInfo;
class GameManagerHostedPlayer;
class PlasmaUser;

/// A player in a game manager game (implemented by GameManagerPlayerImpl): identity, slot and
/// type, the connection to it (direct or through the host), voice, and the Xbox 360 address.
class GameManagerPlayer
{
public:
    virtual ~GameManagerPlayer();

    virtual GameManagerHostedPlayer *GetHostedPlayer() const = 0;

    virtual PlasmaUser *GetUser() const = 0;

    virtual const char *GetName() const = 0;

    virtual __int64 GetUserId() const = 0;

    virtual int GetPlayerRef() const = 0;

    virtual int GetSlotId() const = 0;

    virtual GamePlayerType GetPlayerType() const = 0;

    virtual __int64 GetPlayGroupReference() const = 0;

    virtual bool IsHost() const = 0;

    virtual bool IsLocalPlayer() const = 0;

    virtual int SendTo(const EncodingBuffer &, bool, bool) = 0;

    virtual int SendTo(const void *, unsigned int, bool, bool) = 0;

    virtual bool HasDirectConnection() const = 0;

    virtual const GameManagerConnectionInfo *GetConnectionInfo() const = 0;

    virtual void Mute(bool) = 0;

    virtual void EnableVoiceSending(bool) = 0;

    virtual bool IsVoiceSendingEnabled() const = 0;

    virtual GameManagerSpeakerStatus GetSpeakingStatus() const = 0;

    virtual void Xb360WriteTrueSkillStat(int, int) = 0;

    virtual const XNADDR *GetXb360XnAddr() const = 0;
};

/// A player waiting in a game's join queue (implemented by GameManagerQueuedPlayerImpl): its
/// position and time in the queue; the host can kick it.
class GameManagerQueuedPlayer
{
public:
    // 0x833360A0
    virtual ~GameManagerQueuedPlayer()
    {
    }

    virtual int GetPlayerRef() const = 0;

    virtual __int64 GetUserId() const = 0;

    virtual const char *GetName() const = 0;

    virtual PlasmaUser *GetUser() const = 0;

    virtual unsigned int GetPosition() const = 0;

    virtual unsigned int GetTimeInQueueInMS() const = 0;

    virtual __int64 GetPlayGroupReference() const = 0;

    virtual void Kick(int) = 0;
};

/// A player of a hosted game: attributes, host migration order, kick, host transfer.
class GameManagerHostedPlayer
{
public:
    virtual ~GameManagerHostedPlayer();

    virtual GameManagerPlayer *GetPlayer() const = 0;

    virtual int SetAttribute(const char *, const char *) = 0;

    virtual const char *GetAttribute(const char *) const = 0;

    virtual AttributeMap *GetAttributes() = 0;

    virtual void SetHostMigrationOrder(int) = 0;

    virtual int GetHostMigrationOrder() const = 0;

    virtual void Kick(int) = 0;

    virtual void TransferHost() = 0;
};

} // namespace Fesl

#endif // FESL_GAMEMANAGER_GAMEMANAGERPLAYER_H
