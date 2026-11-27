// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISSetup: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISSETUP_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISSETUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::NISManager::CameraInfoRequest and Lua (the cMsgNISSetup_PostMessage binding) to
/// Sk8::Scene::SceneManagerImpl::ReceiveNISSetupMsg, which takes the camera at time 0 of the scene
/// the scene chooser picks for fSceneType and fSceneName into mCameraPanInfo and has it sent
/// (mSendCameraPanInfo).
class cMsgNISSetup : public Hermes::Message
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

    // 0x827AC4A0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA77175C4);    // EventSys::Hash32("cMsgNISSetup")
    }

    // 0x827AC4B8
    cMsgNISSetup(int SceneType, const char *SceneName)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISSetup), 0)
        , fSceneType(SceneType)
        , fSceneName(SceneName)
    {
    }

    // 0x827AC4F0
    int GetSceneType() const
    {
        return fSceneType;
    }

    void SetSceneType(int);

    // 0x827AC500
    const char *GetSceneName() const
    {
        return fSceneName;
    }

    void SetSceneName(const char *);

    // 0x827AC510
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISSETUP_H
