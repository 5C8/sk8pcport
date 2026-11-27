// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgUnspawnAi: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGUNSPAWNAI_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGUNSPAWNAI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::AI::AISkaterManager::UnspawnAISkater and Lua (the cMsgUnspawnAi_PostMessage
/// binding) to Sk8::PlayerUI::ReceiveAiUnspawnMsg, which sends the player's simulation proxy an
/// unspawn command for AI skater fAiIndex (Sk8::AiUnSpawnData).
class cMsgUnspawnAi : public Hermes::Message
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
        int fAiIndex;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fAiIndex;

public:
    static unsigned int _GetSize();

    // 0x827B0678
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x00D237B9);    // EventSys::Hash32("cMsgUnspawnAi")
    }

    // 0x827B0690
    cMsgUnspawnAi(int AiIndex)
        : Hermes::Message(_GetKind(), sizeof(cMsgUnspawnAi), 0)
        , fAiIndex(AiIndex)
    {
    }

    // 0x827B06C8
    int GetAiIndex() const
    {
        return fAiIndex;
    }

    void SetAiIndex(int);

    // 0x827B06D8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGUNSPAWNAI_H
