// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgChallengeAssetLoadComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGCHALLENGEASSETLOADCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGCHALLENGEASSETLOADCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "generated/attribsys/classes/challenges_hash.h"
#include "singletons/thebackend.h"
/// Sent by Sk8::Challenge::cChallengeAssetManager::Update when the assets of a challenge have
/// loaded (load state eChallengeLoadState_LoadCompleteNotify) and by Lua (the
/// cMsgChallengeAssetLoadComplete_PostMessage binding), through the challenge event broadcaster;
/// fActivityKey is the key of the activity's attribute collection. Handled only in Lua
/// (cMsgChallengeAssetLoadComplete_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgChallengeAssetLoadComplete : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 7,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        unsigned __int64 fActivityKey;

        StaticData(EventSys::Hash32, unsigned __int64);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned __int64 fActivityKey;

public:
    static unsigned int _GetSize();

    // 0x827A92A8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x236A2BD8);    // EventSys::Hash32("cMsgChallengeAssetLoadComplete")
    }

    // 0x827A92C0
    cMsgChallengeAssetLoadComplete(unsigned __int64 _ActivityKey)
        : Hermes::Message(_GetKind(), sizeof(cMsgChallengeAssetLoadComplete), 0)
        , fActivityKey(_ActivityKey)
    {
    }

    // 0x827A92F8
    unsigned __int64 GetActivityKey() const
    {
        return fActivityKey;
    }

    void SetActivityKey(unsigned __int64);

    // 0x827A9308
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGCHALLENGEASSETLOADCOMPLETE_H
