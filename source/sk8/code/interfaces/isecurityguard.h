// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ISecurityGuard, the UCOM interface of a security guard pedestrian.

#ifndef INTERFACES_ISECURITYGUARD_H
#define INTERFACES_ISECURITYGUARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace Sk8 {

/// UCOM interface of a security guard pedestrian (Sk8::SecurityGuard): it has no methods of its own; querying
/// it tells whether an entity is a security guard.
struct ISecurityGuard : public UCOM::IUnknown
{
    // 0x82B22628
    static const char *_IName()
    {
        return "ISecurityGuard";
    }

    // Inlined only (no copy in the binary).
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // Inlined only (no copy in the binary).
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~ISecurityGuard()
    {
    }

private:
    ISecurityGuard(const ISecurityGuard &);

protected:
    // Inlined only (no copy in the binary).
    // Registers the interface with owner under _IName.
    ISecurityGuard(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const ISecurityGuard &operator=(const ISecurityGuard &);
};

} // namespace Sk8

#endif // INTERFACES_ISECURITYGUARD_H
