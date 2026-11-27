// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgFreezeFrameDetected: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGFREEZEFRAMEDETECTED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGFREEZEFRAMEDETECTED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::PhotoReplayController::Update when the photo replay reaches the frame of
/// the current photo (and freezes there) and by Lua (the cMsgFreezeFrameDetected_PostMessage
/// binding), through the challenge event broadcaster; no fields. Handled only in Lua
/// (cMsgFreezeFrameDetected_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgFreezeFrameDetected : public Hermes::Message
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

    // 0x827AA028
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xD0563944);    // EventSys::Hash32("cMsgFreezeFrameDetected")
    }

    // 0x827AA040
    cMsgFreezeFrameDetected()
        : Hermes::Message(_GetKind(), sizeof(cMsgFreezeFrameDetected), 0)
    {
    }

    // 0x827AA070
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGFREEZEFRAMEDETECTED_H
