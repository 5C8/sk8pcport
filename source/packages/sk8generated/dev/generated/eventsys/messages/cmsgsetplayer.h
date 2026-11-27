// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetPlayer: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETPLAYER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Lua (ModuleChallengeManager::SetPlayer, the cMsgSetPlayer_PostMessage binding) and the
/// game and party-play loading states of Sk8::Flow::StateLoading to
/// Sk8::PartyPlayUI::ReceiveSetPlayer, which makes fPlayerIndex the active party-play player
/// (PartyPlayUI::SetPlayer).
class cMsgSetPlayer : public Hermes::Message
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
        int fPlayerIndex;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerIndex;

public:
    static unsigned int _GetSize();

    // 0x827AEF50
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x48D42C2F);    // EventSys::Hash32("cMsgSetPlayer")
    }

    // 0x827AEF68
    cMsgSetPlayer(int PlayerIndex)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetPlayer), 0)
        , fPlayerIndex(PlayerIndex)
    {
    }

    // 0x827AEFA0
    int GetPlayerIndex() const
    {
        return fPlayerIndex;
    }

    void SetPlayerIndex(int);

    // 0x827AEFB0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETPLAYER_H
