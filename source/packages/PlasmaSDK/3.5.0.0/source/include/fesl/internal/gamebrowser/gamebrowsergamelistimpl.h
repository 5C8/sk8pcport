// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameBrowserGameListImpl: the implementation of a game browser game list.

#ifndef FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERGAMELISTIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERGAMELISTIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "gamebrowsergameimpl.h"
#include "fesl/gamebrowser/gamebrowsergamelist.h"

namespace Fesl {

class GameBrowserGame;

/// A list of games (a lobby's game list or the Play Now results): a fixed-capacity heap linked list
/// of GameBrowserGameImpl (Allocate), sorted with a compare function or by sort keys, which
/// DefaultGameCompare reads from the static msNumSortFields/msSortFields during the sort.
class GameBrowserGameListImpl : public GameBrowserGameList
{
    typedef int (*CompareFunc)(GameBrowserGameImpl *, GameBrowserGameImpl *);
    HeapLinkedList<GameBrowserGameImpl> mGameList;
    static int msNumSortFields;
    static const GameSortField *msSortFields;

public:
    // 0x832C9A30
    virtual int GetGameCount() const
    {
        return mGameList.GetSize();
    }

    // 0x832C9A68
    virtual GameBrowserGame *GetGameByIndex(int index) const
    {
        return GetByIndexInternal(index);
    }

    // 0x832C9AA0
    virtual GameBrowserGame *GetGameByRef(int gr) const
    {
        return GetByRefInternal(gr);
    }

    virtual void SortGameList(int (*compare)(GameBrowserGame *, GameBrowserGame *));

    virtual void SortGameList(int numFields, const GameSortField fields[]);

    GameBrowserGameListImpl();

    virtual ~GameBrowserGameListImpl();

    void Allocate(int numGames);

    void Clear();

    // 0x832C8990
    bool IsFull()
    {
        return mGameList.GetSize() >= mGameList.GetAllocatedSize();
    }

    // 0x832C8A10
    int GetAllocatedCount()
    {
        return mGameList.GetAllocatedSize();
    }

    void AddGame(GameBrowserGameImpl *game);

    // 0x832C8A48
    GameBrowserGameImpl *GetByIndexInternal(int index) const
    {
        return mGameList.Get(index);
    }

    GameBrowserGameImpl *GetByRefInternal(int gr) const;

private:
    static int DefaultGameCompare(GameBrowserGameImpl *first, GameBrowserGameImpl *second);
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERGAMELISTIMPL_H
