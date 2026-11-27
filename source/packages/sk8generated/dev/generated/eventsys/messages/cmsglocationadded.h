// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgLocationAdded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGLOCATIONADDED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGLOCATIONADDED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "rw/math/vpu/vector3.h"

/// Posted only by Lua (the cMsgLocationAdded_PostMessage binding): location fhashname at fPosition
/// was added. Handled by Sk8::Challenge::cChallengeCharacterManager::ReceiveLocationAddedMessage
/// (handler added by the cChallengeCharacterManager constructor), which has the pending character
/// spawns updated next frame (UpdatePendingSpawnsNextFrame); the fields are not read.
class cMsgLocationAdded : public Hermes::Message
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
        rw::math::vpu::Vector3 fPosition;
        int fhashname;

        StaticData(EventSys::Hash32, rw::math::vpu::Vector3, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    rw::math::vpu::Vector3 fPosition;
    int fhashname;

public:
    static unsigned int _GetSize();

    // 0x827AB248
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x88A2DA98);    // EventSys::Hash32("cMsgLocationAdded")
    }

    // 0x827AB260
    cMsgLocationAdded(rw::math::vpu::Vector3 _Position, int _hashname)
        : Hermes::Message(_GetKind(), sizeof(cMsgLocationAdded), 0)
        , fPosition(_Position)
        , fhashname(_hashname)
    {
    }

    rw::math::vpu::Vector3 GetPosition() const;

    void SetPosition(rw::math::vpu::Vector3);

    // 0x827AB2A8
    int Gethashname() const
    {
        return fhashname;
    }

    void Sethashname(int);

    // 0x827AB2B8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGLOCATIONADDED_H
