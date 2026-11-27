// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgTrickCalloutDone: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGTRICKCALLOUTDONE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGTRICKCALLOUTDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Lua::ModuleContest::CalledTrickDataDone and Lua (the cMsgTrickCalloutDone_PostMessage
/// binding) to Sk8::FE::FrontEndManager::ReceiveTrickCalloutDoneMsg, which ends the HUD trick
/// callout of player fPlayerID (HudManager::EndTrickCallout).
class cMsgTrickCalloutDone : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 8,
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

    // 0x827B02E0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x9AAAC548);    // EventSys::Hash32("cMsgTrickCalloutDone")
    }

    // 0x827B02F8
    cMsgTrickCalloutDone(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgTrickCalloutDone), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827B0330
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827B0340
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGTRICKCALLOUTDONE_H
