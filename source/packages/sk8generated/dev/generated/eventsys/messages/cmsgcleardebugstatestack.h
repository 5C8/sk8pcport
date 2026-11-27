// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgClearDebugStateStack: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGCLEARDEBUGSTATESTACK_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGCLEARDEBUGSTATESTACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::StateManagerBackEnd::ExecuteActions and Lua (the
/// cMsgClearDebugStateStack_PostMessage binding) to
/// Sk8::Presentation::ReceiveClearDebugStateStackMsg, which empties the presentation's debug copies
/// of the HUD and back-end state stacks (mHUDStates, mBEStates).
class cMsgClearDebugStateStack : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827A9470
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x61DE1823);    // EventSys::Hash32("cMsgClearDebugStateStack")
    }

    // 0x827A9488
    cMsgClearDebugStateStack()
        : Hermes::Message(_GetKind(), sizeof(cMsgClearDebugStateStack), 0)
    {
    }

    // 0x827A94B8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGCLEARDEBUGSTATESTACK_H
