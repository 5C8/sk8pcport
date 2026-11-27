// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Map actions: the actions of a running event (conditions and loops, waits, branches, fades, values,
/// events, game callbacks, pauses and bank loads) and the special and named values they read and set.

#include "pathi.h"

#include <string.h>

namespace Path {

unsigned int milliseconds;

} // namespace Path

// The kPathAssess* values of PATHACTION::assess are in pathi.h (pathevent.cpp indents by them too).

/// Instance bits of an action's track mask (kPathFirstInstanceBit << instance): 0x10000000 is the
/// main voice, the bits above it the other voices.
enum
{
    kPathOtherInstanceBits = 0xE0000000
};

/**
  \brief Appends a copy of an action to an event's action list.
  \param event   The event; its actions follow the PATHEVENT.
  \param action  The action to copy.
*/
// 0x8374D748
void PATHI_addaction(PATHEVENT *event, PATHACTION *action)
{
    PATHACTION *actions = (PATHACTION *)(event + 1);

    actions[event->numactions] = *action;
    event->numactions++;
}

/**
  \brief Runs one action of an event on every track its track mask selects in the current project.
  \param event   The running event; its actions follow the PATHEVENT.
  \param action  The event's current action.
  \return        Nonzero when the action is finished and the event may go on to its next action.
*/
// 0x8375C810
int PATHI_serviceaction(PATHEVENT *event, PATHACTION *action)
{
    static unsigned int lastendif;  // Path time of the last loop end that went back to its loop head
    static unsigned int lastwhile;  // Path time of the last loop head that was assessed

    PATHTRACK savetrack;
    PATHBEATINFO beatinfo;
    PATHACT act = action->act;
    int savenumevents = Path::pfstate->eventindex;

    for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
    {
        int tracks = action->track;
        if ((tracks & (1 << trackIndex)) == 0)
            continue;

        // The track of the current project (and of every instance of it the mask allows).
        unsigned int trackhandle = ((tracks & kPathProjectBits) | 0xF0000000) & Path::pfstate->idflags | (1 << trackIndex);
        PATHTRACK *track = PATHI_gettrackptr(trackhandle);
        if (track == NULL)
            continue;

        Path::IPathTrack *trackimp = track->trackimp;
        if (trackimp == NULL)
            continue;

        // An action for the main voice only runs on the main voice's track, one for the other voices
        // only on theirs.
        unsigned int instancebits = tracks & 0xF0000000;
        bool othervoices = (instancebits & kPathOtherInstanceBits) != 0;
        bool mainvoice = (instancebits & kPathFirstInstanceBit) != 0;
        if (mainvoice && !track->mainvoice)
            continue;
        if (othervoices && !mainvoice && track->mainvoice)
            continue;

        // The cases are in the order of the binary's code.
        switch (action->type)
        {
            case PATHACTION_WAITTIME:
            {
                int waittime = PATHI_getvalue(act.waittime.millisecs, action->rightvaluetype, track, event);
                if (act.waittime.lowest > 0 && act.waittime.lowest < waittime)
                    waittime = 0;

                // Waiting for the next beat, bar or node: remember the shortest time read so far. The
                // binary then waits until milliseconds + 3000 have passed since the last action.
                if (action->rightvaluetype == PATH_VALUE_SPECIAL)
                {
                    switch (act.waittime.millisecs)
                    {
                        case PATH_TIMETONEXTBEAT:
                        case PATH_TIMETONEXTBAR:
                        case PATH_TIMETONEXTNODE:
                            if (action->act.waittime.lowest == 0 || action->act.waittime.lowest > waittime)
                                action->act.waittime.lowest = waittime;
                            if (waittime > 0)
                                waittime = Path::milliseconds + 3000;
                            break;
                    }
                }

                if (waittime <= (int)(Path::IPathToReal::realimp->GetMilliseconds() - event->lastact))
                {
                    action->act.waittime.lowest = 0;
                    action->done = 1;
                    if (Path::debugchannels & kPathDebugActions)
                        PATHI_printf("( %.8s )  PATHACTION_WAITTIME finished (lastact at %d ms)\n", track->trackname, event->lastact);
                }
                continue;
            }

            case PATHACTION_WAITBEAT:
            {
                // The binary's literals have the finished message before the first pass's, but its code
                // the first pass first.
                if (act.waitbeat.millisecs == 0)
                {
                    // First pass: work out how long to wait for the beat and keep it in the action.
                    trackimp->UpdateStatus();
                    if (PATHI_beatinfo(track, &beatinfo) < 0)
                    {
                        action->done = 1;
                        continue;
                    }

                    int waituntil = PATHI_calcwaitbeat(act.waitbeat.every, 1 << act.waitbeat.note, act.waitbeat.offset, &beatinfo);
                    action->act.waitbeat.millisecs = waituntil;
                    if (Path::debugchannels & kPathDebugActions)
                        PATHI_printf("( %.8s )  PATHACTION_WAITBEAT till %d (every %d note %d offset %d, lastact at %d ms)\n",
                                     track->trackname, waituntil, act.waitbeat.every, 1 << act.waitbeat.note,
                                     act.waitbeat.offset, event->lastact);
                }
                else if (act.waitbeat.millisecs <= (int)(Path::IPathToReal::realimp->GetMilliseconds() - event->lastact))
                {
                    // Done once the time from the first pass has passed since the last action.
                    action->act.waitbeat.millisecs = -1;
                    action->done = 1;
                    if (Path::debugchannels & kPathDebugActions)
                        PATHI_printf("( %.8s )  PATHACTION_WAITBEAT finished (lastact at %d ms)\n", track->trackname, event->lastact);
                }
                continue;
            }

            case PATHACTION_BRANCHTO:
            {
                // The track is restored from this copy if the branch cannot be queued.
                memcpy(&savetrack, track, sizeof(PATHTRACK));

                int node = PATHI_getvalue(act.branch.node, action->leftvaluetype, track, event);
                int section = PATHI_getvalue(act.branch.ofsection, action->rightvaluetype, track, event);

                if (node < -1 || node > Path::pfstate->pmap->numnodes)
                {
                    if (Path::debugchannels & kPathDebugActions)
                        PATHI_printf("( %.8s )  PATHACTION_BRANCHTO bad node ID = %d, \n", track->trackname, node);
                    node = -1;
                }

                PATHFINDNODE *pnode = NULL;
                if (node >= 0)
                {
                    if (section < 0)
                    {
                        pnode = PATHI_getnode(node);
                    }
                    else
                    {
                        // Within a section the value counts the section's part starts (nodes with
                        // index 0), from 1.
                        int nodeIndex;
                        for (nodeIndex = 0; nodeIndex < Path::pfstate->pmap->numnodes; ++nodeIndex)
                        {
                            pnode = PATHI_getnode(nodeIndex);
                            if (pnode->sectionID == section && pnode->index == 0 && --node == 0)
                            {
                                node = nodeIndex;
                                break;
                            }
                        }

                        if (nodeIndex >= Path::pfstate->pmap->numnodes)
                            continue;
                    }

                    if (pnode == NULL || pnode->trackID != track->trackID)
                        continue;
                }

                if (track->nobranch)
                    continue;

                int fromnode = track->node;
                if (act.branch.immediate)
                    PATHI_stop(track);

                if (PATHI_readyfornewrequest(track))
                {
                    track->nodebeat = -1;
                    track->node = PATHI_enternode(fromnode, node, track->control, 1);
                    if (PATHI_queuenode(track) >= 0)
                    {
                        action->done = 1;
                        continue;
                    }
                }

                // Not queued: drop the events the branch queued and restore the track.
                Path::pfstate->eventindex = savenumevents;
                memcpy(track, &savetrack, sizeof(PATHTRACK));
                continue;
            }

            case PATHACTION_FADE:
            {
                int ms = PATHI_getvalue(act.fade.ms, action->rightvaluetype, track, event);
                PATHI_startfade(track, PATH_FADE_VOLUME, -1, act.fade.tovol, ms, act.fade.id);
                action->done = 1;
                continue;
            }

            // The binary fades the effects send level for dry level fades too.
            case PATHACTION_DRYLEVELFADE:
            case PATHACTION_SFXFADE:
            {
                int ms = PATHI_getvalue(act.sfxfade.ms, action->rightvaluetype, track, event);
                PATHI_startfade(track, PATH_FADE_SFXSENDLEVEL, -1, act.sfxfade.tovol, ms, act.sfxfade.id);
                action->done = 1;
                continue;
            }

            // The binary fades the effects send level for pitch and stretch fades too.
            case PATHACTION_PITCHFADE:
            case PATHACTION_STRETCHFADE:
            {
                int ms = PATHI_getvalue(act.pitchfade.ms, action->rightvaluetype, track, event);
                PATHI_startfade(track, PATH_FADE_SFXSENDLEVEL, -1, act.pitchfade.tovol, ms, act.pitchfade.id);
                action->done = 1;
                continue;
            }

            case PATHACTION_EVENT:
            {
                // An event ID the value lookup left as it is must match exactly; one read from a
                // value matches on its low 16 bits.
                int eventID = PATHI_getvalue(act.event.eventid, action->leftvaluetype, track, event);
                unsigned int eventIDMask = (eventID != (int)act.event.eventid) ? 0xFFFF : 0xFFFFFFFF;
                PATHEVENT *sendevent = PATHI_getevent(eventID, eventIDMask);

                if (sendevent != NULL)
                {
                    char eventname[256] = "?";
                    PATHI_findnamstring(eventname, 0, eventID);
                    if (Path::debugchannels & kPathDebugActions)
                        PATHI_printf("( %.8s )  PATHACTION_EVENT '%s' (%X)\n", track->trackname, eventname, eventID);

                    PATHEVENT *copy = PATHI_copyevent(sendevent);
                    if (copy != NULL)
                        PATHI_addevent(Path::pfstate->idflags | 0xF0000000, copy);
                    else if (Path::debugchannels & kPathDebugActions)
                        PATHI_printf("( %.8s )  failed to add event '%s' (%X)\n", track->trackname, eventname, eventID);
                }

                action->done = 1;
                continue;
            }

            case PATHACTION_CALLBACK:
            {
                int id = PATHI_getvalue(act.callback.id, action->rightvaluetype, track, event);
                int value = PATHI_getvalue(act.callback.value, action->leftvaluetype, track, event);
                if (Path::eventaction != NULL)
                    Path::eventaction(trackhandle, id, value);
                action->done = 1;
                continue;
            }

            case PATHACTION_SETVALUE:
            {
                int value = PATHI_getvalue(act.setval.towhat, action->rightvaluetype, track, event);
                action->done = 1;
                PATHI_setvalue(act.setval.setwhat, action->leftvaluetype, value, track, event);
                continue;
            }

            case PATHACTION_CALC:
            {
                int value = PATHI_getvalue(act.calc.value, action->leftvaluetype, track, event);
                int by = PATHI_getvalue(act.calc.by, action->rightvaluetype, track, event);
                action->done = 1;

                switch (act.calc.op)
                {
                    case PATH_OPERATOR_ADD:
                        value += by;
                        break;
                    case PATH_OPERATOR_SUB:
                        value -= by;
                        break;
                    case PATH_OPERATOR_MULT:
                        value *= by;
                        break;
                    case PATH_OPERATOR_DIV:
                        value /= by;
                        break;
                    case PATH_OPERATOR_MOD:
                        value %= by;
                        break;
                }

                PATHI_setvalue(act.calc.value, action->leftvaluetype, value, track, event);
                continue;
            }

            case PATHACTION_PAUSE:
            {
                int when = PATHI_getvalue(act.pause.when, action->rightvaluetype, track, event);
                action->done = 1;

                if (when <= 0)
                {
                    trackimp = track->trackimp;
                    track->paused = act.pause.on;
                    if (trackimp != NULL)
                        trackimp->Pause(act.pause.on);
                }
                else
                {
                    // Pause or resume later, in the timer service.
                    if (act.pause.on)
                        track->pauseat = Path::milliseconds + when;
                    else
                        track->resumeat = Path::milliseconds + when;
                }
                continue;
            }

            case PATHACTION_LOADBANK:
            {
                int subbanknum = PATHI_getvalue(act.loadbank.subbanknum, action->rightvaluetype, track, event);
                action->done = 1;
                if (act.loadbank.unload)
                    PATHI_unloadbank(track, subbanknum);
                else
                    PATHI_loadbank(track, subbanknum);
                continue;
            }

            case PATHACTION_CONDITION:
            {
                if (action->assess == kPathAssessElse)
                {
                    action->done = 1;
                    return 1;
                }

                if (action->assess == kPathAssessEnd)
                {
                    action->done = 1;
                    if (!PATHI_restoretolastwhile(action, event))
                        return action->done;

                    // Back to the loop head, which is assessed again on the next pass: make sure that
                    // pass is not in the same millisecond as the last action.
                    if (event->lastact == Path::milliseconds)
                        event->lastact = event->lastact + 1;
                    action->done = 0;
                    lastendif = Path::milliseconds;
                    return action->done;
                }

                int left = PATHI_getvalue(act.only.value, action->leftvaluetype, track, event);
                int right = PATHI_getvalue(act.only.compareValue, action->rightvaluetype, track, event);

                // A track that already stopped counts as ready for its next node.
                if (action->leftvaluetype == PATH_VALUE_SPECIAL && act.only.value == PATH_PLAYSTATUS)
                {
                    PATHTRACKPLAYSTATUS status = PATHI_trackstatus(track);
                    if (right == PATHTRACK_READYFORNEXT && status == PATHTRACK_STOPPED)
                        action->done = 1;
                }

                // The result of the comparison is kept in done.
                switch (action->comparison)
                {
                    case PATH_COMPARE_EQUALS:
                        action->done = left == right;
                        break;
                    case PATH_COMPARE_NOT_EQUAL:
                        action->done = left != right;
                        break;
                    case PATH_COMPARE_GREATER_THAN:
                        action->done = left > right;
                        break;
                    case PATH_COMPARE_LESS_THAN:
                        action->done = left < right;
                        break;
                    case PATH_COMPARE_GREATER_OR_EQUAL:
                        action->done = left >= right;
                        break;
                    case PATH_COMPARE_LESS_OR_EQUAL:
                        action->done = left <= right;
                        break;
                    case PATH_COMPARE_INVALID:
                        action->done = 1;
                        break;
                }

                if (action->assess == kPathAssessWhile)
                {
                    // A false loop condition skips the body; the head itself stays to be assessed
                    // again when the loop end comes back to it.
                    if (!action->done)
                        PATHI_conditiondone(action, 0, (PATHACTION *)(event + 1) + event->numactions - 1);
                    lastwhile = Path::milliseconds;
                    action->done = !action->done;
                    return 1;
                }

                // A true branch condition skips the other branches, a false one its own body.
                PATHI_conditiondone(action, action->done != 0, (PATHACTION *)(event + 1) + event->numactions - 1);
                action->done = 1;
                continue;
            }

            // Also the filter actions, which this version does not run. (eventstr is in the switch's
            // scope, so it does not share its stack space with eventname, as in the binary.)
            default:
                char eventstr[256] = "?";
                PATHI_findnamstring(eventstr, 0, event->eventID);
                if (Path::debugchannels & kPathDebugWarnings)
                    PATHI_printf("WARNING: event '%s' (%X) action %d not recognized.\n", eventstr, event->eventID,
                                 event->currentaction);
                action->done = 1;
                continue;
        }
    }

    return action->done;
}

/**
  \brief Marks the actions after a condition done, as far as its outcome skips them.
  \param action           The condition action.
  \param skiptonextelse   Nonzero when the condition held: its body runs and every later branch at its
                          indent is skipped; zero when it failed: its body is skipped up to the next
                          branch at its indent; negative skips nothing.
  \param endaction        The event's last action.
*/
// 0x8374D790
void PATHI_conditiondone(PATHACTION *action, int skiptonextelse, PATHACTION *endaction)
{
    const int skippingelses = skiptonextelse;
    const unsigned int indent = action->indent;

    for (PATHACTION *next = action + 1; next <= endaction; ++next)
    {
        if (skiptonextelse < 0)
            return;

        if (next->indent == indent)
        {
            // The end of the block finishes it.
            if (next->type == PATHACTION_CONDITION && next->assess == kPathAssessEnd)
            {
                next->done = 1;
                return;
            }

            // The next branch: assessed after a failed condition, skipped with its body after a
            // condition that held.
            if (!skippingelses)
                return;
            skiptonextelse = 0;
        }
        else if (skiptonextelse)
        {
            continue;
        }

        next->done = 1;
    }
}

/**
  \brief Takes an event back from the end of a block to the loop head that opened it.
  \param action  The block's end action.
  \param event   The event.
  \return        1 if the block was a loop (the event's current action is now its head and the loop's
                 actions are pending again), 0 if not.
*/
// 0x8374D820
int PATHI_restoretolastwhile(PATHACTION *action, PATHEVENT *event)
{
    const unsigned int indent = action->indent;
    PATHACTION *actions = (PATHACTION *)(event + 1);
    PATHACTION *endaction = action;

    // The nearest condition before the end at the same indent opened the block.
    if (--action < actions)
        return 0;
    while (action->indent != indent || action->type != PATHACTION_CONDITION)
    {
        if (--action < actions)
            return 0;
    }

    // Only a loop goes back: its actions are pending again from its head on.
    if (action->assess == kPathAssessWhile)
    {
        event->currentaction = action - actions;
        for (; action <= endaction; ++action)
            action->done = 0;
        return 1;
    }

    return 0;
}

/**
  \brief Works out and stores a track's play status.
  \param track  The track, or NULL.
  \return       The status (PATHTRACK_INVALID for no track).
*/
// 0x83751568
PATHTRACKPLAYSTATUS PATHI_trackstatus(PATHTRACK *track)
{
    if (track == NULL)
        return PATHTRACK_INVALID;

    track->status = PATHTRACK_STOPPED;
    if (track->paused)
    {
        track->status = PATHTRACK_PAUSED;
    }
    else if (track->node >= 0)
    {
        track->status = PATHTRACK_PLAYING;

        // Ready for the next node once the current one ends within the track's latency; queueing while
        // less is buffered than remains to play.
        if (PATHI_readyfornewrequest(track) && PATHI_timeremaining(track) <= (int)track->latency)
        {
            track->status = PATHTRACK_READYFORNEXT;
        }
        else if (track->trackimp != NULL && track->trackimp->TimeBuffered() < track->trackimp->TimeRemaining(-1))
        {
            track->status = PATHTRACK_QUEUEING;
        }

        if (PATHI_getfadestats(track, PATH_FADE_VOLUME, -1) != NULL)
            track->status = PATHTRACK_FADING;
    }

    return track->status;
}

/**
  \brief Reads an action value.
  \param val        The value: a literal, a named variable's index or a special value (PATHSPECIALVALUETYPE).
  \param inValType  How to read it (PATHVALUETYPE).
  \param track      The track the action runs on.
  \param event      The event the action belongs to.
  \return           The value; a literal (or an unknown type or special value) comes back as it is.
*/
// 0x8375BCA0
int PATHI_getvalue(int val, int inValType, PATHTRACK *track, PATHEVENT *event)
{
    using Path::pfstate;

    PATHSTATUS trackstatus;  // left as it was when the track has no implementation

    // val becomes the value read; a literal (or an unknown type or special value) stays as it is.
    if (inValType == PATH_VALUE_VARIABLE)
    {
#line 566
        PATHI_ASSERT(val >= 0 && val < pfstate->pmap->numnamedvars);
        val = pfstate->pnamedvars[val].value;
    }
    else if (inValType == PATH_VALUE_SPECIAL)
    {
#line 571
        PATHI_ASSERT(val > PATH_SPECIALVALUE_BAD && val < PATH_SPECIALVALUE_MAX);

        // The cases are in alphabetical order, as in the binary's code.
        switch (val)
        {
            case PATH_CONTROLLER:
                val = track->control;
                break;
            case PATH_CURRENTCHANNELSET:
                val = PATHI_getchannelset(track->node);
                break;
            case PATH_CURRENTNODE:
                val = track->node;
                break;
            case PATH_CURRENTPART:
            {
                PATHFINDNODE *node = track->node >= 0 ? PATHI_getnode(track->node) : NULL;
                val = node != NULL ? (int)node->partID : -1;
                break;
            }
            case PATH_CURRENTSECTION:
            {
                PATHFINDNODE *node = track->node >= 0 ? PATHI_getnode(track->node) : NULL;
                val = node != NULL ? (int)node->sectionID : -1;
                break;
            }
            case PATH_EVENTEXPIRY:
                val = event->expiry;
                break;
            case PATH_EVENTPRIORITY:
                val = event->priority;
                break;
            case PATH_FXBUS:
                val = track->sfxbus;
                break;
            case PATH_FXDRYLEVEL:
                val = track->drylevel;
                break;
            case PATH_FXSENDLEVEL:
                val = track->sfxlevel;
                break;
            case PATH_MAINVOICE:
                val = track->mainvoice;
                break;
            case PATH_NEXTNODE:
            {
                int nextnode = PATHI_nextnode(track->node, track->control, 0);
                val = PATHI_enternode(track->node, nextnode, track->control, 0);
                break;
            }
            case PATH_NOBRANCHING:
                val = track->nobranch;
                break;
            case PATH_NODEDURATION:
                if (track->trackimp != NULL)
                    track->trackimp->GetPathStatus(&trackstatus);
                val = trackstatus.nodeduration;
                break;
            case PATH_PAUSE:
                val = track->paused;
                break;
            case PATH_PITCHMULT:
                val = track->trackimp != NULL ? track->trackimp->GetPitchMult() : 1;
                break;
            case PATH_PLAYINGCHANNELSET:
                if (track->trackimp != NULL)
                    track->trackimp->GetPathStatus(&trackstatus);
                val = PATHI_getchannelset(trackstatus.playingnode);
                break;
            case PATH_PLAYINGNODE:
                if (track->trackimp != NULL)
                    track->trackimp->GetPathStatus(&trackstatus);
                val = trackstatus.playingnode;
                break;
            case PATH_PLAYSTATUS:
                val = PATHI_trackstatus(track);
                break;
            case PATH_RANDOMSHORT:
                val = (unsigned short)(PATHI_random() / 23);
                break;
            case PATH_TIMENOW:
                val = Path::IPathToReal::realimp->GetMilliseconds();
                break;
            case PATH_TIMETONEXTBEAT:
                if (track->trackimp != NULL)
                    track->trackimp->GetPathStatus(&trackstatus);
                val = trackstatus.timeleftinbeat;
                break;
            case PATH_TIMETONEXTBAR:
                if (track->trackimp != NULL)
                    track->trackimp->GetPathStatus(&trackstatus);
                val = trackstatus.timeleftinbar;
                break;
            case PATH_TIMETONEXTNODE:
                if (track->trackimp != NULL)
                    track->trackimp->GetPathStatus(&trackstatus);
                val = trackstatus.timeleftinnode;
                break;
            case PATH_VOLUME:
                // While a volume fade runs the implementation has the current volume.
                val = track->volume;
                if (PATHI_getfadestats(track, PATH_FADE_VOLUME, -1) != NULL && track->trackimp != NULL)
                    val = track->trackimp->GetVolume();
                break;
            case PATH_TIMESTRETCH:
                val = track->trackimp != NULL ? track->trackimp->GetStretchMult() : 1;
                break;
            case PATH_BARDURATION:
                if (track->trackimp != NULL)
                    track->trackimp->GetPathStatus(&trackstatus);
                val = trackstatus.barduration;
                break;
            case PATH_BEATDURATION:
                if (track->trackimp != NULL)
                    track->trackimp->GetPathStatus(&trackstatus);
                val = trackstatus.beatduration;
                break;
        }
    }

    return val;
}

