// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgOpenUnlockCoverageOverlay: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGOPENUNLOCKCOVERAGEOVERLAY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGOPENUNLOCKCOVERAGEOVERLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by cProgressionManager::ProcessActions and Lua (the
/// cMsgOpenUnlockCoverageOverlay_PostMessage binding) to
/// Sk8::FE::FrontEndManager::ReceiveOpenUnlockCoverageOverlayMsg, which pushes the unlock coverage
/// overlay HUD state (eSk8HUDState_UnlockCoverageOverlay).
class cMsgOpenUnlockCoverageOverlay : public Hermes::Message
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

    // 0x827AC8D0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE3D86340);    // EventSys::Hash32("cMsgOpenUnlockCoverageOverlay")
    }

    // 0x827AC8E8
    cMsgOpenUnlockCoverageOverlay()
        : Hermes::Message(_GetKind(), sizeof(cMsgOpenUnlockCoverageOverlay), 0)
    {
    }

    // 0x827AC918
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGOPENUNLOCKCOVERAGEOVERLAY_H
