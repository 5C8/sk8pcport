// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgBrightnessValue: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGBRIGHTNESSVALUE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGBRIGHTNESSVALUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted from Lua (the cMsgBrightnessValue_PostMessage binding) to Sk8::PresThreadMsgMan, which
/// sets the post-FX screen brightness from the front end to fBrightnessValue (and the front-end
/// contrast to 0).
class cMsgBrightnessValue : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 3,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        float fBrightnessValue;

        StaticData(EventSys::Hash32, float);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    float fBrightnessValue;

public:
    static unsigned int _GetSize();

    // 0x827A9028
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x1AC27549);    // EventSys::Hash32("cMsgBrightnessValue")
    }

    // 0x827A9040
    cMsgBrightnessValue(float BrightnessValue)
        : Hermes::Message(_GetKind(), sizeof(cMsgBrightnessValue), 0)
        , fBrightnessValue(BrightnessValue)
    {
    }

    // 0x827A9078
    float GetBrightnessValue() const
    {
        return fBrightnessValue;
    }

    void SetBrightnessValue(float);

    // 0x827A9088
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGBRIGHTNESSVALUE_H
