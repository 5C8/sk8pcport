// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlasmaUserManagerImpl, the Plasma user manager (users by source, lookups, data retrieval
/// rules), and the PlasmaUserMediator interface of its per-subscription data mediators.

#ifndef FESL_INTERNAL_COMMUNICATOR_PLASMAUSERMANAGERIMPL_H
#define FESL_INTERNAL_COMMUNICATOR_PLASMAUSERMANAGERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "plasmauserimpl.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/internal/dispatcher.h"

namespace Fesl {

class PlasmaUser;
class PlasmaUserMediator;
class ServiceHubImpl;
class Transaction;

/// Implementation of the Plasma user manager: owns the PlasmaUserImpl objects the communicator lists
/// share (created and released per PlasmaUserSource), the local user, user lookups by id, name and XUID,
/// the data retrieval rules per source and subscription, and the mediators that sync subscribed data.
class PlasmaUserManagerImpl : public PlasmaUserManager, public HeapStore
{
public:
    /// A pending data sync: source and subscription (for one user or all of them) and the callback to run
    /// when it completes.
    struct SyncTask
    {
        PlasmaUserSource mSource;
        PlasmaDataSubscription mSubscription;
        bool mSingleSubcription;
        PlasmaUserImpl *mUser;
        DelayedFunctor mCallback;
    };

private:
    HeapLinkedList<PlasmaUserImpl> mUserList;
    PlasmaUserImpl *mLocalUser;
    PlasmaUserImpl mLocalMasterUser;
    HeapLinkedList<PlasmaUserManagerImpl::SyncTask> mSyncTaskList;
    bool mRules[13][2];
    PlasmaUserMediator *mMediators[2];
    Dispatcher<PlasmaUserManagerListener,8> mDispatcher;

public:
    PlasmaUserManagerImpl(ServiceHubImpl *shi);

    virtual ~PlasmaUserManagerImpl();

    static void *operator new(unsigned int, void *);

    // 0x8337A9F8
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "PlasmaUserManagerImpl");
    }

    static void *operator new[](unsigned int);

    // 0x8337AA30
    virtual void AddListener(PlasmaUserManagerListener *listener)
    {
        mDispatcher.AddListener(listener);
    }

    // 0x8337AA68
    virtual void RemoveListener(PlasmaUserManagerListener *listener)
    {
        mDispatcher.RemoveListener(listener);
    }

    virtual void SetDataRetrievalRule(PlasmaUserSource source, PlasmaDataSubscription subscription, bool value);

    virtual void ResetDataRetrievalRules();

    virtual PlasmaUser *GetById(__int64);

    virtual PlasmaUser *GetByName(const char *name);

    virtual PlasmaUser *GetByXuid(const unsigned __int64 *xuid);

    virtual PlasmaUser *GetByRef(int ref);

    // 0x8337AAA0
    virtual PlasmaUser *GetLocalUser()
    {
        return mLocalUser;
    }

    // 0x8337AAD0
    virtual const PlasmaUser *GetLocalMasterUser() const
    {
        return &mLocalMasterUser;
    }

    // 0x8337AB00
    virtual void LookupUserByUserId(__int64 id)
    {
        LookupUsersByUserId(&id, 1);
    }

    virtual void LookupUsersByUserId(const __int64 ids[], unsigned int userIdCount);

    // 0x8337AB48
    virtual void LookupUserByUserName(const char *username)
    {
        LookupUsersByUserName(&username, 1);
    }

    virtual void LookupUsersByUserName(const char *usernames[], unsigned int userNameCount);

    // 0x8337AB90
    virtual void LookupUserByXuid(const unsigned __int64 *xuid)
    {
        LookupUsersByXuid(xuid, 1);
    }

    virtual void LookupUsersByXuid(const unsigned __int64 xuids[], unsigned int xuidCount);

    // 0x8337ABD8
    virtual void DropLookedUpUser(PlasmaUser *user)
    {
        DropLookedUpUsers(&user, 1);
    }

    virtual void DropLookedUpUsers(PlasmaUser *users[], unsigned int userCount);

    PlasmaUserImpl *CreateUser(PlasmaUserSource source, const char *name, __int64);

    void ReleaseUser(PlasmaUserSource source, PlasmaUserImpl *user);

    void Sync(PlasmaUserSource source, DelayedFunctor *cb, PlasmaUserImpl *user, int sub);

    void SyncComplete(PlasmaDataSubscription subscription, int err, bool firstCall);

    void RegisterMediator(PlasmaDataSubscription subscription, PlasmaUserMediator *mediator, DelayedFunctor *cb);

    void UnregisterMediator(PlasmaDataSubscription subscription);

    // 0x83377988
    const HeapLinkedList<PlasmaUserImpl> *GetUserList() const
    {
        return &mUserList;
    }

private:
    void LookupUserCb(Transaction *res, void *formal);
};

/// Interface of the per-subscription data mediators (CommunicatorPresenceMediator) registered with the
/// user manager: told when users are added, added in a batch, or removed.
class PlasmaUserMediator
{
public:
    // 0x83376F50
    virtual ~PlasmaUserMediator()
    {
    }

    virtual void OnUserAdded(PlasmaUserSource, PlasmaDataSubscription, PlasmaUserImpl *) = 0;

    virtual void OnBatchAdd(PlasmaUserSource, PlasmaDataSubscription) = 0;

    virtual void OnUserRemoved(PlasmaUserSource, PlasmaUserImpl *) = 0;
};

// PlasmaUserManagerImpl's list and buffer sizes (no header names them; the names are guesses, only the values are
// in the binary).
enum
{
    kPlasmaUserListAlloc = 10,          // users the user list allocates at first and whenever it runs out
    kPlasmaSyncTaskListAlloc = 4,       // likewise the sync task list
    kUserLookupBufferOverhead = 256,    // a user lookup transaction's room besides the users
    kUserLookupBytesPerId = 32,         // its room per user id or Xbox id
    kUserLookupBytesPerName = 48        // its room per user name
};

} // namespace Fesl

#endif // FESL_INTERNAL_COMMUNICATOR_PLASMAUSERMANAGERIMPL_H
