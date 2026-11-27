// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgReplaySetState: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETSTATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/simpres/manualtimecontroller.h"

/// Sent by the replay back end (BackEndState_Replay, BackEndState_FilmChallenge, ReplayBackEnd,
/// ReplayMenuCmdTranslator) to Sk8::ManualTimeController::Implementation: the manual time control
/// state (rewind, forward, frame steps, markers) to switch to.
class cMsgReplaySetState : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 3,
    };

    static const Hermes::MessageDef MessageDefinition;
private:
    Sk8::ManualTimeController::eManualTimeControlState fState;

public:
    static unsigned int _GetSize();

    // 0x82CAD998
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xD4971B6A);    // EventSys::Hash32("cMsgReplaySetState")
    }

    // 0x83835620
    cMsgReplaySetState(Sk8::ManualTimeController::eManualTimeControlState State)
        : Hermes::Message(_GetKind(), sizeof(cMsgReplaySetState), 0)
        , fState(State)
    {
    }

    // 0x82CAD9B0
    Sk8::ManualTimeController::eManualTimeControlState GetState() const
    {
        return fState;
    }

    void SetState(Sk8::ManualTimeController::eManualTimeControlState);

    // 0x83852E48
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETSTATE_H
