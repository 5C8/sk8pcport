// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgReplayUseReplayCameras: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYUSEREPLAYCAMERAS_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYUSEREPLAYCAMERAS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BackEndState_Replay::OnEnter and OnLeave to
/// Sk8::ManualTimeController::Implementation::ReceiveSetUseReplayCamerasMsg, which stores
/// fUseReplayCameras (whether the replay uses its replay cameras) in mUseReplayCameras.
class cMsgReplayUseReplayCameras : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    static const Hermes::MessageDef MessageDefinition;
private:
    bool fUseReplayCameras;

public:
    static unsigned int _GetSize();

    // 0x82CAD9C0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x6A2A4650);    // EventSys::Hash32("cMsgReplayUseReplayCameras")
    }

    // 0x838EE600
    cMsgReplayUseReplayCameras(bool UseReplayCameras)
        : Hermes::Message(_GetKind(), sizeof(cMsgReplayUseReplayCameras), 0)
        , fUseReplayCameras(UseReplayCameras)
    {
    }

    // 0x82CAD9D8
    bool GetUseReplayCameras() const
    {
        return fUseReplayCameras;
    }

    void SetUseReplayCameras(bool);

    // 0x839064C8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYUSEREPLAYCAMERAS_H
