// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgControllerRemoved: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGCONTROLLERREMOVED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGCONTROLLERREMOVED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Input::InputManager::PollHardwareForInput when a controller is disconnected (and by
/// Lua, the cMsgControllerRemoved_PostMessage binding) to
/// Sk8::FE::FEControllerManager::ReceiveControllerRemoveMsg, which marks controller
/// fControllerIndex as not connected and queues it in mControllerRemoved when a human player uses
/// it (in party play: whenever there are players).
class cMsgControllerRemoved : public Hermes::Message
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
        int fControllerIndex;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fControllerIndex;

public:
    static unsigned int _GetSize();

    // 0x827A9620
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x80B49FE8);    // EventSys::Hash32("cMsgControllerRemoved")
    }

    // 0x827A9638
    cMsgControllerRemoved(int ControllerIndex)
        : Hermes::Message(_GetKind(), sizeof(cMsgControllerRemoved), 0)
        , fControllerIndex(ControllerIndex)
    {
    }

    // 0x827A9670
    int GetControllerIndex() const
    {
        return fControllerIndex;
    }

    void SetControllerIndex(int);

    // 0x827A9680
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGCONTROLLERREMOVED_H
