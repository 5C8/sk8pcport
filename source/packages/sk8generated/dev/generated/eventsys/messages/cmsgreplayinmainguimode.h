// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgReplayInMainGUIMode: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYINMAINGUIMODE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYINMAINGUIMODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted by Sk8::BE::ReplayBackEnd::SendMainGUIEnabled and Sk8::BackEndState_Replay::OnLeave to
/// Sk8::ManualTimeController::Implementation, which records whether the replay editor is in its
/// main GUI mode (fbMainGUIMode).
class cMsgReplayInMainGUIMode : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    static const Hermes::MessageDef MessageDefinition;
private:
    bool fbMainGUIMode;

public:
    static unsigned int _GetSize();

    // 0x82CAD910
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x59FDA893);    // EventSys::Hash32("cMsgReplayInMainGUIMode")
    }

    // 0x838E76F8
    cMsgReplayInMainGUIMode(bool bMainGUIMode)
        : Hermes::Message(_GetKind(), sizeof(cMsgReplayInMainGUIMode), 0)
        , fbMainGUIMode(bMainGUIMode)
    {
    }

    // 0x82CAD928
    bool GetbMainGUIMode() const
    {
        return fbMainGUIMode;
    }

    void SetbMainGUIMode(bool);

    // 0x83905B10
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYINMAINGUIMODE_H
