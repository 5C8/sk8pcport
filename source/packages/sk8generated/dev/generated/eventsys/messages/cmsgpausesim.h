// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPauseSim: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPAUSESIM_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPAUSESIM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "command/commanddata.h"
#include "main/simpres/datasysman.h"
/// Sent by Sk8::Scene::SceneManagerImpl (character view mode start, unload view mode stop) and
/// cGameAssetManager::Update to Sk8::SimThreadMsgMan: pauses or resumes the simulation (fPauseOn)
/// with the pause state fPauseState.
class cMsgPauseSim : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 2,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        int fPauseOn;
        Sk8::ePauseState fPauseState;

        StaticData(EventSys::Hash32, int, Sk8::ePauseState);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPauseOn;
    Sk8::ePauseState fPauseState;

public:
    static unsigned int _GetSize();

    // 0x827ACA80
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xDDC8C41A);    // EventSys::Hash32("cMsgPauseSim")
    }

    // 0x827ACA98
    cMsgPauseSim(int PauseOn, Sk8::ePauseState PauseState)
        : Hermes::Message(_GetKind(), sizeof(cMsgPauseSim), 0)
        , fPauseOn(PauseOn)
        , fPauseState(PauseState)
    {
    }

    // 0x827ACAD0
    int GetPauseOn() const
    {
        return fPauseOn;
    }

    void SetPauseOn(int);

    // 0x82CAD708
    Sk8::ePauseState GetPauseState() const
    {
        return fPauseState;
    }

    void SetPauseState(Sk8::ePauseState);

    // 0x827ACAE0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPAUSESIM_H
