// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The communicator's user lists: friends (CommFriendListImpl), blocked users (CommBlockListImpl), recent
/// players (CommRecentPlayersListImpl) and the users a search found (CommFoundUserListImpl).

#include "fesl/internal/communicator/commlistimpl.h"

#include "fesl/communicator/commlistener.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/messengerservice.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/servicehub.h"

#include <string.h>

namespace Fesl {

// The compare function of the last CommFriendListImpl::Sort (NULL: CommFriendListDefaultSort).
int (*CommFriendListImpl::mCompareFunc)(PlasmaUser *, PlasmaUser *);

namespace {

// The communicator singleton (CommunicatorImpl::Instance) under a short name: every list member reaches the
// messenger service, the dispatcher and the local user through it.
// 0x83368A68
CommunicatorImpl *GetCommunicatorImpl() { return CommunicatorImpl::Instance(); }

}


// 0x83368A90
bool IsOnlineHelper(PlasmaUser *user)
{

    return user->GetPresenceStatus() != MESSENGER_PRESENCE_OFFLINE && user->GetPresenceStatus() != MESSENGER_PRESENCE_UNKNOWN;
}
// 0x83368B20
int CommFriendListDefaultSort(PlasmaUser *lhs, PlasmaUser *rhs)
{
    if (IsOnlineHelper(lhs) && !IsOnlineHelper(rhs))
    {
        return -1;
    }

    if (!IsOnlineHelper(lhs) && IsOnlineHelper(rhs))
    {
        return 1;
    }

    return stricmp(lhs->GetUsername(), rhs->GetUsername());
}
// 0x83368BF0
int CommFriendListDefaultSortPassThrough(CommFriendImpl *lhs, CommFriendImpl *rhs)
{
    if (CommFriendListImpl::mCompareFunc == NULL)
    {
        return CommFriendListDefaultSort(lhs->GetUser(), rhs->GetUser());
    }
    else
    {
        return CommFriendListImpl::mCompareFunc(lhs->GetUser(), rhs->GetUser());
    }

}




/**
  \brief Sends a friend request to a user (AddFriendCb reports it); a gagged local user gets COMMUNICATOR_ERR_GAGGED.
*/
// 0x83368CC8
void CommFriendListImpl::AddFriend(const char *userName)
{
    if (!GetCommunicatorImpl()->GetLocalUserInternal()->IsGagged())
    {
        CommUserName fullName(userName, NULL);

        char buf[256];
        Transaction txn(buf, sizeof(buf));

        // A buddy request of the user name without the resource, in the local user's domain.


        GetCommunicatorImpl()->GetMessengerService()->AddRosterRequest(&txn, fullName.mUsername, NULL, GetCommunicatorImpl()->GetLocalUserInternal()->GetDomain(), true, 0, 0, NULL);
        GetCommunicatorImpl()->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommFriendListImpl::AddFriendCb, NULL, kCommTxnTimeoutMillis);
    }
    else
    {
        // No request: the callback gets the error from the transactor's queue.

        static_cast<TransactorImpl *>(GetCommunicatorImpl()->GetMessengerService()->GetTransactor())->QueueError(COMMUNICATOR_ERR_GAGGED, this, &CommFriendListImpl::AddFriendCb, NULL);
    }
}
// 0x83368E50
void CommFriendListImpl::AddFriendCb(Transaction *response, void *)
{
    int error = response->GetErrorCode();


    if (error != ERR_OK)
    {
        // The messenger's own errors about the user and the roster, and the gagged error, reach the listeners
        // as they are.


        if (error != kMessengerErrorUser && error != kMessengerErrorBlocked && error != kMessengerErrorExists && error != kMessengerErrorFull && error != COMMUNICATOR_ERR_GAGGED)
        {
            error = GetCommunicatorImpl()->TranslateErrorCode(error);
        }



        GetCommunicatorImpl()->GetDispatcher()->Dispatch(&CommListener::OnAddFriend, static_cast<CommFriend *>(NULL), error);
    }
    else
    {
        char userName[128];
        // The user name as the server knows it.

        response->GetString("USER", userName, sizeof(userName));

        CommFriendImpl360 *toAdd = mList.PushTail(NULL);
        toAdd->Init(userName, 0);
        toAdd->SetPendingStatus(COMMUNICATOR_PENDING_SENT);


        GetCommunicatorImpl()->GetDispatcher()->Dispatch(&CommListener::OnAddFriend, static_cast<CommFriend *>(toAdd), ERR_OK);
    }
}
// 0x83368FD0
void CommFriendListImpl::RemoveFriend(CommFriend *toRemove)
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));


    GetCommunicatorImpl()->GetMessengerService()->DelRosterMutual(&txn, toRemove->GetUsername(), NULL, GetCommunicatorImpl()->GetLocalUserInternal()->GetDomain());
    GetCommunicatorImpl()->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommFriendListImpl::RemoveFriendCb, toRemove, kCommTxnTimeoutMillis);
}
// 0x833690E0
void CommFriendListImpl::RemoveFriendCb(Transaction *response, void *_toRemove)
{
    int error = GetCommunicatorImpl()->TranslateErrorCode(response->GetErrorCode());


    CommFriendImpl360 *toRemove = static_cast<CommFriendImpl360 *>(_toRemove);




    if (error == ERR_OK)
    {
        // Unlinked only: the listeners still get the friend.


        mList.Remove(toRemove, false);
    }


    GetCommunicatorImpl()->GetDispatcher()->Dispatch(&CommListener::OnRemoveFriend, static_cast<CommFriend *>(toRemove), error);

    if (error == ERR_OK)
    {


        toRemove->~CommFriendImpl360();
    }



}





// 0x833691A8
void CommFriendListImpl::RemoveFriendInternal(CommFriendImpl360 *toRemove, bool deleteFriend)
{
    mList.Remove(toRemove, deleteFriend);
}


// 0x833691E8
void CommFriendListImpl::Broadcast(MessengerMessageType type, const char *subject, const char *message, int secs)
{
    AllocNamePusher tempMemPusher("CommFriendListImpl::Broadcast");

    // The recipients' users, at most one per friend.
    PlasmaUser **array = (PlasmaUser **)AllocatorImpl::InternalInstance()->Alloc(mList.GetSize() * sizeof(PlasmaUser *), ALLOCATION_TYPE_TEMPORARY_USE);

    int counter = 0;
    void *pos = mList.GetHeadPos();
    while (pos != NULL && counter < mList.GetSize())
    {
        CommFriendImpl360 *cur = mList.GetNext(pos);
        if (cur->GetPendingStatus() == COMMUNICATOR_NOT_PENDING)
            array[counter++] = cur->GetUser();
    }

    GetCommunicatorImpl()->Broadcast(array, counter, type, subject, message, secs);

    AllocatorImpl::InternalInstance()->Free(array, ALLOCATION_TYPE_TEMPORARY_USE);
}

// 0x833693A0
void CommFriendListImpl::HandleMutualRosterNotification(MessengerMutualRosterNoticeResult *result)
{
    CommUserName username(result->GetUser(), NULL);

    switch (result->GetChange())
    {
        case MESSENGER_CHANGE_ADDED:
        {
            // A friend may already be in the list (a pending request of the local user).
            CommFriendImpl360 *toAdd = GetByNameInternal(username.mUsername);


            if (toAdd == NULL)
            {
                toAdd = mList.PushTail(NULL);
                toAdd->Init(username.mUsername, result->GetUserId());

                // The mutual roster knows the friend's Xbox user id.

                unsigned __int64 xuid = result->GetXuid();
                static_cast<PlasmaUserImpl *>(toAdd->GetUser())->SetXuid(xuid);
            }






            toAdd->HandleMutualRosterNotification(result);

            break;
        }

        case MESSENGER_CHANGE_DELETED:
        {
            CommFriendImpl360 *toRemove = GetByNameInternal(username.mUsername);



            if (toRemove != NULL)
            {
                // Unlinked, told, then destroyed in place.
                mList.Remove(toRemove, false);
                toRemove->HandleMutualRosterNotification(result);




                toRemove->~CommFriendImpl360();
            }




            break;
        }
        case MESSENGER_CHANGE_STATUS:
        {
            CommFriendImpl360 *toChange = GetByNameInternal(username.mUsername);
            if (toChange != NULL)
            {

                toChange->HandleMutualRosterNotification(result);
            }
            else
                FESL_VERIFY(false && "Could not find friend for MutualRosterNotification status change.");

            break;
        }
        default: FESL_VERIFY(false && "Change not found");
    }
}


/**
  \brief Adds a blocked user to the list and, when doAddRoster is set, puts the user on the messenger's ignore
         roster (BlockUserCb reports it).
*/
// 0x833695E8
void CommBlockListImpl::BlockUserInternal(const char *userName, MessengerAttributeType type, bool doAddRoster)
{
    CommUserName fullName(userName, NULL);

    char buf[256];
    Transaction txn(buf, sizeof(buf));


    CommBlockedUserImpl *user = mList.PushTail(NULL);
    user->Init(fullName.mUsername, 0);
    user->SetBlockTypeInternal(type);

    if (doAddRoster)
    {
        // Blocked users are the ignore roster's entries; type is the block attribute.

        GetCommunicatorImpl()->GetMessengerService()->AddRoster(&txn, MESSENGER_ROSTER_IGNORE, fullName.mUsername, NULL, GetCommunicatorImpl()->GetLocalUserInternal()->GetDomain(), false, type);

        GetCommunicatorImpl()->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommBlockListImpl::BlockUserCb, user, kCommTxnTimeoutMillis);
    }
}

// 0x83369740
void CommBlockListImpl::BlockUserCb(Transaction *response, void *_toAdd)
{
    int error = response->GetErrorCode();

    // The messenger's own errors about the user and the roster reach the listeners as they are.

    if (error != kMessengerErrorUser && error != kMessengerErrorExists && error != kMessengerErrorFull)
    {
        error = GetCommunicatorImpl()->TranslateErrorCode(error);
    }

    CommBlockedUserImpl *toAdd = static_cast<CommBlockedUserImpl *>(_toAdd);

    if (error != ERR_OK)
    {

        mList.Remove(toAdd, true);

        GetCommunicatorImpl()->GetDispatcher()->Dispatch(&CommListener::OnBlockUser, static_cast<CommBlockedUser *>(NULL), error);
    }
    else
    {
        DelayedFunctor fn;
        // Reported once the blocked user is synced (all subscriptions: -1).
        GetCommunicatorImpl()->GetDispatcher()->DelayedDispatch(&fn, &CommListener::OnBlockUser, static_cast<CommBlockedUser *>(toAdd), ERR_OK);

        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->Sync(PLASMA_USER_SOURCE_COMM_BLOCKS, &fn, static_cast<PlasmaUserImpl *>(toAdd->GetUser()), -1);
    }
}


// 0x833698C0
void CommBlockListImpl::UnblockUser(CommBlockedUser *user)
{
    char buf[256];
    Transaction txn(buf, sizeof(buf));


    GetCommunicatorImpl()->GetMessengerService()->DelRoster(&txn, MESSENGER_ROSTER_IGNORE, user->GetUsername(), NULL, GetCommunicatorImpl()->GetLocalUserInternal()->GetDomain(), false);


    GetCommunicatorImpl()->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &CommBlockListImpl::UnblockUserCb, user, kCommTxnTimeoutMillis);
}
// 0x833699D8
void CommBlockListImpl::UnblockUserCb(Transaction *response, void *_toRemove)
{
    int error = response->GetErrorCode();

    if (error != kMessengerErrorUser)
    {
        error = GetCommunicatorImpl()->TranslateErrorCode(error);
    }

    CommBlockedUserImpl *toRemove = static_cast<CommBlockedUserImpl *>(_toRemove);

    if (error == ERR_OK)
    {

        toRemove->SetBlockTypeInternal(MESSENGER_ATTRIBUTE_NULL);


        mList.Remove(toRemove, false);
    }


    GetCommunicatorImpl()->GetDispatcher()->Dispatch(&CommListener::OnUnblockUser, static_cast<CommBlockedUser *>(toRemove), error);

    if (error == ERR_OK)
    {
        toRemove->~CommBlockedUserImpl();
    }
}
/**
  \brief Puts a player at the head of the recent players (moved there when already in the list; the oldest one
         goes when the list is full) and notifies the listeners (OnAddRecentPlayer) once the player is synced.
*/
// 0x83369AC0
void CommRecentPlayersListImpl::AddPlayer(const char *userName, __int64 id)
{


    CommUserName fullName(userName, NULL);


    CommRecentPlayerImpl *old = GetByNameInternal(fullName.mUsername);
    if (old != NULL)
    {
        // Added again at the head below.

        mList.Remove(old, true);
    }

    // Full: the oldest player (the tail) goes first.
    if (mList.GetSize() == GetCommunicatorImpl()->GetMaxRecentPlayersCount())
    {

        RemovePlayer(mList.Get(mList.GetSize() - 1));
    }


    CommRecentPlayerImpl *user = mList.PushHead(NULL);
    user->Init(fullName.mUsername, id);

    // Reported once the player is synced (all subscriptions: -1).
    DelayedFunctor fn;

    GetCommunicatorImpl()->GetDispatcher()->DelayedDispatch(&fn, &CommListener::OnAddRecentPlayer, static_cast<CommRecentPlayer *>(user), ERR_OK);

    static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->Sync(PLASMA_USER_SOURCE_COMM_RECENT_PLAYERS, &fn, static_cast<PlasmaUserImpl *>(user->GetUser()), -1);
}
// 0x83369C68
void CommRecentPlayersListImpl::RemovePlayer(CommRecentPlayer *user)
{



    mList.Remove(static_cast<CommRecentPlayerImpl *>(user), false);


    GetCommunicatorImpl()->GetDispatcher()->Dispatch(&CommListener::OnRemoveRecentPlayer, user, ERR_OK);

    user->~CommRecentPlayer();
}





// 0x83369CF0
void CommFoundUserListImpl::Alloc(int initialAlloc, int grow)
{

    mList.Alloc(initialAlloc > 0 ? initialAlloc : grow, grow, true, false);
}

// 0x83369D60
void CommFoundUserListImpl::Dealloc()
{

    void *pos = mList.GetHeadPos();
    while (pos != NULL)
    {
        PlasmaUserImpl *user = mList.GetNext(pos);

        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->ReleaseUser(PLASMA_USER_SOURCE_FOUND_USERS, user);

    }

    mList.Dealloc();
}
// 0x83369E28
void CommFoundUserListImpl::AddFromUserResult(MessengerUserResult *result)
{

    PlasmaUserImpl *user = static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->CreateUser(PLASMA_USER_SOURCE_FOUND_USERS, result->GetUser(), 0);


    mList.PushTail(user);
}

} // namespace Fesl
