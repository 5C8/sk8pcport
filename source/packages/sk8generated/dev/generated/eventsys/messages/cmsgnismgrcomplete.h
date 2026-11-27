// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISMgrComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISMGRCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISMGRCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Scene::SceneManagerImpl::SendCompletionMessages and Lua (the
/// cMsgNISMgrComplete_PostMessage binding) to Sk8::NISManager::ReceiveNISMgrCompleteMsg, which
/// leaves the non-interactive sequence (clears mIsInNIS, pops the front end's NIS), passes the
/// completion on (cMsgNISChallengeNotify, cMsgNISComplete and cMsgProgressActionDone) and ends or
/// begins the screen transition.
class cMsgNISMgrComplete : public Hermes::Message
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

    // 0x827AC2D8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x62F1478B);    // EventSys::Hash32("cMsgNISMgrComplete")
    }

    // 0x827AC2F0
    cMsgNISMgrComplete()
        : Hermes::Message(_GetKind(), sizeof(cMsgNISMgrComplete), 0)
    {
    }

    // 0x827AC320
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISMGRCOMPLETE_H
