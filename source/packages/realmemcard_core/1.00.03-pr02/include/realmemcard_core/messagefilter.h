// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MessageFilter: the base class of the memory card message filters.

#ifndef REALMEMCARD_CORE_MESSAGEFILTER_H
#define REALMEMCARD_CORE_MESSAGEFILTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "responseptr.h"
#include "task_state.h"

namespace RealmcCore {

class MessagePtr;
class MessageTrc;
class Response;

/// Base class of the memory card message filters: FilterMessage lets the message apply itself to the filter and returns the
/// response (RESPONSE_CONTINUE unless a ProcessMessage overload set another); every ProcessMessage overload does nothing.
class MessageFilter : public IMessageProcessor
{
protected:
    MemcardState *mState;
    ResponsePtr mResponse;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A4F320
    static void *operator new(unsigned int size)
    {
        return AllocateMem("MessageFilter", size);
    }

    static void operator delete(void *, void *);

    // 0x83A51E00
    static void operator delete(void *ptr, unsigned int size)
    {
        FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    MessageFilter(MemcardState *state);

    virtual ~MessageFilter();

    static const ResponsePtr &RESPONSE_CONTINUE();

    virtual ResponsePtr FilterMessage(const MessagePtr &message);

    virtual void Reset();

    // The ProcessMessage overloads do nothing and were defined in the class: the binary emits them on demand
    // right after the constructor that first references the vtable, not with messagefilter.cpp's other leaf
    // functions (Reset, RESPONSE_CONTINUE).

    // 0x83A51EA0
    virtual void ProcessMessage(const RealmcIface::MessageSetActiveCardDone *)
    {
    }

    // 0x83A51E98
    virtual void ProcessMessage(const RealmcIface::MessageSaveReady *)
    {
    }

    // 0x83A51E90
    virtual void ProcessMessage(const RealmcIface::MessageCardRemoved *)
    {
    }

    // 0x83A51E88
    virtual void ProcessMessage(const RealmcIface::MessageCheckLoadedData *)
    {
    }

    // 0x83A51E80
    virtual void ProcessMessage(const RealmcIface::MessageClearEntries *)
    {
    }

    // 0x83A51E78
    virtual void ProcessMessage(const RealmcIface::MessageSetAutosaveDone *)
    {
    }

    // 0x83A51E70
    virtual void ProcessMessage(const RealmcIface::MessageLoadReady *)
    {
    }

    // 0x83A51E68
    virtual void ProcessMessage(const RealmcIface::MessageCheckCardDone *)
    {
    }

    // 0x83A51E60
    virtual void ProcessMessage(const RealmcIface::MessageEntryFound *)
    {
    }

    // 0x83A51E58
    virtual void ProcessMessage(const RealmcIface::MessageEnumDone *)
    {
    }

    // 0x83A51E50
    virtual void ProcessMessage(const RealmcIface::MessageDeleteDone *)
    {
    }

    // 0x83A51E48
    virtual void ProcessMessage(const RealmcIface::MessageLoadDone *)
    {
    }

    // 0x83A51E40
    virtual void ProcessMessage(const RealmcIface::MessageSaveDone *)
    {
    }

    // 0x83A51E38
    virtual void ProcessMessage(const RealmcIface::MessageSaveCheckDone *)
    {
    }

    // 0x83A51E30
    virtual void ProcessMessage(const RealmcIface::MessageBootupDone *)
    {
    }

    // 0x83A51E28
    virtual void ProcessMessage(const MessageClear *)
    {
    }

    // 0x83A51E20
    virtual void ProcessMessage(const MessageTrc *)
    {
    }

    // 0x83A51E18
    virtual void ProcessMessage(const MessageString *)
    {
    }

    // 0x83A51E10
    virtual void ProcessMessage(const Response *)
    {
    }

    // 0x83A51E08
    virtual void ProcessMessage(const Message *)
    {
    }
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_MESSAGEFILTER_H
