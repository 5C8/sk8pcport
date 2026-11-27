// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRequestCull: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREQUESTCULL_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREQUESTCULL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

namespace Sk8 { class ILivingEntity; }

/// Sent by Sk8::LivingWorld::CensusMan::EvaluativeCullOneEntity and Lua (the
/// cMsgRequestCull_PostMessage binding) to
/// Sk8::Challenge::cChallengeCharacterManager::ReceiveRequestCullMessage, which, when fEntity is
/// one of the characters it spawned (CharacterTreeMap), releases the map and model data of its
/// spawn entry.
class cMsgRequestCull : public Hermes::Message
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
        Sk8::ILivingEntity *fEntity;

        StaticData(EventSys::Hash32, Sk8::ILivingEntity *);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::ILivingEntity *fEntity;

public:
    static unsigned int _GetSize();

    // 0x827AE010
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x3BDC78BC);    // EventSys::Hash32("cMsgRequestCull")
    }

    // 0x827AE028
    cMsgRequestCull(Sk8::ILivingEntity *Entity)
        : Hermes::Message(_GetKind(), sizeof(cMsgRequestCull), 0)
        , fEntity(Entity)
    {
    }

    // 0x827AE060
    Sk8::ILivingEntity *GetEntity() const
    {
        return fEntity;
    }

    void SetEntity(Sk8::ILivingEntity *);

    // 0x827AE070
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREQUESTCULL_H
