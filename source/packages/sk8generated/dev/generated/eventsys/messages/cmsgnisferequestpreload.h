// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISFERequestPreload: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISFEREQUESTPRELOAD_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISFEREQUESTPRELOAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "sk8extern/scene/scenefetypes.h"

/// Sent by Sk8::Scene::ScenePlayer::FERequestPreload to
/// Sk8::FE::FrontEndManager::ReceiveNISFERequestPreloadStateMsg, which has the NIS back-end state
/// preload the HUD NIS states listed in fSceneOverlayUsage
/// (Sk8::BackEndState_NIS::PreloadNISStates).
class cMsgNISFERequestPreload : public Hermes::Message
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
        Sk8::Scene::SceneOverlayUsage_t fSceneOverlayUsage;

        StaticData(EventSys::Hash32, Sk8::Scene::SceneOverlayUsage_t);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::Scene::SceneOverlayUsage_t fSceneOverlayUsage;

public:
    static unsigned int _GetSize();

    // 0x827AC068
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x77645B8F);    // EventSys::Hash32("cMsgNISFERequestPreload")
    }

    // 0x827AC080
    cMsgNISFERequestPreload(Sk8::Scene::SceneOverlayUsage_t _SceneOverlayUsage)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISFERequestPreload), 0)
        , fSceneOverlayUsage(_SceneOverlayUsage)
    {
    }

    // 0x838368F0
    Sk8::Scene::SceneOverlayUsage_t GetSceneOverlayUsage() const
    {
        return fSceneOverlayUsage;
    }

    void SetSceneOverlayUsage(Sk8::Scene::SceneOverlayUsage_t);

    // 0x827AC100
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISFEREQUESTPRELOAD_H
