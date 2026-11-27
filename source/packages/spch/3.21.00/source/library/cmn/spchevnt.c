// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH events: finding events in the event databases, the event queue (adding, choosing, clearing) and playing.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; names and
/// source order from the Skate 2 PDB and the Skate It DWARF, spch 3.21.00; Skate 1 has SPCH_CheckEventQueue,
/// SPCH_SetFilter, SPCH_AddEventVList, SPCH_ChooseSpeech and SPCH_PlaySpeech where they have
/// SPCH_AddSmartEventV, and the static iSPCH_ClearFollowData, whose name is a reconstruction).

#include <stdarg.h>
#include <stdio.h>

#include "Spchlib.h"

/// gFilterSetting values (as in spchpick.c): with the length filter on, events with the filter priority flag
/// below their database's filter priority are filtered too.
enum
{
    kSPCH_Filter_Length = 1
};

/// Set while SPCH_PlayLastEvent or SPCH_Play runs (they must not be re-entered).
static int gSPCHPlayStatus;

/// Set while iSPCH_AddEvent runs.
static int gAddEventStatus;

/**
  \brief Packs an event's project, database and event IDs into the int SPCH_AddEventV takes.
  \return  The EventSpec as an int.
*/
// 0x831B2990
int SPCH_MakeEventSpec(int projID, int datID, int eventID)
{
    EventSpec spec;

    spec.projectID = (unsigned char)projID;
    spec.eventDatID = (unsigned char)datID;
    spec.eventID = (unsigned short)eventID;
    return *(int *)&spec;
}

/**
  \brief Finds an event of a database by its ID.
  \return  The event, or NULL.
*/
// 0x831B29A8
static VoxEvent *iSPCH_SearchEventDat(VoxData *eventDat, int eventID)
{
    int eventNum;

    for (eventNum = 0; eventNum < eventDat->numEvents; eventNum++)
    {
        VoxEvent *event = (VoxEvent *)iSPCH_GetOffset16((unsigned char *)eventDat, (unsigned short *)(eventDat + 1),
                                                        eventNum);

        if (event->ID == eventID)
        {
            return event;
        }
    }

    return NULL;
}

/**
  \brief Finds the event database an event spec names (by its project and dat IDs).
  \param datInfo  Receives the database's entry.
  \return         1 if it is loaded, else 0.
*/
// 0x831B29F8
int iSPCH_FindEventDatInfo(EventSpec *eventSpec, EventDatInfo **datInfo)
{
    int found = 0;
    int datNum;

    for (datNum = 0; datNum < SPCH_MAX_CHANNELS; datNum++)
    {
        if (gEventDats[datNum].eventDat && gEventDats[datNum].eventDat->datID == eventSpec->eventDatID &&
            gEventDats[datNum].eventDat->projectID == eventSpec->projectID)
        {
            *datInfo = &gEventDats[datNum];
            found = 1;
            break;
        }
    }

    return found;
}

/**
  \brief Finds the event an event spec names.
  \return  The event, or NULL when its database is not loaded or has no such event.
*/
// 0x831B2A68
VoxEvent *iSPCH_FindEvent(EventSpec *eventSpec)
{
    EventDatInfo *datInfo;
    VoxEvent *event = NULL;

    if (iSPCH_FindEventDatInfo(eventSpec, &datInfo))
    {
        event = iSPCH_SearchEventDat(datInfo->eventDat, eventSpec->eventID);
    }

    return event;
}

/**
  \brief The channel of the event database an event spec names.
  \return  1 if the database is loaded (channel set), else 0.
*/
// 0x831B2B00
int iSPCH_FindEventChannel(EventSpec *eventSpec, unsigned int *channel)
{
    EventDatInfo *datInfo;
    int found = 0;

    if (iSPCH_FindEventDatInfo(eventSpec, &datInfo))
    {
        *channel = datInfo->channel;
        found = 1;
    }

    return found;
}

/**
  \brief The dat ID of the event database an event spec names.
  \return  1 if the database is loaded (datID set), else 0.
*/
// 0x831B2B60
int iSPCH_GetDatID(EventSpec *eventSpec, unsigned int *datID)
{
    EventDatInfo *datInfo;
    int found = 0;

    if (iSPCH_FindEventDatInfo(eventSpec, &datInfo))
    {
        *datID = datInfo->eventDat->datID;
        found = 1;
    }

    return found;
}

/**
  \brief The global match parameters of the event database an event spec names.
  \return  1 if the database is loaded (matchParmArray set), else 0.
*/
// 0x831B2BC0
int iSPCH_GetGlobalMatchParmsArray(EventSpec *eventSpec, unsigned char **matchParmArray)
{
    EventDatInfo *datInfo;
    int found = 0;

    if (iSPCH_FindEventDatInfo(eventSpec, &datInfo))
    {
        *matchParmArray = iSPCH_GetGlobalMatchParmAddr(datInfo->eventDat);
        found = 1;
    }

    return found;
}

/**
  \brief Empties the table of event databases.
*/
// 0x831B2C38
void iSPCH_InitEventDat()
{
    int datNum;

    for (datNum = 0; datNum < SPCH_MAX_CHANNELS; datNum++)
    {
        gEventDats[datNum].eventDat = NULL;
        gEventDats[datNum].channel = 0;
    }
}

/**
  \brief The filter length of the event database an event spec names.
  \return  The filter length, or 0 when the database is not loaded.
*/
// 0x831B2C68
int iSPCH_GetFilterLength(EventSpec *eventSpec)
{
    EventDatInfo *datInfo;
    int filterLength = 0;

    if (iSPCH_FindEventDatInfo(eventSpec, &datInfo))
    {
        filterLength = datInfo->eventDat->eventFilterLength;
    }

    return filterLength;
}

/**
  \brief Tests an event's priority against the filter priority of its database.
  \return  1 if the event is filtered (its priority is below the filter priority), else 0.
*/
// 0x831B2CC8
int iSPCH_TestEventPriority(EventSpec *eventSpec, VoxEvent *event)
{
    EventDatInfo *datInfo;
    int filtered = 0;

    if (iSPCH_FindEventDatInfo(eventSpec, &datInfo))
    {
        if (event->priority < datInfo->eventDat->eventFilterPriority)
        {
            filtered = 1;
        }
    }

    return filtered;
}

/**
  \brief Empties the event queue (frees each event's parameters) and resets the event times.
*/
// 0x831B2D30
void iSPCH_InitEventQueue()
{
    int channel;
    int eventIndex;

    for (channel = 0; channel < SPCH_MAX_CHANNELS; channel++)
    {
        gVoxEvents.numPending[channel] = 0;
        gVoxEvents.lastAddedEvent[channel] = -1;
    }

    for (eventIndex = 0; eventIndex < SPCH_MAX_EVENTS; eventIndex++)
    {
        gVoxEvents.events[eventIndex].pending = 0;
        gVoxEvents.events[eventIndex].subTicks = 0;
        gVoxEvents.events[eventIndex].entryTime = 0;
        gVoxEvents.events[eventIndex].event = NULL;
        gVoxEvents.events[eventIndex].channel = 0xFF;

        if (gVoxEvents.events[eventIndex].memParms)
        {
            iSPCH_MemFree(gVoxEvents.events[eventIndex].memParms);
        }

        gVoxEvents.events[eventIndex].memParms = NULL;
    }

    gLastTick = 0;
    gLastSubTick = 0;
}

/**
  \brief Finds a queue entry for a new event: a free one, else the first expired one (cleared), else the first
         one of the channel whose event has no higher priority (dropped).
  \param eventPriority  The new event's priority.
  \param inChannel      The new event's channel.
  \return               The entry, or -1 when every entry is taken by a higher priority event.
*/
// 0x831B32B8
static int iSPCH_FindEventSlot(unsigned int eventPriority, unsigned int inChannel)
{
    int slot = -1;
    int eventIndex;
    unsigned int currentTime;

    for (eventIndex = 0; eventIndex < SPCH_MAX_EVENTS; eventIndex++)
    {
        if (!gVoxEvents.events[eventIndex].pending)
        {
            return eventIndex;
        }
    }

    currentTime = SPCHEXT_gettick();

    for (eventIndex = 0; eventIndex < SPCH_MAX_EVENTS; eventIndex++)
    {
        if (gVoxEvents.events[eventIndex].event->expiryTime &&
            currentTime - gVoxEvents.events[eventIndex].entryTime > gVoxEvents.events[eventIndex].event->expiryTime &&
            eventIndex != slot)
        {
            iSPCH_ClearEvent(eventIndex);
            return eventIndex;
        }
    }

    for (eventIndex = 0; eventIndex < SPCH_MAX_EVENTS; eventIndex++)
    {
        if (gVoxEvents.events[eventIndex].event->priority <= eventPriority &&
            gVoxEvents.events[eventIndex].channel == inChannel)
        {
            gVoxEvents.events[eventIndex].pending = 0;
            gVoxEvents.numPending[gVoxEvents.events[eventIndex].channel]--;
            return eventIndex;
        }
    }

    SPCHLOG_SaveMessage("No slots available to add event.");
    return slot;
}

