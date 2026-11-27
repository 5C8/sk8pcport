// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetSimRate: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETSIMRATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETSIMRATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Lua (ModuleTime::SetSimRate, the cMsgSetSimRate_PostMessage binding),
/// Sk8::Behaviours::SlowMotionController and the visual director's slow-motion update to
/// Sk8::Simulation::OnRequestSetSimRate, which makes fSimTime the simulation step in seconds (timer
/// at 1 / fSimTime Hz, rounded) and, for any step other than the normal 1/60 s, resets the rate
/// after fTicksOfSlowMotion + 1 ticks (kMaxTicksForSlowMotion when fTicksOfSlowMotion is not
/// positive).
class cMsgSetSimRate : public Hermes::Message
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
        float fSimTime;
        int fTicksOfSlowMotion;

        StaticData(EventSys::Hash32, float, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    float fSimTime;
    int fTicksOfSlowMotion;

public:
    static unsigned int _GetSize();

    // 0x827AF328
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x3FBF5E43);    // EventSys::Hash32("cMsgSetSimRate")
    }

    // 0x827AF340
    cMsgSetSimRate(float SimTime, int TicksOfSlowMotion)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetSimRate), 0)
        , fSimTime(SimTime)
        , fTicksOfSlowMotion(TicksOfSlowMotion)
    {
    }

    // 0x827AF378
    float GetSimTime() const
    {
        return fSimTime;
    }

    void SetSimTime(float);

    // 0x827AF388
    int GetTicksOfSlowMotion() const
    {
        return fTicksOfSlowMotion;
    }

    void SetTicksOfSlowMotion(int);

    // 0x827AF398
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETSIMRATE_H
