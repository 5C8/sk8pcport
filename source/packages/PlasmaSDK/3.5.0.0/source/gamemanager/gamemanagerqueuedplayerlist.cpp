// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerQueuedPlayerImpl and GameManagerQueuedPlayerListImpl: the custom join queue of a hosted
/// game manager game (the theater's queue notices, kicks and dequeues, the queue order sent back).

#include "eastl/sort.h"
#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/hubsingle.h"
#include "fesl/threads.h"
#include "fesl/transactor.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/communicator/plasmausermanagerimpl.h"
#include "fesl/internal/gamemanager/gamemanagergameimpl.h"
#include "fesl/internal/gamemanager/gamemanagerplayerimpl.h"
#include "fesl/internal/gamemanager/gamemanagerqueuedplayerlistimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/transactorimpl.h"

namespace Fesl {



/// A queued player: the list it waits in, its ids and name (a Plasma user of the game manager), and the
/// time it entered the queue.
// 0x83321098
GameManagerQueuedPlayerImpl::GameManagerQueuedPlayerImpl(GameManagerQueuedPlayerListImpl *list, __int64 uid, int pid, __int64 playGroupId, const char *userName, unsigned int entryTimeInMS)
{
    mListImpl = list;
    mPID = pid;
    mUID = uid;
    mPlayGroupRef = playGroupId;
    mQueueEntryTimeInMS = entryTimeInMS;
    mQueuePosition = 0;

    // The player's user, held while the player is queued.
    mUserImpl = static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->CreateUser(PLASMA_USER_SOURCE_GAME_MANAGER_PLAYER, userName, uid);
}

// 0x83321178
GameManagerQueuedPlayerImpl::~GameManagerQueuedPlayerImpl()
{
    if (mUserImpl != NULL)
    {
        // Give back the user CreateUser handed out.
        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->ReleaseUser(PLASMA_USER_SOURCE_GAME_MANAGER_PLAYER, mUserImpl);
    }
}
// 0x83321208
unsigned int GameManagerQueuedPlayerImpl::GetTimeInQueueInMS() const
{
    return Threads::Instance()->GetCurMillis() - mQueueEntryTimeInMS;
}
/// Kicks the player out of the queue (through its list).
// 0x83321268
void GameManagerQueuedPlayerImpl::Kick(int denialReason)
{
    mListImpl->Kick(GetPlayerRef(), denialReason);
}






/// An empty queue of the given hosted game; listener calls go through its dispatcher.
// 0x833212C8
GameManagerQueuedPlayerListImpl::GameManagerQueuedPlayerListImpl(GameManagerHostedGameImpl *game, Dispatcher<GameManagerListener,8> *dispatcher)
{
    mGame = game;
    mDispatcher = dispatcher;
}
/// Cancels the list's pending theater transactions and deletes every player, queued or waiting to be removed.
// 0x83321348
GameManagerQueuedPlayerListImpl::~GameManagerQueuedPlayerListImpl()
{
    ServiceHubImpl::Instance()->GetTheaterConnTransactorImpl()->CancelByTransactorObject(this);

    // The players still in the queue.
    while (mQueuedPlayers.size() > 0)
    {
        GameManagerQueuedPlayerImpl *player = mQueuedPlayers.top();
        mQueuedPlayers.pop();
        delete player;
    }

    // The players kicked or dequeued whose theater answer never came.
    RemovedPlayerList::iterator itend = mRemovedPlayers.end();

    for (RemovedPlayerList::iterator it = mRemovedPlayers.begin(); it != itend; ++it)
    {
        delete it->second;
    }
}
/// The queued player with the given player ref, or NULL.
// 0x833214E0
GameManagerQueuedPlayer *GameManagerQueuedPlayerListImpl::GetPlayerByRef(int ref) const
{
    SortedPriorityQueue::const_iterator itend = mQueuedPlayers.end();
    for (SortedPriorityQueue::const_iterator it = mQueuedPlayers.begin(); it != itend; ++it)
    {
        if ((*it)->GetPlayerRef() == ref)
            return *it;
    }

    return NULL;
}

// 0x833215A0
GameManagerQueuedPlayer *GameManagerQueuedPlayerListImpl::GetPlayerAtIndex(unsigned int index) const
{
    FESL_VERIFY(index < mQueuedPlayers.size());
    return mQueuedPlayers[index];
}

// 0x83321650
void GameManagerQueuedPlayerListImpl::SetDefaultSortCompareFunction(bool (*compareFn)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *))
{
    mQueuedPlayers.set_compare_function(compareFn);
}
/// Reorders the queue (by compareFn if given; the default stays set) and publishes the new order.
// 0x83321688
void GameManagerQueuedPlayerListImpl::Sort(bool (*compareFn)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *))
{
    bool (*storedfn)(GameManagerQueuedPlayer *, GameManagerQueuedPlayer *) = NULL;

    if (compareFn != NULL)
    {
        storedfn = mQueuedPlayers.get_compare_function();
        mQueuedPlayers.set_compare_function(compareFn);
    }
    mQueuedPlayers.resort();

    // The theater gets the new queue order.
    PublishQueuePositions();

    if (storedfn != NULL)
    {
        mQueuedPlayers.set_compare_function(storedfn);
    }
}
/// Kicks a queued player: the theater is asked (OnQueueKickResult); it waits among the removed players.
// 0x83321720
void GameManagerQueuedPlayerListImpl::Kick(int ref, int denialReason)
{
    // The player is only a GameManagerQueuedPlayer to the list's interface.
    GameManagerQueuedPlayerImpl *player = static_cast<GameManagerQueuedPlayerImpl *>(GetPlayerByRef(ref));
    FESL_ASSERT(player != NULL);

    char buf[128];
    Transaction txn(buf, sizeof(buf));

    TheaterService *ts = ServiceHubImpl::Instance()->GetTheaterService();
    ts->QueueKick(&txn, mGame->GetLobbyRef(), mGame->GetGameRef(), ref, denialReason);

    // The player ref rides along as the callback's user data.
    ts->GetTransactor()->Nonblock(&txn, this, &GameManagerQueuedPlayerListImpl::OnQueueKickResult, (void *)ref, DEFAULT_TIMEOUT);

    // Out of the queue now; deleted when the theater answers.
    mQueuedPlayers.remove(player->GetPosition());
    mRemovedPlayers.insert(RemovedPlayerList::value_type(ref, player));
}
/// The theater's answer to a queue kick (Kick): the listeners hear the result and the kicked player is deleted.
// 0x83321940
void GameManagerQueuedPlayerListImpl::OnQueueKickResult(Transaction *txn, void *playerRefData)
{
    int pref = (int)playerRefData;
    GameManagerQueuedPlayerImpl *player = mRemovedPlayers[pref];
    int err = ERR_OK;

    if (txn->IsInError())
    {
        switch (txn->GetErrorCode())
        {
            case THEATER_ERR_NOT_FOUND:
                err = GAMEMANAGER_ERR_PLAYER_NOT_FOUND;
                break;
            default:
                err = GAMEMANAGER_ERR_SERVER;
                break;
        }
    }
    mDispatcher->Dispatch(&GameManagerListener::OnQueuedKickResult, static_cast<const GameManagerQueuedPlayer *>(player), err);

    // operator[] above added a NULL entry when the ref was unknown; it stays.
    if (player != NULL)
    {
        mRemovedPlayers.erase(pref);
        delete player;
    }

    PublishQueuePositions();
}
/// Lets the first queued player in: the theater is asked (OnDequeuePlayerForEntryResult); empty: an error.
// 0x83321A90
void GameManagerQueuedPlayerListImpl::Dequeue()
{
    FESL_VERIFY(mQueuedPlayers.size() > 0);
    if (mQueuedPlayers.size() > 0)
    {
        // A closed or waiting game takes no one in.
        FESL_ASSERT(mGame->GetJoinMode() != GAMEMANAGER_JOIN_MODE_CLOSED && mGame->GetJoinMode() != GAMEMANAGER_JOIN_MODE_WAIT);

        // The player leaves the queue now; deleted when the theater answers, or put back first in the queue.

        GameManagerQueuedPlayerImpl *player = mQueuedPlayers.top();
        int pref = player->GetPlayerRef();

        char buf[128];
        Transaction txn(buf, sizeof(buf));

        TheaterService *ts = ServiceHubImpl::Instance()->GetTheaterService();
        ts->DequeuePlayerForEntry(&txn, mGame->GetLobbyRef(), mGame->GetGameRef(), pref);

        // The player ref rides along as the callback's user data.
        ts->GetTransactor()->Nonblock(&txn, this, &GameManagerQueuedPlayerListImpl::OnDequeuePlayerForEntryResult, (void *)pref, DEFAULT_TIMEOUT);

        // Out of the queue until the answer comes.
        mQueuedPlayers.pop();
        mRemovedPlayers.insert(RemovedPlayerList::value_type(pref, player));

    }
    else
    {
        // Nobody to dequeue.

        mDispatcher->Dispatch(&GameManagerListener::OnDequeueResult, (const GameManagerQueuedPlayer *)NULL, GAMEMANAGER_ERR_SYSTEM);
    }
}
/// The answer to Dequeue: a player the host cannot take yet goes back to the front, any other is deleted.
// 0x83321D60
void GameManagerQueuedPlayerListImpl::OnDequeuePlayerForEntryResult(Transaction *txn, void *playerRefData)
{
    int pref = (int)playerRefData;
    GameManagerQueuedPlayerImpl *player = mRemovedPlayers[pref];
    int err = ERR_OK;
    bool deletePlayer = true;

    if (txn->IsInError())
    {
        switch (txn->GetErrorCode())
        {
            case THEATER_ERR_NOT_FOUND:
                err = GAMEMANAGER_ERR_PLAYER_NOT_FOUND;
                break;
            // The theater's 'gmfl' and 'gmst' errors (no error.h constants): the host cannot take the player now.
            case 'gmfl':
            case 'gmst':
                err = GAMEMANAGER_ERR_HOST_DEQUEUE_NOT_ALLOWED;

                // The player keeps its place: back to the front of the queue,
                mQueuedPlayers.push_front(player);




                // then in order again.
                mQueuedPlayers.resort();
                deletePlayer = false;

                break;
            default:
                err = GAMEMANAGER_ERR_SERVER;
                break;
        }
    }
    mDispatcher->Dispatch(&GameManagerListener::OnDequeueResult, static_cast<const GameManagerQueuedPlayer *>(player), err);

    // operator[] above added a NULL entry when the ref was unknown; it stays.
    if (player != NULL)
    {
        mRemovedPlayers.erase(pref);
        if (deletePlayer)
        {
            delete player;
        }
    }

    PublishQueuePositions();
}
/// Sends the queue order (the queued players' refs, first to last) to the theater; no answer is waited for.
// 0x83321F28
void GameManagerQueuedPlayerListImpl::PublishQueuePositions()
{
    unsigned int numPlayers = mQueuedPlayers.size();

    if (numPlayers > 0)
    {
        // A temporary array of the player refs, in queue order.



        int *prefarray = (int *)AllocatorImpl::InternalInstance()->Alloc(numPlayers * sizeof(int), ALLOCATION_TYPE_TEMPORARY_USE);

        for (unsigned int i = 0; i < numPlayers; ++i)
        {
            prefarray[i] = mQueuedPlayers[i]->GetPlayerRef();
        }

        Transaction txn;

        TheaterService *ts = ServiceHubImpl::Instance()->GetTheaterService();
        ts->QueueUpdate(&txn, mGame->GetLobbyRef(), mGame->GetGameRef(), prefarray, numPlayers);
        ts->GetTransactor()->Nonblock(&txn);

        AllocatorImpl::InternalInstance()->Free(prefarray, ALLOCATION_TYPE_TEMPORARY_USE);
    }
}
/// The theater's notice of a player entering the queue: the player is queued in order, the listeners hear
/// of it (OnQueuedPlayerEntry) and the new order is published.
// 0x83322130
void GameManagerQueuedPlayerListImpl::HandleQueuedPlayerEntryNotice(Transaction *txn)
{
    // An errored notice adds nobody; the order is published all the same.
    if (!txn->IsInError())
    {
        TheaterQueueEnterResult result(txn);

        // The queue entry time is now.




        GameManagerQueuedPlayerImpl *player = new GameManagerQueuedPlayerImpl(this, result.GetUserId(), result.GetPlayerRef(), result.GetPlayGroupRef(), result.GetName(), Threads::Instance()->GetCurMillis());

        mQueuedPlayers.push(player);

        // A temporary array for the user ids of the player's group. Binary bug, kept: it is never filled
        // (TheaterQueueEnterResult::GetGroupUserIdAtIndex is not called), so the listeners get the group
        // size with uninitialized ids.
        __int64 *groupuids = (__int64 *)AllocatorImpl::InternalInstance()->Alloc(result.GetGroupUserIdCount() * sizeof(__int64), ALLOCATION_TYPE_TEMPORARY_USE);






        mDispatcher->Dispatch(&GameManagerListener::OnQueuedPlayerEntry, static_cast<const GameManagerQueuedPlayer *>(player), result.GetRequestAttributes(), groupuids, result.GetGroupUserIdCount(), result.GetPlayGroupRef());

        AllocatorImpl::InternalInstance()->Free(groupuids, ALLOCATION_TYPE_TEMPORARY_USE);
    }

    PublishQueuePositions();
}
/// The theater's notice of a player leaving the queue: taken out, reported (OnQueuedPlayerExit) and deleted.
// 0x83322300
void GameManagerQueuedPlayerListImpl::HandleQueuedPlayerLeaveNotice(Transaction *txn)
{
    // An errored notice removes nobody; the order is published all the same.
    if (!txn->IsInError())
    {
        TheaterQueueLeaveResult result(txn);

        GameManagerQueuedPlayerImpl *player = static_cast<GameManagerQueuedPlayerImpl *>(GetPlayerByRef(result.GetPlayerRef()));
        FESL_VERIFY(player != NULL);
        if (player != NULL)
        {
            mQueuedPlayers.remove(player->GetPosition());
            mDispatcher->Dispatch(&GameManagerListener::OnQueuedPlayerExit, static_cast<const GameManagerQueuedPlayer *>(player));
            delete player;
        }
    }

    PublishQueuePositions();
}



