// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISLoadFinish: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISLOADFINISH_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISLOADFINISH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Scene::SceneManagerImpl::UpdateLoadState and Lua (the cMsgNISLoadFinish_PostMessage
/// binding) to Sk8::FE::FrontEndManager::ReceiveNISLoadFinnishedMsg, which clears mNISLoading and
/// ends the simulation's current transition (Sk8::TransitionManager::EndTransition).
class cMsgNISLoadFinish : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 4,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AC1C8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE22FAFF7);    // EventSys::Hash32("cMsgNISLoadFinish")
    }

    // 0x827AC1E0
    cMsgNISLoadFinish()
        : Hermes::Message(_GetKind(), sizeof(cMsgNISLoadFinish), 0)
    {
    }

    // 0x827AC210
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISLOADFINISH_H
