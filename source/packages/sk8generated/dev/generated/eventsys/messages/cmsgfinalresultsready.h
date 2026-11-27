// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgFinalResultsReady: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGFINALRESULTSREADY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGFINALRESULTSREADY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "rwmovie/utils/flvutils.h"
#include "command/commandtypes.h"
#include "util/metacontainer.h"
/// Sent by Sk8::Flow::StateOnlineGame::SendPlayerResults when the final results of an online game
/// have arrived (mFinalResultsMsg) and by Lua (the cMsgFinalResultsReady_PostMessage binding),
/// through the challenge event broadcaster; no fields. Handled only in Lua
/// (cMsgFinalResultsReady_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgFinalResultsReady : public Hermes::Message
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
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827A9E78
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x39EA45FD);    // EventSys::Hash32("cMsgFinalResultsReady")
    }

    // 0x827A9E90
    cMsgFinalResultsReady()
        : Hermes::Message(_GetKind(), sizeof(cMsgFinalResultsReady), 0)
    {
    }

    // 0x827A9EC0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGFINALRESULTSREADY_H
