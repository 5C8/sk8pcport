// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgManualCompleted: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGMANUALCOMPLETED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGMANUALCOMPLETED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Physics::GenerateScoringMessages when the skater has just finished a manual and by
/// Lua (the cMsgManualCompleted_PostMessage binding), through the challenge event broadcaster:
/// player fPlayerID and the manual's length (fManualLength); GenerateScoringMessages always sends
/// fWipedout = 0. Handled only in Lua (cMsgManualCompleted_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgManualCompleted : public Hermes::Message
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
        int fWipedout;
        float fManualLength;

        StaticData(EventSys::Hash32, int, int, float);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;
    int fWipedout;
    float fManualLength;

public:
    static unsigned int _GetSize();

    // 0x827AB388
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x3DF1C471);    // EventSys::Hash32("cMsgManualCompleted")
    }

    // 0x827AB3A0
    cMsgManualCompleted(int PlayerID, int Wipedout, float ManualLength)
        : Hermes::Message(_GetKind(), sizeof(cMsgManualCompleted), 0)
        , fPlayerID(PlayerID)
        , fWipedout(Wipedout)
        , fManualLength(ManualLength)
    {
    }

    // 0x827AB3E0
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AB3F0
    int GetWipedout() const
    {
        return fWipedout;
    }

    void SetWipedout(int);

    // 0x827AB400
    float GetManualLength() const
    {
        return fManualLength;
    }

    void SetManualLength(float);

    // 0x827AB410
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGMANUALCOMPLETED_H
