// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgClearSessionMarker: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGCLEARSESSIONMARKER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGCLEARSESSIONMARKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "singletons/thepausemanager.h"
/// Sent by Sk8::Challenge::cActivityManager::CompleteChallenge and Lua (the
/// cMsgClearSessionMarker_PostMessage binding) to Sk8::PlayerUI::ReceiveClearSessionMarkerMsg,
/// which clears the player's session marker (when the player UI has one).
class cMsgClearSessionMarker : public Hermes::Message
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

    // 0x827A94F8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x523ED4CC);    // EventSys::Hash32("cMsgClearSessionMarker")
    }

    // 0x827A9510
    cMsgClearSessionMarker()
        : Hermes::Message(_GetKind(), sizeof(cMsgClearSessionMarker), 0)
    {
    }

    // 0x827A9540
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGCLEARSESSIONMARKER_H
