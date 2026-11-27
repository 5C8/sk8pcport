// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgOutOfBoundaryAmount: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGOUTOFBOUNDARYAMOUNT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGOUTOFBOUNDARYAMOUNT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted from the Update of Sk8::Challenge::cChallengeBoundaryManager and
/// Sk8::Challenge::InvisibleBoundaryManager (and from Lua) to Sk8::VisualDirector::VDWriter: how
/// far the skater is past the play area boundary, normalized (fNormalizedAmount).
class cMsgOutOfBoundaryAmount : public Hermes::Message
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
        float fNormalizedAmount;

        StaticData(EventSys::Hash32, float);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    float fNormalizedAmount;

public:
    static unsigned int _GetSize();

    // 0x827AC9E0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA5BE2E3B);    // EventSys::Hash32("cMsgOutOfBoundaryAmount")
    }

    // 0x827AC9F8
    cMsgOutOfBoundaryAmount(float NormalizedAmount)
        : Hermes::Message(_GetKind(), sizeof(cMsgOutOfBoundaryAmount), 0)
        , fNormalizedAmount(NormalizedAmount)
    {
    }

    // 0x827ACA30
    float GetNormalizedAmount() const
    {
        return fNormalizedAmount;
    }

    void SetNormalizedAmount(float);

    // 0x827ACA40
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGOUTOFBOUNDARYAMOUNT_H
