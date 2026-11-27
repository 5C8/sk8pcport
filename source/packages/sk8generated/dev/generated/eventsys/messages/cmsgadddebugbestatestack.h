// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAddDebugBEStateStack: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGADDDEBUGBESTATESTACK_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGADDDEBUGBESTATESTACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "fe/fe_thumbnail.h"

/// Sent by Sk8::StateManagerBackEnd::AddBEStateToDebugList to
/// Sk8::Presentation::ReceiveAddDebugBEStateStackMsg, which appends fBEStateDebug (state, sub-
/// state, HUD flag) to the presentation's debug list of HUD states or of back-end states, as its
/// mIsHUD says.
class cMsgAddDebugBEStateStack : public Hermes::Message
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
        Sk8::FE::BEStateDebug fBEStateDebug;

        StaticData(EventSys::Hash32, Sk8::FE::BEStateDebug);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::FE::BEStateDebug fBEStateDebug;

public:
    static unsigned int _GetSize();

    // 0x827A7A50
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE43B7D37);    // EventSys::Hash32("cMsgAddDebugBEStateStack")
    }

    // 0x827A7A68
    cMsgAddDebugBEStateStack(Sk8::FE::BEStateDebug _BEStateDebug)
        : Hermes::Message(_GetKind(), sizeof(cMsgAddDebugBEStateStack), 0)
        , fBEStateDebug(_BEStateDebug)
    {
    }

    // 0x82E47EE8
    Sk8::FE::BEStateDebug GetBEStateDebug() const
    {
        return fBEStateDebug;
    }

    void SetBEStateDebug(Sk8::FE::BEStateDebug);

    // 0x827A7AC8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGADDDEBUGBESTATESTACK_H
