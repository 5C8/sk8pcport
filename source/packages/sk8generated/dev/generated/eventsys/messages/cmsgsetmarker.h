// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetMarker: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETMARKER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETMARKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::PlayerUI (ResetPlayer, UpdateSessionMarker) and Lua
/// (ModuleChallenge::ResetChallengeSessionMarker, the cMsgSetMarker_PostMessage binding) to
/// Sk8::Challenge::Sk8ChallengeSystem::ReceiveSetMarkerMessage, which records the running own-the-
/// spot, pro or photo mission (challenge type, activity key, boundary state) as the session marker;
/// fPlayerID is not read there.
class cMsgSetMarker : public Hermes::Message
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

    // 0x827AEEB0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF90E4922);    // EventSys::Hash32("cMsgSetMarker")
    }

    // 0x827AEEC8
    cMsgSetMarker(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetMarker), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827AEF00
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AEF10
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETMARKER_H
