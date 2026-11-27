// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISTimeSelect: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISTIMESELECT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISTIMESELECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::NISManager::TimeSelect and Lua (the cMsgNISTimeSelect_PostMessage binding) to
/// Sk8::Scene::SceneManagerImpl::ReceiveNISTimeSelectMsg, which moves the scene player's active
/// scene to fSeconds (IScenePlayer::SetTimeElapsed).
class cMsgNISTimeSelect : public Hermes::Message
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
        float fSeconds;

        StaticData(EventSys::Hash32, float);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    float fSeconds;

public:
    static unsigned int _GetSize();

    // 0x827AC668
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x74CD526A);    // EventSys::Hash32("cMsgNISTimeSelect")
    }

    // 0x827AC680
    cMsgNISTimeSelect(float Seconds)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISTimeSelect), 0)
        , fSeconds(Seconds)
    {
    }

    // 0x827AC6B8
    float GetSeconds() const
    {
        return fSeconds;
    }

    void SetSeconds(float);

    // 0x827AC6C8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISTIMESELECT_H
