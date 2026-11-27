// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgFETimeline: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGFETIMELINE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGFETIMELINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

namespace Sk8 { namespace BE { struct tBasicKeyframes; } }

/// Sent by Sk8::BE::ReplayEditingTimeline::SendTimelineToPresentation to
/// Sk8::ManualTimeController::Implementation::ReceiveFETimelineMsg, which turns the camera and
/// effect selection modes off, copies the 20 keyframes fKeyFrames points to into its presentation
/// timeline (frames below 0 as -1) and deletes fKeyFrames (the sender allocates it).
class cMsgFETimeline : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    static const Hermes::MessageDef MessageDefinition;
private:
    Sk8::BE::tBasicKeyframes *fKeyFrames;

public:
    static unsigned int _GetSize();

    // 0x82CAD8D8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x17C16572);    // EventSys::Hash32("cMsgFETimeline")
    }

    // 0x838E77F0
    cMsgFETimeline(Sk8::BE::tBasicKeyframes *KeyFrames)
        : Hermes::Message(_GetKind(), sizeof(cMsgFETimeline), 0)
        , fKeyFrames(KeyFrames)
    {
    }

    // 0x82CAD8F0
    Sk8::BE::tBasicKeyframes *GetKeyFrames() const
    {
        return fKeyFrames;
    }

    void SetKeyFrames(Sk8::BE::tBasicKeyframes *);

    // 0x83905BA0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGFETIMELINE_H