/// An empty queue without a compare function (push then only appends).
// 0x83322488
GameManagerQueuedPlayerListImpl::SortedPriorityQueue::SortedPriorityQueue()
{
    mCompareFn = NULL;
}
/// Adds a player at the back of the queue, then, with a compare function, moves it towards the front past every
/// player it compares before, swapping queue positions on the way.
// 0x833224E8
void GameManagerQueuedPlayerListImpl::SortedPriorityQueue::push(GameManagerQueuedPlayerImpl *player)
{
    push_back(player);
    player->SetPosition(size() - 1);

    if (mCompareFn != NULL)
    {
        // Walk from the back: rit is the new player's place, rit + 1 the player in front of it.


        reverse_iterator rit = rbegin();
        reverse_iterator ritend = rend();

        while (rit + 1 != ritend)
        {
            GameManagerQueuedPlayerImpl *curPlayer = *rit;
            GameManagerQueuedPlayerImpl *nextPlayer = *(rit + 1);

            // The player in front stays in front: the new player is in place.
            if (mCompareFn(nextPlayer, curPlayer))
                break;

            // Swap the two players and their positions.
            unsigned int storedPosition = curPlayer->GetPosition();
            curPlayer->SetPosition(nextPlayer->GetPosition());
            nextPlayer->SetPosition(storedPosition);

            *rit = nextPlayer;
            ++rit;
            *rit = curPlayer;
        }
    }
}

