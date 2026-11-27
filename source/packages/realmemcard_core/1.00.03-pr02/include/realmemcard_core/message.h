// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::Message: the reference counted base of the memory-card messages (the message processor
/// interface is in messageprocessor.h, the allocator in memalloc.h, the object manager in core_object_manager.h).

#ifndef REALMEMCARD_CORE_MESSAGE_H
#define REALMEMCARD_CORE_MESSAGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "memalloc.h"
#include "core_object_manager.h" // ObjectManager lived here in the generated tree; its users include message.h
#include "messageprocessor.h"
#include "refcount.h"

namespace RealmcCore {

class Message;
class MessageClear;
class MessagePtr;
class MessageString;
class MessageTrc;
class Response;
class ResponsePtr;

/// Base class of the memory-card messages; Apply hands the message to an IMessageProcessor.
class Message : public RefCount
{
public:
    static void *operator new(unsigned int, void *);

    // 0x83A4FFF0
    static void *operator new(unsigned int size)
    {
        return AllocateMem("Message", size);
    }

    static void operator delete(void *, void *);

    // 0x83A50F28
    static void operator delete(void *ptr, unsigned int size)
    {
        FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    Message();

    virtual ~Message();

    virtual void Apply(IMessageProcessor *) const;
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_MESSAGE_H
