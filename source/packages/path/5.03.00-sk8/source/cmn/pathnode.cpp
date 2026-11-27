// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Map nodes: sample offsets and beat positions, beat synchronization, the branch a node takes, routing
/// and the special nodes passed on the way (section starts, repeats, random control, events), and
/// queuing the next node on a track.

#include "pathi.h"

#include <string.h>

namespace Path {

void (*songprogress)(int, int, int, int);

} // namespace Path

/// How a part's entry node synchronizes with the playing node of the master track (PATHFINDNODE::synch;
/// names reconstructed): start on the next beat and count the beats on, start on the next beat
/// counted back from the end of the node, or start on the next beat at beat 1.
enum
{
    kPathSynchNone = 0,
    kPathSynchNextBeat = 1,
    kPathSynchBeatFromEnd = 2,
    kPathSynchNextBeatRestart = 3
};

/// Index values of the special nodes that are passed through, not played (PATHFINDNODE::index;
/// names reconstructed): the start of a section, a repeat marker, random control and an event trigger.
enum
{
    kPathNodeSectionStart = 0,
    kPathNodeRepeat = -1,
    kPathNodeRandomControl = -2,
    kPathNodeEvent = -3
};

/**
  \brief Gives the offset of a node's sample in the track's stream file.
  \param node  The node.
  \return      The sample offset (in 128-byte blocks), 0 for a node without a sample or an invalid node.
*/
// 0x83752F08
unsigned int PATHI_sampleoffset(int node)
{
    unsigned int offset = 0;
    bool invalid = node < 0 || node >= Path::pfstate->pmap->numnodes;

    if (invalid)
    {
#line 21
        PATHI_ABORT("PATHI_sampleoffset invalid node %d\n", node);
    }
    if (invalid)
        return 0;

    int index = PATHI_getnode(node)->index;
    if (index > 0)
    {
        int sampleindex = index - 1;
        if (sampleindex < 0)
        {
#line 31
            PATHI_ABORT("PATHI_sampleoffset node %d invalid sampleindex %d\n", node, sampleindex);
        }
        offset = Path::pfstate->psampleoffsets[sampleindex].offset;
    }

    return offset;
}

/**
  \brief Gets the beat position of a track's playing node from its implementation's play status.
  \param track     The track.
  \param beatinfo  Receives the time signature, durations and times to the next beat, bar and node
                   (may be NULL).
  \return          The playing beat, -1 if the track has no node.
*/
// 0x83752FF0
int PATHI_beatinfo(PATHTRACK *track, PATHBEATINFO *beatinfo)
{
    if (track->node < 0)
        return -1;

    PATHFINDNODE *nodeinfo = PATHI_getnode(track->node);
#line 52
    PATHI_ASSERT(nodeinfo->index > 0);
    PATHI_ASSERT(nodeinfo->bars);

    // Without an implementation the status stays uninitialized (as in the original).
    PATHSTATUS status;
    if (track->trackimp != NULL)
        track->trackimp->GetPathStatus(&status);

    if (beatinfo != NULL)
    {
        beatinfo->beats = nodeinfo->beats;
        beatinfo->beatduration = status.beatduration;
        beatinfo->barduration = status.barduration;
        beatinfo->nodeduration = status.nodeduration;
        beatinfo->timetonextbar = status.timeleftinbar;
        beatinfo->timetonextbeat = status.timeleftinbeat;
        beatinfo->timetonextnode = status.timeleftinnode;
        beatinfo->notes = nodeinfo->notes;
        beatinfo->playingbeat = status.playingbeat;
    }

    return status.playingbeat;
}

/**
  \brief Computes how long to wait for the next synchronization point in the bar: points come every
         `every` notes from `offset` notes into the bar.
  \param every     Interval between the points, in notes.
  \param note      Note value the interval and offset count in (4 for quarter notes).
  \param offset    First point, in notes from the start of the bar.
  \param beatinfo  Beat position of the track.
  \return          Milliseconds to the next point.
*/
// 0x8374EB68
int PATHI_calcwaitbeat(int every, int note, int offset, PATHBEATINFO *beatinfo)
{
    int barduration = beatinfo->barduration;
    int timeinbar = beatinfo->barduration - beatinfo->timetonextbar;
    float beatduration = (float)beatinfo->beatduration;
    float beatspernote = (float)beatinfo->notes / (float)note;
    int firstsynchtime = (int)((float)offset * beatspernote * beatduration);
    float synchbeats = (float)every * beatspernote;

    int nextsynchtime = firstsynchtime;
    if (nextsynchtime < timeinbar && nextsynchtime < barduration)
    {
        do
            nextsynchtime += (int)(synchbeats * beatduration);
        while (nextsynchtime <= timeinbar && nextsynchtime < barduration);
    }

    // Past the end of the bar: the first point of the next bar.
    if (nextsynchtime > barduration)
        nextsynchtime = firstsynchtime + barduration;

#line 114
    PATHI_ASSERT(nextsynchtime > timeinbar);

    return nextsynchtime - timeinbar;
}

/**
  \brief Chooses when a part's entry node starts so that it keeps the beat of the node playing on the
         master track, as the entry node's synch mode says.
  \param overnode  The node playing on the master track.
  \param nextnode  The entry node of the part to start.
  \param beatinfo  Beat position of the master track.
  \param waitms    Receives the Path time to start at (unchanged when the mode does not synchronize;
                   left 0 when no wait is needed).
  \return          The beat the entry node starts on, -1 if the mode does not synchronize, 1 if no
                   synchronization applies.
*/
// 0x83753138
int PATHI_choosesynchtime(int node, const PATHFINDNODE &entryinfo, const PATHBEATINFO &masterinfo, unsigned int &waitms)
{
    // Part IDs from 0x8000 up do not synchronize.
    if (entryinfo.partID >= 0x8000 || node < 0)
        return 1;

    PATHFINDNODE *overinfo = PATHI_getnode(node);
    PATHFINDSAMPLE oversample = Path::pfstate->psampleoffsets[overinfo->index - 1];
    float beatlength = (float)oversample.duration;
    if (overinfo->beats != 0)
        beatlength /= (float)(overinfo->beats * overinfo->bars);
    if (overinfo->extra.beat.forcesynch)
        beatlength = (float)masterinfo.beatduration;

    int result = -1;
    float perbeat = 1.0f / beatlength;
    int overbeatsleft = (int)((float)masterinfo.timetonextnode * perbeat);
    float timedone = (float)(int)(masterinfo.nodeduration - masterinfo.timetonextnode);
    int overbeatsdone = (int)(timedone * perbeat);

    switch (entryinfo.synch)
    {
    case kPathSynchNextBeat:
        waitms = (unsigned int)((float)(overbeatsdone + 1) * beatlength - timedone);
        result = (overbeatsdone + 1) % overinfo->beats + 1;
        break;
    case kPathSynchBeatFromEnd:
        waitms = masterinfo.timetonextnode % (int)((float)overbeatsleft * beatlength);
        result = overinfo->beats - overbeatsleft % overinfo->beats + 1;
        break;
    case kPathSynchNextBeatRestart:
        result = 1;
        waitms = (unsigned int)((float)(overbeatsdone + 1) * beatlength - timedone);
        break;
    }

    if (waitms != 0)
        waitms += Path::milliseconds;
    return result;
}

/**
  \brief Gives the time to a track's next beat.
  \param track       The track.
  \param outbeatlen  Receives the beat duration, 0 if the track has no node (may be NULL).
  \return            Milliseconds to the next beat, -1 if the track has no node.
*/
// 0x83753388
int PATHI_timetonextbeat(PATHTRACK *track, unsigned int *outbeatlen)
{
    PATHBEATINFO beatinfo;
    int timetonextbeat;
    unsigned int beatlen;

    if (PATHI_beatinfo(track, &beatinfo) < 0)
    {
        beatlen = 0;
        timetonextbeat = -1;
    }
    else
    {
        timetonextbeat = beatinfo.timetonextbeat;
        beatlen = beatinfo.beatduration;
    }

    if (outbeatlen != NULL)
        *outbeatlen = beatlen;
    return timetonextbeat;
}

/**
  \brief Adds up the time remaining of a track's queued requests.
  \param track  The track.
  \return       Milliseconds remaining.
*/
// 0x8374ECB8
int PATHI_timeremaining(PATHTRACK *track)
{
    int total = 0;

    // The implementation ends the list with a negative time. (A track without an implementation
    // never ends the loop, as in the original.)
    for (int request = 0;; ++request)
    {
        int remaining = 0;
        if (track->trackimp != NULL)
        {
            remaining = track->trackimp->TimeRemaining(request);
            if (remaining < 0)
                break;
        }
        total += remaining;
    }

    return total;
}

/**
  \brief Picks the branch whose controller range lies closest to a controller value.
  \param numBranches  Number of branches.
  \param control      The controller value.
  \param branch       The branches.
  \return             The destination node of the closest branch, -1 if there are no branches.
*/
// 0x8374ED18
int PATHI_pickclosestbranch(int numBranches, int control, PATHFINDBRANCH *branch)
{
    if (numBranches <= 0)
        return -1;

    // branch ends up at the closest one.
    int closestdistance = 127;
    PATHFINDBRANCH *candidate;
    int branchIndex;

    for (candidate = branch, branchIndex = 0; branchIndex < numBranches; ++branchIndex, ++candidate)
    {
        int mindistance = candidate->controlmin - control;
        int maxdistance = candidate->controlmax - control;
        if (mindistance < 0)
            mindistance = -mindistance;
        if (maxdistance < 0)
            maxdistance = -maxdistance;
        if (mindistance >= maxdistance)
            mindistance = maxdistance;

        if (closestdistance > mindistance)
        {
            closestdistance = mindistance;
            branch = candidate;
        }
    }

    return branch->dstnode;
}

/**
  \brief Finds the node a node leads to: the branch whose controller range holds the controller value
         (on the track's repeat node the remaining repeat count is the value), else the closest one.
  \param node     The node.
  \param control  The track's controller value.
  \param forreal  Nonzero when the track really moves on (counts down repeats, reports dead ends).
  \return         The next node, -1 if there is none.
*/
// 0x837533E0
int PATHI_nextnode(int node, int control, int forreal)
{
    using Path::pfstate;

    if (node < 0)
        return -1;

    PATHFINDNODE *nodeinfo = PATHI_getnode(node);
    if (nodeinfo == NULL)
    {
#line 347
        PATHI_ASSERT(nodeinfo != NULL);
        return -1;
    }

#line 351
    PATHI_ASSERT(nodeinfo->trackID < PATH_MAX_TRACKS);
    if (nodeinfo->trackID >= PATH_MAX_TRACKS)
        return -1;

#line 355
    PATHI_ASSERT(pfstate != NULL);
    if (pfstate == NULL)
        return -1;

    PATHTRACK *track = pfstate->track[nodeinfo->trackID];
    if (track == NULL)
    {
#line 360
        PATHI_ASSERT(track != NULL);
        return -1;
    }

    PATHFINDBRANCH *branch = (PATHFINDBRANCH *)(nodeinfo + 1);  // the branches follow the node

    // On the repeat node the remaining repeats pick the branch.
    if (track->repeatnode == node)
    {
        control = track->repeat & 0x7F;
        if (nodeinfo->repeat > 0 && forreal)
        {
            if (track->repeat-- == 0)
                track->repeatnode = -1;
        }
    }

    int next = -1;
    unsigned int numbranches = nodeinfo->numbranches;
    for (unsigned int branchIndex = 0; branchIndex < numbranches; ++branchIndex)
    {
        if (control >= branch[branchIndex].controlmin && control <= branch[branchIndex].controlmax)
        {
            next = (short)branch[branchIndex].dstnode;
            break;
        }
    }

    if (next < 0)
    {
        next = PATHI_pickclosestbranch(numbranches, control, branch);
        if (next < 0 && forreal && (Path::debugchannels & (kPathDebugWarnings | kPathDebugTracks)))
            PATHI_printf("( %s )  %s", track->trackname, "Dead end.\n");
    }

    return next;
}

