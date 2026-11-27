// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgHUDStreetSelected: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGHUDSTREETSELECTED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGHUDSTREETSELECTED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgHUDStreetSelected_PostMessage binding) when a street is selected on
/// the HUD. Handled only in Lua (cMsgHUDStreetSelected_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgHUDStreetSelected : public Hermes::Message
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

    // 0x827AA6F8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x5E1AE043);    // EventSys::Hash32("cMsgHUDStreetSelected")
    }

    // 0x827AA710
    cMsgHUDStreetSelected()
        : Hermes::Message(_GetKind(), sizeof(cMsgHUDStreetSelected), 0)
    {
    }

    // 0x827AA740
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGHUDSTREETSELECTED_H
