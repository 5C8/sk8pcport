// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgFilmReplayFinished: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGFILMREPLAYFINISHED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGFILMREPLAYFINISHED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::FilmReplayController::Update and Lua (the
/// cMsgFilmReplayFinished_PostMessage binding) to
/// Sk8::Audio::AudioSystem::AudioFilmReplayFinishedMsg, which tells the pause sound object
/// (Sk8::Audio::SFXObj_Pause::FilmReplayFinished, when there is one) and clears
/// mbInFilmReplayChallenge.
class cMsgFilmReplayFinished : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 10,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827A9DF0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xB63D4790);    // EventSys::Hash32("cMsgFilmReplayFinished")
    }

    // 0x827A9E08
    cMsgFilmReplayFinished()
        : Hermes::Message(_GetKind(), sizeof(cMsgFilmReplayFinished), 0)
    {
    }

    // 0x827A9E38
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGFILMREPLAYFINISHED_H
