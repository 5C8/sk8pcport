// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MessagePtr: reference-counted pointer to a memory card message.

#ifndef REALMEMCARD_CORE_MESSAGEPTR_H
#define REALMEMCARD_CORE_MESSAGEPTR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "memalloc.h"

namespace RealmcCore {

class IMessageProcessor;
class Message;

/// Reference-counted pointer to a Message (mpImpl): the copy constructor and operator= count the references with
/// atomic increments and release the old message; Apply hands the message to an IMessageProcessor; EMPTY_MESSAGE is a
/// shared empty pointer. Base of ResponsePtr.
class MessagePtr
{
protected:
    Message *mpImpl;

public:
    // 0x83A4E358
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    // 0x83A4FFE0
    static void *operator new(unsigned int size)
    {
        return AllocateMem("MessagePtr", size);
    }

    static void operator delete(void *, void *);

    // 0x83A51030
    static void operator delete(void *ptr, unsigned int size)
    {
        FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    MessagePtr(const Message *);

    MessagePtr(const MessagePtr &);

    MessagePtr();

    virtual ~MessagePtr();

    MessagePtr &operator=(const MessagePtr &);

    bool operator==(const Message *) const;

    bool operator==(const MessagePtr &) const;

    bool operator!=(const Message *) const;

    bool operator!=(const MessagePtr &) const;

    virtual void Apply(IMessageProcessor *) const;

    static const MessagePtr &EMPTY_MESSAGE();
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_MESSAGEPTR_H