/// Path's warning for a value it clipped: when cond holds and warnings are enabled
/// (kPathDebugWarnings), records the source position like PATHI_ASSERT and prints the message.
#define PATHI_CLIPWARNING(cond, ...)                                            \
    {                                                                           \
        if ((cond) && (Path::debugchannels & kPathDebugWarnings))               \
        {                                                                       \
            Path::IPathToReal::assertfilename = __FILE__;                       \
            Path::IPathToReal::assertfileline = __LINE__;                       \
            PATHI_printf(__VA_ARGS__);                                          \
        }                                                                       \
    }

/**
  \brief Sets a value from an action.
  \param setwhat    What to set: a named variable's index or a special value (PATHSPECIALVALUETYPE).
  \param inValType  Which of the two it is (PATHVALUETYPE); other types set nothing.
  \param towhat     The new value.
  \param track      The track the action runs on.
  \param event      The event the action belongs to.
*/
// 0x837596C8
void PATHI_setvalue(int setwhat, int inValType, int towhat, PATHTRACK *track, PATHEVENT *event)
{
    using Path::pfstate;

    if (inValType == PATH_VALUE_VARIABLE)
    {
#line 693
        PATHI_ASSERT(setwhat >= 0 && setwhat < pfstate->pmap->numnamedvars);

        // Named variables are shared by every loaded instance of the project.
        for (int project = 0; project < kPathMaxProjects; ++project)
        {
            if (Path::pfstates[project] != NULL && ((Path::pfstates[project]->idflags ^ pfstate->idflags) & kPathProjectBits) == 0)
                Path::pfstates[project]->pnamedvars[setwhat].value = towhat;
        }
    }
    else if (inValType == PATH_VALUE_SPECIAL)
    {
#line 713
        PATHI_ASSERT(setwhat > PATH_SPECIALVALUE_BAD && setwhat < PATH_SPECIALVALUE_MAX);

        switch (setwhat)
        {
            case PATH_CONTROLLER:
                track->control = towhat;
                if (towhat < 0)
                    towhat = 0;
                else if (towhat > 127)
                    towhat = 127;
                // The binary tests !towhat == control (meant: the stored control differs from towhat).
#line 722
                PATHI_CLIPWARNING(!towhat == (int)track->control, "invalid track control %d clipped to %d\n", track->control, towhat);
                break;

            case PATH_EVENTEXPIRY:
                event->expiry = towhat;
                break;

            case PATH_EVENTPRIORITY:
                event->priority = towhat;
                if (towhat < -7)
                    event->priority = -7;
                if (towhat > 7)
                    event->priority = 7;
                // The same test as for the controller.
#line 732
                PATHI_CLIPWARNING(!towhat == event->priority, "invalid event priority %d clipped to %d\n", towhat, event->priority);
                break;

            case PATH_FXBUS:
                track->sfxbus = towhat;
                break;

            case PATH_FXDRYLEVEL:
            {
                if (towhat > 127)
                    towhat = 127;
                else if (towhat < 0)
                    towhat = 0;

                Path::IPathTrack *trackimp = track->trackimp;
                track->drylevel = towhat;
                if (trackimp != NULL)
                    trackimp->SetDryLevel(towhat);
                break;
            }

            case PATH_FXSENDLEVEL:
                if (towhat > 127)
                    towhat = 127;
                else if (towhat < 0)
                    towhat = 0;

                if (track->trackimp != NULL)
                    track->trackimp->SetFXSendLevel(track->sfxbus, towhat);
                track->sfxlevel = towhat;
                break;

            case PATH_MAINVOICE:
                PATHI_mainvoice(track, towhat);
                break;

            case PATH_NOBRANCHING:
                track->nobranch = towhat != 0;
                break;

            case PATH_PAUSE:
            {
                Path::IPathTrack *trackimp = track->trackimp;
                track->paused = towhat != 0;
                if (trackimp != NULL)
                    trackimp->Pause(towhat != 0);
                break;
            }

            case PATH_PITCHMULT:
                if (track->trackimp != NULL)
                    track->trackimp->SetPitchMult(towhat);
                break;

            case PATH_VOLUME:
                if (towhat > 127)
                    towhat = 127;
                else if (towhat < 0)
                    towhat = 0;
                PATHI_volume(track, (signed char)towhat);
                break;

            case PATH_TIMESTRETCH:
                if (track->trackimp != NULL)
                    track->trackimp->SetStretchMult(towhat);
                break;
        }
    }
}
