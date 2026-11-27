// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISFEPopState: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISFEPOPSTATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISFEPOPSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::ICE::EditorOff when the ICE (NIS editor) is switched off, after the ICE scene is
/// released and the data system gets a game streamer controller and a real-time controller back,
/// and by Lua (the cMsgNISFEPopState_PostMessage binding); no fields. Handled only in Lua
/// (cMsgNISFEPopState_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgNISFEPopState : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 2,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827ABEB8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xB0496666);    // EventSys::Hash32("cMsgNISFEPopState")
    }

    // 0x827ABED0
    cMsgNISFEPopState()
        : Hermes::Message(_GetKind(), sizeof(cMsgNISFEPopState), 0)
    {
    }

    // 0x827ABF00
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISFEPOPSTATE_H
