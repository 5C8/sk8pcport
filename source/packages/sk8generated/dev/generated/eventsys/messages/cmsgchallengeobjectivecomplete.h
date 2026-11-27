// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgChallengeObjectiveComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGCHALLENGEOBJECTIVECOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGCHALLENGEOBJECTIVECOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "generated/eventsys/messages/cmsgsetsimrate.h"
/// Sent by Lua (Lua::ModuleHUD::MarkTutorialObjectiveComplete, the
/// cMsgChallengeObjectiveComplete_PostMessage binding) to
/// Sk8::VisualDirector::VDWriter::ReceiveChallengeObjectiveCompleteMsg, which restarts
/// mTimeSinceChallengeObjective (the time since a challenge objective was last completed) at 0.
class cMsgChallengeObjectiveComplete : public Hermes::Message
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
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827A9348
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x72A3428B);    // EventSys::Hash32("cMsgChallengeObjectiveComplete")
    }

    // 0x827A9360
    cMsgChallengeObjectiveComplete()
        : Hermes::Message(_GetKind(), sizeof(cMsgChallengeObjectiveComplete), 0)
    {
    }

    // 0x827A9390
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGCHALLENGEOBJECTIVECOMPLETE_H
