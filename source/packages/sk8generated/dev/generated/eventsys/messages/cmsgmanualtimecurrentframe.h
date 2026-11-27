// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgManualTimeCurrentFrame: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGMANUALTIMECURRENTFRAME_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGMANUALTIMECURRENTFRAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::ManualTimeController::Implementation (SetCurrentFrame, Update) and Lua (the
/// cMsgManualTimeCurrentFrame_PostMessage binding) to
/// Sk8::FE::FrontEndManager::ReceiveManualTimeCurrentFrameMsg, which keeps fCurrentFrame as the
/// front end's copy of the replay's current frame (mManualTimeCurrentFrame).
class cMsgManualTimeCurrentFrame : public Hermes::Message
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
        unsigned int fCurrentFrame;

        StaticData(EventSys::Hash32, unsigned int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned int fCurrentFrame;

public:
    static unsigned int _GetSize();

    // 0x827AB4E0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x331AD2D3);    // EventSys::Hash32("cMsgManualTimeCurrentFrame")
    }

    // 0x827AB4F8
    cMsgManualTimeCurrentFrame(unsigned int CurrentFrame)
        : Hermes::Message(_GetKind(), sizeof(cMsgManualTimeCurrentFrame), 0)
        , fCurrentFrame(CurrentFrame)
    {
    }

    // 0x827AB530
    unsigned int GetCurrentFrame() const
    {
        return fCurrentFrame;
    }

    void SetCurrentFrame(unsigned int);

    // 0x827AB540
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGMANUALTIMECURRENTFRAME_H
