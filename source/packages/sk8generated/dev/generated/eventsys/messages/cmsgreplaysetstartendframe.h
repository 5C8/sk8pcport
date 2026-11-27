// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgReplaySetStartEndFrame: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETSTARTENDFRAME_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETSTARTENDFRAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted by the replay editor (Sk8::FE::ReplayMenuCmdTranslator SetStartEndFrames,
/// Sk8::BE::ReplayBackEnd::RenderUpdate and CancelMovieRendering) to
/// Sk8::ManualTimeController::Implementation, which sets the replay's start and end frames
/// (fStartFrameNumber, fEndFrameNumber).
class cMsgReplaySetStartEndFrame : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 3,
    };

    static const Hermes::MessageDef MessageDefinition;
private:
    unsigned int fStartFrameNumber;
    unsigned int fEndFrameNumber;

public:
    static unsigned int _GetSize();

    // 0x82CAD960
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x47998A75);    // EventSys::Hash32("cMsgReplaySetStartEndFrame")
    }

    // 0x838353D8
    cMsgReplaySetStartEndFrame(unsigned int StartFrameNumber, unsigned int EndFrameNumber)
        : Hermes::Message(_GetKind(), sizeof(cMsgReplaySetStartEndFrame), 0)
        , fStartFrameNumber(StartFrameNumber)
        , fEndFrameNumber(EndFrameNumber)
    {
    }

    // 0x82CAD978
    unsigned int GetStartFrameNumber() const
    {
        return fStartFrameNumber;
    }

    void SetStartFrameNumber(unsigned int);

    // 0x82CAD988
    unsigned int GetEndFrameNumber() const
    {
        return fEndFrameNumber;
    }

    void SetEndFrameNumber(unsigned int);

    // 0x83852D28
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETSTARTENDFRAME_H
