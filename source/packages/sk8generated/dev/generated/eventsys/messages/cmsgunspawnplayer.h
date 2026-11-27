// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgUnspawnPlayer: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGUNSPAWNPLAYER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGUNSPAWNPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Lua (ModuleChallengeManager::SpawnPlayer, ModuleOnline::SpawnLocalPlayer, the
/// cMsgUnspawnPlayer_PostMessage binding) to Sk8::PlayerUI::ReceiveUnspawnMsg, which issues an
/// unspawn command (Sk8::PlayerUnSpawnData with the player's index) through its command proxy.
class cMsgUnspawnPlayer : public Hermes::Message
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

    // 0x827B0718
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x9A249E13);    // EventSys::Hash32("cMsgUnspawnPlayer")
    }

    // 0x827B0730
    cMsgUnspawnPlayer()
        : Hermes::Message(_GetKind(), sizeof(cMsgUnspawnPlayer), 0)
    {
    }

    // 0x827B0760
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGUNSPAWNPLAYER_H
