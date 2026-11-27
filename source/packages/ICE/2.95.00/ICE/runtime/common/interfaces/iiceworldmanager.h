// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE world manager interface: the world queries (collision, ground height) ICE cameras make.

#ifndef ICE_RUNTIME_COMMON_INTERFACES_IICEWORLDMANAGER_H
#define ICE_RUNTIME_COMMON_INTERFACES_IICEWORLDMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

namespace ICE {

struct Matrix4;
struct Vector3;

} // namespace ICE

/// Game side of the world queries ICE cameras make: segment collision with the world, resolving a
/// camera matrix against static and dynamic objects, ground elevation, and resets; implemented by
/// the game (User_ICEWorldManager, vtable 0x8220C798; its Reset, ResetEffects and GetGroundElevation
/// are stubs).
class ICEWorldManager
{
public:
    static void *operator new(unsigned int, void *);

    // 0x82F637E8
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEWorldManager");
    }

    static void operator delete(void *, void *);

    // 0x82F637F8
    static void operator delete(void *mem, unsigned int)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x82F57170
    ICEWorldManager()
    {
    }

    // 0x82F57188
    virtual ~ICEWorldManager()
    {
    }

    virtual void Reset() = 0;

    virtual void ResetEffects() = 0;

    virtual bool SegmentCollideWithWorld(const ICE::Vector3 *, const ICE::Vector3 *) = 0;

    virtual bool ResolveAgainstStaticObjects(ICE::Matrix4 *, const ICE::Vector3 *) = 0;

    virtual bool ResolveAgainstDynamicObjects(ICE::Matrix4 *, const ICE::Vector3 *, const ICE::Vector3 *) = 0;

    virtual float GetGroundElevation(float, const ICE::Vector3 *) = 0;
};

#endif // ICE_RUNTIME_COMMON_INTERFACES_IICEWORLDMANAGER_H
