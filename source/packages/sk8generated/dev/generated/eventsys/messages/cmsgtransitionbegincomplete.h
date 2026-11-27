// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgTransitionBeginComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGTRANSITIONBEGINCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGTRANSITIONBEGINCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::TransitionManager::ReceivePresentationTransitionCompleteMsg when the way in of a
/// visual transition has finished (cMsgPresentationTransitionComplete with
/// VISUAL_TRANSITION_DIRECTION_IN), and by Lua (the cMsgTransitionBeginComplete_PostMessage
/// binding), through the challenge event broadcaster. Handled only in Lua
/// (cMsgTransitionBeginComplete_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgTransitionBeginComplete : public Hermes::Message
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

    // 0x827B0130
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xCABD5C35);    // EventSys::Hash32("cMsgTransitionBeginComplete")
    }

    // 0x827B0148
    cMsgTransitionBeginComplete()
        : Hermes::Message(_GetKind(), sizeof(cMsgTransitionBeginComplete), 0)
    {
    }

    // 0x827B0178
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGTRANSITIONBEGINCOMPLETE_H
