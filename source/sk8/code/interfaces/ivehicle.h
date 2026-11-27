// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IVehicle, the UCOM interface that marks a living world vehicle's component object.

#ifndef INTERFACES_IVEHICLE_H
#define INTERFACES_IVEHICLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace Sk8 {

/// UCOM interface of a living world vehicle (Sk8::Vehicle): no methods of its own, it only
/// registers the vehicle under "IVehicle" so other components can find it through its UCOM object.
struct IVehicle : public UCOM::IUnknown
{
    // 0x82AC8730
    static const char *_IName()
    {
        return "IVehicle";
    }

    // 0x82AC8740
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82B27628
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IVehicle()
    {
    }

private:
    IVehicle(const IVehicle &);

protected:
    // 0x82B27648
    // Registers the interface with owner under _IName.
    IVehicle(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IVehicle &operator=(const IVehicle &);
};

} // namespace Sk8

#endif // INTERFACES_IVEHICLE_H
