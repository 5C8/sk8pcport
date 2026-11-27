// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgProgressActionDone: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPROGRESSACTIONDONE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPROGRESSACTIONDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "be/map/be_spotbible.h"
/// Posted by back-end (menu) states when their progression action is done
/// (BackEndState_*::OnOutroDone); Type: 0 unlock, 1 movie, 2 challenge, unlock coverage, spot
/// bible, log book, trick tutorial, 3 Adidas promotion.
class cMsgProgressActionDone : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 4,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        int fType;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fType;

public:
    static unsigned int _GetSize();

    // 0x827AD660
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x87EFA9C6);    // EventSys::Hash32("cMsgProgressActionDone")
    }

    // 0x827AD678
    cMsgProgressActionDone(int Type)
        : Hermes::Message(_GetKind(), sizeof(cMsgProgressActionDone), 0)
        , fType(Type)
    {
    }

    // 0x827AD6B0
    int GetType() const
    {
        return fType;
    }

    void SetType(int);

    // 0x827AD6C0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPROGRESSACTIONDONE_H
