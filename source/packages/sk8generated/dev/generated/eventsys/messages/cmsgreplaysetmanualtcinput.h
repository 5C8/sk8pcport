// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgReplaySetManualTCInput: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETMANUALTCINPUT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETMANUALTCINPUT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted from Lua script (cMsgReplaySetManualTCInput_PostMessage_LuaBinding) to
/// Sk8::ManualTimeController::Implementation: turns the manual time controller on or off
/// (fbTimeControllerEnabled).
class cMsgReplaySetManualTCInput : public Hermes::Message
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
        bool fbTimeControllerEnabled;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fbTimeControllerEnabled;

public:
    static unsigned int _GetSize();

    // 0x827ADEB8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xB132FE30);    // EventSys::Hash32("cMsgReplaySetManualTCInput")
    }

    // 0x827ADED0
    cMsgReplaySetManualTCInput(bool bTimeControllerEnabled)
        : Hermes::Message(_GetKind(), sizeof(cMsgReplaySetManualTCInput), 0)
        , fbTimeControllerEnabled(bTimeControllerEnabled)
    {
    }

    // 0x827ADF08
    bool GetbTimeControllerEnabled() const
    {
        return fbTimeControllerEnabled;
    }

    void SetbTimeControllerEnabled(bool);

    // 0x827ADF18
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETMANUALTCINPUT_H
