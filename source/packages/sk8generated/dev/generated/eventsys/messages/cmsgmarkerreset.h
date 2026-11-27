// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgMarkerReset: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGMARKERRESET_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGMARKERRESET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::Sk8ChallengeSystem::ResolveOTSMarkerTeleport while a challenge is
/// running (player fPlayerID, the challenge type chalType as fChallengeType, the boundary state
/// intBoundaryState as fMarkerState) and by Lua (the cMsgMarkerReset_PostMessage binding), through
/// the challenge event broadcaster. Handled only in Lua (cMsgMarkerReset_HandleMessage_LuaBinding,
/// the handler BindAllMessageHandlersToLua creates).
class cMsgMarkerReset : public Hermes::Message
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
        int fChallengeType;
        int fMarkerState;

        StaticData(EventSys::Hash32, int, int, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;
    int fChallengeType;
    int fMarkerState;

public:
    static unsigned int _GetSize();

    // 0x827AB630
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF8D0DF8A);    // EventSys::Hash32("cMsgMarkerReset")
    }

    // 0x827AB648
    cMsgMarkerReset(int PlayerID, int ChallengeType, int MarkerState)
        : Hermes::Message(_GetKind(), sizeof(cMsgMarkerReset), 0)
        , fPlayerID(PlayerID)
        , fChallengeType(ChallengeType)
        , fMarkerState(MarkerState)
    {
    }

    // 0x827AB688
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AB698
    int GetChallengeType() const
    {
        return fChallengeType;
    }

    void SetChallengeType(int);

    // 0x827AB6A8
    int GetMarkerState() const
    {
        return fMarkerState;
    }

    void SetMarkerState(int);

    // 0x827AB6B8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGMARKERRESET_H
