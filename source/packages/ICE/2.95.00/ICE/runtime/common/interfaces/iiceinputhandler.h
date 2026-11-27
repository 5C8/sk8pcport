// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE input handler interface: how the ICE editor reads joypad actions from the game.

#ifndef ICE_RUNTIME_COMMON_INTERFACES_IICEINPUTHANDLER_H
#define ICE_RUNTIME_COMMON_INTERFACES_IICEINPUTHANDLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

/// One editor input: the joypad action (ICE::eJoyAtion) and its value.
struct ICEAction
{
    int mId;
    float mValue;
};

/// Interface the ICE editor reads its input through, one action at a time; implemented by the game
/// (User_ICEInputHandler, which queues ICEActions from the pad).
class ICEInputHandler
{
public:
    static void *operator new(unsigned int, void *);

    // 0x82A69178
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEInputHandler");
    }

    static void operator delete(void *, void *);

    // 0x82A691A0
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x82A69188
    ICEInputHandler()
    {
    }

    // 0x82A691A8
    virtual ~ICEInputHandler()
    {
    }

    virtual void GetInput(int &id, float &value) = 0;

    virtual bool HasMoreInputs() = 0;

    virtual void ClearProcessedInput() = 0;

    virtual void InitializeInputs() = 0;

    virtual void UpdateInput() = 0;
};

#endif // ICE_RUNTIME_COMMON_INTERFACES_IICEINPUTHANDLER_H
