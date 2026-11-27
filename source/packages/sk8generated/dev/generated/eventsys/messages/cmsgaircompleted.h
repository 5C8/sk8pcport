// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAirCompleted: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGAIRCOMPLETED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGAIRCOMPLETED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "generated/attribsys/classes/anim_carving_hash.h"
#include "generated/attribsys/classes/aud_wheelslide.h"
#include "camera/controllers/game/playerdata.h"
#include "physics/systems/physicstrajectoryselector.h"
#line 17

/// Sent by Sk8::Physics::GenerateScoringMessages when the skater's air has finished and by Lua (the
/// cMsgAirCompleted_PostMessage binding), through the challenge event broadcaster: player
/// fPlayerID, whether the air ended in a wipeout (fWipedout) and the scorable of its initial trick
/// (fFirstScorableId, eScorableID_INVALID when none). Handled only in Lua
/// (cMsgAirCompleted_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgAirCompleted : public Hermes::Message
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
        int fFirstScorableId;

        StaticData(EventSys::Hash32, int, int, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;
    int fWipedout;
    int fFirstScorableId;

public:
    static unsigned int _GetSize();

    // 0x827A7DA8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x33B34DCC);    // EventSys::Hash32("cMsgAirCompleted")
    }

    // 0x827A7DC0
    cMsgAirCompleted(int PlayerID, int Wipedout, int FirstScorableId)
        : Hermes::Message(_GetKind(), sizeof(cMsgAirCompleted), 0)
        , fPlayerID(PlayerID)
        , fWipedout(Wipedout)
        , fFirstScorableId(FirstScorableId)
    {
    }

    // 0x827A7E00
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827A7E10
    int GetWipedout() const
    {
        return fWipedout;
    }

    void SetWipedout(int);

    // 0x827A7E20
    int GetFirstScorableId() const
    {
        return fFirstScorableId;
    }

    void SetFirstScorableId(int);

    // 0x827A7E30
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGAIRCOMPLETED_H
