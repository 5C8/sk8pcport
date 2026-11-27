// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameBrowserGameListImpl: a game browser game list and its sorts.

#include "fesl/internal/gamebrowser/gamebrowsergamelistimpl.h"

#include <string.h>

namespace Fesl {

int GameBrowserGameListImpl::msNumSortFields;
const GameSortField *GameBrowserGameListImpl::msSortFields = NULL;

/**
  \brief Destroys the game list interface.
*/
// 0x832B9420
GameBrowserGameList::~GameBrowserGameList()
{
}

/**
  \brief Creates an empty game list (no capacity until Allocate).
*/
// 0x832B9450
GameBrowserGameListImpl::GameBrowserGameListImpl()
{
    Clear();
}

/**
  \brief Releases the games and frees the list.
*/
// 0x832B94A8
GameBrowserGameListImpl::~GameBrowserGameListImpl()
{
    Clear();
}

/**
  \brief Releases the current games and makes room for numGames games.
  \param numGames  The capacity of the list.
*/
// 0x832B94F8
void GameBrowserGameListImpl::Allocate(int numGames)
{
    Clear();
    // Grows by 1; the items hold references to the games.
    mGameList.Alloc(numGames, 1, true, false);
}

/**
  \brief Releases the reference the list holds on each game and frees the list.
*/
// 0x832B9540
void GameBrowserGameListImpl::Clear()
{
    void *pos = mGameList.GetHeadPos();

    while (pos != NULL)
    {
        GameBrowserGameImpl *game = mGameList.GetNext(pos);
        game->RemoveRef();
    }

    mGameList.Dealloc();
}

/**
  \brief Appends a game to the list, which holds a reference to it.
  \param game  The game to add.
*/
// 0x832B95D0
void GameBrowserGameListImpl::AddGame(GameBrowserGameImpl *game)
{
    mGameList.PushTail(game);
    game->AddRef();
}

/**
  \brief Looks up a game of the list by its game reference.
  \param gr      The game reference.
  \return        The game, or NULL when the list has no game with that reference.
*/
// 0x832B9610
GameBrowserGameImpl *GameBrowserGameListImpl::GetByRefInternal(int gr) const
{
    return mGameList.GetByKey(gr, &GameBrowserGameImpl::GetGameRef);
}

/**
  \brief Sorts the games with a compare function; does nothing when compare is NULL.
  \param compare  Returns <0, 0 or >0 as its first game orders before, with or after the second.
*/
// 0x832B9658
void GameBrowserGameListImpl::SortGameList(int (*compare)(GameBrowserGame *, GameBrowserGame *))
{
    if (compare != NULL)
    {
        mGameList.Sort((CompareFunc)compare);
    }
}

/**
  \brief Sorts the games by sort keys (DefaultGameCompare); does nothing without keys.
  \param numFields  The number of sort keys.
  \param fields     The sort keys, most significant first.
*/
// 0x832B9698
void GameBrowserGameListImpl::SortGameList(int numFields, const GameSortField fields[])
{
    if (numFields > 0 && fields != NULL)
    {
        // The sort's compare function is a plain function: it reads the keys from these statics.
        msNumSortFields = numFields;
        msSortFields = fields;
        mGameList.Sort(DefaultGameCompare);
    }
}

/**
  \brief Compares two games by the sort keys msSortFields: the first key on which they differ
         decides; strings compare only when both games have them (strcmp).
  \param first   The first game.
  \param second  The second game.
  \return        1 when first orders after second, -1 when before (the opposite for a descending
                 key), else the last string comparison (0 when no key tells them apart).
*/
// 0x832B9710
int GameBrowserGameListImpl::DefaultGameCompare(GameBrowserGameImpl *first, GameBrowserGameImpl *second)
{
    int lastResult = 0;

    for (int i = 0; i < msNumSortFields; i++)
    {
        const GameSortField *field = &msSortFields[i];
        const char *firstStr = NULL;
        const char *secondStr = NULL;
        int firstNum = 0;
        int secondNum = 0;
        bool firstBool = false;
        bool secondBool = false;
        lastResult = 0;

        // Fetch the values the key compares.
        switch (field->GetType())
        {
            case GameSortField::SORT_NAME:
                firstStr = first->GetName();
                secondStr = second->GetName();
                break;

            case GameSortField::SORT_ATTRIBUTE:
                if (field->GetAttributeNamePtr() != NULL)
                {
                    firstStr = first->GetAttribute(field->GetAttributeNamePtr());
                    secondStr = second->GetAttribute(field->GetAttributeNamePtr());
                }
                break;

            case GameSortField::SORT_DETAILED_ATTRIBUTE:
                if (field->GetAttributeNamePtr() != NULL)
                {
                    firstStr = first->GetDetailedAttribute(field->GetAttributeNamePtr());
                    secondStr = second->GetDetailedAttribute(field->GetAttributeNamePtr());
                }
                break;

            case GameSortField::SORT_FAVORITE:
                firstBool = first->IsFavorite();
                secondBool = second->IsFavorite();
                break;

            case GameSortField::SORT_PARTICIPANT_CAPACITY:
                firstNum = first->GetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT);
                secondNum = second->GetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT);
                break;

            case GameSortField::SORT_PARTICIPANT_COUNT:
                firstNum = first->GetPlayerTypeCount(GAME_PLAYER_TYPE_PARTICIPANT);
                secondNum = second->GetPlayerTypeCount(GAME_PLAYER_TYPE_PARTICIPANT);
                break;

            case GameSortField::SORT_AVAILABLE_OBSERVER_SLOTS:
                firstNum = first->GetPlayerTypeCapacity(GAME_PLAYER_TYPE_OBSERVER) - first->GetPlayerTypeCount(GAME_PLAYER_TYPE_OBSERVER);
                secondNum = second->GetPlayerTypeCapacity(GAME_PLAYER_TYPE_OBSERVER) - second->GetPlayerTypeCount(GAME_PLAYER_TYPE_OBSERVER);
                break;

            case GameSortField::SORT_PING:
                firstNum = first->GetPing();
                secondNum = second->GetPing();
                break;
        }

        // Compare them; equal values fall through to the next key.
        switch (field->GetType())
        {
            case GameSortField::SORT_NAME:
            case GameSortField::SORT_ATTRIBUTE:
            case GameSortField::SORT_DETAILED_ATTRIBUTE:
                if (firstStr != NULL && secondStr != NULL)
                {
                    lastResult = strcmp(firstStr, secondStr);
                    if (lastResult > 0)
                    {
                        return field->IsAscendingSort() ? 1 : -1;
                    }
                    else if (lastResult < 0)
                    {
                        return field->IsAscendingSort() ? -1 : 1;
                    }
                }
                break;

            case GameSortField::SORT_FAVORITE:
                // A favorite orders after a non-favorite in an ascending sort.
                if (firstBool && !secondBool)
                {
                    return field->IsAscendingSort() ? 1 : -1;
                }
                else if (!firstBool && secondBool)
                {
                    return field->IsAscendingSort() ? -1 : 1;
                }
                break;

            case GameSortField::SORT_PARTICIPANT_CAPACITY:
            case GameSortField::SORT_PARTICIPANT_COUNT:
            case GameSortField::SORT_AVAILABLE_OBSERVER_SLOTS:
            case GameSortField::SORT_PING:
                if (firstNum < secondNum)
                {
                    return field->IsAscendingSort() ? -1 : 1;
                }
                else if (firstNum > secondNum)
                {
                    return field->IsAscendingSort() ? 1 : -1;
                }
                break;
        }
    }

    return lastResult;
}

} // namespace Fesl
