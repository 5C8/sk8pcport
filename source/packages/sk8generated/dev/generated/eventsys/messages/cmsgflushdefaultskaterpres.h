// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgFlushDefaultSkaterPres: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGFLUSHDEFAULTSKATERPRES_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGFLUSHDEFAULTSKATERPRES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BackEndState_Cheats::UpdateProSkater and Lua (the
/// cMsgFlushDefaultSkaterPres_PostMessage binding) to
/// Sk8::PresThreadMsgMan::ReceiveFlushDefaultSkaterPresMsg, which flushes the default skater of the
/// skater presentation (Sk8::SkaterPresentation::FlushDefault).
class cMsgFlushDefaultSkaterPres : public Hermes::Message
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

    // 0x827A9F00
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x47625FF9);    // EventSys::Hash32("cMsgFlushDefaultSkaterPres")
    }

    // 0x827A9F18
    cMsgFlushDefaultSkaterPres()
        : Hermes::Message(_GetKind(), sizeof(cMsgFlushDefaultSkaterPres), 0)
    {
    }

    // 0x827A9F48
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGFLUSHDEFAULTSKATERPRES_H
