// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MessageClear: the message that clears the message on display.

#ifndef REALMEMCARD_CORE_MESSAGE_CLEAR_H
#define REALMEMCARD_CORE_MESSAGE_CLEAR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "message.h"

namespace RealmcCore {

/// Message asking the game to take the message on display (a MessageTrc) off the screen.
class MessageClear : public Message
{
public:
    static void *operator new(unsigned int, void *);

    // 0x83A5AB50
    static void *operator new(unsigned int size)
    {
        return AllocateMem("MessageClear", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5AC40
    static void operator delete(void *ptr, unsigned int size)
    {
        FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5AC48
    virtual void Apply(IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // The constructor (0x83A5AC00) and the virtual destructor (0x83A5AC68) are implicit.
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_MESSAGE_CLEAR_H
