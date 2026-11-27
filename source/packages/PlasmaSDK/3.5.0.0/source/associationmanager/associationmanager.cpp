// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationManagerImpl: the association manager. It loads association lists (subscribed for the local user,
/// looked up for other owners) with GetAssociations transactions, adds and deletes associates with
/// AddAssociations/DeleteAssociations transactions, applies the server's association update notifications and
/// reports the results to the AssociationManagerListeners.

#include "eastl/map.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/debug.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/associationmanager/associationlistimpl.h"
#include "fesl/internal/associationmanager/associationlistoutcomecollectionimpl.h"
#include "fesl/internal/associationmanager/associationmanagerimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"

namespace Fesl {

enum
{
    kAssociationTxnTimeoutMillis = 10000,   ///< How long an association transaction may take.
    kInitialListCapacity = 32,              ///< mLists' initial capacity (HandleListLoaded warns when it has to grow).
    kInitialPendingListCapacity = 8         ///< mPendingLists' initial capacity.
};

/// Creates the association manager of the service hub.
/// \param sh  The service hub.
// 0x83290F38
Manager *CreateAssociationManager(ServiceHubImpl *sh)
{
    return new AssociationManagerImpl(sh);
}

/// Creates the manager of a service hub and registers it for the server's association update notifications.
// 0x83290FA8
AssociationManagerImpl::AssociationManagerImpl(ServiceHubImpl *shi)
    : mLastInternalError(0), mServiceHubImpl(shi)
{
    mServiceHubImpl->GetAssociationService()->GetTransactor()->SetAsyncCallback(
        ASSOCIATION_TXN_NOTIFY_ASSOCIATION_UPDATE, _OnNotifyAssociationUpdate, this);
    mLists.reserve(kInitialListCapacity);
    mPendingLists.reserve(kInitialPendingListCapacity);
}

/// Cancels the manager's pending association transactions and deletes its lists, loaded and loading.
// 0x832910F8
AssociationManagerImpl::~AssociationManagerImpl()
{
    TransactorImpl *assocTransactorImpl =
        static_cast<TransactorImpl *>(mServiceHubImpl->GetAssociationService()->GetTransactor());
    if (assocTransactorImpl != NULL)
    {
        assocTransactorImpl->CancelByTransactorObject(this);
    }

    AssociationListContainer::iterator iter = mLists.begin();
    AssociationListContainer::iterator end = mLists.end();
    while (iter != end)
    {
        delete *iter;
        ++iter;
    }

    iter = mPendingLists.begin();
    end = mPendingLists.end();
    while (iter != end)
    {
        delete *iter;
        ++iter;
    }

    mServiceHubImpl = NULL;
}

/**
  \brief Whether the server keeps lists of a type up to date for this client (a subscription), which it does only
         in the service hub's default domain partition.
  \param listType  The list type.
  \return          true when the list type's domain partition is the default one's domain and, if it has a
                   sub-domain, also the default one's sub-domain.
*/
// 0x832912F0
bool AssociationManagerImpl::CanSubscribeToDomainPartition(const AssociationListType *listType) const
{
    const DomainPartition *defaultDomainPartition = mServiceHubImpl->GetDefaultDomainPartition();
    const DomainPartition *listDomainPartition = listType->GetDomainPartition();

    if (!listDomainPartition->IsSameDomain(defaultDomainPartition))
        return false;

    if (listDomainPartition->HasSubDomain() && !listDomainPartition->IsSameSubDomain(defaultDomainPartition))
        return false;

    return true;
}

/**
  \brief Reports a failed list load to the listeners (OnListLoaded) later, from the transactor's error queue, not
         from within the call that failed.
  \param theList  The list concerned (NULL when there is none).
  \param err      One of the association manager's error codes.
*/
// 0x832913B8
void AssociationManagerImpl::DispatchDelayedLoadListError(const AssociationList *theList, int err)
{
    TransactorImpl *transactorImpl =
        static_cast<TransactorImpl *>(mServiceHubImpl->GetAssociationService()->GetTransactor());
    transactorImpl->QueueError(err, this, &AssociationManagerImpl::LoadListErrorCallback,
                               const_cast<AssociationList *>(theList));
}

/// Subscribes to a list of the local user: loads it, and the server keeps it up to date. Failures (no list type, a
/// domain partition without list updates, no local user) are reported through FESL_VERIFY and then to the listeners
/// (OnListLoaded), as are those of LoadList.
/// \param listType  The type of the list to subscribe to.
// 0x83291468
void AssociationManagerImpl::SubscribeList(const AssociationListType *listType)
{
    if (listType == NULL)
    {
        FESL_VERIFY(listType != NULL);
        DispatchDelayedLoadListError(NULL, kAssociationErrorInvalidListType);
        return;
    }

    // The server sends list updates only for lists in the default domain partition (and sub-domain); other lists
    // have to be looked up.
    if (!CanSubscribeToDomainPartition(listType))
    {
        FESL_VERIFY(false && "Can't subscribe to this list because domainPartition prevents async list updates... Use LookupList instead.");
        DispatchDelayedLoadListError(NULL, kAssociationErrorNoSubscription);
        return;
    }

    PlasmaUser *localUser = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser();
    if (localUser == NULL)
    {
        FESL_VERIFY(localUser != NULL && "Error: cannot call AssociationManager::SubscribeList when there's no local user.");
        DispatchDelayedLoadListError(NULL, kAssociationErrorInvalidOwner);
        return;
    }

    // The local user's list.
    Owner localOwner(localUser);
    LoadList(listType, &localOwner);
}

/**
  \brief Loads the current state of a list of another owner (the server does not keep it up to date: Refresh
         loads it again).
  \param listType   The list's type.
  \param listOwner  The list's owner.

  The local user's own lists are subscribed to instead (SubscribeList), unless their domain partition gets no list
  updates from the server.
  Failures (no list type or owner, a list of the local user that could be subscribed to instead) are reported
  through FESL_VERIFY and then to the listeners (OnListLoaded), as are those of LoadList.
*/
// 0x83291678
void AssociationManagerImpl::LookupList(const AssociationListType *listType, const Owner *listOwner)
{
    if (listType == NULL)
    {
        FESL_VERIFY(listType != NULL);
        DispatchDelayedLoadListError(NULL, kAssociationErrorInvalidListType);
        return;
    }

    if (listOwner == NULL)
    {
        FESL_VERIFY(listOwner != NULL);
        DispatchDelayedLoadListError(NULL, kAssociationErrorInvalidOwner);
        return;
    }

    // A list of the local user is looked up only where it cannot be subscribed to (see
    // CanSubscribeToDomainPartition).
    Owner localOwner(mServiceHubImpl->GetPlasmaUserManager()->GetLocalUser());
    if (*listOwner == localOwner
        && CanSubscribeToDomainPartition(listType))
    {
        FESL_VERIFY(false && "Error: use SubscribeList when getting a list owned by the local player.");
        DispatchDelayedLoadListError(NULL, kAssociationErrorUseSubscribeList);
        return;
    }

    LoadList(listType, listOwner);
}

/**
  \brief Creates a list of an owner and type and starts loading it (it stays in mPendingLists until loaded).
  \param listType   The list's type.
  \param listOwner  The list's owner.
  A list that is already loaded or loading is reported through FESL_VERIFY and then to the listeners (OnListLoaded).
*/
// 0x83291890
void AssociationManagerImpl::LoadList(const AssociationListType *listType, const Owner *listOwner)
{
    AssociationListImpl *foundList = GetAssociationListImpl(listType, listOwner);
    if (foundList != NULL)
    {
        // Already loaded (the listeners hear of it as a failed load of that list).
        FESL_VERIFY(false && "Warning: Trying to lookup or subscribe to a list that you've already got!");
        DispatchDelayedLoadListError(foundList, kAssociationErrorListLoaded);
        return;
    }

    // Still loading?
    foundList = GetPendingAssociationListImpl(listType, listOwner);
    if (foundList != NULL)
    {
        FESL_VERIFY(false && "Warning: Trying to lookup or subscribe to a list that's already loading!");
        DispatchDelayedLoadListError(foundList, kAssociationErrorListLoading);
        return;
    }

    // A new list, loading until HandleListLoaded moves it to mLists.
    AssociationListImpl *newList = new AssociationListImpl(listOwner, listType);
    mPendingLists.push_back(newList);

    LoadList(newList);
}

/**
  \brief Sends the GetAssociations transaction that loads a list; the list's LoadListCallback receives the result.
  \param theList  The list (loading, or loaded and refreshed).

  The transaction's buffer is on the stack: the transactor keeps its own copy of the request. A list that is
  destroyed while the transaction runs cancels it (AssociationListImpl::~AssociationListImpl), and its callback then
  ignores the result.
*/
// 0x83291A38
void AssociationManagerImpl::LoadList(AssociationListImpl *theList)
{
    char txnBuffer[ASSOCIATION_TXN_GET_ASSOCIATIONS_SIZE];

    Transaction ft(txnBuffer, sizeof(txnBuffer));
    AssociationService *assocService = mServiceHubImpl->GetAssociationService();
    assocService->GetAssociations(&ft, theList->GetType()->GetAssociationName(), theList->GetOwner(),
                                  theList->GetType()->GetDomainPartition());

    assocService->GetTransactor()->Nonblock(&ft, theList, &AssociationListImpl::LoadListCallback, NULL,
                                            kAssociationTxnTimeoutMillis);
}

/**
  \brief Takes the result of a list's GetAssociations transaction (through AssociationListImpl::LoadListCallback).
  \param res      The transaction.
  \param theList  The list: it moves from mPendingLists to mLists (or is deleted after LoadListErrorCallback when the
                  transaction failed), takes the associates, and the listeners hear of it (OnListLoaded).
*/
// 0x83291BA0
void AssociationManagerImpl::HandleListLoaded(Transaction *res, AssociationListImpl *theList)
{
    // A refreshed list is not pending.
    AssociationListContainer::iterator iter = plasma_eastl::find(mPendingLists.begin(), mPendingLists.end(), theList);
    if (iter != mPendingLists.end())
    {
        mPendingLists.erase(iter);
    }

    AssociationGetAssociationsResult result(res);
    if (res->IsInError())
    {
        LoadListErrorCallback(res, theList);
        delete theList;
        return;
    }

    if (mLists.size() == mLists.capacity())
    {
        Debug::Instance()->Log("Warning: AssociationManager resizing the associationList container... don't forget to drop lists that are no longer needed!");
    }
    mLists.push_back(theList);

    theList->HandleListLoaded(&result);
    int translatedErrorCode = TranslateErrorCode(0);
    mDispatcher.Dispatch(&AssociationManagerListener::OnListLoaded, static_cast<const AssociationList *>(theList),
                         translatedErrorCode);
}

/**
  \brief Reports a failed list load to the listeners (OnListLoaded), with the translated error code.

  Called by HandleListLoaded for a failed GetAssociations transaction, and by the transactor for the errors
  DispatchDelayedLoadListError queued.
  \param res   The failed transaction (or the error DispatchDelayedLoadListError queued).
  \param data  The list concerned, or NULL.
*/
// 0x83291D80
void AssociationManagerImpl::LoadListErrorCallback(Transaction *res, void *data)
{
    FESL_VERIFY(res->IsInError());
    const AssociationList *theList = static_cast<const AssociationList *>(data);
    int translatedErrorCode = TranslateErrorCode(res->GetErrorCode());
    FESL_VERIFY(false && "error in GetAssociationsCallback");
    mDispatcher.Dispatch(&AssociationManagerListener::OnListLoaded, theList, translatedErrorCode);
}

/// Asks the association service to add numAssociates owners to a list (AssociationList::Add). The outcome comes back
/// through AddAssociatesCallback, as does a refused request (no associates, or the list's owner in a list without
/// FLAG_ALLOW_OWNER_IN_LIST), which is reported through FESL_VERIFY first.
/// \param theList        The list.
/// \param associates     The owners to add.
/// \param numAssociates  How many there are.
// 0x83291EA8
void AssociationManagerImpl::AddAssociates(const AssociationListImpl *theList, const Owner *associates,
                                           unsigned int numAssociates)
{
    AllocNamePusher tempMemPusher("AssociationManagerImpl::AddAssociates");

    if (theList == NULL)
    {
        // Nothing to report to.
        FESL_VERIFY(theList != NULL);
        return;
    }

    AssociationService *assocService = mServiceHubImpl->GetAssociationService();
    // The callback rebuilds the list type from the result and these flags.
    void *userData = reinterpret_cast<void *>(theList->GetType()->GetFlags());

    if (associates == NULL || numAssociates == 0)
    {
        FESL_VERIFY(false && "calling AssociationList::Add with no associates...");
        TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(assocService->GetTransactor());
        transactorImpl->QueueError(kAssociationErrorNoAssociates, this, &AssociationManagerImpl::AddAssociatesCallback, userData);
        return;
    }

    // The list's owner may be in the list only when its type allows it.
    bool disallowOwnerInList = (theList->GetType()->GetFlags() & AssociationListType::FLAG_ALLOW_OWNER_IN_LIST) == 0;
    if (disallowOwnerInList)
    {
        const Owner &listOwner = *theList->GetOwner();
        for (unsigned int i = 0; i < numAssociates; ++i)
        {
            if (associates[i] == listOwner)
            {
                // The whole request is refused.
                FESL_VERIFY(false && "Trying to add the list's owner to his list when FLAG_ALLOW_OWNER_IN_LIST is not set...");
                TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(assocService->GetTransactor());
                transactorImpl->QueueError(kAssociationErrorOwnerInList, this, &AssociationManagerImpl::AddAssociatesCallback, userData);
                return;
            }
        }
    }

    AssociationRequest *associatesRequests = AllocAssociationRequestArray(theList, associates, numAssociates);

    unsigned int txnBufferSize = assocService->GetAddAssociationsTxnBufferSize(numAssociates);
    char *txnBuffer = static_cast<char *>(AllocatorImpl::InternalInstance()->Alloc(txnBufferSize, ALLOCATION_TYPE_TEMPORARY_USE));
    Transaction ft(txnBuffer, txnBufferSize);

    assocService->AddAssociations(&ft, theList->GetType()->GetAssociationName(), associatesRequests, numAssociates,
                                  theList->GetType()->GetDomainPartition());
    assocService->GetTransactor()->Nonblock(&ft, this, &AssociationManagerImpl::AddAssociatesCallback, userData,
                                            kAssociationTxnTimeoutMillis);

    // The transaction has encoded the requests and keeps its own copy of the buffer.
    FreeAssocationRequestArray(associatesRequests, numAssociates);
    AllocatorImpl::InternalInstance()->Free(txnBuffer, ALLOCATION_TYPE_TEMPORARY_USE);
}

/// Completion callback of an AddAssociations transaction (userData: the list type's flags): hands the outcomes to the
/// lists concerned (ProcessAssociationBaseResult), or tells the listeners of the failure (OnAssociationsAdded).
// 0x83292338
void AssociationManagerImpl::AddAssociatesCallback(Transaction *res, void *userData)
{
    if (res->IsInError())
    {
        // The request failed as a whole: there are no outcomes, nor a list to give them to.
        FESL_VERIFY(false && "error in AddAssociationsCallback");
        int translatedErrorCode = TranslateErrorCode(res->GetErrorCode());

        mDispatcher.Dispatch(&AssociationManagerListener::OnAssociationsAdded, static_cast<const AssociationList *>(NULL),
                             static_cast<const AssociationListOutcomeCollection *>(NULL), translatedErrorCode);
        return;
    }

    AssociationBaseResult result(res);

    // The result names the association type and domain partition; the flags come from the request.
    int listFlags = reinterpret_cast<int>(userData);
    AssociationListType listType(result.GetAssociationType(), listFlags, result.GetDomainPartition());

    ProcessAssociationBaseResult(&result, &listType, true);
}

/// Asks the association service to delete numAssociates owners from a list (AssociationList::Delete, DeleteAll). The
/// outcome comes back through DeleteAssociatesCallback, as does a request without associates, which is reported
/// through FESL_VERIFY first.
/// \param theList        The list.
/// \param associates     The owners to delete.
/// \param numAssociates  How many there are.
// 0x83292498
void AssociationManagerImpl::DeleteAssociates(const AssociationListImpl *theList, const Owner *associates,
                                              unsigned int numAssociates)
{
    AllocNamePusher tempMemPusher("AssociationManagerImpl::DeleteAssociates");

    if (theList == NULL)
    {
        // Nothing to report to.
        FESL_VERIFY(theList != NULL);
        return;
    }

    AssociationService *assocService = mServiceHubImpl->GetAssociationService();
    // The callback rebuilds the list type from the result and these flags.
    void *userData = reinterpret_cast<void *>(theList->GetType()->GetFlags());
    if (associates == NULL || numAssociates == 0)
    {
        FESL_VERIFY(false && "calling AssociationList::Delete with no associates...");
        TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(assocService->GetTransactor());
        transactorImpl->QueueError(kAssociationErrorNoAssociates, this, &AssociationManagerImpl::DeleteAssociatesCallback, userData);
        return;
    }

    AssociationRequest *associatesRequests = AllocAssociationRequestArray(theList, associates, numAssociates);

    // The buffer is sized as for an AddAssociations transaction, which encodes the same requests.
    unsigned int txnBufferSize = assocService->GetAddAssociationsTxnBufferSize(numAssociates);
    char *txnBuffer = static_cast<char *>(AllocatorImpl::InternalInstance()->Alloc(txnBufferSize, ALLOCATION_TYPE_TEMPORARY_USE));
    Transaction ft(txnBuffer, txnBufferSize);

    assocService->DeleteAssociations(&ft, theList->GetType()->GetAssociationName(), associatesRequests, numAssociates,
                                     theList->GetType()->GetDomainPartition());
    assocService->GetTransactor()->Nonblock(&ft, this, &AssociationManagerImpl::DeleteAssociatesCallback, userData,
                                            kAssociationTxnTimeoutMillis);

    // The transaction has encoded the requests and keeps its own copy of the buffer.
    FreeAssocationRequestArray(associatesRequests, numAssociates);
    AllocatorImpl::InternalInstance()->Free(txnBuffer, ALLOCATION_TYPE_TEMPORARY_USE);
}

/**
  \brief Completion callback of a DeleteAssociations transaction: hands the outcomes to the lists concerned
         (ProcessAssociationBaseResult), or tells the listeners of the failure (OnAssociationsDeleted).
  \param res       The transaction.
  \param userData  The list type's flags (DeleteAssociates).
*/
// 0x832927E8
void AssociationManagerImpl::DeleteAssociatesCallback(Transaction *res, void *userData)
{
    if (res->IsInError())
    {
        // The request failed as a whole: there are no outcomes, nor a list to give them to.
        FESL_VERIFY(false && "error in DeleteAssociationsCallback");
        int translatedErrorCode = TranslateErrorCode(res->GetErrorCode());

        mDispatcher.Dispatch(&AssociationManagerListener::OnAssociationsDeleted,
                             static_cast<const AssociationList *>(NULL),
                             static_cast<const AssociationListOutcomeCollection *>(NULL), translatedErrorCode);
        return;
    }

    AssociationBaseResult result(res);

    // The result names the association type and domain partition; the flags come from the request.
    int listFlags = reinterpret_cast<int>(userData);
    AssociationListType listType(result.GetAssociationType(), listFlags, result.GetDomainPartition());

    ProcessAssociationBaseResult(&result, &listType, false);
}

/// Hands the outcomes of an AddAssociations (isAddResult) or DeleteAssociations result to the lists of listType they
/// concern: the outcomes are grouped by owner, and each loaded list of one of the owners gets its group
/// (AssociationListImpl::HandleAssociatesAdded/Deleted, with kAssociationErrorSomeFailed when any of them failed).
// 0x83292948
void AssociationManagerImpl::ProcessAssociationBaseResult(AssociationBaseResult *result,
                                                          const AssociationListType *listType, bool isAddResult)
{
    plasma_eastl::map<Owner, AssociationListOutcomeCollectionImpl *> listOwnerMap;
    const Owner *listOwner;
    for (unsigned int i = 0; i < result->GetCount(); ++i)
    {
        listOwner = result->GetByIndex(i)->GetOwnerInfo();
        if (listOwnerMap.find(*listOwner) == listOwnerMap.end())
        {
            // The collection takes every outcome of this owner.

            listOwnerMap[*listOwner] = new AssociationListOutcomeCollectionImpl(listOwner, result);
        }
    }

    plasma_eastl::map<Owner, AssociationListOutcomeCollectionImpl *>::iterator iter;
    AssociationListOutcomeCollectionImpl *listOutcomeCollection;
    int translatedErrorCode;
    for (iter = listOwnerMap.begin(); iter != listOwnerMap.end(); ++iter)
    {
        listOwner = &iter->first;
        listOutcomeCollection = iter->second;
        AssociationListImpl *curList = GetAssociationListImpl(listType, listOwner);

        if (curList != NULL)
        {
            translatedErrorCode = listOutcomeCollection->IsInError() ? kAssociationErrorSomeFailed : 0;

            if (isAddResult)
            {
                // The list adds the associates whose addition succeeded and tells the listeners.
                curList->HandleAssociatesAdded(listOutcomeCollection, translatedErrorCode);
            }
            else
            {
                curList->HandleAssociatesDeleted(listOutcomeCollection, translatedErrorCode);
            }
        }

        // Owners without a loaded list (e.g. the members of mutual requests) get nothing.
        delete listOutcomeCollection;
    }
}

/// Builds the requests of an add or delete, one (list owner, associate) per associate, in temporary memory.
/// \param theList        The list (its owner and type).
/// \param associates     The associates (numAssociates of them).
/// \return               The requests; FreeAssocationRequestArray releases them.
// 0x83292BE0
AssociationRequest *AssociationManagerImpl::AllocAssociationRequestArray(const AssociationList *theList,
                                                                         const Owner *associates, unsigned int numAssociates)
{
    AllocNamePusher tempMemPusher("AssociationManagerImpl::AllocAssociationRequestArray");

    const Owner *listOwner = theList->GetOwner();
    bool mutualOperations = theList->GetType()->IsMutualOperation();
    const Owner *listAssociate;

    AssociationRequest *associatesRequests = static_cast<AssociationRequest *>(
        AllocatorImpl::InternalInstance()->Alloc(numAssociates * sizeof(AssociationRequest), ALLOCATION_TYPE_TEMPORARY_USE));
    for (unsigned int i = 0; i < numAssociates; ++i)
    {
        listAssociate = &associates[i];

        new (&associatesRequests[i]) AssociationRequest(listOwner, listAssociate, mutualOperations);
    }

    return associatesRequests;
}

/// Destroys and frees the numRequests requests AllocAssociationRequestArray built.
/// \param associatesRequests  The requests.
// 0x83292D68
void AssociationManagerImpl::FreeAssocationRequestArray(AssociationRequest *associatesRequests, unsigned int numRequests)
{
    // They were constructed in place (AllocAssociationRequestArray): destroy them one by one.
    for (unsigned int i = 0; i < numRequests; ++i)
    {
        associatesRequests[i].~AssociationRequest();
    }

    AllocatorImpl::InternalInstance()->Free(associatesRequests, ALLOCATION_TYPE_TEMPORARY_USE);
}

/// The loaded list at an index, or NULL when the index is out of range (reported through FESL_VERIFY).
/// \param index  The index, below GetAssociationListCount().
// 0x83292E10
AssociationList *AssociationManagerImpl::GetAssociationListByIndex(unsigned int index) const
{
    if (index < mLists.size())
        return mLists[index];

    FESL_VERIFY(false && "Index out of bounds!");
    return NULL;
}
// 0x83292EC8
void AssociationManagerImpl::DropList(const AssociationList *list)
{
    FESL_VERIFY(list != NULL);
    if (list != NULL)
    {
        AssociationListContainer::iterator iter = plasma_eastl::find(mLists.begin(), mLists.end(), list);
        if (iter == mLists.end())
        {
            FESL_VERIFY(false && "couldn't drop list (not loaded)");
            return;
        }
        // A loaded list (one GetAssociationListBy... returned): delete it.
        delete *iter;
        mLists.erase(iter);
    }
}

/// The loaded list of a type and owner (NULL as the owner: the local user), or NULL.
// 0x83293068
AssociationList *AssociationManagerImpl::GetAssociationListByType(const AssociationListType *listType, const Owner *listOwner) const
{
    return GetAssociationListImpl(listType, listOwner);
}

/// Maps an error code of the association service or of a transaction to the association manager's code for the
/// listeners (0 and the manager's own codes pass through), and records it as the last internal error.
// 0x832930A8
int AssociationManagerImpl::TranslateErrorCode(int errorCode)
{
    mLastInternalError = errorCode;
    switch (errorCode)
    {
        case 23001:
            return kAssociationErrorInvalidOwner;
        case 23002:
            return kAssociationErrorNoAssociates;
        case 23003:
            return kAssociationErrorService23003;
        case 23004:
            return kAssociationErrorService23004;
        case 23005:
        case 23006:
            return kAssociationErrorService23005;
        // Failed transactions (the transactor's ERR_REQUEST_IN_ERROR -103, ERR_BAD_SERVICE_STATE -105, ...).
        case 99:
        case -100:
        case -103:
        case kTransactionErrorCancelled:
        case -105:
        case -109:
            return kAssociationErrorTransaction;
        default:
            return errorCode;
    }
}

/// Finds a loaded list of a type and owner (NULL as listOwner: the local user). Returns NULL when there is none, or,
/// reported through FESL_VERIFY, when listType is NULL or listOwner is NULL without a local user.
// 0x83293500
AssociationListImpl *AssociationManagerImpl::GetAssociationListImpl(const AssociationListType *listType,
                                                                    const Owner *listOwner) const
{
    if (listType == NULL)
    {
        FESL_VERIFY(listType != NULL && "Calling GetAssociationList with NULL listType!");
        return NULL;
    }

    Owner targetOwner;
    if (listOwner != NULL)
    {
        targetOwner = *listOwner;
    }
    else
    {
        // The local user's list.
        PlasmaUser *localUser = mServiceHubImpl->GetPlasmaUserManager()->GetLocalUser();
        if (localUser == NULL)
        {
            FESL_VERIFY(localUser != NULL && "Calling GetAssociationList with NULL listOwner when localUser is undefined!");
            return NULL;
        }

        targetOwner.SetType(kOwnerTypeUser);
        targetOwner.SetId(localUser->GetUserId());
    }

    // Look for the list of the owner and type.
    AssociationListContainer::const_iterator iter;
    AssociationListContainer::const_iterator end = mLists.end();
    AssociationListImpl *currentList;
    for (iter = mLists.begin(); iter != end; ++iter)
    {
        currentList = *iter;

        if (*currentList->GetOwner() == targetOwner && *currentList->GetType() == *listType)
        {
            return currentList;
        }
    }

    return NULL;
}

/**
  \brief Finds a list that is loading, as GetAssociationListImpl finds a loaded one.
  \param listType   The list's type.
  \param listOwner  The list's owner; NULL stands for the local user.
  \return           The list, or NULL when it is not loading; a NULL listType, or a NULL listOwner without a local
                    user, is reported through FESL_VERIFY.
*/
// 0x832937C8
AssociationListImpl *AssociationManagerImpl::GetPendingAssociationListImpl(const AssociationListType *listType,
                                                                           const Owner *listOwner) const
{
    if (listType == NULL)
    {
        FESL_VERIFY(listType != NULL && "Calling GetAssociationList with NULL listType!");
        return NULL;
    }

    Owner targetOwner;
    if (listOwner != NULL)
    {
        targetOwner = *listOwner;
    }
    else
    {
        // The local user's list.
        PlasmaUser *localUser = mServiceHubImpl->GetPlasmaUserManager()->GetLocalUser();
        if (localUser == NULL)
        {
            FESL_VERIFY(localUser != NULL && "Calling GetAssociationList with NULL listOwner when localUser is undefined!");
            return NULL;
        }

        targetOwner.SetType(kOwnerTypeUser);
        targetOwner.SetId(localUser->GetUserId());
    }

    // Look for the list of the owner and type.
    AssociationListContainer::const_iterator iter;
    AssociationListContainer::const_iterator end = mPendingLists.end();
    AssociationListImpl *currentList;
    for (iter = mPendingLists.begin(); iter != end; ++iter)
    {
        currentList = *iter;

        if (*currentList->GetOwner() == targetOwner && *currentList->GetType() == *listType)
        {
            return currentList;
        }
    }

    return NULL;
}

/**
  \brief The transactor's callback for the server's association update notifications (set by the constructor).
  \param txn                     The NotifyAssociationUpdate transaction.
  \param associationManagerImpl  The manager.
*/
// 0x83293A90
void AssociationManagerImpl::_OnNotifyAssociationUpdate(Transaction *txn, void *associationManagerImpl)
{
    static_cast<AssociationManagerImpl *>(associationManagerImpl)->OnNotifyAssociationUpdate(txn);
}

/// Applies a NotifyAssociationUpdate transaction of the server (an associate added to or deleted from a subscribed
/// list of the local user) to the loaded list, which tells the listeners (as if the change had been requested here,
/// with error 0).
/// \param txn  The transaction (one in error is reported through FESL_VERIFY and ignored).
// 0x83293AC0
void AssociationManagerImpl::OnNotifyAssociationUpdate(Transaction *txn)
{
    if (txn->IsInError())
    {
        FESL_VERIFY(false && "Error: got invalid OnNotifyAssociationUpdate txn from server...");

        return;
    }

    AssociationNotifyAssociationUpdateResult result(txn);
    AssociationListType listType(result.GetAssociationType(), AssociationListType::FLAG_DEFAULT, result.GetDomainPartition());
    AssociationListImpl *theList = GetAssociationListImpl(&listType, NULL);
    if (theList != NULL)
    {
        AssociationListOutcomeCollectionImpl outcomes(&result);

        switch (result.GetOperation())
        {
            case AssociationNotifyAssociationUpdateResult::OPERATION_ADDED:
                // The outcome of the notified associate, without error.
                theList->HandleAssociatesAdded(&outcomes, 0);
                break;

            case AssociationNotifyAssociationUpdateResult::OPERATION_DELETED:
                theList->HandleAssociatesDeleted(&outcomes, 0);
                break;

            default:
                FESL_VERIFY(false && "SDK ERROR: Unknown NotifyAssociationUpdate Operation encountered!");
                return;
        }
    }
}

} // namespace Fesl