/**
  \brief Enters a node: routes it, then passes the special nodes on the way (section starts, repeat
         markers, random control, event triggers; their effects only when forreal) until a node
         with a sample.
  \param origin   The node the track comes from (its router redirects the destinations).
  \param node     The node to enter.
  \param control  The track's controller value.
  \param forreal  Nonzero when the track really moves on.
  \return         The node to play, -1 if none.
*/
// 0x8375AF28
int PATHI_enternode(int origin, int node, int control, int forreal)
{
    // Random control nodes change the controller value for the next node only.
    int savecontrol = control;

    if (node < 0)
        return -1;

    node = (short)PATHI_routenode(origin, node);
    if (node < 0)
    {
#line 425
        PATHI_ASSERT(node >= 0);
        return -1;
    }

    PATHFINDNODE *nodeinfo = PATHI_getnode(node);
    if (nodeinfo == 0)
    {
#line 430
        PATHI_ASSERT(nodeinfo != 0);
        return -1;
    }

    // The track of the first node; the nodes passed belong to it too.
    PATHTRACK *track = Path::pfstate->track[nodeinfo->trackID];

    while (nodeinfo->index <= 0)
    {
        if (forreal)
        {
            int index = nodeinfo->index;
            if (index == kPathNodeSectionStart)
            {
                track->entryinfo = nodeinfo;
                if (nodeinfo->controller == 1)
                    control = PATHI_random() & 0x7F;
                if (Path::songprogress != NULL)
                    Path::songprogress(Path::pfstate->idflags, nodeinfo->sectionID, nodeinfo->partID, node);
            }
            else if (index == kPathNodeRepeat)
            {
                int repeat = nodeinfo->repeat;
                if (repeat != 0 && node != track->repeatnode)
                {
                    track->repeatnode = node;
                    track->repeat = repeat;
                }
            }
            else if (index == kPathNodeRandomControl)
            {
                control = PATHI_random() & 0x7F;
                if (Path::debugchannels & (kPathDebugTracks | kPathDebugControl))
                    PATHI_printf("( %.8s )  random control = %d (%d percent)\n", track->trackname, control,
                                 (int)((float)control * (100.0 / 127.0)));
            }
            else if (index == kPathNodeEvent)
            {
                PATHEVENT *event = PATHI_getevent(nodeinfo->extra.sendevent.eventID, 0xFFFFFFFF);
                PATHEVENT *copy;
                if (event != NULL && (copy = PATHI_copyevent(event)) != NULL)
                {
                    PATHI_addevent(Path::pfstate->idflags | kPathInstanceBits, copy);
                    if (Path::debugchannels & (kPathDebugTracks | kPathDebugActions))
                        PATHI_printf("( %.8s )  trigger event = %X\n", track->trackname, nodeinfo->extra.sendevent.eventID);
                }
                else if (Path::debugchannels & (kPathDebugWarnings | kPathDebugTracks | kPathDebugActions))
                {
                    Path::IPathToReal::assertfilename = __FILE__;
#line 489
                    Path::IPathToReal::assertfileline = __LINE__;
                    PATHI_printf("( %.8s )  could not trigger event = %X\n", track->trackname,
                                 nodeinfo->extra.sendevent.eventID);
                }
            }
        }

        node = PATHI_nextnode(node, control, forreal);
        if (node < 0 || (node = (short)PATHI_routenode(origin, node)) < 0)
        {
            if (Path::songprogress != NULL && forreal && origin >= 0)
                Path::songprogress(Path::pfstate->idflags, -1, -1, node);
            return -1;
        }

        nodeinfo = PATHI_getnode(node);
        if (nodeinfo == 0)
        {
#line 508
            PATHI_ASSERT(nodeinfo != 0);
            return -1;
        }
        control = savecontrol;
    }

    return (short)PATHI_routenode(origin, node);
}

/**
  \brief Redirects a destination node through a node's router: each route of the router maps one
         destination to another, in table order.
  \param node     The node whose router applies.
  \param dstnode  The destination node.
  \return         The destination after routing.
*/
// 0x83753650
int PATHI_routenode(int fromnode, int destnode)
{
    if (fromnode >= 0)
    {
        unsigned int routerID = PATHI_getnode(fromnode)->routerID;
        if (routerID != 0)
        {
            // The router's routes lie between its offset and the next router's (32-bit words from
            // the map start); each holds the destination in its high half and the replacement in
            // its low half.
            int firstroute = Path::pfstate->prouters[routerID - 1];
            int numroutes = Path::pfstate->prouters[routerID] - firstroute;
            int *route = (int *)Path::pfstate->pmap + firstroute;

            for (int routeIndex = 0; routeIndex < numroutes; ++routeIndex)
            {
                if (destnode == route[routeIndex] >> 16)
                    destnode = route[routeIndex] & 0xFFFF;
            }
        }
    }

    return destnode;
}

