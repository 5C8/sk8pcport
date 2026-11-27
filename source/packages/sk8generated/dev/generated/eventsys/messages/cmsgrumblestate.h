// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRumbleState: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLESTATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLESTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted from Lua script (cMsgRumbleState_PostMessage_LuaBinding) to Sk8::PlayerUI: whether
/// controller rumble is enabled.
class cMsgRumbleState : public Hermes::Message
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
        bool fEnabledState;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fEnabledState;

public:
    static unsigned int _GetSize();

    // 0x827AE320
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xB40F549C);    // EventSys::Hash32("cMsgRumbleState")
    }

    // 0x827AE338
    cMsgRumbleState(bool EnabledState)
        : Hermes::Message(_GetKind(), sizeof(cMsgRumbleState), 0)
        , fEnabledState(EnabledState)
    {
    }

    // 0x827AE370
    bool GetEnabledState() const
    {
        return fEnabledState;
    }

    void SetEnabledState(bool);

    // 0x827AE380
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLESTATE_H
