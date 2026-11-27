// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameBrowserLobby: interface of a lobby of the game browser.

#ifndef FESL_GAMEBROWSER_GAMEBROWSERLOBBY_H
#define FESL_GAMEBROWSER_GAMEBROWSERLOBBY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class AttributeMap;
class GameBrowserGameList;

/// Interface of one lobby of the game browser (implemented by GameBrowserLobbyImpl): its name, whether it is the
/// internet lobby, its reference, the counts of games and players (filtered, favorite, server, active), and its game
/// list, which UpdateGameList refreshes with filters (favorites only, not full, not private, not closed, minimum
/// players, attributes), the favorite players and games and a window of games (maxGames from startingGameId).
class GameBrowserLobby
{
public:
    virtual ~GameBrowserLobby();

    virtual const char *GetName() const = 0;

    virtual bool IsInternetLobby() const = 0;

    virtual int GetLobbyRef() const = 0;

    virtual int GetFilteredGameCount() const = 0;

    virtual int GetFavoriteGameCount() const = 0;

    virtual int GetFavoritePlayerCount() const = 0;

    virtual int GetMaxNumberOfGames() const = 0;

    virtual int GetServerGameCount() const = 0;

    virtual void UpdateActivePlayerCount() = 0;

    virtual int GetActivePlayerCount() const = 0;

    virtual void DropGameList() = 0;

    virtual void UpdateGameList(bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, int minPlayers, const AttributeMap *attributes, const char *favPlayers, const char *favGames, __int64 *favPlayerUIDs, unsigned int favPlayerCount, const char **favPersistentIDs, unsigned int favGameCount, int maxGames, int startingGameId) = 0;

    virtual GameBrowserGameList *GetGameList() = 0;
};

} // namespace Fesl

#endif // FESL_GAMEBROWSER_GAMEBROWSERLOBBY_H
