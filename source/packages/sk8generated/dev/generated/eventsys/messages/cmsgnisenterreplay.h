// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISEnterReplay: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISENTERREPLAY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISENTERREPLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::NISManager::RunReplayNIS and Lua (the cMsgNISEnterReplay_PostMessage binding) to
/// Sk8::Scene::SceneManagerImpl::ReceiveNISEnterReplayMsg, which sets the scene player's replay
/// frames to fStartFrameNumber to fEndFrameNumber and starts the non-interactive sequence (NIS) the
/// scene chooser picks for fSceneType and fSceneName.
class cMsgNISEnterReplay : public Hermes::Message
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
        unsigned int fStartFrameNumber;
        unsigned int fEndFrameNumber;

        StaticData(EventSys::Hash32, int, const char *, unsigned int, unsigned int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fSceneType;
    const char *fSceneName;
    unsigned int fStartFrameNumber;
    unsigned int fEndFrameNumber;

public:
    static unsigned int _GetSize();

    // 0x827ABC10
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x01AD5D91);    // EventSys::Hash32("cMsgNISEnterReplay")
    }

    // 0x827ABC28
    cMsgNISEnterReplay(int SceneType, const char *SceneName, unsigned int StartFrameNumber, unsigned int EndFrameNumber)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISEnterReplay), 0)
        , fSceneType(SceneType)
        , fSceneName(SceneName)
        , fStartFrameNumber(StartFrameNumber)
        , fEndFrameNumber(EndFrameNumber)
    {
    }

    // 0x827ABC70
    int GetSceneType() const
    {
        return fSceneType;
    }

    void SetSceneType(int);

    // 0x827ABC80
    const char *GetSceneName() const
    {
        return fSceneName;
    }

    void SetSceneName(const char *);

    // 0x827ABC90
    unsigned int GetStartFrameNumber() const
    {
        return fStartFrameNumber;
    }

    void SetStartFrameNumber(unsigned int);

    // 0x827ABCA0
    unsigned int GetEndFrameNumber() const
    {
        return fEndFrameNumber;
    }

    void SetEndFrameNumber(unsigned int);

    // 0x827ABCB0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISENTERREPLAY_H
