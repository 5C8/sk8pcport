// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPowerslideCompleted: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPOWERSLIDECOMPLETED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPOWERSLIDECOMPLETED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Physics::GenerateScoringMessages when the skater has just finished a powerslide
/// (Scoring2 mJustFinishedPowerslide) and by Lua (the cMsgPowerslideCompleted_PostMessage binding),
/// through the challenge event broadcaster: player fPlayerID, the powerslide's length
/// (fPowerslideLength, Scoring2 mFinishedPowerslideLength) and fWipedout, which
/// GenerateScoringMessages always sets to 0. Handled only in Lua
/// (cMsgPowerslideCompleted_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgPowerslideCompleted : public Hermes::Message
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
        float fPowerslideLength;

        StaticData(EventSys::Hash32, int, int, float);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;
    int fWipedout;
    float fPowerslideLength;

public:
    static unsigned int _GetSize();

    // 0x827AD2C8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x79EC5B36);    // EventSys::Hash32("cMsgPowerslideCompleted")
    }

    // 0x827AD2E0
    cMsgPowerslideCompleted(int PlayerID, int Wipedout, float PowerslideLength)
        : Hermes::Message(_GetKind(), sizeof(cMsgPowerslideCompleted), 0)
        , fPlayerID(PlayerID)
        , fWipedout(Wipedout)
        , fPowerslideLength(PowerslideLength)
    {
    }

    // 0x827AD320
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AD330
    int GetWipedout() const
    {
        return fWipedout;
    }

    void SetWipedout(int);

    // 0x827AD340
    float GetPowerslideLength() const
    {
        return fPowerslideLength;
    }

    void SetPowerslideLength(float);

    // 0x827AD350
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPOWERSLIDECOMPLETED_H
