// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgOpenUnlockOverlay: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGOPENUNLOCKOVERLAY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGOPENUNLOCKOVERLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted by cProgressionManager::ProcessActions and from Lua (the
/// cMsgOpenUnlockOverlay_PostMessage binding) to open the front end's unlock overlay. No C++
/// handler in the binary (Lua handles it).
class cMsgOpenUnlockOverlay : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 8,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AC958
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA0C15D93);    // EventSys::Hash32("cMsgOpenUnlockOverlay")
    }

    // 0x827AC970
    cMsgOpenUnlockOverlay()
        : Hermes::Message(_GetKind(), sizeof(cMsgOpenUnlockOverlay), 0)
    {
    }

    // 0x827AC9A0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGOPENUNLOCKOVERLAY_H
