// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgGrindCompleted: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGGRINDCOMPLETED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGGRINDCOMPLETED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Physics::GenerateScoringMessages when the skater has just finished a grind and by
/// Lua (the cMsgGrindCompleted_PostMessage binding), through the challenge event broadcaster:
/// player fPlayerID and the grind's length (fGrindLength); GenerateScoringMessages always sends
/// fWipedout = 0. Handled only in Lua (cMsgGrindCompleted_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgGrindCompleted : public Hermes::Message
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
        float fGrindLength;

        StaticData(EventSys::Hash32, int, int, float);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;
    int fWipedout;
    float fGrindLength;

public:
    static unsigned int _GetSize();

    // 0x827AA1F0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xABE4B475);    // EventSys::Hash32("cMsgGrindCompleted")
    }

    // 0x827AA208
    cMsgGrindCompleted(int PlayerID, int Wipedout, float GrindLength)
        : Hermes::Message(_GetKind(), sizeof(cMsgGrindCompleted), 0)
        , fPlayerID(PlayerID)
        , fWipedout(Wipedout)
        , fGrindLength(GrindLength)
    {
    }

    // 0x827AA248
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AA258
    int GetWipedout() const
    {
        return fWipedout;
    }

    void SetWipedout(int);

    // 0x827AA268
    float GetGrindLength() const
    {
        return fGrindLength;
    }

    void SetGrindLength(float);

    // 0x827AA278
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGGRINDCOMPLETED_H