/**
  \brief Moves a track on to its next node (or the next beat of a node that plays beats) and queues
         it; if queuing fails, the track and the event queue are restored.
  \param track  The track.
*/
// 0x8375B2D0
void PATHI_seeknextnode(PATHTRACK *track)
{
    int next = -1;
    int savenumevents = Path::pfstate->eventindex;

    if (track->node < 0)
        return;

    PATHTRACK savetrack = *track;
    PATHFINDNODE *nodeinfo = PATHI_getnode(track->node);
    char nodebeat = track->ramtrack ? 1 : -1;

    if (track->nodebeat > 0 && nodeinfo->extra.beat.playbeats &&
        track->nodebeat <= (int)(nodeinfo->beats * nodeinfo->bars))
    {
        // A node that plays beat by beat: the same node again, from the track's next beat.
        nodebeat = track->nodebeat;
        next = track->node;
    }
    else if (track->node >= 0)
    {
        next = PATHI_nextnode(track->node, track->control, 1);
        if (Path::songprogress != NULL && next < 0)
            Path::songprogress(Path::pfstate->idflags, -1, -1, next);
    }

    if (next >= 0)
        next = PATHI_enternode(track->node, next, track->control, 1);

    track->node = next;
    track->nodebeat = next < 0 ? -1 : nodebeat;

    int result = PATHI_queuenode(track);
    if (result < 0 && result != kPathErrorNotReady)
    {
        Path::pfstate->eventindex = savenumevents;
        *track = savetrack;
    }
}

/**
  \brief Moves a track on a channel-branching node to its next node at once: mutes the playing node's
         channel set and brings the next node's up to full level.
  \param track  The track.
*/
// 0x837536F8
void PATHI_channelbranch(PATHTRACK *track)
{
    int next = PATHI_nextnode(track->node, track->control, 0);

    if (track->trackimp != NULL && next >= 0)
    {
        PATHFINDNODE *nodeinfo = PATHI_getnode(track->node);
        PATHFINDNODE *nextinfo = PATHI_getnode(next);
        if (nextinfo != NULL)
        {
            track->trackimp->SetChannelsVolume(nodeinfo->extra.channelbranch.channelset, 0, -1, -1, -1);
            track->trackimp->SetChannelsVolume(nextinfo->extra.channelbranch.channelset, 127, -1, -1, -1);
        }
    }

    track->node = next;
}

