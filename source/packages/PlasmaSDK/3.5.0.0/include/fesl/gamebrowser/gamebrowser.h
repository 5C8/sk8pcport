// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameBrowser: interface of the Fesl game browser (lobbies, game lookups, ping sites, Play Now).

#ifndef FESL_GAMEBROWSER_GAMEBROWSER_H
#define FESL_GAMEBROWSER_GAMEBROWSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/manager.h"
#include "fesl/gamemanager/gamemanagertypes.h"

/// The lobby reference of LAN games (the LAN theater interceptor's lobby; no Theater lobby has it).
#define GAMEBROWSER_LAN_LOBBY_ID (-2)

namespace Fesl {

class AttributeMap;
class GameBrowserGame;
class GameBrowserGameList;
class GameBrowserListener;
class GameBrowserLobby;
class GameBrowserPingSite;
class PlayNowOptions;
class ServiceHubImpl;

/// Interface of the game browser manager (implemented by GameBrowserImpl, made by CreateGameBrowser): its listeners,
/// the lobby list and the active player counts, game lookups (by lobby and game reference, name, user id or XUID),
/// the ping sites and their latencies, the firewall type of this host, and Play Now (automatic matchmaking).
class GameBrowser : public Manager
{
public:
    virtual ~GameBrowser();

    virtual void AddListener(GameBrowserListener *gbl) = 0;

    virtual void RemoveListener(GameBrowserListener *gbl) = 0;

    virtual int GetLastInternalError() const = 0;

    virtual void DropLobbyList() = 0;

    virtual void UpdateTotalActivePlayerCount() = 0;

    virtual int GetTotalActivePlayerCount() const = 0;

    virtual void UpdateLobbyList(bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, unsigned int minPlayers, const AttributeMap *attributes, const char *favPlayers, const char *favGames, __int64 *favPlayerUIDs, unsigned int favPlayerCount, const char **favPersistentIDs, unsigned int favGameCount) = 0;

    virtual int GetLobbyCount() const = 0;

    virtual GameBrowserLobby *GetLobbyByIndex(int index) const = 0;

    virtual GameBrowserLobby *GetLobbyByRef(int lr) const = 0;

    virtual void LookupGame(int lr, int gr) = 0;

    virtual void LookupGame(const char *name) = 0;

    virtual void LookupGame(__int64 id) = 0;

    virtual void LookupGame(const unsigned __int64 &xuid) = 0;

    virtual void DropLookedUpGames() = 0;

    virtual GameBrowserGame *GetGameByRef(int lr, int gr) const = 0;

    virtual void RefreshPingSiteLatencies() = 0;

    virtual unsigned int GetPingSiteCount() const = 0;

    virtual GameBrowserPingSite *GetPingSiteByIndex(unsigned int index) const = 0;

    virtual GameBrowserFirewallType GetFirewallType() const = 0;

    virtual void StartPlayNow(PlayNowOptions *options) = 0;

    virtual void CancelPlayNow() = 0;

    virtual GameBrowserGameList *GetPlayNowResultList() = 0;

    virtual void DropPlayNowResultList() = 0;
};

/// A site the game browser pings to measure latency (implemented by GameBrowserPingSiteImpl, read with
/// GameBrowser::GetPingSiteByIndex): its name, type, address and the latency measured to it.
class GameBrowserPingSite
{
public:
    virtual ~GameBrowserPingSite();

    virtual const char *GetName() const = 0;

    virtual GameBrowserPingSiteType GetType() const = 0;

    virtual const char *GetAddressString() const = 0;

    virtual int GetLatency() const = 0;

    virtual void SetLatency(int) = 0;
};

Manager *CreateGameBrowser(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_GAMEBROWSER_GAMEBROWSER_H
