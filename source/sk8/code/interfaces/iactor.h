// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IActor, the UCOM interface of an actor entity (Sk8::Actor): local-player test and position.

#ifndef INTERFACES_IACTOR_H
#define INTERFACES_IACTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"
#include "rw/math/vpu/vector3.h"

#include <xtl.h>
#include <xobjbase.h>
#include "interfaces/ischeduler.h"
namespace Sk8 {

/// UCOM interface of an actor: whether it is the local player, and its world position.
struct IActor : public UCOM::IUnknown
{
    // 0x82A3A690
    static const char *_IName()
    {
        return "IActor";
    }

    // 0x82A3A6A0
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82A3F0C0
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IActor()
    {
    }

protected:
    // 0x82A3F0E0
    // Registers the interface with owner under _IName.
    IActor(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

public:
    virtual bool IsLocalPlayer() const = 0;

    virtual rw::math::vpu::Vector3 GetPosition() const = 0;
};

} // namespace Sk8

#endif // INTERFACES_IACTOR_H
