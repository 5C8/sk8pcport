// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgControllerInserted: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGCONTROLLERINSERTED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGCONTROLLERINSERTED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Input::InputManager::PollHardwareForInput when controller fControllerIndex is
/// connected (and by Lua, the cMsgControllerInserted_PostMessage binding), through the front-end
/// manager's event broadcaster, to Sk8::FE::FEControllerManager::ReceiveControllerInsertMsg
/// (handler added by FEControllerManager::Initialize), which marks the controller connected
/// (mControllerStatus) and takes it off the mControllerRemoved list.
class cMsgControllerInserted : public Hermes::Message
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

    // 0x827A9580
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x9C2BD2C5);    // EventSys::Hash32("cMsgControllerInserted")
    }

    // 0x827A9598
    cMsgControllerInserted(int ControllerIndex)
        : Hermes::Message(_GetKind(), sizeof(cMsgControllerInserted), 0)
        , fControllerIndex(ControllerIndex)
    {
    }

    // 0x827A95D0
    int GetControllerIndex() const
    {
        return fControllerIndex;
    }

    void SetControllerIndex(int);

    // 0x827A95E0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGCONTROLLERINSERTED_H
