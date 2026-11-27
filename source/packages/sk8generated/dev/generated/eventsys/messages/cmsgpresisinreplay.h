// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPresIsInReplay: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPRESISINREPLAY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPRESISINREPLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::DataSysMan::ResetSystem and RestoreFrame and Lua (the
/// cMsgPresIsInReplay_PostMessage binding) to Sk8::Simulation::OnPresIsInReplay, which stores
/// fPresIsInReplay (whether the presentation is showing a replay) in mPresIsInReplay.
class cMsgPresIsInReplay : public Hermes::Message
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
        bool fPresIsInReplay;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fPresIsInReplay;

public:
    static unsigned int _GetSize();

    // 0x827AD5C0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x99F5B31B);    // EventSys::Hash32("cMsgPresIsInReplay")
    }

    // 0x827AD5D8
    cMsgPresIsInReplay(bool PresIsInReplay)
        : Hermes::Message(_GetKind(), sizeof(cMsgPresIsInReplay), 0)
        , fPresIsInReplay(PresIsInReplay)
    {
    }

    // 0x827AD610
    bool GetPresIsInReplay() const
    {
        return fPresIsInReplay;
    }

    void SetPresIsInReplay(bool);

    // 0x827AD620
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPRESISINREPLAY_H
