// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgHUDRampSelected: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGHUDRAMPSELECTED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGHUDRAMPSELECTED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgHUDRampSelected_PostMessage binding) when a ramp is selected on the
/// HUD. Handled only in Lua (cMsgHUDRampSelected_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgHUDRampSelected : public Hermes::Message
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

    // 0x827AA560
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x016B6B12);    // EventSys::Hash32("cMsgHUDRampSelected")
    }

    // 0x827AA578
    cMsgHUDRampSelected()
        : Hermes::Message(_GetKind(), sizeof(cMsgHUDRampSelected), 0)
    {
    }

    // 0x827AA5A8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGHUDRAMPSELECTED_H
