// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISEnterBasic: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISENTERBASIC_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISENTERBASIC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "generated/eventsys/messages/cmsgnisfepopstate.h"
/// Sent by Sk8::NISManager::RunBasicNIS and Lua (the cMsgNISEnterBasic_PostMessage binding) to
/// Sk8::Scene::SceneManagerImpl::ReceiveNISEnterBasicMsg, which starts the non-interactive sequence
/// (NIS) the scene chooser picks for fSceneType and fSceneName (VerifyScene, StartNIS).
class cMsgNISEnterBasic : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        int fSceneType;
        const char *fSceneName;

        StaticData(EventSys::Hash32, int, const char *);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fSceneType;
    const char *fSceneName;

public:
    static unsigned int _GetSize();

    // 0x827ABB60
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x70779205);    // EventSys::Hash32("cMsgNISEnterBasic")
    }

    // 0x827ABB78
    cMsgNISEnterBasic(int SceneType, const char *SceneName)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISEnterBasic), 0)
        , fSceneType(SceneType)
        , fSceneName(SceneName)
    {
    }

    // 0x827ABBB0
    int GetSceneType() const
    {
        return fSceneType;
    }

    void SetSceneType(int);

    // 0x827ABBC0
    const char *GetSceneName() const
    {
        return fSceneName;
    }

    void SetSceneName(const char *);

    // 0x827ABBD0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISENTERBASIC_H
