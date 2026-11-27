// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgLineTimerStarted: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGLINETIMERSTARTED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGLINETIMERSTARTED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Physics::GenerateScoringMessages when the skater's line timer has just started
/// (mJustStartedLineTimer of the physics output's Scoring2 state), and by Lua (the
/// cMsgLineTimerStarted_PostMessage binding), through the challenge event broadcaster: fPlayerID is
/// the skater's player ID. Handled only in Lua (cMsgLineTimerStarted_HandleMessage_LuaBinding, the
/// handler BindAllMessageHandlersToLua creates).
class cMsgLineTimerStarted : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 7,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        int fPlayerID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;

public:
    static unsigned int _GetSize();

    // 0x827AB080
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x49F84DD6);    // EventSys::Hash32("cMsgLineTimerStarted")
    }

    // 0x827AB098
    cMsgLineTimerStarted(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgLineTimerStarted), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827AB0D0
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AB0E0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGLINETIMERSTARTED_H
