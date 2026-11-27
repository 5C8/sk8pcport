// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISFEGo: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISFEGO_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISFEGO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::NISManager::FEGo and Lua (the cMsgNISFEGo_PostMessage binding) to
/// Sk8::Scene::SceneManagerImpl::ReceiveNISFEGoMsg, which lets the scene player go on with the non-
/// interactive sequence (NIS) it holds for the front end (clears its mIsFEWaitForGo).
class cMsgNISFEGo : public Hermes::Message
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

    // 0x827ABD90
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x5E51F32E);    // EventSys::Hash32("cMsgNISFEGo")
    }

    // 0x827ABDA8
    cMsgNISFEGo()
        : Hermes::Message(_GetKind(), sizeof(cMsgNISFEGo), 0)
    {
    }

    // 0x827ABDD8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISFEGO_H
