// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationListImpl: an association list's associates and the PlasmaUser references of its users, the
/// requests that change the list (made through the association manager) and the handling of their results.

#include "fesl/debug.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/associationmanager/associationlistimpl.h"
#include "fesl/internal/associationmanager/associationlistoutcomecollectionimpl.h"
#include "fesl/internal/associationmanager/associationmanagerimpl.h"
#include "fesl/internal/communicator/plasmausermanagerimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"

#include <string.h>

namespace Fesl {

/**
  \brief The default order of a list's associates (the compare function every list starts with): users by user
         name.
  \param a  The first associate.
  \param b  The second associate.
  \return   true when a sorts before b.

  Associates that are not two users the PlasmaUserManager knows are not expected here: they are reported
  through FESL_VERIFY (logged, not fatal) and ordered by Owner::operator< instead, which compares type, then
  id.
*/
// 0x8328F2E8
bool AssociationListImpl::DefaultSortCompare(const Owner &a, const Owner &b)
{
    // Two users: compare their names.
    if (a.GetType() == b.GetType() && a.GetType() == kOwnerTypeUser)
    {
        PlasmaUser *userA = HubSingle::Instance()->GetPlasmaUserManager()->GetById(a.GetId());
        PlasmaUser *userB = HubSingle::Instance()->GetPlasmaUserManager()->GetById(b.GetId());

        if (userA != NULL && userB != NULL)
        {
            return strcmp(userA->GetUsername(), userB->GetUsername()) < 0;
        }
    }

    // Anything else: order by type and id.
    FESL_VERIFY(false && "Warning, default sort function didn't expect non-players (sorting by id)...");
    return a < b;
}

/**
  \brief Creates an empty list of the given owner and type, sorted with DefaultSortCompare.
  \param owner     The list's owner (copied).
  \param listType  The list's type (copied).
*/
// 0x8328F4B8
AssociationListImpl::AssociationListImpl(const Owner *owner, const AssociationListType *listType)
    : mType(*listType)
{
    mIsDestructing = false;
    mOwner = *owner;
    mSortFunc = DefaultSortCompare;
    mMaxListSize = -1;
}

/**
  \brief Cancels the list's pending association transactions and releases its users' PlasmaUser references.
*/
// 0x8328F5B0
AssociationListImpl::~AssociationListImpl()
{
    // A cancelled transaction still calls back (LoadListCallback): let it know that the list is going away.
    mIsDestructing = true;
    TransactorImpl *assocTransactorImpl =
        static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAssociationService()->GetTransactor());
    if (assocTransactorImpl != NULL)
    {
        assocTransactorImpl->CancelByTransactorObject(this);
    }

    ClearList();
}

/**
  \brief Sets the order of the list's associates, and sorts the list again when it changes.
  \param func  The compare function; NULL restores DefaultSortCompare.
*/
// 0x8328F680
void AssociationListImpl::SetSortCompareFunction(bool (*func)(const Owner &, const Owner &))
{
    if (func == NULL)
        func = DefaultSortCompare;

    if (mSortFunc != func)
    {
        mSortFunc = func;
        Sort();
    }
}

/**
  \brief The associate at an index of the sorted list.
  \param index  The index, below GetCount().
  \return       The associate, or NULL when the index is out of range (reported through FESL_VERIFY).
*/
// 0x8328F6F8
const Owner *AssociationListImpl::GetByIndex(unsigned int index) const
{
    if (index < mAssociates.size())
        return &mAssociates[index];

    FESL_VERIFY(false && "Index out of bounds!");
    return NULL;
}

/**
  \brief The service hub's association manager (an AssociationManagerImpl).
*/
// 0x8328F7B0
AssociationManagerImpl *AssociationListImpl::GetAssociationManagerImpl()
{
    return static_cast<AssociationManagerImpl *>(HubSingle::Instance()->GetAssociationManager());
}

/// Asks the association manager to add numAssociates owners to the list; the listeners hear the outcome
/// (AssociationManagerListener::OnAssociationsAdded).
// 0x8328F808
void AssociationListImpl::Add(const Owner *associates, unsigned int numAssociates)
{
    // The list changes when the outcome arrives (HandleAssociatesAdded).
    GetAssociationManagerImpl()->AddAssociates(this, associates, numAssociates);
}

/// Asks the association manager to delete numAssociates owners from the list; the listeners hear the outcome
/// (AssociationManagerListener::OnAssociationsDeleted).
// 0x8328F850
void AssociationListImpl::Delete(const Owner *associates, unsigned int numAssociates)
{
    // The list changes when the outcome arrives (HandleAssociatesDeleted).
    GetAssociationManagerImpl()->DeleteAssociates(this, associates, numAssociates);
}

/// Asks the association manager to delete every associate of the list; the listeners hear the outcome
/// (AssociationManagerListener::OnAssociationsDeleted).
// 0x8328F898
void AssociationListImpl::DeleteAll()
{
    AllocNamePusher tempMemPusher("AssociationListImpl::DeleteAll");

    // DeleteAssociates gets a copy of the list's owners in temporary memory (the list itself changes when the
    // outcome arrives, in HandleAssociatesDeleted).
    unsigned int numAssociates = mAssociates.size();
    Owner *associates = static_cast<Owner *>(
        AllocatorImpl::InternalInstance()->Alloc(numAssociates * sizeof(Owner), ALLOCATION_TYPE_TEMPORARY_USE));

    for (unsigned int i = 0; i < numAssociates; ++i)
    {
        new (&associates[i]) Owner(mAssociates[i].GetId(), mAssociates[i].GetType());
    }

    GetAssociationManagerImpl()->DeleteAssociates(this, associates, numAssociates);

    for (unsigned int i = 0; i < numAssociates; ++i)
    {
        associates[i].~Owner();
    }
    AllocatorImpl::InternalInstance()->Free(associates, ALLOCATION_TYPE_TEMPORARY_USE);
}

/**
  \brief Asks the association manager to load the list again; the listeners hear the outcome
         (AssociationManagerListener::OnListLoaded).

  A subscribed list (IsSubscribed) is kept up to date by the server: refreshing it does nothing and is reported
  through FESL_VERIFY (logged, not fatal).
*/
// 0x8328FA50
void AssociationListImpl::Refresh()
{
    if (IsSubscribed())
    {
        FESL_VERIFY(false && "warning: trying to refresh a list you're already subscribed to... This is a no-op.");
        return;
    }

    // Not subscribed: load the associations again.
    GetAssociationManagerImpl()->LoadList(this);
}

/// Whether an owner is in the list (an associate with the same type and id).
/// \param associate  The owner to look for.
// 0x8328FB00
bool AssociationListImpl::IsAssociate(const Owner *associate) const
{
    AssociatesContainer::const_iterator iter = plasma_eastl::find(mAssociates.begin(), mAssociates.end(), *associate);

    return iter != mAssociates.end();
}

/// Whether the list is subscribed: the server keeps the local user's own lists up to date, while the lists of
/// other owners are loaded on request (Refresh).
// 0x8328FB80
bool AssociationListImpl::IsSubscribed() const
{
    // Subscribed lists are the ones the local user owns.
    return mOwner.GetType() == kOwnerTypeUser
        && mOwner.GetId() == HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId();
}

/// Creates the PlasmaUser of an associate that is a user, with the association list as a source, and gives it the
/// XUID the association service reported. Returns the user, or NULL when the associate is not a user.
// 0x8328FC68
PlasmaUserImpl *AssociationListImpl::CreatePlasmaUser(const AssociationOwnerInfo *associateInfo)
{
    // Only users have a PlasmaUser.
    if (associateInfo->GetType() != kOwnerTypeUser)
        return NULL;

    PlasmaUserManagerImpl *userMgrImpl =
        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager());
    PlasmaUserImpl *userImpl =
        userMgrImpl->CreateUser(PLASMA_USER_SOURCE_ASSOCIATION_LIST, associateInfo->GetName(), associateInfo->GetId());
    if (associateInfo->GetXuid() != 0)
        userImpl->SetXuid(associateInfo->GetXuid());
    return userImpl;
}

/// Releases the reference an associate's PlasmaUser holds for the association list (CreatePlasmaUser), when the
/// associate is a user the user manager knows.
// 0x8328FD58
void AssociationListImpl::ReleasePlasmaUser(const Owner *associate)
{
    // Only users have a PlasmaUser.
    if (associate->GetType() != kOwnerTypeUser)
        return;

    PlasmaUserManagerImpl *userMgrImpl =
        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager());
    if (userMgrImpl != NULL)
    {
        PlasmaUserImpl *userImpl = static_cast<PlasmaUserImpl *>(userMgrImpl->GetById(associate->GetId()));
        if (userImpl != NULL)
        {
            userMgrImpl->ReleaseUser(PLASMA_USER_SOURCE_ASSOCIATION_LIST, userImpl);
        }
    }
}

/**
  \brief Empties the list.

  Each user in the list first releases the PlasmaUser reference it holds for the list (ReleasePlasmaUser).
  Called before the list is loaded again (HandleListLoaded) and when it is destroyed.
*/
// 0x8328FE18
void AssociationListImpl::ClearList()
{
    unsigned int numAssociates = mAssociates.size();
    for (unsigned int i = 0; i < numAssociates; ++i)
    {
        ReleasePlasmaUser(&mAssociates[i]);
    }

    mAssociates.clear();
}

/**
  \brief Completion callback of the transaction that loads the list (AssociationManagerImpl::LoadList).
  \param res       The transaction.
  \param userData  Unused.

  Hands the result to the association manager, unless the list cancelled the transaction in its destructor.
*/
// 0x8328FEB0
void AssociationListImpl::LoadListCallback(Transaction *res, void *userData)
{
    // CancelByTransactorObject still calls back, with kTransactionErrorCancelled: the list is going away then,
    // so there is nothing to load.
    if (res->GetErrorCode() == kTransactionErrorCancelled && mIsDestructing)
        return;

    GetAssociationManagerImpl()->HandleListLoaded(res, this);
}

