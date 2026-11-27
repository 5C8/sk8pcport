// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameBrowserLobbyImpl: a lobby of the game browser, its game counts and its game list.

#include "fesl/internal/gamebrowser/gamebrowserimpl.h"
#include "fesl/internal/gamebrowser/gamebrowserlobbyimpl.h"

namespace Fesl {

/**
  \brief Creates an empty lobby that belongs to no game browser yet.
*/
// 0x832B9C90
GameBrowserLobbyImpl::GameBrowserLobbyImpl()
{
    mGameBrowser = NULL;
    mFilteredGameCount = 0;
    mFavoriteGameCount = 0;
    mFavoritePlayerCount = 0;
    mMaxNumberOfGames = 0;
    mServerGameCount = 0;
    mActivePlayerCount = 0;
}

/**
  \brief Destroys the lobby and its game list.
*/
// 0x832B9D50
GameBrowserLobbyImpl::~GameBrowserLobbyImpl()
{
    mGameBrowser = NULL;
}

/**
  \brief Takes the lobby's description from a Theater lobby list entry.
  \param ldr  The lobby data the Theater server sent.
  \param gb   The game browser the lobby belongs to.
*/
// 0x832B9DB8
void GameBrowserLobbyImpl::SetData(TheaterLobbyDataResult *ldr, GameBrowserImpl *gb)
{
    mGameBrowser = gb;
    mName.Set(ldr->GetName());
    mLocale.Set(ldr->GetLocale());
    mLobbyRef = ldr->GetLobbyId();
    mFilteredGameCount = ldr->GetGamesPassed();
    mFavoriteGameCount = ldr->GetFavoriteGames();
    mFavoritePlayerCount = ldr->GetFavoritePlayers();
    mMaxNumberOfGames = ldr->GetMaxGames();
    mServerGameCount = ldr->GetGameCount();
}

/**
  \brief Takes the lobby's active player count from a Theater answer.
  \param res  The active player count result.
*/
// 0x832B9E80
void GameBrowserLobbyImpl::SetActivePlayerCount(TheaterGetActivePlayerCountInLobbyResult *res)
{
    mActivePlayerCount = res->GetCount();
}

/**
  \brief Starts a new game list of the size a game list answer announces.
  \param gglr  The game list answer.
  \param tid   The transaction id of the game list update; the games that follow carry it.
*/
// 0x832B9EB8
void GameBrowserLobbyImpl::SetGameList(TheaterGetGameListResult *gglr, int tid)
{
    int numGames = gglr->GetGameDataCount();
    mGameList.Allocate(numGames);
    mGameUpdateTid = tid;
}

/**
  \brief Adds a game to the lobby's game list unless the list already has it.
  \param game  The game.
  \return      true when the list is full (every announced game arrived).
*/
// 0x832B9F18
bool GameBrowserLobbyImpl::AddGame(GameBrowserGameImpl *game)
{
    if (mGameList.GetByRefInternal(game->GetGameRef()) == NULL)
        mGameList.AddGame(game);
    return mGameList.IsFull();
}

/**
  \brief Destroys the lobby interface.
*/
// 0x832B9F90
GameBrowserLobby::~GameBrowserLobby()
{
}

// 0x832B9FC0
const char *GameBrowserLobbyImpl::GetName() const
{
    return mName.Get();
}

// 0x832B9FF8
const char *GameBrowserLobbyImpl::GetLocale() const
{
    return mLocale.Get();
}

/**
  \brief Tells whether this is an Internet lobby (every lobby but the LAN one).
*/
// 0x832BA030
bool GameBrowserLobbyImpl::IsInternetLobby() const
{
    return mLobbyRef != GAMEBROWSER_LAN_LOBBY_ID;
}

// 0x832BA078
int GameBrowserLobbyImpl::GetLobbyRef() const
{
    return mLobbyRef;
}

// 0x832BA0A8
int GameBrowserLobbyImpl::GetFilteredGameCount() const
{
    return mFilteredGameCount;
}

// 0x832BA0D8
int GameBrowserLobbyImpl::GetFavoriteGameCount() const
{
    return mFavoriteGameCount;
}

// 0x832BA108
int GameBrowserLobbyImpl::GetFavoritePlayerCount() const
{
    return mFavoritePlayerCount;
}

// 0x832BA138
int GameBrowserLobbyImpl::GetMaxNumberOfGames() const
{
    return mMaxNumberOfGames;
}

// 0x832BA168
int GameBrowserLobbyImpl::GetServerGameCount() const
{
    return mServerGameCount;
}

// 0x832BA198
int GameBrowserLobbyImpl::GetActivePlayerCount() const
{
    return mActivePlayerCount;
}

/**
  \brief Releases the lobby's game list and forgets its update transaction.
*/
// 0x832BA1C8
void GameBrowserLobbyImpl::DropGameList()
{
    mGameList.Clear();
    mGameUpdateTid = 0;
}

/**
  \brief Drops the current game list and asks the game browser for a new one of this lobby.
  \param favoritesOnly     Only favorite games and games of favorite players.
  \param notFull           Leave out full games.
  \param notPrivate        Leave out private games.
  \param notClosed         Leave out closed games.
  \param minPlayers        The minimum number of players in a game.
  \param attributes        Game attributes a game must match, or NULL.
  \param favPlayers        The favorite players' names, or NULL.
  \param favGames          The favorite games' names, or NULL.
  \param favPlayerUIDs     The favorite players' user ids.
  \param favPlayerCount    The number of favPlayerUIDs.
  \param favPersistentIDs  The favorite games' persistent ids.
  \param favGameCount      The number of favPersistentIDs.
  \param maxGames          The maximum number of games to list.
  \param startingGameId    The game to start the list from.
*/
// 0x832BA200
void GameBrowserLobbyImpl::UpdateGameList(bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, int minPlayers, const AttributeMap *attributes, const char *favPlayers, const char *favGames, __int64 favPlayerUIDs[], unsigned int favPlayerCount, const char *favPersistentIDs[], unsigned int favGameCount, int maxGames, int startingGameId)
{
    DropGameList();
    mGameBrowser->UpdateGameList(mLobbyRef, favoritesOnly, notFull, notPrivate, notClosed, minPlayers, attributes,
                                 favPlayers, favGames, favPlayerUIDs, favPlayerCount, favPersistentIDs, favGameCount,
                                 maxGames, startingGameId);
}

/**
  \brief Asks the game browser for the lobby's active player count.
*/
// 0x832BA2C0
void GameBrowserLobbyImpl::UpdateActivePlayerCount()
{
    mGameBrowser->UpdateLobbyActivePlayerCount(mLobbyRef);
}

} // namespace Fesl
