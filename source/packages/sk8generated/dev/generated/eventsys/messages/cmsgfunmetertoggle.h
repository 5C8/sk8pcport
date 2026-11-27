// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgFunMeterToggle: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGFUNMETERTOGGLE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGFUNMETERTOGGLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BackEndState_MainMenuOptions::ToggleOption and Lua (the
/// cMsgFunMeterToggle_PostMessage binding) to Sk8::PresThreadMsgMan::ReceiveFunMeterToggleMsg,
/// which turns the fun meter post effect on or off (Sk8::Render::RenderMan's
/// m_PostFX.m_FromFE_FunMeter = fFunMeterValue).
class cMsgFunMeterToggle : public Hermes::Message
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
        bool fFunMeterValue;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fFunMeterValue;

public:
    static unsigned int _GetSize();

    // 0x827AA150
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x1C71A4B6);    // EventSys::Hash32("cMsgFunMeterToggle")
    }

    // 0x827AA168
    cMsgFunMeterToggle(bool FunMeterValue)
        : Hermes::Message(_GetKind(), sizeof(cMsgFunMeterToggle), 0)
        , fFunMeterValue(FunMeterValue)
    {
    }

    // 0x827AA1A0
    bool GetFunMeterValue() const
    {
        return fFunMeterValue;
    }

    void SetFunMeterValue(bool);

    // 0x827AA1B0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGFUNMETERTOGGLE_H
