// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlasmaUserManagerImpl: creates and shares the Plasma users, looks them up, and syncs their data.

#include "fesl/accountservice.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/transactor.h"

#include <string.h>
#include <xtl.h>

namespace Fesl {

// 0x83373468
PlasmaUserManager::~PlasmaUserManager()
{
}

// 0x833734A0
Manager *CreatePlasmaUserManager(ServiceHubImpl *sh)
{
    return new PlasmaUserManagerImpl(sh);
}
// 0x83373510
PlasmaUserManagerImpl::PlasmaUserManagerImpl(ServiceHubImpl *shi)
{
    mUserList.Alloc(kPlasmaUserListAlloc, kPlasmaUserListAlloc, false, false);
    mSyncTaskList.Alloc(kPlasmaSyncTaskListAlloc, kPlasmaSyncTaskListAlloc, false, false);
    mLocalUser = NULL;
    ResetDataRetrievalRules();
    memset(mMediators, 0, sizeof(mMediators));
}
// 0x833735E8
PlasmaUserManagerImpl::~PlasmaUserManagerImpl()
{
    mSyncTaskList.Dealloc();
    mUserList.Dealloc();
    mLocalUser = NULL;
}
/**
  \brief Sets whether the users of a source get the data of a subscription.
*/
// 0x83373678
void PlasmaUserManagerImpl::SetDataRetrievalRule(PlasmaUserSource source, PlasmaDataSubscription subscription, bool value)
{
    mRules[source][subscription] = value;

    // Makes sure the club manager exists.
    if (subscription == PLASMA_USER_SUBSCRIPTION_CLUB_INFO)
        HubSingle::Instance()->GetClubManager();
}
// 0x83373700
void PlasmaUserManagerImpl::ResetDataRetrievalRules()
{

    memset(mRules, 0, sizeof(mRules));

    SetDataRetrievalRule(PLASMA_USER_SOURCE_COMM_FRIENDS, PLASMA_USER_SUBSCRIPTION_PRESENCE, true);
    SetDataRetrievalRule(PLASMA_USER_SOURCE_MY_CLUB_MEMBERS, PLASMA_USER_SUBSCRIPTION_PRESENCE, true);
    SetDataRetrievalRule(PLASMA_USER_SOURCE_ASSOCIATION_LIST, PLASMA_USER_SUBSCRIPTION_PRESENCE, true);
}
// 0x833737A0
PlasmaUser *PlasmaUserManagerImpl::GetById(__int64 id)
{
    PlasmaUser *result = NULL;


    if (id <= 0)
        return NULL;

    void *pos = mUserList.GetHeadPos();
    while (pos != NULL && result == NULL)
    {
        PlasmaUserImpl *user = mUserList.GetNext(pos);
        if (user->GetUserId() == id)
        {
            result = user;
        }
    }

    return result;
}
// 0x83373890
PlasmaUser *PlasmaUserManagerImpl::GetByName(const char *name)
{
    PlasmaUser *result = NULL;


    if (name == NULL || name[0] == 0)
    {
        return NULL;
    }


    void *pos = mUserList.GetHeadPos();
    while (pos != NULL && result == NULL)
    {
        PlasmaUserImpl *user = mUserList.GetNext(pos);
        if (strcmp(user->GetUsername(), name) == 0)
        {
            result = user;
        }
    }
    return result;
}
// 0x833739A0
PlasmaUser *PlasmaUserManagerImpl::GetByXuid(const unsigned __int64 *xuid)
{
    PlasmaUser *result = NULL;


    if (xuid == NULL)
    {
        return NULL;
    }


    void *pos = mUserList.GetHeadPos();
    while (pos != NULL && result == NULL)
    {
        PlasmaUserImpl *user = mUserList.GetNext(pos);
        unsigned __int64 userxuid;
        user->GetXuid(&userxuid);

        if (userxuid != 0 && userxuid == *xuid)
        {
            result = user;
        }
    }
    return result;
}
// 0x83373AA8
PlasmaUser *PlasmaUserManagerImpl::GetByRef(int ref)
{
    PlasmaUser *result = NULL;

    void *pos = mUserList.GetHeadPos();
    while (pos != NULL && result == NULL)
    {
        PlasmaUserImpl *user = mUserList.GetNext(pos);
        if (user->GetReference() == ref)
        {
            result = user;
        }
    }

    return result;
}
// 0x83373B80
void PlasmaUserManagerImpl::LookupUsersByUserId(const __int64 ids[], unsigned int userIdCount)
{
    AllocNamePusher tempMemPusher("PlasmaUserManagerImpl::LookupUsersByUserId");


    int bufSize = userIdCount * kUserLookupBytesPerId + kUserLookupBufferOverhead;
    char *buf = static_cast<char *>(AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE));
    Transaction txn(buf, bufSize);

    HubSingle::Instance()->GetAccountService()->LookupUserInfo(&txn, ids, userIdCount, NULL, 0, NULL, 0);

    HubSingle::Instance()->GetAccountService()->GetTransactor()->Nonblock(&txn, this, &PlasmaUserManagerImpl::LookupUserCb, NULL, kCommTxnTimeoutMillis);


    AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x83373D40
void PlasmaUserManagerImpl::LookupUsersByUserName(const char *usernames[], unsigned int userNameCount)
{
    AllocNamePusher tempMemPusher("PlasmaUserManagerImpl::LookupUsersByUserName");


    int bufSize = userNameCount * kUserLookupBytesPerName + kUserLookupBufferOverhead;
    char *buf = static_cast<char *>(AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE));
    Transaction txn(buf, bufSize);

    HubSingle::Instance()->GetAccountService()->LookupUserInfo(&txn, NULL, 0, usernames, userNameCount, NULL, 0);

    HubSingle::Instance()->GetAccountService()->GetTransactor()->Nonblock(&txn, this, &PlasmaUserManagerImpl::LookupUserCb, NULL, kCommTxnTimeoutMillis);


    AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x83373F00
void PlasmaUserManagerImpl::LookupUsersByXuid(const unsigned __int64 xuids[], unsigned int xuidCount)
{
    AllocNamePusher tempMemPusher("PlasmaUserManagerImpl::LookupUsersByXuid");


    int bufSize = xuidCount * kUserLookupBytesPerId + kUserLookupBufferOverhead;
    char *buf = static_cast<char *>(AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE));
    Transaction txn(buf, bufSize);

    HubSingle::Instance()->GetAccountService()->LookupUserInfo(&txn, NULL, 0, NULL, 0, xuids, xuidCount);

    HubSingle::Instance()->GetAccountService()->GetTransactor()->Nonblock(&txn, this, &PlasmaUserManagerImpl::LookupUserCb, NULL, kCommTxnTimeoutMillis);


    AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x833740C0
void PlasmaUserManagerImpl::LookupUserCb(Transaction *res, void *)
{
    AllocNamePusher tempMemPusher("PlasmaUserManagerImpl::LookupUserCb");

    AccountLookupUserInfoResult result(res);

    PlasmaUser **resultList = NULL;
    unsigned int resultCount = result.GetUserInfoCount();
    unsigned int userCounter = 0;
    if (!res->IsInError() && resultCount > 0)
    {


        resultList = static_cast<PlasmaUser **>(AllocatorImpl::InternalInstance()->Alloc(resultCount * sizeof(PlasmaUser *), ALLOCATION_TYPE_TEMPORARY_USE));


        for (unsigned int counter = 0; counter < resultCount; counter++)
        {
            AccountLookupUserInfo info;
            if (result.GetUserInfoAtIndex(counter, &info))
            {


                PlasmaUserImpl *user = static_cast<PlasmaUserImpl *>(GetById(info.GetUserId()));
                if (user == NULL)
                {
                    // A new user.


                    user = CreateUser(PLASMA_USER_SOURCE_LOOKUP, info.GetUsername(), info.GetUserId());
                    if (*info.GetXUID() != 0)
                    {
                        user->SetXuid(*info.GetXUID());
                    }
                }
                else
                {
                    // A known user is referenced once by the lookups.

                    if (user->GetTypeCount(PLASMA_USER_SOURCE_LOOKUP) == 0)
                    {
                        user->AddType(PLASMA_USER_SOURCE_LOOKUP);
                    }
                }
                resultList[userCounter++] = user;
            }
            else
            {
                FESL_VERIFY(false && "LookupUserCb: Bad account user info!");
            }
        }
    }
    else
    {
        resultCount = 0;
    }



    mDispatcher.Dispatch(&PlasmaUserManagerListener::OnLookupUser, resultList, userCounter, res->GetErrorCode());

    if (resultList != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(resultList, ALLOCATION_TYPE_TEMPORARY_USE);
    }
}
// 0x83374380
void PlasmaUserManagerImpl::DropLookedUpUsers(PlasmaUser *users[], unsigned int userCount)
{
    if (users != NULL)
    {
        for (unsigned int counter = 0; counter < userCount; counter++)
        {

            if (users[counter]->IsType(PLASMA_USER_SOURCE_LOOKUP))
            {
                ReleaseUser(PLASMA_USER_SOURCE_LOOKUP, static_cast<PlasmaUserImpl *>(users[counter]));
            }
        }
    }
}
// 0x83374448
PlasmaUserImpl *PlasmaUserManagerImpl::CreateUser(PlasmaUserSource source, const char *name, __int64 id)
{

    PlasmaUserImpl *result = NULL;
    if (id != 0)
    {
        result = static_cast<PlasmaUserImpl *>(GetById(id));
    }
    else
    {
        result = static_cast<PlasmaUserImpl *>(GetByName(name));
    }


    if (result == NULL)
    {

        result = mUserList.PushTail(NULL);
    }


    result->Init(name, id);
    result->AddType(source);


    if (source == PLASMA_USER_SOURCE_LOCAL)
    {
        mLocalUser = result;

        unsigned __int64 xuid;





        int localUserIndex = HubSingle::ConnInstance()->GetActiveUserIndex();
        XUserGetXUID(localUserIndex, &xuid);
        mLocalUser->SetXuid(xuid);







    }
    else if (source == PLASMA_USER_SOURCE_LOCAL_MASTER)
    {
        mLocalMasterUser.SetName(name);
        mLocalMasterUser.SetId(id);



        result = &mLocalMasterUser;
    }
    return result;
}
// 0x833745E8
void PlasmaUserManagerImpl::ReleaseUser(PlasmaUserSource source, PlasmaUserImpl *user)
{
    if (user == NULL)
        return;

    bool lastReference = user->RemoveType(source);


    for (int counter = 0; counter < PLASMA_USER_SUBSCRIPTION_MAX; counter++)
    {
        if (mRules[source][counter] && mMediators[counter] != NULL)
        {
            mMediators[counter]->OnUserRemoved(source, user);
        }
    }

    if (lastReference)
    {
        // The user's sync tasks are void.
        void *iter = mSyncTaskList.GetHeadPos();
        SyncTask *task = mSyncTaskList.GetNext(iter);
        while (task != NULL)
        {
            if (task->mUser != NULL && task->mUser == user)
            {
                SyncTask *taskToDelete = task;
                mSyncTaskList.Remove(task, true);
            }

            task = mSyncTaskList.GetNext(iter);
        }


        mUserList.Remove(user, true);

        if (source == PLASMA_USER_SOURCE_LOCAL)
            mLocalUser = NULL;
    }
}
// 0x833747D0
void PlasmaUserManagerImpl::Sync(PlasmaUserSource source, DelayedFunctor *cb, PlasmaUserImpl *user, int sub)
{

    SyncTask *task = mSyncTaskList.PushTail(NULL);
    task->mSource = source;
    task->mSubscription = static_cast<PlasmaDataSubscription>(sub != -1 ? sub : PLASMA_USER_SUBSCRIPTION_PRESENCE);
    task->mSingleSubcription = sub != -1;
    task->mUser = user;

    if (cb != NULL)
        task->mCallback = *cb;

    if (mSyncTaskList.GetSize() == 1)
    {


        SyncComplete(PLASMA_USER_SUBSCRIPTION_PRESENCE, ERR_OK, true);
    }

}
// 0x833748D8
void PlasmaUserManagerImpl::SyncComplete(PlasmaDataSubscription subscription, int err, bool firstCall)
{




    FESL_VERIFY((err == ERR_OK) || (err == ERR_CANCELLED));

    SyncTask *currentTask = mSyncTaskList.Get(0);
    if (currentTask == NULL)
    {

        return;
    }

    // A task for one subscription syncs just that one; the others go through all of them.



    int startSubscription = firstCall ? currentTask->mSubscription : currentTask->mSubscription + 1;

    int endSubscription = currentTask->mSingleSubcription ? currentTask->mSubscription + 1 : PLASMA_USER_SUBSCRIPTION_MAX;



    bool mediatorCalled = false;
    if (firstCall || !currentTask->mSingleSubcription)
    {
        for (int counter = startSubscription; counter < endSubscription; counter++)
        {
            if (mRules[currentTask->mSource][counter] && mMediators[counter] != NULL)
            {

                currentTask->mSubscription = static_cast<PlasmaDataSubscription>(counter);
                if (currentTask->mUser != NULL && currentTask->mUser->GetUserId() != 0)
                {


                    mMediators[counter]->OnUserAdded(currentTask->mSource, static_cast<PlasmaDataSubscription>(counter), currentTask->mUser);
                }
                else
                {


                    mMediators[counter]->OnBatchAdd(currentTask->mSource, static_cast<PlasmaDataSubscription>(counter));
                }



                mediatorCalled = true;
                break;
            }
        }
    }

    if (!mediatorCalled)
    {
        currentTask->mCallback.Execute();
        mSyncTaskList.Remove(currentTask, true);
        if (mSyncTaskList.GetSize() > 0)
        {
            SyncComplete(PLASMA_USER_SUBSCRIPTION_PRESENCE, ERR_OK, true);
        }
    }
}
// 0x83374BD8
void PlasmaUserManagerImpl::RegisterMediator(PlasmaDataSubscription subscription, PlasmaUserMediator *mediator, DelayedFunctor *cb)
{
    mMediators[subscription] = mediator;




    for (int counter = PLASMA_USER_SOURCE_LOCAL; counter < PLASMA_USER_SOURCE_LOCAL_MASTER; counter++)
        Sync(static_cast<PlasmaUserSource>(counter), NULL, NULL, subscription);

    Sync(PLASMA_USER_SOURCE_LOCAL_MASTER, cb, NULL, subscription);
}
// 0x83374C80
void PlasmaUserManagerImpl::UnregisterMediator(PlasmaDataSubscription subscription)
{
    FESL_VERIFY(mMediators[subscription] != 0);
    mMediators[subscription] = NULL;
}

} // namespace Fesl
