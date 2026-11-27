// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSpawnPlayer: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSPAWNPLAYER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSPAWNPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted from Lua (ModuleChallengeManager::SpawnPlayer, ModuleOnline::SpawnLocalPlayer and the
/// cMsgSpawnPlayer_PostMessage binding) to Sk8::PlayerUI: spawns the local player.
class cMsgSpawnPlayer : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 4,
    };

    /// The message as data (kind, port): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AFB60
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x4D9828B9);    // EventSys::Hash32("cMsgSpawnPlayer")
    }

    // 0x827AFB78
    cMsgSpawnPlayer()
        : Hermes::Message(_GetKind(), sizeof(cMsgSpawnPlayer), 0)
    {
    }

    // 0x827AFBA8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSPAWNPLAYER_H
