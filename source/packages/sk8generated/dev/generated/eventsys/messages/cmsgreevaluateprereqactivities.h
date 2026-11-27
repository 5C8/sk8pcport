// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgReevaluatePrereqActivities: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREEVALUATEPREREQACTIVITIES_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREEVALUATEPREREQACTIVITIES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::cActivityManager::ReevaluatePrereqActivities to
/// Sk8::SimUnlockableManager::ReceiveReevaluatePrereqActivitiesMsg, which updates the locks of the
/// unlockable locations (SimUnlockableLocationMan::UpdateLocationsLocksStatus) and of their
/// environment instances (UnlockableLocationMan::UpdateEnviroInstanceLocks).
class cMsgReevaluatePrereqActivities : public Hermes::Message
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

    // 0x827AD910
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x60630046);    // EventSys::Hash32("cMsgReevaluatePrereqActivities")
    }

    // 0x827AD928
    cMsgReevaluatePrereqActivities()
        : Hermes::Message(_GetKind(), sizeof(cMsgReevaluatePrereqActivities), 0)
    {
    }

    // 0x827AD958
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREEVALUATEPREREQACTIVITIES_H
