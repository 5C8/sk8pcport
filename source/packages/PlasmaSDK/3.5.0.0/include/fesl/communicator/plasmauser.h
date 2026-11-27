// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlasmaUser, the interface of a user as the communicator hands it out: presence, name, user id,
/// list references and the platform ids (XUID, PS3 NP id).

#ifndef FESL_COMMUNICATOR_PLASMAUSER_H
#define FESL_COMMUNICATOR_PLASMAUSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "commuser.h"
#include "communicatortypes.h"
#include "fesl/ps3types.h"

namespace Fesl {

/// A Plasma user (implemented by PlasmaUserImpl): its presence (CommPresenceUser), name and user id, the
/// reference count and list membership (PlasmaUserSource), and its XUID or PS3 NP id where known.
class PlasmaUser : public CommPresenceUser
{
public:
    // 0x8337A170
    virtual ~PlasmaUser()
    {
    }

    virtual const char *GetUsername() const = 0;

    virtual __int64 GetUserId() const = 0;

    virtual int GetReference() const = 0;

    virtual bool IsType(PlasmaUserSource) const = 0;

    virtual bool GetXuid(unsigned __int64 *) const = 0;

    virtual unsigned __int64 GetXuid() const = 0;

    virtual bool GetSceNpId(SceNpId *) const = 0;
};

} // namespace Fesl

#endif // FESL_COMMUNICATOR_PLASMAUSER_H
