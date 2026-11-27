// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationListType: the constructors (which validate the association name and the domain partition),
/// the domain partition lookup and the comparison of two list types.

#include "fesl/associationmanager/associationlisttype.h"
#include "fesl/debug.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/util.h"

#include <string.h>

namespace Fesl {

/**
  \brief Copies another association list type.
  \param rhs  The type to copy.

  DomainPartition has no default constructor: the partition is constructed empty, then the compiler-generated
  assignment copies every member from rhs.
*/
// 0x832908D0
AssociationListType::AssociationListType(const AssociationListType &rhs)
    : mDomainPartition("")
{
    *this = rhs;
}

/**
  \brief Creates a list type in the default domain partition.
  \param associationName  The association's name: shorter than ASSOCIATION_TYPE_MAX_LENGTH and not one of the
                          names Fesl reserves (see ValidateAssociationName); an invalid name is reported and
                          leaves the type's name empty.
  \param flags            ListTypeFlags.

  Validation failures are reported through FESL_VERIFY (logged, not fatal).
*/
// 0x83290930
AssociationListType::AssociationListType(const char *associationName, int flags)
    : mDomainPartition("")
    , mFlags(flags)
{
    mAssociationName[0] = '\0';

    if (!ValidateAssociationName(associationName))
        return;

    Utilities::StringCopy(mAssociationName, sizeof(mAssociationName), associationName);
    // mDomainPartition stays empty: GetDomainPartition then returns the service hub's default one.
}

/**
  \brief Creates a list type in the given domain partition.
  \param associationName  The association's name, validated as by the constructor without a domain partition.
  \param flags            ListTypeFlags.
  \param domainPartition  The domain partition the type's lists live in; must be neither NULL nor empty.

  The name and the partition are only taken when both are valid; otherwise the name stays empty and the
  partition empty, as if no partition had been given. Validation failures are reported through FESL_VERIFY
  (logged, not fatal).
  Unlike the copy constructor, the partition is copied with the plain DomainPartition assignment (a memberwise
  copy of the 99 bytes).
*/
// 0x832909D0
AssociationListType::AssociationListType(const char *associationName, int flags,
                                         const DomainPartition *domainPartition)
    : mDomainPartition("")
    , mFlags(flags)
{
    mAssociationName[0] = '\0';

    if (!ValidateAssociationName(associationName) || !ValidateDomainPartition(domainPartition))
        return;

    Utilities::StringCopy(mAssociationName, sizeof(mAssociationName), associationName);
    mDomainPartition = *domainPartition;
}

/**
  \brief The domain partition the type's lists live in.
  \return  The type's own partition, or the service hub's default one when the type's partition is empty.

  The default is looked up on every call, so a type follows changes of the default partition.
*/
// 0x83290AA8
const DomainPartition *AssociationListType::GetDomainPartition() const
{
    if (mDomainPartition.IsEmpty())
    {
        return ServiceHubImpl::Instance()->GetDefaultDomainPartition();
    }
    return &mDomainPartition;
}

/**
  \brief Checks that a name can be used as an association name.
  \param associationName  The name to check.
  \return                 true when the name is neither NULL nor empty, fits into mAssociationName and is not one
                          of the association types Fesl reserves (compared case-insensitively); otherwise the
                          failure is reported through FESL_VERIFY and false comes back.
*/
// 0x83290B20
bool AssociationListType::ValidateAssociationName(const char *associationName) const
{
    // Make sure it is neither NULL nor empty.
    if (associationName == NULL || associationName[0] == '\0')
    {
        FESL_VERIFY(false && "associationName param cannot be NULL or empty string.");
        return false;
    }

    // Make sure it fits into mAssociationName with its terminator.
    if (strlen(associationName) >= ASSOCIATION_TYPE_MAX_LENGTH)
    {
        FESL_VERIFY(false && "associationName is too long (can't fit into char buffer[ASSOCIATION_TYPE_MAX_LENGTH]!");
        return false;
    }

    if (stricmp(associationName, ASSOCIATION_TYPE_FRIENDS) == 0)
    {
        FESL_VERIFY(false && "associationName ASSOCIATION_TYPE_FRIENDS is reserved by Fesl!");
        return false;
    }

    if (stricmp(associationName, ASSOCIATION_TYPE_BLOCK_VOICE) == 0)
    {
        FESL_VERIFY(false && "associationName ASSOCIATION_TYPE_BLOCK_VOICE is reserved by Fesl!");
        return false;
    }

    if (stricmp(associationName, ASSOCIATION_TYPE_BLOCK_TEXT) == 0)
    {
        FESL_VERIFY(false && "associationName ASSOCIATION_TYPE_BLOCK_TEXT is reserved by Fesl!");
        return false;
    }

    if (stricmp(associationName, ASSOCIATION_TYPE_BLOCK_INVITE) == 0)
    {
        FESL_VERIFY(false && "associationName ASSOCIATION_TYPE_BLOCK_INVITE is reserved by Fesl!");
        return false;
    }

    return true;
}

/**
  \brief Checks that a domain partition can be given to a list type.
  \param domainPartition  The partition to check.
  \return                 true when it is neither NULL nor empty; otherwise the failure is reported through
                          FESL_VERIFY and false comes back.
*/
// 0x83290DE8
bool AssociationListType::ValidateDomainPartition(const DomainPartition *domainPartition) const
{
    if (domainPartition == NULL || domainPartition->IsEmpty())
    {
        FESL_VERIFY(false && " domainPartition cannot be NULL or empty!");
        return false;
    }

    return true;
}

/**
  \brief Compares two list types by association name and domain partition (the flags are not compared).
  \param rhs  The type to compare with.
  \return     true when the names are equal (compared case-insensitively) and so are the domain partitions
              (each side's own one, or the default one).
*/
// 0x83290E98
bool AssociationListType::operator==(const AssociationListType &rhs) const
{
    // Each side's partition is its own or the default one (GetDomainPartition).
    return stricmp(mAssociationName, rhs.mAssociationName) == 0 && *GetDomainPartition() == *rhs.GetDomainPartition();
}

} // namespace Fesl
