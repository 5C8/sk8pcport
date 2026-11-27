// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Types the Theater service shares with the game browser and game manager (player type, join mode, abuse
/// kinds, game type) and TheaterCreateGameParams, the base of the game manager's create-game parameters.

#ifndef FESL_THEATERTYPES_H
#define FESL_THEATERTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/feslgeneral.h"
#include "fesl/gamemanager/gamemanagertypes.h"

#include <xtl.h>        // XNKID (winsockx.h, through the Xbox 360 system headers).

namespace Fesl {

class AttributeMap;

/// Kinds of player in a Theater game (participant, observer).
enum GamePlayerType
{
    GAME_PLAYER_TYPE_PARTICIPANT = 0,
    GAME_PLAYER_TYPE_OBSERVER = 1,
    GAME_PLAYER_TYPE_COUNT = 2,
};

/// Kinds of abuse a Theater abuse report names.
enum TheaterAbuseType
{
    THEATER_ABUSE_NULL = 0,
    THEATER_ABUSE_LANGUAGE = 1,
    THEATER_ABUSE_HARASSMENT = 2,
    THEATER_ABUSE_CHEATING = 3,
    THEATER_ABUSE_ILLEGAL = 4,
    THEATER_ABUSE_GENERAL = 5,
    THEATER_ABUSE_OTHER = 6,
};

/// Whether a Theater game is open to join, waiting, or closed.
enum TheaterJoinMode
{
    THEATER_JOIN_OPEN = 0,
    THEATER_JOIN_WAIT = 1,
    THEATER_JOIN_CLOSED = 2,
    THEATER_JOIN_COUNT = 3,
};

/// Kinds of Theater game (game, play group).
enum TheaterGameType
{
    THEATER_GAME_TYPE_GAME = 0,
    THEATER_GAME_TYPE_PLAYGROUP = 1,
    THEATER_GAME_TYPE_COUNT = 2,
};

/// Parameters of a Theater create-game request: protocol version, lobby, name, type, port, password
/// flag, reserved player ids, secret and service ids, XLSP server, join mode, host migration and
/// queue settings.
class TheaterCreateGameParams
{
    char mVersion[128];
    int mLobbyRef;
    unsigned int mQueueLength;
    bool mReserveHost;
    char mGameName[128];
    TheaterGameType mGameType;
    int mPort;
    bool mPasswordUsed;
    AttributeMap *mAttributeMap;
    __int64 *mReserveIds;
    unsigned int mReserveIdsSize;
    int mReserveTimeout;
    Guid mPersistentId;
    char mSecret[128];
    int mSgPort;
    char mServiceId[32];
    int mXLSPPort;
    char mXLSPName[64];
    char mResetTicket[128];
    TheaterJoinMode mJoinMode;
    XNKID mXb360SessionId;
    bool mHostMigrationEnabled;
    GameManagerHostMigrationOrder mHostMigrationOrder;
    unsigned int mPlayerTypeCapacity[2];
    bool mEnableCustomQueuing;

public:
    TheaterCreateGameParams();

    virtual ~TheaterCreateGameParams();

    TheaterCreateGameParams &operator=(const TheaterCreateGameParams &other);

    const char *GetGameProtocolVersion() const;

    void SetGameProtocolVersion(const char *version);

    int GetLobbyRef() const;

    void SetLobbyRef(int lobbyRef);

    bool GetReserveHostStatus() const;

    void SetReserveHostStatus(bool reserveHost);

    const char *GetGameName() const;

    void SetGameName(const char *gameName);

    TheaterGameType GetGameType() const;

    void SetGameType(TheaterGameType);

    int GetPort() const;

    void SetPort(int port);

    unsigned int GetPlayerTypeCapacity(GamePlayerType) const;

    void SetPlayerTypeCapacity(GamePlayerType, unsigned int);

    unsigned int GetMaxPlayers() const;

    bool Validate() const;

    bool GetPasswordUsed() const;

    void SetPasswordUsed(bool passwordUsed);

    const AttributeMap *GetAttributes() const;

    AttributeMap *GetAttributes();

    const __int64 *GetReserveIds() const;

    unsigned int GetReserveCount() const;

    void SetReserveIds(const __int64 *const reserveIDs, unsigned int reserveCount);

    int GetReserveTimeout() const;

    void SetReserveTimeout(int reserveTimeout);

    const Guid *GetPersistentId() const;

    void SetPersistentId(const Guid &persistentId);

    const char *GetSecret() const;

    void SetSecret(const char *secret);

    int GetSgPort() const;

    void SetSgPort(int sgPort);

    const char *GetServiceId() const;

    void SetServiceId(const char *serviceId);

    int GetXLSPPort() const;

    void SetXLSPPort(int port);

    const char *GetXLSPName() const;

    void SetXLSPName(const char *xlspName);

    const char *GetResetTicket() const;

    void SetResetTicket(const char *resetTicket);

    TheaterJoinMode GetTheaterJoinMode() const;

    void SetTheaterJoinMode(TheaterJoinMode);

    bool IsHostMigrationEnabled() const;

    void SetHostMigrationEnabled(bool enabled);

    GameManagerHostMigrationOrder GetHostMigrationOrder() const;

    void SetHostMigrationOrder(GameManagerHostMigrationOrder);

    const XNKID *GetXb360SessionId() const;

    void SetXb360SessionId(const XNKID *id);

    unsigned int GetQueueLength() const;

    void SetQueueLength(unsigned int length);

    bool IsCustomQueuingEnabled() const;

    void SetCustomQueuing(bool enable);
};

} // namespace Fesl

#endif // FESL_THEATERTYPES_H
