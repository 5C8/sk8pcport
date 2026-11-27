// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgCheatState: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGCHEATSTATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGCHEATSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted from Lua (the cMsgCheatState_PostMessage binding) to Sk8::PresThreadMsgMan, which copies
/// fCheatState to the cheatEnable flag of the presentation's default post-FX data.
class cMsgCheatState : public Hermes::Message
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
        bool fCheatState;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fCheatState;

public:
    static unsigned int _GetSize();

    // 0x827A93D0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x4C1CC9F8);    // EventSys::Hash32("cMsgCheatState")
    }

    // 0x827A93E8
    cMsgCheatState(bool CheatState)
        : Hermes::Message(_GetKind(), sizeof(cMsgCheatState), 0)
        , fCheatState(CheatState)
    {
    }

    // 0x827A9420
    bool GetCheatState() const
    {
        return fCheatState;
    }

    void SetCheatState(bool);

    // 0x827A9430
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGCHEATSTATE_H
