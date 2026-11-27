// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IProp, the UCOM interface of a living world prop.

#ifndef INTERFACES_IPROP_H
#define INTERFACES_IPROP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace Sk8 {

/// UCOM interface of a living world prop: lets its owner move it.
struct IProp : public UCOM::IUnknown
{
    // 0x82AC9CB0
    static const char *_IName()
    {
        return "IProp";
    }

    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IProp()
    {
    }

private:
    IProp(const IProp &);

protected:
    // Registers the interface with owner under _IName.
    IProp(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IProp &operator=(const IProp &);

public:
    virtual void SetPropPosition(const rw::math::vpu::Vector3 &position) = 0;
};

} // namespace Sk8

#endif // INTERFACES_IPROP_H
