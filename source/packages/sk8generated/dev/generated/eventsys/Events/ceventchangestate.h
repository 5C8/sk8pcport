// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cEventChangeState: the generated EventSys event that switches a challenge activity's state.

#ifndef GENERATED_EVENTSYS_EVENTS_CEVENTCHANGESTATE_H
#define GENERATED_EVENTSYS_EVENTS_CEVENTCHANGESTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/eventdef.h"
#include "eventsys/runtime/eventsys.h"
namespace ChallengeRuntime { class cActivity; }
/// Queued by ChallengeRuntime::cActivity::Run and cActivity::ChangeStateFromScript: when the event
/// queue runs (destroys) it, activity fActivity enters its state named fStateNameHash.
class cEventChangeState : public EventSys::Event
{
public:
    // Initialized in the class: operator new passes the queue as a constant (li r4, 7).
    static const int kQueue = 7;
    static const unsigned int kEventID = 0x4C7711C7;    // EventSys::Hash32("cEventChangeState")
    static const EventSys::EventDef EventDefinition;
private:
    ChallengeRuntime::cActivity *fActivity;
    unsigned int fStateNameHash;

public:
    // 0x8377A0C8
    /// Allocates the event in the buffer of its queue.
    static void *operator new(unsigned int size)
    {
        return EventSys::Event::Allocate(size, kQueue);
    }

    cEventChangeState(ChallengeRuntime::cActivity *pActivity, unsigned int pStateNameHash);

    virtual ~cEventChangeState();

    virtual const void *Print() const;

    virtual const char *GetEventName() const;
};

#endif // GENERATED_EVENTSYS_EVENTS_CEVENTCHANGESTATE_H
