// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Events::cEventManager: starts the EA event system (EventSys) and gives it its memory.

#ifndef EVENT_EVENTMANAGER_H
#define EVENT_EVENTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/eventsys.h"

#include <string.h>
#include "memory.h"
namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace Sk8 {
namespace Events {

/// The game's EventSys allocator (system memory category, permanent allocations) and the set-up of
/// the event system: its queues and their event pools.
class cEventManager : public EventSys::IAllocator
{
    EA::Allocator::ICoreAllocator *mCoreAllocator;

public:
    cEventManager();

    virtual ~cEventManager();

    /// Starts the event system on this allocator, with Hermes messaging, no sequencer and no debugger
    /// link; the event pool of each of the 11 queues (by priority) is 20 KB, except queue 0 (1 KB),
    /// queues 2 to 5 (24 KB) and queue 7 (64 KB).
    // 0x82BEA170
    void InitEventSystem()
    {
        EventSys::InitParameters params;

        params.allocator = this;
        params.allow_messages = true;
        params.event_pool_sizes[0] = 1 * 1024;
        params.event_pool_sizes[1] = 20 * 1024;
        params.event_pool_sizes[2] = 24 * 1024;
        params.event_pool_sizes[3] = 24 * 1024;
        params.event_pool_sizes[4] = 24 * 1024;
        params.event_pool_sizes[5] = 24 * 1024;
        params.event_pool_sizes[6] = 20 * 1024;
        params.event_pool_sizes[7] = 64 * 1024;
        params.event_pool_sizes[8] = 20 * 1024;
        params.event_pool_sizes[9] = 20 * 1024;
        params.event_pool_sizes[10] = 20 * 1024;
#if defined(SK8_PC)
        // A queue's buffer only goes back to its start once a flush empties it, and the handlers
        // of a flush append to it (ReceiveCollectionMsg posts a Reg / DReg and a callback message
        // for each collection message it runs). The PC loads a world far faster than the console,
        // so many more collection messages arrive between two presentation-thread dispatches:
        // queue 3 reached 14.8 KB of its 24 KB during a debug-FE world load (no stall), and past
        // 24 KB Queue::New / EmbedField report the overflow (printing the queue, which read the
        // EPostman under construction) and then write past the buffer. PC: four times the pools.
        for (int i = 0; i < 11; ++i)
            params.event_pool_sizes[i] *= 4;
#endif
        EventSys::Init(&params);
    }

    void FlushAllQueues();

    virtual void *Alloc(unsigned int bytes, const char *name);

    virtual void Free(void *p, unsigned int bytes, const char *name);
};

} // namespace Events
} // namespace Sk8

#endif // EVENT_EVENTMANAGER_H
