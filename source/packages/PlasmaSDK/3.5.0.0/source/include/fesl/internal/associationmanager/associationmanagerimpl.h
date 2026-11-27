// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationManagerImpl: the association manager behind Fesl::AssociationManager.

#ifndef FESL_INTERNAL_ASSOCIATIONMANAGER_ASSOCIATIONMANAGERIMPL_H
#define FESL_INTERNAL_ASSOCIATIONMANAGER_ASSOCIATIONMANAGERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/associationmanager/associationmanager.h"
#include "fesl/associationmanager/associationmanagerlistener.h"
#include "fesl/internal/dispatcher.h"
#include "fesl/internal/heapstore.h"

namespace Fesl {

class AssociationBaseResult;
class AssociationList;
class AssociationListImpl;
class AssociationListType;
class AssociationRequest;
class Owner;
class ServiceHubImpl;
class Transaction;

/// The association manager: loads, subscribes to and drops the association lists (the associates of one list
/// type and owner; mLists, with mPendingLists still loading), adds and deletes associates through association
/// transactions, follows the server's association update notices, and reports the results to its listeners
/// (mDispatcher). Created by CreateAssociationManager.
class AssociationManagerImpl : public AssociationManager, public HeapStore
{
    typedef plasma_eastl::vector<AssociationListImpl *,plasma_eastl::allocator> AssociationListContainer;
protected:
    int mLastInternalError;
    Dispatcher<AssociationManagerListener,8> mDispatcher;
    ServiceHubImpl *mServiceHubImpl;
    plasma_eastl::vector<AssociationListImpl *,plasma_eastl::allocator> mLists;
    plasma_eastl::vector<AssociationListImpl *,plasma_eastl::allocator> mPendingLists;

public:
    AssociationManagerImpl(ServiceHubImpl *shi);

    virtual ~AssociationManagerImpl();

    // 0x83294818
    virtual void AddListener(AssociationManagerListener *listener)
    {
        mDispatcher.AddListener(listener);
    }

    // 0x83294850
    virtual void RemoveListener(AssociationManagerListener *listener)
    {
        mDispatcher.RemoveListener(listener);
    }

    virtual void SubscribeList(const AssociationListType *listType);

    virtual void LookupList(const AssociationListType *listType, const Owner *listOwner);

    virtual void DropList(const AssociationList *list);

    // 0x83294888
    virtual unsigned int GetAssociationListCount() const
    {
        return mLists.size();
    }

    virtual AssociationList *GetAssociationListByIndex(unsigned int index) const;

    virtual AssociationList *GetAssociationListByType(const AssociationListType *listType, const Owner *listOwner) const;

    // 0x832948C0
    virtual int GetLastInternalError() const
    {
        return mLastInternalError;
    }

protected:
    void LoadList(const AssociationListType *listType, const Owner *listOwner);

public:
    void LoadList(AssociationListImpl *theList);

    void HandleListLoaded(Transaction *res, AssociationListImpl *theList);

    void LoadListErrorCallback(Transaction *res, void *data);

    void AddAssociates(const AssociationListImpl *theList, const Owner *associates, unsigned int numAssociates);

    void AddAssociatesCallback(Transaction *res, void *userData);

    void DeleteAssociates(const AssociationListImpl *theList, const Owner *associates, unsigned int numAssociates);

    void DeleteAssociatesCallback(Transaction *res, void *userData);

    int TranslateErrorCode(int errorCode);

    // 0x832940A0
    Dispatcher<AssociationManagerListener,8> *GetDispatcher()
    {
        return &mDispatcher;
    }

    static void *operator new(unsigned int, void *);

    // 0x832947E0
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "AssociationManagerImpl");
    }

    static void *operator new[](unsigned int);

protected:
    static void _OnNotifyAssociationUpdate(Transaction *txn, void *associationManagerImpl);

    void OnNotifyAssociationUpdate(Transaction *txn);

    AssociationListImpl *GetAssociationListImpl(const AssociationListType *listType, const Owner *listOwner) const;

    AssociationListImpl *GetPendingAssociationListImpl(const AssociationListType *listType, const Owner *listOwner) const;

    void DispatchDelayedLoadListError(const AssociationList *theList, int err);

    AssociationRequest *AllocAssociationRequestArray(const AssociationList *theList, const Owner *associates, unsigned int numAssociates);

    void FreeAssocationRequestArray(AssociationRequest *associatesRequests, unsigned int numRequests);

    void ProcessAssociationBaseResult(AssociationBaseResult *result, const AssociationListType *listType, bool isAddResult);

    bool CanSubscribeToDomainPartition(const AssociationListType *listType) const;
};

} // namespace Fesl

#endif // FESL_INTERNAL_ASSOCIATIONMANAGER_ASSOCIATIONMANAGERIMPL_H
