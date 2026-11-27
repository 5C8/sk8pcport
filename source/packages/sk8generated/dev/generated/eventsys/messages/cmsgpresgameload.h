// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPresGameLoad: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPRESGAMELOAD_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPRESGAMELOAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::GameModule::GameLoad through the broadcaster of the presentation thread's message
/// manager (PresThreadMsgMan::mBroadcaster), and by Lua (the cMsgPresGameLoad_PostMessage binding).
/// Handled by Sk8::PresThreadMsgMan::ReceiveGameLoadMsg (handler added by the PresThreadMsgMan
/// constructor), which loads the presentation's game (Sk8::Presentation::GameLoad), and in Lua
/// (cMsgPresGameLoad_HandleMessage_LuaBinding).
class cMsgPresGameLoad : public Hermes::Message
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

    // 0x827AD4B0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x6B320D8F);    // EventSys::Hash32("cMsgPresGameLoad")
    }

    // 0x827AD4C8
    cMsgPresGameLoad()
        : Hermes::Message(_GetKind(), sizeof(cMsgPresGameLoad), 0)
    {
    }

    // 0x827AD4F8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPRESGAMELOAD_H
