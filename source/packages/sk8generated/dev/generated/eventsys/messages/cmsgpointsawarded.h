// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPointsAwarded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPOINTSAWARDED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPOINTSAWARDED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Physics::GenerateScoringMessages when the skater banked points this frame
/// (mBankedPointChangeThisFrame of the physics output's Scoring2 state is positive), and by Lua
/// (the cMsgPointsAwarded_PostMessage binding), through the challenge event broadcaster: fPlayerID
/// is the skater's player ID, fScore the banked point change. Handled only in Lua
/// (cMsgPointsAwarded_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgPointsAwarded : public Hermes::Message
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
        int fScore;

        StaticData(EventSys::Hash32, int, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;
    int fScore;

public:
    static unsigned int _GetSize();

    // 0x827AD190
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x071DE273);    // EventSys::Hash32("cMsgPointsAwarded")
    }

    // 0x827AD1A8
    cMsgPointsAwarded(int PlayerID, int Score)
        : Hermes::Message(_GetKind(), sizeof(cMsgPointsAwarded), 0)
        , fPlayerID(PlayerID)
        , fScore(Score)
    {
    }

    // 0x827AD1E0
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AD1F0
    int GetScore() const
    {
        return fScore;
    }

    void SetScore(int);

    // 0x827AD200
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPOINTSAWARDED_H
