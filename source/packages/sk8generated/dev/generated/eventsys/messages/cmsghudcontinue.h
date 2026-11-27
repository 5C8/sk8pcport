// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgHUDContinue: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGHUDCONTINUE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGHUDCONTINUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// The player chose to continue from a challenge or menu screen (posted by back-end states:
/// Challenge101, LeaderBoard, SignUpPoster, EndChallengeOptions, Options, PhotoChallenge,
/// XGamesMegaramp).
class cMsgHUDContinue : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 7,
    };

    /// The message as data (kind, port): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AA340
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x1E053B88);    // EventSys::Hash32("cMsgHUDContinue")
    }

    // 0x827AA358
    cMsgHUDContinue()
        : Hermes::Message(_GetKind(), sizeof(cMsgHUDContinue), 0)
    {
    }

    // 0x827AA388
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGHUDCONTINUE_H
