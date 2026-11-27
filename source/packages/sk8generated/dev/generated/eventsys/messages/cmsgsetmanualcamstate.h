// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetManualCamState: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETMANUALCAMSTATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETMANUALCAMSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sets the manual camera state (posted by BackEndState_CaC::ReceiveInput, handled by
/// Sk8::Presentation).
class cMsgSetManualCamState : public Hermes::Message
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
        int fManualCamState;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fManualCamState;

public:
    static unsigned int _GetSize();

    // 0x827AEE10
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xBBE60F48);    // EventSys::Hash32("cMsgSetManualCamState")
    }

    // 0x827AEE28
    cMsgSetManualCamState(int ManualCamState)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetManualCamState), 0)
        , fManualCamState(ManualCamState)
    {
    }

    // 0x827AEE60
    int GetManualCamState() const
    {
        return fManualCamState;
    }

    void SetManualCamState(int);

    // 0x827AEE70
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETMANUALCAMSTATE_H
