// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgFrontEndTest: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGFRONTENDTEST_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGFRONTENDTEST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgFrontEndTest_PostMessage binding), a test message of the front end.
/// Handled only in Lua (cMsgFrontEndTest_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgFrontEndTest : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 8,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        const char *fFrontEndTestString;

        StaticData(EventSys::Hash32, const char *);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    const char *fFrontEndTestString;

public:
    static unsigned int _GetSize();

    // 0x827AA0B0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xC10E8F7B);    // EventSys::Hash32("cMsgFrontEndTest")
    }

    // 0x827AA0C8
    cMsgFrontEndTest(const char *FrontEndTestString)
        : Hermes::Message(_GetKind(), sizeof(cMsgFrontEndTest), 0)
        , fFrontEndTestString(FrontEndTestString)
    {
    }

    // 0x827AA100
    const char *GetFrontEndTestString() const
    {
        return fFrontEndTestString;
    }

    void SetFrontEndTestString(const char *);

    // 0x827AA110
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGFRONTENDTEST_H
