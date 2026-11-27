// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgFlushSkaterPres: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGFLUSHSKATERPRES_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGFLUSHSKATERPRES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::GameModule::ClearGame and ResetGame and Lua (the cMsgFlushSkaterPres_PostMessage
/// binding) to Sk8::PresThreadMsgMan::ReceiveFlushSkaterPresMsg, which flushes the skater
/// presentation (Sk8::SkaterPresentation::Flush, passing fFlushRecipes: flush the skater recipes
/// too).
class cMsgFlushSkaterPres : public Hermes::Message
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
        bool fFlushRecipes;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fFlushRecipes;

public:
    static unsigned int _GetSize();

    // 0x827A9F88
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x3B6C5D61);    // EventSys::Hash32("cMsgFlushSkaterPres")
    }

    // 0x827A9FA0
    cMsgFlushSkaterPres(bool FlushRecipes)
        : Hermes::Message(_GetKind(), sizeof(cMsgFlushSkaterPres), 0)
        , fFlushRecipes(FlushRecipes)
    {
    }

    // 0x827A9FD8
    bool GetFlushRecipes() const
    {
        return fFlushRecipes;
    }

    void SetFlushRecipes(bool);

    // 0x827A9FE8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGFLUSHSKATERPRES_H
