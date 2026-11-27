// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE camera anchor interface: the object an ICE camera is placed relative to.

#ifndef ICE_RUNTIME_COMMON_INTERFACES_IICEANCHOR_H
#define ICE_RUNTIME_COMMON_INTERFACES_IICEANCHOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

namespace ICE {

struct Matrix4;
struct Vector3;

} // namespace ICE

/// What an ICE camera is anchored to: its orientation, position, velocity and acceleration, supplied by
/// the game (User_ICECameraAnchor, vtable 0x820A8DF8).
class ICECameraAnchor
{
public:
    static void *operator new(unsigned int, void *);

    // 0x82F63608
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICECameraAnchor");
    }

    static void operator delete(void *, void *);

    // 0x82A6ADE8
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x82A6ADD0
    ICECameraAnchor()
    {
    }

    // 0x82A6ADF0
    virtual ~ICECameraAnchor()
    {
    }

    virtual const ICE::Matrix4 *GetOrientation() const = 0;

    virtual const ICE::Vector3 *GetPosition() const = 0;

    virtual const ICE::Vector3 *GetVelocity() const = 0;

    virtual const ICE::Vector3 *GetAcceleration() const = 0;
};

#endif // ICE_RUNTIME_COMMON_INTERFACES_IICEANCHOR_H
