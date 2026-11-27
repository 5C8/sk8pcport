// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgHUDRequestNIS: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGHUDREQUESTNIS_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGHUDREQUESTNIS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BackEndState_SpotChallenge::OnEnterState when the spot challenge HUD enters its NIS
/// state (eSk8HUDSpotState_NIS) and by Lua (the cMsgHUDRequestNIS_PostMessage binding), through the
/// challenge event broadcaster; no fields. Handled only in Lua
/// (cMsgHUDRequestNIS_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgHUDRequestNIS : public Hermes::Message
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

    // 0x827AA5E8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x47828941);    // EventSys::Hash32("cMsgHUDRequestNIS")
    }

    // 0x827AA600
    cMsgHUDRequestNIS()
        : Hermes::Message(_GetKind(), sizeof(cMsgHUDRequestNIS), 0)
    {
    }

    // 0x827AA630
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGHUDREQUESTNIS_H
