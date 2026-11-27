// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Map events: starting events (copies of the map's events in each project's event heap), the event
/// queue that runs their actions, priorities, expiry and release.

#include "pathi.h"

#include <string.h>

namespace Path {

void (*eventrelease)(void *, PATHEVENTRESULT);

} // namespace Path

/// The event number part of an event ID (PATHEVENT::eventID); the bits above it are project bits.
enum
{
    kPathEventNumberBits = 0x00FFFFFF
};

/**
  \brief Queues an event in every project whose ID flags lie within projectflags, after setting the
         indent (block depth) of each of its actions from the condition actions that open and close
         blocks.
  \param projectflags  Instance and project bits of the projects to queue the event in.
  \param event         The event (a copy in an event heap, or one the game keeps).
  \return              0 if the event was queued, kPathErrorInvalid if no project matched,
                       kPathErrorFull if a matching project's queue is full.
*/
// 0x8374DE88
int PATHI_addevent(unsigned int projectflags, PATHEVENT *event)
{
    int result = kPathErrorInvalid;
    PATHACTION *actions = (PATHACTION *)(event + 1);
    int depth = 0;
    unsigned int projectbits = projectflags & (kPathInstanceBits | kPathProjectBits);
    for (unsigned int actionIndex = 0; actionIndex < event->numactions; ++actionIndex)
    {
        PATHACTION *action = &actions[actionIndex];

        if (action->type == PATHACTION_CONDITION)
        {
            switch (action->assess)
            {
            case kPathAssessWhile:
            case kPathAssessIf:
                action->indent = depth++;
                break;
            case kPathAssessElseIf:
            case kPathAssessElse:
                // Else branches line up with the head of their block, one level above its body.
                action->indent = depth - 1;
                break;
            case kPathAssessEnd:
                --depth;
                action->indent = depth;
                break;
            }
        }
        else
        {
            action->indent = depth;
        }
    }

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        PATHFINDERSTATE *state = Path::pfstates[project];
        if (state == NULL || (state->idflags & projectbits) != state->idflags)
            continue;

        int eventindex = state->eventindex;
        if (eventindex >= kPathMaxQueuedEvents)
            return kPathErrorFull;

        result = 0;
        event->queued = event->lastact = Path::IPathToReal::realimp->GetMilliseconds();
        Path::pfstates[project]->eventqueue[eventindex] = event;
        Path::pfstates[project]->eventindex = eventindex + 1;
    }

    return result;
}

/**
  \brief Starts a map event: in every project the tracks select whose project bit the event ID has,
         queues a copy of the map's event, unless the event is being filtered.
  \param tracks   Tracks (projects) to start the event in.
  \param eventID  Project bits and event number.
  \return         The last PATHI_addevent result, kPathErrorInvalid if no project had the event or it is
                  being filtered, kPathErrorLocked if the lock failed.
*/
// 0x8375A8D8
int PATH_event(int tracks, unsigned int eventID)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    unsigned int projectbits = eventID & kPathProjectBits;
    int result = kPathErrorInvalid;
    unsigned int eventnumber = eventID & kPathEventNumberBits;
    char logged = 0;
    // The copy is made once, in the first project's event heap, and queued in every project that has
    // the event.
    PATHEVENT *copy = NULL;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject((unsigned char)project, tracks))
            continue;
        if ((projectbits & (kPathFirstProjectBit << Path::pfstate->pmap->projectID)) == 0)
            continue;

        PATHEVENT *event = PATHI_getevent(eventnumber, 0xFFFFFFFF);
        if (event == NULL)
            continue;

        char eventname[256] = "?";
        PATHI_findnamstring(eventname, 0, eventnumber);

        if (!logged)
        {
            if (Path::debugchannels & kPathDebugActions)
                PATHI_logf("PF_es  ( %8X )  START event '%s' (%X) \n", tracks, eventname, eventnumber);
            logged = 1;
        }

        if (!event->beingFiltered)
        {
            if (copy == NULL)
            {
                copy = PATHI_copyevent(event);
                if (copy == NULL)
                    continue;
            }
            result = PATHI_addevent(Path::pfstates[project]->idflags, copy);
        }
        else
        {
            if (Path::debugchannels & kPathDebugActions)
                PATHI_logf("PF_es  ( %8X )  **** REJECTED **** event  '%s' (%X) being filtered\n", tracks, eventname,
                           eventnumber);
            result = kPathErrorInvalid;
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Purges every queued event of the projects selected.
  \param projects  Project bits (and instance bits) of the projects to clear.
  \return          0 if a project was cleared, kPathErrorInvalid if none matched, kPathErrorLocked if
                   the lock failed.
*/
// 0x8375AB18
int PATH_clearallevents(int projects)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorInvalid;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject((unsigned char)project, projects))
            continue;

        result = 0;
        for (int e = 0; e < kPathMaxQueuedEvents; ++e)
        {
            if (Path::pfstate->eventqueue[e] != NULL)
            {
                // Releasing moves the later events up one slot: look at this slot again.
                PATHI_releaseevent(e, PATHEVENT_PURGED);
                --e;
            }
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Counts the queued events of the first project the project bits select.
  \param project  Project bits.
  \return         The number of queued events (0 if no project matched), kPathErrorLocked if the lock
                  failed.
*/
// 0x8375AC70
int PATH_numevents(int project)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int numevents = 0;

    for (int p = 0; p < kPathMaxProjects; ++p)
    {
        if (!PATHI_switchproject((unsigned char)p, project & kPathProjectBits))
            continue;

        for (int e = 0; e < kPathMaxQueuedEvents; ++e)
        {
            if (Path::pfstate->eventqueue[e] != NULL)
                ++numevents;
        }
        break;
    }

    PATHI_unlock();
    return numevents;
}

/**
  \brief Copies an event and its actions into the current project's event heap, after the queued
         events that lie in it.
  \param event  The event (in the map).
  \return       The copy, or NULL if the heap has no room for it.
*/
// 0x8374DFE8
PATHEVENT *PATHI_copyevent(PATHEVENT *event)
{
    char *heap = Path::pfstate->eventheap;
    char *heapend = Path::pfstate->eventheap + sizeof(Path::pfstate->eventheap);
    int size = sizeof(PATHEVENT) + event->numactions * sizeof(PATHACTION);

    // The queued copies lie in the heap in queue order: the free space starts after the last one.
    for (int e = 0; e < kPathMaxQueuedEvents; ++e)
    {
        PATHEVENT *queued = Path::pfstate->eventqueue[e];
        if ((char *)queued >= heap && (char *)queued < heapend)
            heap += sizeof(PATHEVENT) + queued->numactions * sizeof(PATHACTION);
    }

    if (heap + size < heapend)
    {
        memcpy(heap, event, size);

        char eventname[256] = "?";
        PATHI_findnamstring(eventname, 0, event->eventID);

        if (Path::debugchannels & kPathDebugActions)
            PATHI_printf("( %.8X )  Added event '%s' (%X), %d bytes left in event space\n", Path::pfstate->idflags,
                         eventname, event->eventID, heapend - heap - size);

        // The 3-bit field takes the low 3 bits of the ID flags (track bits, not the project bits).
        PATHEVENT *copy = (PATHEVENT *)heap;
        copy->project = Path::pfstate->idflags;
        return copy;
    }

    if (Path::debugchannels & (kPathDebugWarnings | kPathDebugActions))
        PATHI_printf("Can't add new event to project %X, size %d bytes (%d bytes free).\n", Path::pfstate->idflags, size,
                     heapend - heap);
    return NULL;
}

/**
  \brief Takes an event off the current project's queue. A copy in the event heap is removed from the
         heap (the copies after it move down); for an event outside the heap the game's event release
         callback is called when the event's project field is negative.
  \param e       Queue index of the event.
  \param result  How the event ended.
*/
// 0x83751D88
void PATHI_releaseevent(int e, PATHEVENTRESULT result)
{
    static char *eventstatus[] = { "pending", "expired", "purged", "completed" };

    char *heap = Path::pfstate->eventheap;
    char *heapend = Path::pfstate->eventheap + sizeof(Path::pfstate->eventheap);
    PATHEVENT *event = Path::pfstate->eventqueue[e];
    int size = sizeof(PATHEVENT) + event->numactions * sizeof(PATHACTION);
    PATHEVENT copyevent = *event;  // the heap copy is overwritten below; keep the ID for the message

    bool inheap = (char *)event >= heap && (char *)event < heapend;
    if (inheap)
    {
        // Close the gap (memcpy on overlapping memory, as the original).
        memcpy(event, (char *)event + size, heapend - size - (char *)event);

        // Update the queue entries of the copies that moved; heap ends up past the last of them.
        // (The loop also reads the slot after the queue, the first word of the heap.)
        for (unsigned int other = 0; other <= kPathMaxQueuedEvents; ++other)
        {
            PATHEVENT *moved = Path::pfstate->eventqueue[other];
            if (moved > event && (char *)moved < heapend)
            {
                PATHEVENT *newlocation = (PATHEVENT *)((char *)moved - size);
                PATHI_moveevent(moved, newlocation);
                if (heap <= (char *)newlocation)
                    heap = (char *)newlocation + sizeof(PATHEVENT) + newlocation->numactions * sizeof(PATHACTION);
            }
        }

        char eventname[256] = "?";
        unsigned int eventID = copyevent.eventID;
        PATHI_findnamstring(eventname, 0, eventID);

        if (Path::debugchannels & kPathDebugActions)
            PATHI_printf("( %.8X )  Event '%s' (%X) %s, %d bytes left in event space\n", Path::pfstate->idflags,
                         eventname, eventID, eventstatus[result], heapend - heap);
    }
    else if (Path::eventrelease != NULL && event->project < 0)
    {
        Path::eventrelease(event, result);
    }

    PATHI_removeevent(event);
}

/**
  \brief Removes an event from the queue of every project, moving the events after it up one slot.
  \param event  The event.
*/
// 0x8374E1C8
void PATHI_removeevent(PATHEVENT *event)
{
    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        PATHFINDERSTATE *state = Path::pfstates[project];
        if (state == NULL)
            continue;

        // Like PATHI_releaseevent, the search also looks at the slot after the queue.
        for (int e = 0; e <= kPathMaxQueuedEvents; ++e)
        {
            if (state->eventqueue[e] == event)
            {
                state->eventqueue[e] = NULL;
                --state->eventindex;
                for (++e; e < kPathMaxQueuedEvents; ++e)
                    state->eventqueue[e - 1] = state->eventqueue[e];
            }
        }
    }
}

/**
  \brief Points every queue entry of every project that holds an event at its new location.
  \param event        The event's old location.
  \param newlocation  Its new location.
*/
// 0x8374E278
void PATHI_moveevent(PATHEVENT *event, PATHEVENT *newlocation)
{
    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        PATHFINDERSTATE *state = Path::pfstates[project];
        if (state == NULL)
            continue;

        // Also the slot after the queue, as PATHI_removeevent.
        for (int e = 0; e <= kPathMaxQueuedEvents; ++e)
        {
            if (state->eventqueue[e] == event)
                state->eventqueue[e] = newlocation;
        }
    }
}

/**
  \brief Runs the actions of a queued event of the current project from its current action on, until
         one is not finished yet (actions already done are skipped).
  \param eventindex  Queue index of the event.
  \return            The number of actions finished.
*/
// 0x8375D520
int PATHI_serviceevent(int eventindex)
{
    int serviced = 0;
    PATHEVENT *event = Path::pfstate->eventqueue[eventindex];

    if (event->lastact > Path::milliseconds)
        return 0;

    for (unsigned int actionIndex = event->currentaction; actionIndex < event->numactions; ++actionIndex)
    {
        PATHACTION *action = (PATHACTION *)(event + 1) + actionIndex;  // the actions follow the event
        if (!action->done && !PATHI_serviceaction(event, action))
            break;

        ++serviced;
        ++event->currentaction;
        event->lastact = Path::milliseconds;
    }

    return serviced;
}

/**
  \brief Services the current project's event queue: releases finished and expired events and events
         a higher priority event purges, and runs the actions of the others.
  \return  The number of actions finished.
*/
// 0x8375D5E8
int PATHI_serviceeventqueue()
{
    int serviced = 0;
    int endofqueue = kPathMaxQueuedEvents;

    for (int e = 0; e < kPathMaxQueuedEvents; ++e)
    {
        if (e >= Path::pfstate->eventindex)
            Path::pfstate->eventqueue[e] = NULL;

        PATHEVENT *event = Path::pfstate->eventqueue[e];
        if (event == NULL)
        {
            endofqueue = e;
            continue;
        }

#line 535
        PATHI_ASSERT(e < endofqueue);

        PATHEVENTRESULT eventresult = PATHEVENT_PENDING;
        if (event->currentaction >= event->numactions)
            eventresult = PATHEVENT_FINISHED;
        if (event->expiry != 0 && event->queued + event->expiry < Path::milliseconds)
            eventresult = PATHEVENT_EXPIRED;
        if (event->priority != 0 && !PATHI_eventtakespriority(e))
            eventresult = PATHEVENT_PURGED;

        if (eventresult != PATHEVENT_PENDING)
        {
            // The events after it move up one slot: look at this slot again.
            PATHI_releaseevent(e, eventresult);
            --e;
        }
        else
        {
            serviced += PATHI_serviceevent(e);
        }
    }

    return serviced;
}

/**
  \brief Weighs a queued event's priority against the events queued after it. A positive priority
         purges the later prioritized events below it; the event loses to a later event whose
         priority is negative or above its own. An odd priority counts one more.
  \param e  Queue index of the event (current project).
  \return   1 if the event goes on, 0 if a later event takes priority over it.
*/
// 0x83751F40
int PATHI_eventtakespriority(int e)
{
    PATHEVENT *event = Path::pfstate->eventqueue[e];
    int priority = event->priority;
    int oddbonus = priority % 2;

    if (priority <= 0)
        priority = -priority;

    for (int other = e + 1; other < kPathMaxQueuedEvents; ++other)
    {
        PATHEVENT *otherevent = Path::pfstate->eventqueue[other];
        if (otherevent == NULL)
            continue;

        int otherpriority = otherevent->priority;
        if (otherpriority == 0)
            continue;

        int otherlevel = otherpriority;
        if (otherlevel < 0)
            otherlevel = -otherlevel;

        if (event->priority > 0 && otherlevel < priority + oddbonus)
        {
            // Released: the events after it move up one slot.
            PATHI_releaseevent(other, PATHEVENT_PURGED);
            --other;
            continue;
        }

        if ((otherpriority < 0 || otherlevel > priority) && priority < otherlevel + otherlevel % 2)
            return 0;
    }

    return 1;
}
