// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationListType, the type of an association list (its association name, domain partition and flags).

#ifndef FESL_ASSOCIATIONMANAGER_ASSOCIATIONLISTTYPE_H
#define FESL_ASSOCIATIONMANAGER_ASSOCIATIONLISTTYPE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/domainpartition.h"

/// Size of an association name buffer, terminator included (AssociationListType::mAssociationName).
#define ASSOCIATION_TYPE_MAX_LENGTH 65

namespace Fesl {

/// Association types Fesl reserves for its own lists (friends, blocked players), which an AssociationListType
/// may not be named after (defined in the PlasmaSDK main bulk-build unit).
extern const char *ASSOCIATION_TYPE_FRIENDS;
extern const char *ASSOCIATION_TYPE_BLOCK_INVITE;
extern const char *ASSOCIATION_TYPE_BLOCK_TEXT;
extern const char *ASSOCIATION_TYPE_BLOCK_VOICE;

/// The type of an association list (172 bytes), e.g. a friends list: the association's name (at most 64
/// characters, validated by the constructors), the domain partition it lives in (the service hub's default one
/// when empty) and ListTypeFlags. The association manager subscribes to and looks up lists by type.
class AssociationListType
{
public:
    /// Flags of an association list type (mFlags).
    enum ListTypeFlags
    {
        FLAG_DEFAULT = 0,
        FLAG_MUTUAL_OPERATIONS = 1,
        FLAG_ALLOW_OWNER_IN_LIST = 2,
    };

protected:
    char mAssociationName[ASSOCIATION_TYPE_MAX_LENGTH];
    DomainPartition mDomainPartition;
    int mFlags;

public:
    AssociationListType(const AssociationListType &rhs);

    AssociationListType(const char *associationName, int flags, const DomainPartition *domainPartition);

    AssociationListType(const char *associationName, int flags);

    // 0x83293F20
    virtual ~AssociationListType()
    {
    }

    // 0x83294A18
    const char *GetAssociationName() const
    {
        return mAssociationName;
    }

    const DomainPartition *GetDomainPartition() const;

    // 0x83294B30
    bool IsMutualOperation() const
    {
        // Converted to bool without a compare: the binary only masks the bit (an explicit != 0 adds one).
        return mFlags & FLAG_MUTUAL_OPERATIONS;
    }

    // 0x83294A48
    int GetFlags() const
    {
        return mFlags;
    }

    bool operator==(const AssociationListType &rhs) const;

protected:
    bool ValidateAssociationName(const char *associationName) const;

    bool ValidateDomainPartition(const DomainPartition *domainPartition) const;
};

} // namespace Fesl

#endif // FESL_ASSOCIATIONMANAGER_ASSOCIATIONLISTTYPE_H
