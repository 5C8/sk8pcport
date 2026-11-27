// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPlayerDisconnected: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPLAYERDISCONNECTED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPLAYERDISCONNECTED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "generated/eventsys/messages/cmsgrumblechannel.h"
/// Sent by Sk8::SkaterManager::OnCommand when a player un-spawn command (Sk8::PlayerUnSpawnData)
/// says the player disconnected (mDisconnected), after the player is destroyed, and by Lua (the
/// cMsgPlayerDisconnected_PostMessage binding), through the challenge event broadcaster:
/// fPlayerIndex is the un-spawned mPlayerIndex. Handled only in Lua
/// (cMsgPlayerDisconnected_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgPlayerDisconnected : public Hermes::Message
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

    // 0x827ACCE8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xAE2B908E);    // EventSys::Hash32("cMsgPlayerDisconnected")
    }

    // 0x827ACD00
    cMsgPlayerDisconnected(int PlayerIndex)
        : Hermes::Message(_GetKind(), sizeof(cMsgPlayerDisconnected), 0)
        , fPlayerIndex(PlayerIndex)
    {
    }

    // 0x827ACD38
    int GetPlayerIndex() const
    {
        return fPlayerIndex;
    }

    void SetPlayerIndex(int);

    // 0x827ACD48
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPLAYERDISCONNECTED_H
