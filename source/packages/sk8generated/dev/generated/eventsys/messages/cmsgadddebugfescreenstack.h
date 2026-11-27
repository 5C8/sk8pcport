// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAddDebugFEScreenStack: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGADDDEBUGFESCREENSTACK_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGADDDEBUGFESCREENSTACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "fe/fe_util.h"

/// Sent by Sk8::FE::FrontEndManager::AddScreenToDebugList to
/// Sk8::Presentation::ReceiveAddDebugFEScreenStackMsg, which appends fScreenName to the
/// presentation's debug list of front-end screen names.
class cMsgAddDebugFEScreenStack : public Hermes::Message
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
        Sk8::FE::FEString fScreenName;

        StaticData(EventSys::Hash32, Sk8::FE::FEString);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::FE::FEString fScreenName;

public:
    static unsigned int _GetSize();

    // 0x827A7B08
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x5CA126C0);    // EventSys::Hash32("cMsgAddDebugFEScreenStack")
    }

    // 0x827A7B20
    cMsgAddDebugFEScreenStack(Sk8::FE::FEString _ScreenName)
        : Hermes::Message(_GetKind(), sizeof(cMsgAddDebugFEScreenStack), 0)
        , fScreenName(_ScreenName)
    {
    }

    // 0x82E47E58
    Sk8::FE::FEString GetScreenName() const
    {
        return fScreenName;
    }

    void SetScreenName(Sk8::FE::FEString);

    // 0x827A7BA8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGADDDEBUGFESCREENSTACK_H
