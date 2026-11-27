// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgReplaySetCurrentFrame: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETCURRENTFRAME_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETCURRENTFRAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted by the replay editor (Sk8::FE::ReplayMenuCmdTranslator
/// MovePlayheadToFrame/MovePlayheadToMarker, Sk8::BE::ReplayBackEnd::RenderUpdate and
/// CancelMovieRendering) to Sk8::ManualTimeController::Implementation, which moves the replay to
/// frame fCurrentFrameNumber (SetCurrentFrame).
class cMsgReplaySetCurrentFrame : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 3,
    };

    static const Hermes::MessageDef MessageDefinition;
private:
    unsigned int fCurrentFrameNumber;

public:
    static unsigned int _GetSize();

    // 0x82CAD938
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xCE3FCD14);    // EventSys::Hash32("cMsgReplaySetCurrentFrame")
    }

    // 0x838354E0
    cMsgReplaySetCurrentFrame(unsigned int CurrentFrameNumber)
        : Hermes::Message(_GetKind(), sizeof(cMsgReplaySetCurrentFrame), 0)
        , fCurrentFrameNumber(CurrentFrameNumber)
    {
    }

    // 0x82CAD950
    unsigned int GetCurrentFrameNumber() const
    {
        return fCurrentFrameNumber;
    }

    void SetCurrentFrameNumber(unsigned int);

    // 0x83852DB8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETCURRENTFRAME_H
