// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISLoadStart: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISLOADSTART_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISLOADSTART_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgNISLoadStart_PostMessage binding) when an NIS (non-interactive
/// sequence) starts loading; no fields. Handled only in Lua
/// (cMsgNISLoadStart_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgNISLoadStart : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 4,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AC250
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x163A1D81);    // EventSys::Hash32("cMsgNISLoadStart")
    }

    // 0x827AC268
    cMsgNISLoadStart()
        : Hermes::Message(_GetKind(), sizeof(cMsgNISLoadStart), 0)
    {
    }

    // 0x827AC298
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISLOADSTART_H
