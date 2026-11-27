// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IAreaLock, the UCOM interface that marks a living world area lock prop.

#ifndef INTERFACES_IAREALOCK_H
#define INTERFACES_IAREALOCK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"

#include <xobjbase.h>
#include "trigger/triggervolumeutils.h"
namespace Sk8 {

/// UCOM interface of an area lock (the AreaLock prop); it has no methods of its own, so finding the interface
/// on an object is the test.
struct IAreaLock : public UCOM::IUnknown
{
    // 0x82B244F0
    static const char *_IName()
    {
        return "IAreaLock";
    }

    // 0x82B24500
    static const char *(*_IHandle())()
    {
        return IAreaLock::_IName;
    }

    // 0x82B24510
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IAreaLock()
    {
    }

private:
    IAreaLock(const IAreaLock &);

protected:
    // 0x82B24530
    // Registers the interface with owner under _IName.
    IAreaLock(UCOM::Object *owner)
        : UCOM::IUnknown(owner, IAreaLock::_IName)
    {
    }

private:
    const IAreaLock &operator=(const IAreaLock &);
};

} // namespace Sk8

#endif // INTERFACES_IAREALOCK_H
