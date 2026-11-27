// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE camera interface: the game camera the ICE runtime drives.

#ifndef ICE_RUNTIME_COMMON_INTERFACES_IICECAMERA_H
#define ICE_RUNTIME_COMMON_INTERFACES_IICECAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

namespace ICE {

struct Matrix4;
struct Vector3;

} // namespace ICE

/// Interface of the game camera ICE drives (implemented by the game): the camera mover sets its matrix,
/// field of view (16-bit angle), target distance and simulation time multiplier, and reads back its
/// position and direction.
class ICECamera
{
public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICECamera");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICECamera()
    {
    }

    virtual ~ICECamera()
    {
    }

    virtual void Reset() = 0;

    virtual void SetSimTimeMultiplier(float) = 0;

    virtual void SetFieldOfView(unsigned short) = 0;

    virtual unsigned short GetFieldOfView() const = 0;

    virtual void SetCameraMatrix(const ICE::Matrix4 &, float) = 0;

    virtual const ICE::Vector3 *GetPosition() const = 0;

    virtual const ICE::Vector3 *GetDirection() const = 0;

    virtual void SetTargetDistance(float) = 0;
};

#endif // ICE_RUNTIME_COMMON_INTERFACES_IICECAMERA_H