/**
  \brief Replaces the list's associates with the ones the association service returned.
  \param result  The result of the GetAssociations transaction.

  Releases the PlasmaUsers of the previous associates, creates those of the new ones (each queued for a
  synchronization of its data), records the maximum list size and sorts the list.
*/
// 0x8328FF28
void AssociationListImpl::HandleListLoaded(const AssociationGetAssociationsResult *result)
{
    PlasmaUserManagerImpl *userMgrImpl =
        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager());
    unsigned int numAssociates = result->GetCount();
    ClearList();
    mAssociates.reserve(numAssociates);
    mMaxListSize = result->GetMaxListSize();

    // Each associate is added as an Owner; a user also gets its PlasmaUser, queued for a synchronization of its
    // data (all subscriptions).
    const AssociationOwnerInfo *associateInfo;
    for (unsigned int i = 0; i < numAssociates; ++i)
    {
        associateInfo = result->GetByIndex(i);

        PlasmaUserImpl *user = CreatePlasmaUser(associateInfo);
        mAssociates.push_back(*associateInfo);

        if (user != NULL)
        {
            userMgrImpl->Sync(PLASMA_USER_SOURCE_ASSOCIATION_LIST, NULL, user, -1);
        }
    }

    Sort();
}

/// Adds the associates whose addition succeeded and that are not in the list yet, then passes the outcomes and
/// translatedErrorCode on to the listeners (AssociationManagerListener::OnAssociationsAdded).
/// \param outcomeCollection    The outcome of the request for each associate.
/// \param translatedErrorCode  The request's error code (AssociationManagerImpl::TranslateErrorCode).
// 0x83290088
void AssociationListImpl::HandleAssociatesAdded(const AssociationListOutcomeCollection *outcomeCollection,
                                                int translatedErrorCode)
{
    PlasmaUserManagerImpl *userMgrImpl =
        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager());
    const AssociationListOutcomeImpl *outcomeImpl;
    const AssociationOwnerInfo *associateInfo;

    unsigned int numAdditions = outcomeCollection->GetCount();
    mAssociates.reserve(numAdditions + mAssociates.size());

    // Each new associate that is a user also gets its PlasmaUser.
    for (unsigned int i = 0; i < numAdditions; ++i)
    {
        outcomeImpl = static_cast<const AssociationListOutcomeImpl *>(outcomeCollection->GetByIndex(i));
        associateInfo = outcomeImpl->GetAssociateInfo();
        if (outcomeImpl->GetErrorCode() == 0 && !IsAssociate(associateInfo))
        {
            CreatePlasmaUser(associateInfo);
            mAssociates.push_back(*associateInfo);
        }
    }

    // Queue a synchronization of the data of the list's users, the new ones included (all subscriptions).
    userMgrImpl->Sync(PLASMA_USER_SOURCE_ASSOCIATION_LIST, NULL, NULL, -1);

    Sort();

    GetAssociationManagerImpl()->GetDispatcher()->Dispatch(&AssociationManagerListener::OnAssociationsAdded,
        static_cast<const AssociationList *>(this), outcomeCollection, translatedErrorCode);
}

/// Removes the associates whose deletion succeeded, passes the outcomes and translatedErrorCode on to the
/// listeners (AssociationManagerListener::OnAssociationsDeleted), then releases the removed users' PlasmaUsers.
// 0x83290290
void AssociationListImpl::HandleAssociatesDeleted(const AssociationListOutcomeCollection *outcomeCollection,
                                                  int translatedErrorCode)
{
    const AssociationListOutcome *outcome;

    // Remove the associates whose deletion succeeded; their PlasmaUsers stay until the listeners have seen the
    // outcomes.
    unsigned int numDeletions = outcomeCollection->GetCount();
    for (unsigned int i = 0; i < numDeletions; ++i)
    {
        outcome = outcomeCollection->GetByIndex(i);
        if (outcome->GetErrorCode() == 0)
        {
            const Owner &associate = *outcome->GetAssociate();
            AssociatesContainer::iterator iter = plasma_eastl::find(mAssociates.begin(), mAssociates.end(), associate);
            if (iter != mAssociates.end())
            {
                mAssociates.erase(iter);
            }
        }
    }

    Sort();

    GetAssociationManagerImpl()->GetDispatcher()->Dispatch(&AssociationManagerListener::OnAssociationsDeleted,
        static_cast<const AssociationList *>(this), outcomeCollection, translatedErrorCode);
    // The listeners have seen the removed associates: now release their users.
    for (unsigned int i = 0; i < numDeletions; ++i)
    {
        outcome = outcomeCollection->GetByIndex(i);
        if (outcome->GetErrorCode() == 0)
        {
            ReleasePlasmaUser(outcome->GetAssociate());
        }
    }
}

} // namespace Fesl
