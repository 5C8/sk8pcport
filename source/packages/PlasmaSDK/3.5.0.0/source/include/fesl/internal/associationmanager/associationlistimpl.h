// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationListImpl, the association manager's implementation of an association list.

#ifndef FESL_INTERNAL_ASSOCIATIONMANAGER_ASSOCIATIONLISTIMPL_H
#define FESL_INTERNAL_ASSOCIATIONMANAGER_ASSOCIATIONLISTIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/sort.h"
#include "eastl/vector.h"
#include "fesl/owner.h"
#include "fesl/associationmanager/associationlist.h"
#include "fesl/associationmanager/associationlisttype.h"
#include "fesl/internal/heapstore.h"

namespace Fesl {

class AssociationGetAssociationsResult;
class AssociationListOutcomeCollection;
class AssociationManagerImpl;
class AssociationOwnerInfo;
class PlasmaUserImpl;
class Transaction;

/// Implementation of AssociationList (224 bytes): the owner and type of the list, its associates (sorted with
/// mSortFunc, DefaultSortCompare unless the game sets its own) and the maximum list size the server reported.
/// Requests go through the AssociationManagerImpl, which hands the results back (HandleListLoaded,
/// HandleAssociatesAdded/Deleted). Every user in the list holds a PlasmaUser reference of the association list
/// source while it is listed.
class AssociationListImpl : public AssociationList, public HeapStore
{
    typedef plasma_eastl::vector<Owner,plasma_eastl::allocator> AssociatesContainer;
protected:
    Owner mOwner;
    AssociationListType mType;
    bool (*mSortFunc)(const Owner &, const Owner &);
    bool mIsDestructing;
    int mMaxListSize;
    plasma_eastl::vector<Owner,plasma_eastl::allocator> mAssociates;

private:
    AssociationListImpl &operator=(const AssociationListImpl &);

public:
    AssociationListImpl(const Owner *owner, const AssociationListType *listType);

    virtual ~AssociationListImpl();

    // 0x83293CB0
    virtual const Owner *GetOwner() const
    {
        return &mOwner;
    }

    // 0x83293CE0
    virtual const AssociationListType *GetType() const
    {
        return &mType;
    }

    // 0x83293D10
    virtual int GetMaxSize() const
    {
        return mMaxListSize;
    }

    virtual void Add(const Owner *associates, unsigned int numAssociates);

    virtual void Delete(const Owner *associates, unsigned int numAssociates);

    virtual void DeleteAll();

    virtual void Refresh();

    // 0x83293D40
    virtual unsigned int GetCount() const
    {
        return mAssociates.size();
    }

    virtual const Owner *GetByIndex(unsigned int index) const;

    virtual bool IsAssociate(const Owner *associate) const;

    virtual void SetSortCompareFunction(bool (*func)(const Owner &, const Owner &));

    // 0x83293D78
    virtual SortCompareFunction GetSortCompareFunction() const
    {
        return mSortFunc;
    }

    // 0x83293DA8
    virtual void Sort()
    {
        plasma_eastl::sort(mAssociates.begin(), mAssociates.end(), mSortFunc);
    }

    void HandleListLoaded(const AssociationGetAssociationsResult *result);

    void HandleAssociatesAdded(const AssociationListOutcomeCollection *outcomeCollection, int translatedErrorCode);

    void HandleAssociatesDeleted(const AssociationListOutcomeCollection *outcomeCollection, int translatedErrorCode);

    void InitializeAssociations(AssociationGetAssociationsResult *result);

    bool IsSubscribed() const;

    void LoadListCallback(Transaction *res, void *userData);

protected:
    AssociationManagerImpl *GetAssociationManagerImpl();

    PlasmaUserImpl *CreatePlasmaUser(const AssociationOwnerInfo *associateInfo);

    void ReleasePlasmaUser(const Owner *associate);

    void ClearList();

    static bool DefaultSortCompare(const Owner &a, const Owner &b);
};

} // namespace Fesl

#endif // FESL_INTERNAL_ASSOCIATIONMANAGER_ASSOCIATIONLISTIMPL_H
