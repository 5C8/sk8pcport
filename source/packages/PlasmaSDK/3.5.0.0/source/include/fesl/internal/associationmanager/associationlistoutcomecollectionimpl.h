// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationListOutcomeCollectionImpl: the per-associate outcomes of a change to an association list (adding
/// or removing members), built from the association service's results.

#ifndef FESL_INTERNAL_ASSOCIATIONMANAGER_ASSOCIATIONLISTOUTCOMECOLLECTIONIMPL_H
#define FESL_INTERNAL_ASSOCIATIONMANAGER_ASSOCIATIONLISTOUTCOMECOLLECTIONIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/vector.h"
#include "fesl/associationmanager/associationlistoutcomecollection.h"
#include "fesl/internal/associationservice.h"
#include "fesl/internal/heapstore.h"

namespace Fesl {

class Owner;

/// The outcome of an association list change for one associate (88 bytes): a copy of the associate's owner info and
/// the (translated) error code of the request for it.
class AssociationListOutcomeImpl : public AssociationListOutcome, public HeapStore
{
    AssociationOwnerInfo mAssociateInfo;
    int mErrorCode;

public:
    // 0x83294288
    AssociationListOutcomeImpl(const AssociationOwnerInfo *associateInfo, int errorCode)
        : mAssociateInfo(*associateInfo),
          mErrorCode(errorCode)
    {
    }

    // 0x832942F0
    virtual ~AssociationListOutcomeImpl()
    {
    }

    // 0x832943B8
    virtual const Owner *GetAssociate() const
    {
        return &mAssociateInfo;
    }

    // 0x832940D0
    const AssociationOwnerInfo *GetAssociateInfo() const
    {
        return &mAssociateInfo;
    }

    // 0x83294418
    virtual int GetErrorCode() const
    {
        return mErrorCode;
    }

    // 0x83297C90
    AssociationListOutcomeImpl &operator=(const AssociationListOutcomeImpl &rhs)
    {
        mAssociateInfo = rhs.mAssociateInfo;
        mErrorCode = rhs.mErrorCode;
        return *this;
    }
};

/// Implementation of AssociationListOutcomeCollection (24 bytes): the outcomes of an association list change, one
/// per associate (from the request outcomes of an AssociationBaseResult that belong to the list's owner, or from an
/// update notification); IsInError tells whether the request failed as a whole.
class AssociationListOutcomeCollectionImpl : public AssociationListOutcomeCollection, public HeapStore
{
    plasma_eastl::vector<AssociationListOutcomeImpl,plasma_eastl::allocator> mOutcomes;
    bool mIsInError;

    AssociationListOutcomeCollectionImpl &operator=(const AssociationListOutcomeCollectionImpl &);

public:
    AssociationListOutcomeCollectionImpl(const AssociationNotifyAssociationUpdateResult *result);

    AssociationListOutcomeCollectionImpl(const Owner *owner, const AssociationBaseResult *result);

    // 0x832944E0
    virtual unsigned int GetCount() const
    {
        return mOutcomes.size();
    }

    virtual const AssociationListOutcome *GetByIndex(unsigned int index) const;

    virtual const AssociationListOutcome *GetByAssociate(const Owner *associate) const;

    // 0x83294AD8
    bool IsInError() const
    {
        return mIsInError;
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_ASSOCIATIONMANAGER_ASSOCIATIONLISTOUTCOMECOLLECTIONIMPL_H