/**
  \brief Queues a track's node with its implementation. A RAM (bank) track's node may wait for the
         master track's beat: its part's entry node can synchronize with the master's playing node,
         or start on the master's next beat.
  \param track  The track.
  \return       The request handle (0 if the track has no node or the node waits for its synch time),
                kPathErrorNotReady if the master's next beat is too far off, or the implementation's
                error.
*/
// 0x837537C0
int PATHI_queuenode(PATHTRACK *track)
{
    PATHTRACK *master = NULL;
    int nodebeat = 0;

    if (Path::pfstate->mastertrack >= 0)
        master = Path::pfstate->track[Path::pfstate->mastertrack];

    if (track->node < 0)
    {
        track->entryinfo = NULL;
        track->newestrequesthandle = -1;
        track->node = -1;
        track->nodebeat = -1;
        return 0;
    }

    PATHFINDNODE *nodeinfo = PATHI_getnode(track->node);
    track->entryinfo = PATHI_getnode(nodeinfo->partID);
    unsigned int duration = Path::pfstate->psampleoffsets[nodeinfo->index - 1].duration;
    track->beattime = track->bartime = duration;
    if (nodeinfo->bars)
        track->bartime = duration / nodeinfo->bars;
    if (nodeinfo->beats)
        track->beattime = duration / (nodeinfo->beats * nodeinfo->bars);

    if (!track->ramtrack)
    {
        track->nodebeat = -1;
    }
    else
    {
        bool synchtomaster = master != NULL && master != track;
        bool forcesynch = track->entryinfo->extra.beat.forcesynch && synchtomaster;
        bool playbeats = track->entryinfo->extra.beat.playbeats != 0;

        PATHBEATINFO masterinfo;
        masterinfo.timetonextbeat = 0;
        masterinfo.beatduration = 0;
        if (synchtomaster)
            PATHI_beatinfo(master, &masterinfo);

        if (track->nodebeat < 0)
        {
            // A part's first node: wait for the time its entry node synchronizes at.
            if (track->entryinfo->synch != kPathSynchNone && synchtomaster)
            {
                track->nodebeat = PATHI_choosesynchtime(track->node, *track->entryinfo, masterinfo, track->nextbeattime);
                track->nextbeattime -= 5 * Path::pfstate->timerinterval;
                if (Path::debugchannels & kPathDebugBeats)
                    PATHI_printf("JUST SET nextbeattime %d (%d), nodebeat %d\n", track->nextbeattime,
                                 5 * Path::pfstate->timerinterval + track->nextbeattime, track->nodebeat);
                if (Path::debugchannels & kPathDebugBeats)
                    PATHI_printf("masterinfo.timetonextbeat %d beatduration %d\n", masterinfo.timetonextbeat,
                                 masterinfo.beatduration);
                return 0;
            }
        }
        else if (forcesynch && masterinfo.timetonextbeat >= Path::pfstate->timerinterval &&
                 masterinfo.timetonextbeat < masterinfo.beatduration / 2)
        {
            // Too early for the master's next beat: try again on a later service pass.
            if (Path::debugchannels & kPathDebugBeats)
                PATHI_printf("skipped playing cuz timetonextbeat %d too long (nextbeatttime %d)\n",
                             masterinfo.timetonextbeat, track->nextbeattime);
            return kPathErrorNotReady;
        }

        if (track->nodebeat <= 0)
            track->nodebeat = 1;
        track->nextbeattime = 0;
        nodebeat = track->nodebeat;

        if (forcesynch && masterinfo.beatduration != 0)
        {
            if (masterinfo.timetonextbeat < Path::pfstate->timerinterval)
                masterinfo.timetonextbeat += masterinfo.beatduration;
            track->nextbeattime = Path::milliseconds + masterinfo.timetonextbeat;
            track->nextbeattime -= 5 * Path::pfstate->timerinterval;
            if (Path::debugchannels & kPathDebugBeats)
                PATHI_printf("nextbeattime %d (%d) nodebeat %d masterinfo.timetonextbeat %d\n", track->nextbeattime,
                             5 * Path::pfstate->timerinterval + track->nextbeattime, nodebeat,
                             masterinfo.timetonextbeat);
        }

        // A node that plays beat by beat goes on with its next beat (from 0 after its last); the
        // request covers one beat.
        if (!playbeats || track->nodebeat++ >= (int)(nodeinfo->beats * nodeinfo->bars))
            track->nodebeat = 0;
        if (playbeats)
            duration /= nodeinfo->beats * nodeinfo->bars;
    }

    if (Path::debugchannels & (kPathDebugBank | kPathDebugStream))
        PATHI_printf("( %.8s )%.1s Queue node %d beat %d offset 0x%X\n", track->trackname, &Path::bankservice,
                     track->node, nodebeat, PATHI_sampleoffset(track->node));

    unsigned int sampleoffset = PATHI_sampleoffset(track->node);
    track->newestrequesthandle = track->trackimp->Play(track->node, sampleoffset, nodebeat, 0, duration);

    if (track->newestrequesthandle < 0)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATHI_queuenode - failed, result = %x\n", track->newestrequesthandle);
        return track->newestrequesthandle;
    }

    if (Path::debugchannels & (kPathDebugBank | kPathDebugStream))
    {
        int now = 0;
        if (Path::IPathToReal::realimp != NULL)
            now = Path::IPathToReal::realimp->GetMilliseconds();
        PATHI_printf("                start play at %.3f\n", (float)now * 0.001f);
    }

    if (Path::songprogress != NULL)
        Path::songprogress(Path::pfstate->idflags, nodeinfo->sectionID, nodeinfo->partID, track->node);

    return track->newestrequesthandle;
}
