// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgEnterCaCTime: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGENTERCACTIME_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGENTERCACTIME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::FE::CaCManager::Startup (entering create-a-character) and Lua (the
/// cMsgEnterCaCTime_PostMessage binding) to Sk8::PresThreadMsgMan::ReceiveEnterCaCTimeMsg, which
/// gives the presentation's data system a new Sk8::CAC_TimeController as its time controller.
class cMsgEnterCaCTime : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 3,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827A9760
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xECFDA0A2);    // EventSys::Hash32("cMsgEnterCaCTime")
    }

    // 0x827A9778
    cMsgEnterCaCTime()
        : Hermes::Message(_GetKind(), sizeof(cMsgEnterCaCTime), 0)
    {
    }

    // 0x827A97A8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGENTERCACTIME_H
