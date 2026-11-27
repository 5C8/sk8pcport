// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cEventTest: the generated EventSys test event.

#ifndef GENERATED_EVENTSYS_EVENTS_CEVENTTEST_H
#define GENERATED_EVENTSYS_EVENTS_CEVENTTEST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/eventdef.h"
#include "eventsys/runtime/eventsys.h"

/// The EventSys test event: no code in the binary creates it (the binary has no copy of its
/// operator new). Its constructor prints that it was created; its destructor, which runs when the
/// event queue reaches it, prints fTestEventText and fTestEventFloat.
class cEventTest : public EventSys::Event
{
public:
    // Initialized in the class, as the same generator does for cEventChangeState (whose operator
    // new passes kQueue as a constant).
    static const int kQueue = 1;
    static const unsigned int kEventID = 0x7AED9ECC;    // EventSys::Hash32("cEventTest")
    static const EventSys::EventDef EventDefinition;
private:
    const char *fTestEventText;
    float fTestEventFloat;

public:
    /// Allocates the event in the buffer of its queue.
    static void *operator new(unsigned int size)
    {
        return EventSys::Event::Allocate(size, kQueue);
    }

    cEventTest(const char *pTestEventText, float pTestEventFloat);

    virtual ~cEventTest();

    virtual const void *Print() const;

    virtual const char *GetEventName() const;
};

#endif // GENERATED_EVENTSYS_EVENTS_CEVENTTEST_H
