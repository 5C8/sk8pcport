// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgManualTimeStartEndFrames: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGMANUALTIMESTARTENDFRAMES_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGMANUALTIMESTARTENDFRAMES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::ManualTimeController::Implementation (SetStartFrame, SetEndFrame) and Lua (the
/// cMsgManualTimeStartEndFrames_PostMessage binding) to
/// Sk8::FE::FrontEndManager::ReceiveManualTimeStartEndFramesMsg, which sets the replay back end's
/// timeline to frames fStartFrame to fEndFrame (ReplayTimeline::SetStartEndFrames).
class cMsgManualTimeStartEndFrames : public Hermes::Message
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
        unsigned int fStartFrame;
        unsigned int fEndFrame;

        StaticData(EventSys::Hash32, unsigned int, unsigned int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned int fStartFrame;
    unsigned int fEndFrame;

public:
    static unsigned int _GetSize();

    // 0x827AB580
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xFE5F4951);    // EventSys::Hash32("cMsgManualTimeStartEndFrames")
    }

    // 0x827AB598
    cMsgManualTimeStartEndFrames(unsigned int StartFrame, unsigned int EndFrame)
        : Hermes::Message(_GetKind(), sizeof(cMsgManualTimeStartEndFrames), 0)
        , fStartFrame(StartFrame)
        , fEndFrame(EndFrame)
    {
    }

    // 0x827AB5D0
    unsigned int GetStartFrame() const
    {
        return fStartFrame;
    }

    void SetStartFrame(unsigned int);

    // 0x827AB5E0
    unsigned int GetEndFrame() const
    {
        return fEndFrame;
    }

    void SetEndFrame(unsigned int);

    // 0x827AB5F0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGMANUALTIMESTARTENDFRAMES_H
