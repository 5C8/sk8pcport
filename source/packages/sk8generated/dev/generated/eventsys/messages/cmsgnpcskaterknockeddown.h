// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNPCSkaterKnockedDown: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNPCSKATERKNOCKEDDOWN_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNPCSKATERKNOCKEDDOWN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgNPCSkaterKnockedDown_PostMessage binding) when an NPC skater is
/// knocked down; no fields. Handled only in Lua (cMsgNPCSkaterKnockedDown_HandleMessage_LuaBinding,
/// the handler BindAllMessageHandlersToLua creates).
class cMsgNPCSkaterKnockedDown : public Hermes::Message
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

    // 0x827AC708
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF0D28C4A);    // EventSys::Hash32("cMsgNPCSkaterKnockedDown")
    }

    // 0x827AC720
    cMsgNPCSkaterKnockedDown()
        : Hermes::Message(_GetKind(), sizeof(cMsgNPCSkaterKnockedDown), 0)
    {
    }

    // 0x827AC750
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNPCSKATERKNOCKEDDOWN_H
