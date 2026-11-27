// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPresGameUnload: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPRESGAMEUNLOAD_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPRESGAMEUNLOAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::GameModule::GameUnload and Lua (the cMsgPresGameUnload_PostMessage binding) to
/// Sk8::PresThreadMsgMan::ReceiveGameUnloadMsg, which unloads the game from the presentation
/// (Sk8::Presentation::GameUnload).
class cMsgPresGameUnload : public Hermes::Message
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

    // 0x827AD538
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x4B58EB8F);    // EventSys::Hash32("cMsgPresGameUnload")
    }

    // 0x827AD550
    cMsgPresGameUnload()
        : Hermes::Message(_GetKind(), sizeof(cMsgPresGameUnload), 0)
    {
    }

    // 0x827AD580
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPRESGAMEUNLOAD_H
