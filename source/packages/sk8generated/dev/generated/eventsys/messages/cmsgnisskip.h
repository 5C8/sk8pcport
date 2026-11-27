// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISSkip: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISSKIP_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISSKIP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::NISManager::SkipNIS and Lua (the cMsgNISSkip_PostMessage binding) to
/// Sk8::Scene::SceneManagerImpl::ReceiveNISSkipMsg, which, unless the ICE editor is on, a kill is
/// pending or the non-interactive sequence (NIS) cannot be skipped, has it killed (mDoKillNIS, kill
/// type NIS_KILL_TYPE_INPUT).
class cMsgNISSkip : public Hermes::Message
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

    // 0x827AC550
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x72DAE530);    // EventSys::Hash32("cMsgNISSkip")
    }

    // 0x827AC568
    cMsgNISSkip()
        : Hermes::Message(_GetKind(), sizeof(cMsgNISSkip), 0)
    {
    }

    // 0x827AC598
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISSKIP_H
