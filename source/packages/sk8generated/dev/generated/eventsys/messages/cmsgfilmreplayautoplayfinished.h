// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgFilmReplayAutoplayFinished: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGFILMREPLAYAUTOPLAYFINISHED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGFILMREPLAYAUTOPLAYFINISHED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::FilmReplayController::Update and Lua (the
/// cMsgFilmReplayAutoplayFinished_PostMessage binding) to
/// Sk8::FE::FrontEndManager::ReceiveFilmReplayAutoPlayFinishedMsg, which, in a film challenge, sets
/// the film challenge HUD state (eSk8HUDState_MissionFilmChallenge) to its sub-state 6; the handler
/// does not read fFilmReplayFinished.
class cMsgFilmReplayAutoplayFinished : public Hermes::Message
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
        bool fFilmReplayFinished;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fFilmReplayFinished;

public:
    static unsigned int _GetSize();

    // 0x827A9D50
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF5562738);    // EventSys::Hash32("cMsgFilmReplayAutoplayFinished")
    }

    // 0x827A9D68
    cMsgFilmReplayAutoplayFinished(bool FilmReplayFinished)
        : Hermes::Message(_GetKind(), sizeof(cMsgFilmReplayAutoplayFinished), 0)
        , fFilmReplayFinished(FilmReplayFinished)
    {
    }

    // 0x827A9DA0
    bool GetFilmReplayFinished() const
    {
        return fFilmReplayFinished;
    }

    void SetFilmReplayFinished(bool);

    // 0x827A9DB0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGFILMREPLAYAUTOPLAYFINISHED_H
