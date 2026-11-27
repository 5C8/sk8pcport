// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISFEPreloaded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISFEPRELOADED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISFEPRELOADED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::NISManager::FEPreloaded and Lua (the cMsgNISFEPreloaded_PostMessage binding) to
/// Sk8::Scene::SceneManagerImpl::ReceiveNISFEPreloadedMsg, which tells the scene player that the
/// front end has preloaded what the non-interactive sequence (NIS) needs
/// (ScenePlayer::SetFEPreloaded).
class cMsgNISFEPreloaded : public Hermes::Message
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
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827ABF40
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE2DA931F);    // EventSys::Hash32("cMsgNISFEPreloaded")
    }

    // 0x827ABF58
    cMsgNISFEPreloaded()
        : Hermes::Message(_GetKind(), sizeof(cMsgNISFEPreloaded), 0)
    {
    }

    // 0x827ABF88
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISFEPRELOADED_H
