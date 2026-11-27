// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetSpawnStance: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETSPAWNSTANCE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETSPAWNSTANCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "entity/iskatermotiongraph.h"

/// Sent by Lua (ModuleAI::SpawnSkaterRegular) and Sk8::Flow::StateLoading::SendTeleportMsg to
/// Sk8::PlayerUI::ReceiveSetSpawnStanceMsg, which stores fFootForward (the stance the skater spawns
/// in) as the player's mFootForward.
class cMsgSetSpawnStance : public Hermes::Message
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
        Sk8::Skater::FootForward fFootForward;

        StaticData(EventSys::Hash32, Sk8::Skater::FootForward);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::Skater::FootForward fFootForward;

public:
    static unsigned int _GetSize();

    // 0x827AF3D8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x8BAC4885);    // EventSys::Hash32("cMsgSetSpawnStance")
    }

    // 0x827AF3F0
    cMsgSetSpawnStance(Sk8::Skater::FootForward FootForward)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetSpawnStance), 0)
        , fFootForward(FootForward)
    {
    }

    // 0x83098398
    Sk8::Skater::FootForward GetFootForward() const
    {
        return fFootForward;
    }

    void SetFootForward(Sk8::Skater::FootForward);

    // 0x827AF428
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETSPAWNSTANCE_H
