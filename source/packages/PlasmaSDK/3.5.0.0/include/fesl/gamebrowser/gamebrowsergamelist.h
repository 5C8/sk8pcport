// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameBrowserGameList: interface of a list of games of the game browser, and GameSortField.

#ifndef FESL_GAMEBROWSER_GAMEBROWSERGAMELIST_H
#define FESL_GAMEBROWSER_GAMEBROWSERGAMELIST_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class GameBrowserGame;
class GameSortField;

/// Interface of a list of games (implemented by GameBrowserGameListImpl: a lobby's game list or the Play Now
/// results): the games by index or game reference, sorted by sort keys or by a compare function.
class GameBrowserGameList
{
public:
    virtual ~GameBrowserGameList();

    virtual int GetGameCount() const = 0;

    virtual GameBrowserGame *GetGameByIndex(int index) const = 0;

    virtual GameBrowserGame *GetGameByRef(int gr) const = 0;

    virtual void SortGameList(int (*compare)(GameBrowserGame *, GameBrowserGame *)) = 0;

    virtual void SortGameList(int numFields, const GameSortField *fields) = 0;
};

/// One key of a game list sort (GameBrowserGameList::SortGameList): what to sort by (name, favorite, capacity,
/// player count, free observer slots, ping, an attribute or a detailed attribute), ascending or descending.
class GameSortField
{
public:
    enum Type
    {
        SORT_NAME = 0,
        SORT_FAVORITE = 1,
        SORT_PARTICIPANT_CAPACITY = 2,
        SORT_PARTICIPANT_COUNT = 3,
        SORT_AVAILABLE_OBSERVER_SLOTS = 4,
        SORT_PING = 5,
        SORT_ATTRIBUTE = 6,
        SORT_DETAILED_ATTRIBUTE = 7,
    };

private:
    GameSortField::Type mType;
    bool mSortAscending;
    const char *mAttrName;

public:
    GameSortField();

    GameSortField(GameSortField::Type type, bool sortAscending, const char *attrName);

    void SetType(GameSortField::Type type);

    GameSortField::Type GetType() const;

    void SetAscendingSort(bool sortAscending);

    // 0x832C9B98
    bool IsAscendingSort() const
    {
        return mSortAscending;
    }

    void SetAttributeNamePtr(const char *attrName);

    // 0x832C9BC8
    const char *GetAttributeNamePtr() const
    {
        return mAttrName;
    }
};

// 0x832C9B68
inline GameSortField::Type GameSortField::GetType() const
{
    return mType;
}

} // namespace Fesl

#endif // FESL_GAMEBROWSER_GAMEBROWSERGAMELIST_H
