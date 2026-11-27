// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameBrowserLobbyImpl: the implementation of a game browser lobby.

#ifndef FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERLOBBYIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERLOBBYIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "gamebrowsergamelistimpl.h"
#include "fesl/gamebrowser/gamebrowserlobby.h"

namespace Fesl {

class AttributeMap;
class GameBrowserGameImpl;
class GameBrowserGameList;
class GameBrowserImpl;
class TheaterGetActivePlayerCountInLobbyResult;
class TheaterGetGameListResult;
class TheaterLobbyDataResult;

/// A theater lobby as the game browser lists it: its name, locale and game counts (from the lobby
/// list), its active player count, and its game list, filled from the theater's game list results.
class GameBrowserLobbyImpl : public GameBrowserLobby
{
    GameBrowserImpl *mGameBrowser;
    int mLobbyRef;
    HeapString mName;
    HeapString mLocale;
    GameBrowserGameListImpl mGameList;
    int mGameUpdateTid;
    int mFilteredGameCount;
    int mFavoriteGameCount;
    int mFavoritePlayerCount;
    int mMaxNumberOfGames;
    int mServerGameCount;
    int mActivePlayerCount;

public:
    virtual ~GameBrowserLobbyImpl();

    virtual const char *GetName() const;

    virtual bool IsInternetLobby() const;

    virtual int GetLobbyRef() const;

    virtual int GetFilteredGameCount() const;

    virtual int GetFavoriteGameCount() const;

    virtual int GetFavoritePlayerCount() const;

    virtual int GetMaxNumberOfGames() const;

    virtual int GetServerGameCount() const;

    virtual void UpdateActivePlayerCount();

    virtual int GetActivePlayerCount() const;

    virtual void DropGameList();

    virtual void UpdateGameList(bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, int minPlayers, const AttributeMap *attributes, const char *favPlayers, const char *favGames, __int64 favPlayerUIDs[], unsigned int favPlayerCount, const char *favPersistentIDs[], unsigned int favGameCount, int maxGames, int startingGameId);

    // 0x832C9BF8
    virtual GameBrowserGameList *GetGameList()
    {
        return &mGameList;
    }

    GameBrowserLobbyImpl();

    void SetData(TheaterLobbyDataResult *ldr, GameBrowserImpl *gb);

    void SetGameList(TheaterGetGameListResult *gglr, int tid);

    void SetActivePlayerCount(TheaterGetActivePlayerCountInLobbyResult *res);

    bool AddGame(GameBrowserGameImpl *game);

    // 0x832CD0E0
    int GetOrdering()
    {
        return mLobbyRef;
    }

    virtual const char *GetLocale() const;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERLOBBYIMPL_H