/**
  \brief Whether the last event added to a channel is a valid queue entry.
*/
// 0x831B2DC8
static int iSPCH_CheckLastEventIndex(unsigned int inChannel)
{
    int valid = 1;

    if (gVoxEvents.lastAddedEvent[inChannel] < 0 || gVoxEvents.lastAddedEvent[inChannel] >= SPCH_MAX_EVENTS)
    {
        valid = 0;
    }

    return valid;
}

/**
  \brief Adds an event to the queue (subject to its frequency), and plays it at once if it interrupts.
  \param parms  The event spec and the event's parameters (memory from iSPCH_MemAlloc; the queue owns it once
                the event is added).
  \return       1 if the event was added, else 0 (the caller still owns parms).
*/
// 0x831B33D8
int iSPCH_AddEvent(unsigned int *parms)
{
    EventSpec eventSpec;
    unsigned int channel;
    char message[64];
    int added = 0;

    if (!gAddEventStatus)
    {
        gAddEventStatus = 1;

        if (!parms)
        {
            SPCHDBG_abortmessage("iSPCH_AddEvent - no parms mem");
        }
        else
        {
            VoxEvent *event;

            eventSpec = *(EventSpec *)parms;
            event = iSPCH_FindEvent(&eventSpec);

            if (!event)
            {
                sprintf(message, "SPCH_AddEvent - Event %d not found.", eventSpec.eventID);
                SPCHLOG_SaveMessage(message);
            }
            else
            {
                SPCHLOG_SaveAddEvent(event, parms);

                if (iSPCH_FindEventChannel(&eventSpec, &channel))
                {
                    int frequency = event->frequency;

                    // The event is added with a chance of its frequency in percent.
                    if (iSPCH_Rand(100, -1) > frequency)
                    {
                        SPCHLOG_SaveMessage("iSPCH_AddEvent - not added because of event frequency.");
                    }
                    else
                    {
                        int slot = iSPCH_FindEventSlot(event->priority, channel);

                        if (slot < 0)
                        {
                            if (VoxEvent_GetInterruptFlag(event))
                            {
                                SPCHDBG_abortmessage("iSPCH_AddEvent - Failed to find event slot for interrupt event.");
                            }

                            SPCHLOG_SaveMessage("iSPCH_AddEvent - iSPCH_FindEventSlot failed.");
                        }
                        else
                        {
                            unsigned int tick = SPCHEXT_gettick();

                            // Events added in the same tick are ordered by a sub tick count.
                            if (tick == gLastTick)
                            {
                                gLastSubTick++;
                            }
                            else
                            {
                                gLastSubTick = 0;
                            }

                            gLastTick = tick;
                            gVoxEvents.events[slot].entryTime = tick;
                            gVoxEvents.events[slot].event = event;
                            gVoxEvents.events[slot].channel = (unsigned char)channel;
                            gVoxEvents.events[slot].subTicks = gLastSubTick;

                            if (gVoxEvents.events[slot].memParms)
                            {
                                iSPCH_MemFree(gVoxEvents.events[slot].memParms);
                            }

                            gVoxEvents.events[slot].memParms = parms;
                            gVoxEvents.numPending[channel]++;
                            gVoxEvents.events[slot].pending = 1;
                            gVoxEvents.lastAddedEvent[channel] = slot;

                            if (VoxEvent_GetInterruptFlag(event))
                            {
                                SPCH_PlayLastEvent(channel);
                            }

                            added = 1;
                        }
                    }
                }
            }
        }
    }
    else
    {
        SPCHDBG_abortmessage("Tried to re-enter SPCH_AddEvent");
    }

    gAddEventStatus = 0;
    return added;
}

/**
  \brief Adds an event with its parameters (the event spec from SPCH_MakeEventSpec, then numArgs ints).
  \return  1 if the event was added, else 0.
*/
// 0x831B3620
int SPCH_AddEventV(int eventID, int numArgs, ...)
{
    va_list parmlist;
    unsigned int *parms;
    int added = 0;
    int argNum;

    va_start(parmlist, numArgs);
    parms = (unsigned int *)iSPCH_MemAlloc((numArgs + 1) * sizeof(unsigned int));

    if (!parms)
    {
        SPCHLOG_SaveMessage("SPCH_AddEventV failed.");
    }
    else
    {
        parms[0] = eventID;

        for (argNum = 1; argNum <= numArgs; argNum++)
        {
            parms[argNum] = va_arg(parmlist, unsigned int);
        }

        added = iSPCH_AddEvent(parms);

        if (!added)
        {
            iSPCH_MemFree(parms);
        }
    }

    return added;
}

/**
  \brief SPCH_AddEventV with the parameters as a va_list.
  \return  1 if the event was added, else 0.
*/
// 0x831B36F0
int SPCH_AddEventVList(int eventID, int numArgs, char *parmlist)
{
    unsigned int *parms;
    int added = 0;
    int argNum;

    parms = (unsigned int *)iSPCH_MemAlloc((numArgs + 1) * sizeof(unsigned int));

    if (!parms)
    {
        SPCHLOG_SaveMessage("SPCH_AddEventVList failed.");
    }
    else
    {
        parms[0] = eventID;

        for (argNum = 1; argNum <= numArgs; argNum++)
        {
            parms[argNum] = va_arg(parmlist, unsigned int);
        }

        added = iSPCH_AddEvent(parms);

        if (!added)
        {
            iSPCH_MemFree(parms);
        }
    }

    return added;
}

/**
  \brief Empties a follow group.
*/
// 0x831B2DF8
static void iSPCH_ClearFollowData(SPCHType_FollowData *followData)
{
    followData->numEvents = 0;
    followData->ID = NULL;
}

/**
  \brief Whether an event is one of a follow group.
  \return  1 if it is, else 0.
*/
// 0x831B2E08
static int iSPCH_EventInFollowGroup(unsigned short eventID, SPCHType_FollowData *followData)
{
    int inGroup = 0;
    int eventNum;

    if (!followData)
    {
        SPCHDBG_abortmessage("iSPCH_EventInFollowGroup - followData = 0");
    }

    if (followData->numEvents <= 0)
    {
        SPCHDBG_abortmessage("iSPCH_EventInFollowGroup - followData->numEvents <= 0");
    }

    if (!followData->ID)
    {
        SPCHDBG_abortmessage("iSPCH_EventInFollowGroup - followData->ID = 0");
    }

    for (eventNum = 0; eventNum < followData->numEvents; eventNum++)
    {
        if (followData->ID[eventNum] == eventID)
        {
            inGroup = 1;
            break;
        }
    }

    return inGroup;
}

/**
  \brief Chooses the event of a channel to play: the pending event of the highest priority, of equal priorities
         the oldest (by time, then sub tick); expired events are cleared, filtered ones and, with a follow group,
         those not in it are skipped.
  \param followData  The follow group of the channel's last event, or NULL for any event.
  \return            The queue entry, or -1 when none qualifies.
*/
// 0x831B37A0
static int iSPCH_ChooseEventSearch(SPCHType_FollowData *followData, unsigned int inChannel)
{
    unsigned int currentTime = SPCHEXT_gettick() + gPreLoadTicks;
    int bestPriority = 0;
    int chosenIndex = -1;
    unsigned int bestAge = 0xFFFFFFFF;
    unsigned short bestSubTicks = 0;
    int eventIndex;

    for (eventIndex = 0; eventIndex < SPCH_MAX_EVENTS; eventIndex++)
    {
        if (gVoxEvents.events[eventIndex].pending && gVoxEvents.events[eventIndex].channel == inChannel)
        {
            if (!gVoxEvents.events[eventIndex].memParms)
            {
                SPCHDBG_abortmessage("iSPCH_ChooseEventSearch - invalid event: parms pointer == 0");
            }
            else
            {
                VoxEvent *event = gVoxEvents.events[eventIndex].event;
                int expired = 0;
                int filtered = 0;
                int inGroup = 1;
                unsigned int age;

                if (followData)
                {
                    inGroup = iSPCH_EventInFollowGroup(event->ID, followData);
                }

                age = currentTime - gVoxEvents.events[eventIndex].entryTime;

                if (event->expiryTime && age > event->expiryTime)
                {
                    expired = 1;
                }

                if (gFilterSetting[inChannel] == kSPCH_Filter_Length && VoxEvent_GetFilterPriorityFlag(event))
                {
                    EventSpec eventSpec = *(EventSpec *)gVoxEvents.events[eventIndex].memParms;

                    filtered = iSPCH_TestEventPriority(&eventSpec, event);
                }

                if (expired)
                {
                    SPCHLOG_SaveEventAttempt(&gVoxEvents.events[eventIndex]);
                    SPCHLOG_SaveEventRejected(gVoxEvents.events[eventIndex].event,
                                              gVoxEvents.events[eventIndex].entryTime, kSPCH_EventRejected_Expired);
                    iSPCH_ClearEvent(eventIndex);
                }
                else if (!inGroup || filtered)
                {
                    if (!inGroup)
                    {
                        SPCHLOG_SaveEventRejected(gVoxEvents.events[eventIndex].event,
                                                  gVoxEvents.events[eventIndex].entryTime,
                                                  kSPCH_EventRejected_NotInFollowGroup);
                    }

                    if (filtered)
                    {
                        SPCHLOG_SaveEventRejected(gVoxEvents.events[eventIndex].event,
                                                  gVoxEvents.events[eventIndex].entryTime,
                                                  kSPCH_EventRejected_PriorityFiltered);
                    }
                }
                else if (event->priority > bestPriority)
                {
                    bestSubTicks = gVoxEvents.events[eventIndex].subTicks;
                    chosenIndex = eventIndex;
                    bestAge = age;
                    bestPriority = event->priority;
                    SPCHLOG_SaveMessage("Chosen by priority");
                }
                else if (event->priority == bestPriority)
                {
                    if (age < bestAge || (age == bestAge && gVoxEvents.events[eventIndex].subTicks > bestSubTicks))
                    {
                        bestSubTicks = gVoxEvents.events[eventIndex].subTicks;
                        chosenIndex = eventIndex;
                        bestAge = age;
                        SPCHLOG_SaveMessage("Chosen by equal priority later time.");
                    }
                }
            }
        }
    }

    return chosenIndex;
}

/**
  \brief Chooses the event of a channel to play: one of the follow group of the channel's last event if it has
         one and such an event is pending, else any.
  \return  The queue entry, or -1.
*/
// 0x831B39F8
static int iSPCH_ChooseEvent(unsigned int inChannel)
{
    SPCHType_FollowData followData;
    VoxEvent *lastEvent;
    int eventIndex;

    iSPCH_ClearFollowData(&followData);

    if (gVoxInGame[inChannel].lastEventSpec.eventID != 0xFFFF)
    {
        lastEvent = iSPCH_FindEvent(&gVoxInGame[inChannel].lastEventSpec);

        if (lastEvent && VoxEvent_GetFollowEventData(lastEvent, &followData))
        {
            eventIndex = iSPCH_ChooseEventSearch(&followData, inChannel);

            if (eventIndex >= 0)
            {
                return eventIndex;
            }

            SPCHLOG_SaveMessage("Follow Group Event not found");
        }
    }

    return iSPCH_ChooseEventSearch(NULL, inChannel);
}

/**
  \brief Empties the event queue (frees each pending event's parameters), checking it is consistent, and
         resets the channels' last events.
*/
// 0x831B2EB0
void SPCH_ClearEventQueue()
{
    int eventIndex;
    int channel;

    SPCHLOG_SaveMessage("ClearEventQueue");

    for (eventIndex = 0; eventIndex < SPCH_MAX_EVENTS; eventIndex++)
    {
        if (gVoxEvents.events[eventIndex].pending)
        {
            gVoxEvents.events[eventIndex].pending = 0;

            if (gVoxEvents.events[eventIndex].memParms)
            {
                iSPCH_MemFree(gVoxEvents.events[eventIndex].memParms);
                gVoxEvents.events[eventIndex].memParms = NULL;
            }
            else
            {
                SPCHDBG_abortmessage("SPCH_ClearEventQueue - invalid parms field.");
            }

            gVoxEvents.numPending[gVoxEvents.events[eventIndex].channel]--;
        }
        else if (gVoxEvents.events[eventIndex].memParms)
        {
            SPCHDBG_abortmessage("SPCH_ClearEventQueue - parms not cleared for non-pending event.");
        }
    }

    for (channel = 0; channel < SPCH_MAX_CHANNELS; channel++)
    {
        gVoxEvents.lastAddedEvent[channel] = -1;

        if (gVoxEvents.numPending[channel])
        {
            gVoxEvents.numPending[channel] = 0;
            SPCHDBG_abortmessage("SPCH_ClearEventQueue - found discrepancy in numPending");
        }
    }

    iSPCH_InitInGame();
}

/**
  \brief The number of events pending on a channel.
*/
// 0x831B2F88
int SPCH_CheckEventQueue(unsigned int inChannel)
{
    return gVoxEvents.numPending[inChannel];
}

/**
  \brief Takes an event out of the queue and frees its parameters.
*/
// 0x831B2FA0
void iSPCH_ClearEvent(int eventIndex)
{
    char messbuf[64];

    if (gVoxEvents.events[eventIndex].memParms)
    {
        sprintf(messbuf, "Clear event %d", *gVoxEvents.events[eventIndex].memParms);
        SPCHLOG_SaveMessage(messbuf);
    }
    else
    {
        SPCHLOG_SaveMessage("Clearing unknown event. Parms pointer = 0.");
    }

    if (eventIndex < 0 || eventIndex >= SPCH_MAX_EVENTS)
    {
        SPCHDBG_abortmessage("iSPCH_ClearEvent - start event index out of bounds.\n");
    }
    else
    {
        int channel;

        if (gVoxEvents.events[eventIndex].memParms)
        {
            iSPCH_MemFree(gVoxEvents.events[eventIndex].memParms);
            gVoxEvents.events[eventIndex].memParms = NULL;
        }
        else
        {
            SPCHDBG_abortmessage("iSPCH_ClearEvent - event has no parms memory.");
        }

        channel = gVoxEvents.events[eventIndex].channel;
        gVoxEvents.events[eventIndex].pending = 0;

        if (eventIndex == gVoxEvents.lastAddedEvent[channel])
        {
            gVoxEvents.lastAddedEvent[channel] = -1;
        }

        gVoxEvents.numPending[channel]--;

        if (gVoxEvents.numPending[channel] < 0)
        {
            gVoxEvents.numPending[channel] = 0;
            SPCHDBG_abortmessage("iSPCH_ClearEvent - numPending < 0");
        }
    }
}

/**
  \brief Clears the events of the chosen event's channel added before it, except those kept till they expire.
  \param oldest  The chosen event's queue entry.
*/
// 0x831B3088
static void iSPCH_ClearOldEvents(int oldest)
{
    unsigned int entryTime = gVoxEvents.events[oldest].entryTime;
    unsigned int subTicks = gVoxEvents.events[oldest].subTicks;
    unsigned int channel = gVoxEvents.events[oldest].channel;
    int eventIndex;

    for (eventIndex = 0; eventIndex < SPCH_MAX_EVENTS; eventIndex++)
    {
        if (eventIndex != oldest && gVoxEvents.events[eventIndex].pending &&
            gVoxEvents.events[eventIndex].channel == channel)
        {
            if ((gVoxEvents.events[eventIndex].entryTime < entryTime ||
                 (gVoxEvents.events[eventIndex].entryTime == entryTime &&
                  gVoxEvents.events[eventIndex].subTicks < subTicks)) &&
                !VoxEvent_GetKeepTillExpiresFlag(gVoxEvents.events[eventIndex].event))
            {
                iSPCH_ClearEvent(eventIndex);
                SPCHLOG_SaveEventRejected(gVoxEvents.events[eventIndex].event, gVoxEvents.events[eventIndex].entryTime,
                                          kSPCH_EventRejected_OlderThanSelected);
            }
        }
    }
}

/**
  \brief Asks the game's event rule callback whether an event may play.
  \return  The callback's result; kSPCH_EventRule_OK without a callback.
*/
// 0x831B3148
static SPCHType_EventRuleResult iSPCH_Callback_EventRule(EventSpec *eventSpec)
{
    SPCHType_EventRuleResult result = kSPCH_EventRule_OK;

    if (gCallbacks.eventRule)
    {
        result = gCallbacks.eventRule(eventSpec);
    }

    return result;
}

/**
  \brief Plays the event last added to a channel at once (interrupt events), taking it out of the queue.
*/
// 0x831B3178
void SPCH_PlayLastEvent(unsigned int inChannel)
{
    if (gSPCHPlayStatus)
    {
        SPCHDBG_abortmessage("Tried to re-enter SPCH_PlayLastEvent.");
    }
    else
    {
        gSPCHPlayStatus = 1;

        if (inChannel >= SPCH_MAX_CHANNELS)
        {
            SPCHDBG_abortmessage("iSPCH_PlayLastEvent - channel out of bounds.");
        }
        else if (iSPCH_CheckLastEventIndex(inChannel))
        {
            int eventIndex = gVoxEvents.lastAddedEvent[inChannel];
            int chosen;

            if (!gVoxEvents.numPending[inChannel])
            {
                SPCHDBG_abortmessage("Trapped the numpending abort.");
            }

            iSPCH_ClearSentenceChoiceChannel(inChannel);
            chosen = iSPCH_ChooseSingleSentence(eventIndex);
            iSPCH_ClearEvent(eventIndex);

            if (chosen)
            {
                iSPCH_PlayChosen(inChannel);
            }
        }
    }

    gSPCHPlayStatus = 0;
}

/**
  \brief Sets a channel's filter (logged when it changes).
*/
// 0x831B3260
void SPCH_SetFilter(int filter, unsigned int inChannel)
{
    char message[256];

    if (gFilterSetting[inChannel] != filter)
    {
        sprintf(message, "SPCH_SetFilter: setting: %d channel: %u", filter, inChannel);
        SPCHLOG_SaveMessage(message);
    }

    gFilterSetting[inChannel] = filter;
}

/**
  \brief Plays a channel's chosen sentence, choosing one first if none is chosen.
  \return  What iSPCH_PlayChosen returns, or 0 when nothing could be chosen.
*/
// 0x831B3CD0
int SPCH_Play(unsigned int inChannel)
{
    int played = 0;

    if (gSPCHPlayStatus)
    {
        SPCHDBG_abortmessage("Tried to re-enter SPCH_Play.");
    }
    else
    {
        gSPCHPlayStatus = 1;

        if (iSPCH_OneChosen(inChannel) || SPCH_Choose(inChannel))
        {
            played = iSPCH_PlayChosen(inChannel);
        }
    }

    gSPCHPlayStatus = 0;
    return played;
}

/**
  \brief SPCH_Play on channel 0.
*/
// 0x831B3D58
void SPCH_PlaySpeech()
{
    SPCH_Play(0);
}

/**
  \brief Chooses the event and sentence a channel plays next: events the game's event rule rejects or that have
         no valid sentence are cleared, and once one is chosen the channel's older events are cleared with it.
  \return  1 if a sentence was chosen, else 0.
*/
// 0x831B3A90
int SPCH_Choose(unsigned int inChannel)
{
    int chosen = 0;

    if (inChannel >= SPCH_MAX_CHANNELS)
    {
        SPCHDBG_abortmessage("SPCH_Choose - channel out of bounds.");
        return chosen;
    }

    if (gVoxEvents.numPending[inChannel])
    {
        int eventIndex;

        // Events the game rejects or that have no valid sentence are dropped until one plays.
        do
        {
            EventSpec eventSpec;

            eventIndex = iSPCH_ChooseEvent(inChannel);

            if (eventIndex < 0)
            {
                return chosen;
            }

            eventSpec = *(EventSpec *)gVoxEvents.events[eventIndex].memParms;

            if (iSPCH_Callback_EventRule(&eventSpec) == kSPCH_EventRule_OK)
            {
                iSPCH_ClearSentenceChoiceChannel(inChannel);
                chosen = iSPCH_ChooseSingleSentence(eventIndex);

                if (!chosen)
                {
                    SPCHLOG_SaveEventRejected(gVoxEvents.events[eventIndex].event,
                                              gVoxEvents.events[eventIndex].entryTime,
                                              kSPCH_EventRejected_NoSentenceChosen);
                    iSPCH_ClearEvent(eventIndex);
                }
            }
            else
            {
                SPCHLOG_SaveEventRejected(gVoxEvents.events[eventIndex].event, gVoxEvents.events[eventIndex].entryTime,
                                          kSPCH_EventRejected_EventRule);
                iSPCH_ClearEvent(eventIndex);
            }
        } while (!chosen);

        SPCHLOG_SaveEventAttempt(&gVoxEvents.events[eventIndex]);
        iSPCH_ClearOldEvents(eventIndex);
        iSPCH_ClearEvent(eventIndex);
    }

    return chosen;
}

/**
  \brief SPCH_Choose on channel 0.
*/
// 0x831B3CC8
int SPCH_ChooseSpeech()
{
    return SPCH_Choose(0);
}
