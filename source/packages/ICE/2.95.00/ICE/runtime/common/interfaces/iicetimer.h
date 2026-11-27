// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE timer interface: the frame time and frame rate the ICE camera system runs on.

#ifndef ICE_RUNTIME_COMMON_INTERFACES_IICETIMER_H
#define ICE_RUNTIME_COMMON_INTERFACES_IICETIMER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

/// Frame timer ICE reads: the time elapsed over the last frame and the frame rate, updated once a
/// frame; implemented by the game (User_ICETimer, vtable 0x820A8DCC).
class ICETimer
{
public:
    static void *operator new(unsigned int, void *);

    // 0x82F63628
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICETimer");
    }

    static void operator delete(void *, void *);

    // 0x82A6AC68
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x82A6AC50
    ICETimer()
    {
    }

    // 0x82A6AC70
    virtual ~ICETimer()
    {
    }

    virtual float GetTimeElapsed() = 0;

    virtual float GetFrameRate() = 0;

    virtual void Update() = 0;
};

#endif // ICE_RUNTIME_COMMON_INTERFACES_IICETIMER_H
