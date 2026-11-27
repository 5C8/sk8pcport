// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPhotographerKnockedDown: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPHOTOGRAPHERKNOCKEDDOWN_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPHOTOGRAPHERKNOCKEDDOWN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgPhotographerKnockedDown_PostMessage binding) when a photographer is
/// knocked down; no fields. Handled only in Lua
/// (cMsgPhotographerKnockedDown_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgPhotographerKnockedDown : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 7,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827ACB20
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xFE38C363);    // EventSys::Hash32("cMsgPhotographerKnockedDown")
    }

    // 0x827ACB38
    cMsgPhotographerKnockedDown()
        : Hermes::Message(_GetKind(), sizeof(cMsgPhotographerKnockedDown), 0)
    {
    }

    // 0x827ACB68
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPHOTOGRAPHERKNOCKEDDOWN_H
