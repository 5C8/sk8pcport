// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAdvanceTime: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGADVANCETIME_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGADVANCETIME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BE::ReplayBackEnd::RenderUpdate and Lua (the cMsgAdvanceTime_PostMessage binding)
/// to Sk8::EncoderTimeController::ReceiveAdvanceTimeMsg, which, while a replay is encoded to video,
/// adds the keyframe speed (in percent) times the video frame stride to the frames to advance and
/// skips the replay data forward by the whole frames, at most to the end frame.
class cMsgAdvanceTime : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 3,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827A7C98
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x83E972E5);    // EventSys::Hash32("cMsgAdvanceTime")
    }

    // 0x827A7CB0
    cMsgAdvanceTime()
        : Hermes::Message(_GetKind(), sizeof(cMsgAdvanceTime), 0)
    {
    }

    // 0x827A7CE0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGADVANCETIME_H
