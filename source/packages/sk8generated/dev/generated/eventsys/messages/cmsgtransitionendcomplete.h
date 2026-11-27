// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgTransitionEndComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGTRANSITIONENDCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGTRANSITIONENDCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent when a transition ends (TransitionManager::mIsInTransition cleared): by
/// Sk8::TransitionManager::ReceivePresentationTransitionCompleteMsg when the way out of a visual
/// transition has finished (VISUAL_TRANSITION_DIRECTION_OUT) and by
/// TransitionManager::LoadScreenComplete for a load-screen transition (TRANSITION_TYPE_LOADSCREEN,
/// TRANSITION_TYPE_NISLOADSCREEN), and by Lua (the cMsgTransitionEndComplete_PostMessage binding),
/// through the challenge event broadcaster. Handled only in Lua
/// (cMsgTransitionEndComplete_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgTransitionEndComplete : public Hermes::Message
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

    // 0x827B01B8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xB4E53017);    // EventSys::Hash32("cMsgTransitionEndComplete")
    }

    // 0x827B01D0
    cMsgTransitionEndComplete()
        : Hermes::Message(_GetKind(), sizeof(cMsgTransitionEndComplete), 0)
    {
    }

    // 0x827B0200
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGTRANSITIONENDCOMPLETE_H
