// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgTeleport: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGTELEPORT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGTELEPORT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "rw/math/vpu/matrix44affine.h"

/// Teleports the skater to Transform (handled by Sk8::SimController and Sk8::PlayerUI).
class cMsgTeleport : public Hermes::Message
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
        rw::math::vpu::Matrix44Affine fTransform;

        StaticData(EventSys::Hash32, rw::math::vpu::Matrix44Affine);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    rw::math::vpu::Matrix44Affine fTransform;

public:
    static unsigned int _GetSize();

    // 0x827AFFC8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x8FCDC5E2);    // EventSys::Hash32("cMsgTeleport")
    }

    // 0x827AFFE0
    cMsgTeleport(rw::math::vpu::Matrix44Affine _Transform)
        : Hermes::Message(_GetKind(), sizeof(cMsgTeleport), 0)
        , fTransform(_Transform)
    {
    }

    // 0x83099100
    rw::math::vpu::Matrix44Affine GetTransform() const
    {
        return fTransform;
    }

    void SetTransform(rw::math::vpu::Matrix44Affine);

    // 0x827B0050
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGTELEPORT_H
