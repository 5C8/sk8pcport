// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerQueuedPlayerListImpl: the custom join queue of a hosted game.

#ifndef FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERQUEUEDPLAYERLISTIMPL_H
#define FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERQUEUEDPLAYERLISTIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/gamemanager/gamemanagergame.h"
#include "fesl/gamemanager/gamemanagerlistener.h"
#include "fesl/internal/dispatcher.h"
#include "fesl/internal/heapstore.h"
#include "eastl/vector.h"
#include "eastl/vector_map.h"

namespace Fesl {

class GameManagerHostedGameImpl;
class GameManagerQueuedPlayer;
class GameManagerQueuedPlayerImpl;
class Transaction;

/// The custom join queue of a hosted game (52 bytes): the queued players in queue order, the players taken
/// out of the queue (Kick, Dequeue) until the theater answers, by player ref, and the game and listener
/// dispatcher. Fed by the theater's queued player entry and leave notices; Dequeue lets the first player
/// in, Sort reorders the queue, PublishQueuePositions sends the queue order (player refs) to the theater.
class GameManagerQueuedPlayerListImpl : public GameManagerQueuedPlayerList, public HeapStore
{
public:
    /// The queued players, kept sorted by a compare function (push inserts in order and renumbers the queue
    /// positions).
    class SortedPriorityQueue : public plasma_eastl::vector<GameManagerQueuedPlayerImpl *,plasma_eastl::allocator>
    {
        bool (*mCompareFn)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *);

    public:
        SortedPriorityQueue();

        // 0x833362A8
        void set_compare_function(bool (*compareFn)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *))
        {
            mCompareFn = compareFn;
        }

        // 0x833362D8
        bool (*get_compare_function() const)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *)
        {
            return mCompareFn;
        }

        // 0x83336220
        GameManagerQueuedPlayerImpl *top() const
        {
            return front();
        }

        void push(GameManagerQueuedPlayerImpl *player);

        void pop();

        void resort();

        void remove(unsigned int pos);

        void push_front(GameManagerQueuedPlayerImpl *player);
    };

    typedef plasma_eastl::vector_map<int,GameManagerQueuedPlayerImpl *,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,GameManagerQueuedPlayerImpl *>,plasma_eastl::allocator> > RemovedPlayerList;
private:
    GameManagerQueuedPlayerListImpl::SortedPriorityQueue mQueuedPlayers;
    plasma_eastl::vector_map<int,GameManagerQueuedPlayerImpl *,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,GameManagerQueuedPlayerImpl *>,plasma_eastl::allocator> > mRemovedPlayers;
    GameManagerHostedGameImpl *mGame;
    Dispatcher<GameManagerListener,8> *mDispatcher;

public:
    // 0x833360D0
    virtual unsigned int GetPlayerCount() const
    {
        return mQueuedPlayers.size();
    }

    virtual GameManagerQueuedPlayer *GetPlayerByRef(int ref) const;

    virtual GameManagerQueuedPlayer *GetPlayerAtIndex(unsigned int index) const;

    virtual void SetDefaultSortCompareFunction(bool (*compareFn)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *));

    virtual void Sort(bool (*compareFn)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *));

    virtual void Dequeue();

protected:
    void PublishQueuePositions();

public:
    GameManagerQueuedPlayerListImpl(GameManagerHostedGameImpl *game, Dispatcher<GameManagerListener,8> *dispatcher);

    virtual ~GameManagerQueuedPlayerListImpl();

    void Kick(int ref, int denialReason);

    void HandleQueuedPlayerEntryNotice(Transaction *txn);

    void HandleQueuedPlayerLeaveNotice(Transaction *txn);

private:
    void OnQueueKickResult(Transaction *txn, void *playerRefData);

    void OnDequeuePlayerForEntryResult(Transaction *txn, void *playerRefData);

    void OnUpdateQueueResult(Transaction *, void *);
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERQUEUEDPLAYERLISTIMPL_H
