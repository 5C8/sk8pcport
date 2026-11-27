// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgStreamerStalledPresToPres: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSTREAMERSTALLEDPRESTOPRES_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSTREAMERSTALLEDPRESTOPRES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "singletons/thepausemanager.h"
/// Posted by Sk8::GameModule::DoLoadScreenOnStreamerStalled (and from Lua) on the presentation side
/// to the replay time controllers (Sk8::ManualTimeController,
/// Sk8::Scene::SceneReplayTimeController, Sk8::Challenge::PhotoReplayController): tells them
/// whether the world streamer is stalled (fStreamerIsStalled).
class cMsgStreamerStalledPresToPres : public Hermes::Message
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
        bool fStreamerIsStalled;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fStreamerIsStalled;

public:
    static unsigned int _GetSize();

    // 0x827AFE58
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA44D13CE);    // EventSys::Hash32("cMsgStreamerStalledPresToPres")
    }

    // 0x827AFE70
    cMsgStreamerStalledPresToPres(bool StreamerIsStalled)
        : Hermes::Message(_GetKind(), sizeof(cMsgStreamerStalledPresToPres), 0)
        , fStreamerIsStalled(StreamerIsStalled)
    {
    }

    // 0x827AFEA8
    bool GetStreamerIsStalled() const
    {
        return fStreamerIsStalled;
    }

    void SetStreamerIsStalled(bool);

    // 0x827AFEB8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSTREAMERSTALLEDPRESTOPRES_H
