// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationListOutcomeCollectionImpl: the outcomes of a change to an association list, built from an
/// association service result or from an association update notification.

#include "fesl/debug.h"
#include "fesl/internal/associationmanager/associationlistoutcomecollectionimpl.h"
#include "fesl/internal/associationmanager/associationmanagerimpl.h"
#include "fesl/internal/servicehubimpl.h"

namespace Fesl {

/**
  \brief Collects the outcomes of an add or delete request that concern one list owner.
  \param owner   The owner of the list the request changed.
  \param result  The association service's result, one outcome per (owner, member) request.

  Each outcome of the owner's becomes an AssociationListOutcomeImpl for the member; any failure sets IsInError.
*/
// 0x832904A8
AssociationListOutcomeCollectionImpl::AssociationListOutcomeCollectionImpl(const Owner *owner,
                                                                           const AssociationBaseResult *result)
    : mIsInError(false)
{
    AssociationManagerImpl *assocMgr =
        static_cast<AssociationManagerImpl *>(ServiceHubImpl::Instance()->GetAssociationManager());
    const AssociationRequestOutcome *outcome;
    const Owner *outcomeOwner;
    int errorCode;
    unsigned int numOutcomes = result->GetCount();
    mOutcomes.reserve(numOutcomes);
    for (unsigned int i = 0; i < numOutcomes; ++i)
    {
        outcome = result->GetByIndex(i);
        outcomeOwner = outcome->GetOwnerInfo(); // not used: the test below asks the outcome again
        if (*outcome->GetOwnerInfo() == *owner)
        {
            errorCode = assocMgr->TranslateErrorCode(outcome->GetErrorCode());
            mOutcomes.push_back(AssociationListOutcomeImpl(outcome->GetMemberInfo(), errorCode));
            if (errorCode != 0)
                mIsInError = true;
        }
    }
}

/// Collects the outcome of an association update notification: its member, without error.
// 0x83290680
AssociationListOutcomeCollectionImpl::AssociationListOutcomeCollectionImpl(
    const AssociationNotifyAssociationUpdateResult *result)
    : mIsInError(false)
{
    mOutcomes.push_back(AssociationListOutcomeImpl(result->GetMemberInfo(), 0));
}

/// The outcome at an index, or NULL when the index is out of range (reported through FESL_VERIFY).
// 0x83290740
const AssociationListOutcome *AssociationListOutcomeCollectionImpl::GetByIndex(unsigned int index) const
{
    if (index < mOutcomes.size())
        return &mOutcomes[index];

    FESL_VERIFY(false && "Index out of bounds!");
    return NULL;
}

/// The outcome for an associate (the same type and id), or NULL when there is none or associate is NULL.
/// \param associate  The associate to look for.
// 0x832907F8
const AssociationListOutcome *AssociationListOutcomeCollectionImpl::GetByAssociate(const Owner *associate) const
{
    if (associate != NULL)
    {
        for (unsigned int i = 0; i < mOutcomes.size(); ++i)
        {
            if (*associate == *mOutcomes[i].GetAssociate())
                return &mOutcomes[i];
        }
    }

    return NULL;
}

} // namespace Fesl