/// Puts a player back at the front of the queue (OnDequeuePlayerForEntryResult) and renumbers the positions.
// 0x83322680
void GameManagerQueuedPlayerListImpl::SortedPriorityQueue::push_front(GameManagerQueuedPlayerImpl *player)
{
    insert(begin(), player);

    unsigned int lastpos = size();
    for (unsigned int ipos = 0; ipos < lastpos; ++ipos)
    {
        at(ipos)->SetPosition(ipos);
    }

}

/// Takes the first player out of the queue.
// 0x83322730
void GameManagerQueuedPlayerListImpl::SortedPriorityQueue::pop()
{
    FESL_VERIFY(size() > 0);

    remove(0);
}

/// Sorts the queue by the compare function (if one is set) and renumbers the positions.
// 0x833227C0
void GameManagerQueuedPlayerListImpl::SortedPriorityQueue::resort()
{
    if (mCompareFn != NULL)
    {
        plasma_eastl::sort(begin(), end(), mCompareFn);
    }

    // Positions follow the order.
    unsigned int lastpos = size();
    for (unsigned int ipos = 0; ipos < lastpos; ++ipos)
    {
        at(ipos)->SetPosition(ipos);
    }
}
/// Takes the player at queue position pos out: it bubbles to the back (the players behind it move up one
/// position) and is popped.
// 0x83322890
void GameManagerQueuedPlayerListImpl::SortedPriorityQueue::remove(unsigned int pos)
{
    unsigned int lastpos = size();
    FESL_VERIFY(pos < lastpos);

    for (unsigned int ipos = 0; ipos < lastpos; ++ipos)
    {
        if (ipos == pos)
        {
            // Swap it back to the end, renumbering each player it passes.

            for (unsigned int ipos2 = ipos; ipos2 < lastpos - 1; ++ipos2)
            {
                at(ipos2 + 1)->SetPosition(ipos2);
                plasma_eastl::swap(at(ipos2), at(ipos2 + 1));
            }
            pop_back();
            return;
        }
    }

    // pos was not in the queue.
    FESL_VERIFY(false);
}

} // namespace Fesl
