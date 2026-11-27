// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgHUDLoaded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGHUDLOADED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGHUDLOADED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::FE::HudManager::OpenHUD (when the active challenge HUD is open) and
/// HudManager::OverlayReady (when a challenge HUD overlay is ready) and by Lua (the
/// cMsgHUDLoaded_PostMessage binding), through the challenge event broadcaster; no fields. Handled
/// only in Lua (cMsgHUDLoaded_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgHUDLoaded : public Hermes::Message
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

    // 0x827AA3C8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x03561D20);    // EventSys::Hash32("cMsgHUDLoaded")
    }

    // 0x827AA3E0
    cMsgHUDLoaded()
        : Hermes::Message(_GetKind(), sizeof(cMsgHUDLoaded), 0)
    {
    }

    // 0x827AA410
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGHUDLOADED_H
