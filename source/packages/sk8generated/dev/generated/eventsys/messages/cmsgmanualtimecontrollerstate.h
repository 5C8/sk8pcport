// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgManualTimeControllerState: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGMANUALTIMECONTROLLERSTATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGMANUALTIMECONTROLLERSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/simpres/manualtimecontroller.h"

/// Sent by Sk8::ManualTimeController::Implementation (SetState, ReadInput and Update) to
/// Sk8::FE::FrontEndManager::ReceiveManualTimeControllerStateMsg, which keeps fState as the front
/// end's copy of the manual time controller's state (mManualTimeControllerState).
class cMsgManualTimeControllerState : public Hermes::Message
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
        Sk8::ManualTimeController::eManualTimeControlState fState;

        StaticData(EventSys::Hash32, Sk8::ManualTimeController::eManualTimeControlState);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::ManualTimeController::eManualTimeControlState fState;

public:
    static unsigned int _GetSize();

    // 0x827AB450
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x03FCFF70);    // EventSys::Hash32("cMsgManualTimeControllerState")
    }

    // 0x827AB468
    cMsgManualTimeControllerState(Sk8::ManualTimeController::eManualTimeControlState State)
        : Hermes::Message(_GetKind(), sizeof(cMsgManualTimeControllerState), 0)
        , fState(State)
    {
    }

    // 0x838369E8
    Sk8::ManualTimeController::eManualTimeControlState GetState() const
    {
        return fState;
    }

    void SetState(Sk8::ManualTimeController::eManualTimeControlState);

    // 0x827AB4A0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGMANUALTIMECONTROLLERSTATE_H
