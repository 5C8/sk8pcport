// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSecuritySpotted: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYSPOTTED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYSPOTTED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Behaviours::ChaseSkater::Begin and Lua (the cMsgSecuritySpotted_PostMessage
/// binding), through the challenge event broadcaster, to
/// Sk8::FE::FrontEndManager::ReceiveSecuritySpottedMsg (handler added by
/// FrontEndManager::StartInGame), which shows on the map that pedestrian fID (a security guard)
/// started chasing the skater (MapBackEndManager::UpdatePedestrianIconChaseStarted).
class cMsgSecuritySpotted : public Hermes::Message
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
        int fID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fID;

public:
    static unsigned int _GetSize();

    // 0x827AE810
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF566FF27);    // EventSys::Hash32("cMsgSecuritySpotted")
    }

    // 0x827AE828
    cMsgSecuritySpotted(int ID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSecuritySpotted), 0)
        , fID(ID)
    {
    }

    // 0x827AE860
    int GetID() const
    {
        return fID;
    }

    void SetID(int);

    // 0x827AE870
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYSPOTTED_H
