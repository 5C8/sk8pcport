// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Owner: the owner of Plasma data built from a user, and the order of owners.

#include "fesl/communicator/plasmauser.h"
#include "fesl/owner.h"

#include <stddef.h>
namespace Fesl {
/**
  \brief A user owner: type kOwnerTypeUser with the user's id (id 0 when there is no user).
*/
// 0x83231180
Owner::Owner(const PlasmaUser *plasmaUser)
{
    SetType(kOwnerTypeUser);
    if (plasmaUser == NULL)
        SetId(0);
    else
        SetId(plasmaUser->GetUserId());
}
// 0x83231200
bool Owner::operator<(const Owner &rhs) const
{
    if (mType < rhs.mType) // by type first, then by id
        return true;
    if (mType > rhs.mType)
        return false;
    else
        return mId < rhs.mId;
}

} // namespace Fesl
