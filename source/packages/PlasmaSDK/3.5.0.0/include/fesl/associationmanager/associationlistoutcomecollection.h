// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationListOutcome and Fesl::AssociationListOutcomeCollection, the per-associate results of a change
/// to an association list, as AssociationManagerListener receives them.

#ifndef FESL_ASSOCIATIONMANAGER_ASSOCIATIONLISTOUTCOMECOLLECTION_H
#define FESL_ASSOCIATIONMANAGER_ASSOCIATIONLISTOUTCOMECOLLECTION_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class Owner;

/// The outcome of an association list change for one associate (implemented by AssociationListOutcomeImpl): the
/// associate and the error code of the request for it (0 when it succeeded).
class AssociationListOutcome
{
public:
    // 0x83294338
    virtual ~AssociationListOutcome()
    {
    }

    virtual const Owner *GetAssociate() const = 0;

    virtual int GetErrorCode() const = 0;

protected:
    AssociationListOutcome &operator=(const AssociationListOutcome &);
};

/// The outcomes of an association list change, one per associate (implemented by
/// AssociationListOutcomeCollectionImpl).
class AssociationListOutcomeCollection
{
public:
    // 0x83294600
    virtual ~AssociationListOutcomeCollection()
    {
    }

    virtual unsigned int GetCount() const = 0;

    virtual const AssociationListOutcome *GetByIndex(unsigned int index) const = 0;

    virtual const AssociationListOutcome *GetByAssociate(const Owner *associate) const = 0;

private:
    AssociationListOutcomeCollection &operator=(const AssociationListOutcomeCollection &);
};

} // namespace Fesl

#endif // FESL_ASSOCIATIONMANAGER_ASSOCIATIONLISTOUTCOMECOLLECTION_H
