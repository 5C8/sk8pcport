// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetSessionMarker: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETSESSIONMARKER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETSESSIONMARKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"

/// Posted by Lua (ModuleChallenge::SetNewSessionMarker, ModuleAI::StreamTeleportLocalPlayer) and
/// Sk8::Challenge::ChallengeAIManager::RepositionAI to Sk8::PlayerUI: sets the player's session
/// marker (the spot the skater respawns at) to fTransform, with fFootForward as the leading foot.
class cMsgSetSessionMarker : public Hermes::Message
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
        Sk8::Skater::FootForward fFootForward;

        StaticData(EventSys::Hash32, rw::math::vpu::Matrix44Affine, Sk8::Skater::FootForward);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    rw::math::vpu::Matrix44Affine fTransform;
    Sk8::Skater::FootForward fFootForward;

public:
    static unsigned int _GetSize();

    // 0x827AF1C0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x9A96B5F7);    // EventSys::Hash32("cMsgSetSessionMarker")
    }

    // 0x827AF1D8
    cMsgSetSessionMarker(rw::math::vpu::Matrix44Affine _Transform, Sk8::Skater::FootForward _FootForward)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetSessionMarker), 0)
        , fTransform(_Transform)
        , fFootForward(_FootForward)
    {
    }

    // 0x83099190
    rw::math::vpu::Matrix44Affine GetTransform() const
    {
        return fTransform;
    }

    void SetTransform(rw::math::vpu::Matrix44Affine);

    // 0x83098388
    Sk8::Skater::FootForward GetFootForward() const
    {
        return fFootForward;
    }

    void SetFootForward(Sk8::Skater::FootForward);

    // 0x827AF248
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETSESSIONMARKER_H
