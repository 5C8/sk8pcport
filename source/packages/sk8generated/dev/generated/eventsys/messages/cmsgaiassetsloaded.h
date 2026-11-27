// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAIAssetsLoaded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGAIASSETSLOADED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGAIASSETSLOADED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgAIAssetsLoaded_PostMessage binding); it has no fields. Handled only
/// in Lua (cMsgAIAssetsLoaded_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgAIAssetsLoaded : public Hermes::Message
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

    // 0x827A7D20
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA09C2C10);    // EventSys::Hash32("cMsgAIAssetsLoaded")
    }

    // 0x827A7D38
    cMsgAIAssetsLoaded()
        : Hermes::Message(_GetKind(), sizeof(cMsgAIAssetsLoaded), 0)
    {
    }

    // 0x827A7D68
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGAIASSETSLOADED_H
