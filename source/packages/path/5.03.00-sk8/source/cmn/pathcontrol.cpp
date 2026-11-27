// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Track control: the controller value that picks a node's branches, jumps to a node, latency, pause,
/// stop and the play status of tracks.

#include "pathi.h"

#include <string.h>

// A tracks argument selects tracks as PATHI_switchproject does: the project bits must match a
// project's idflags, and bits 0-23 pick the tracks of each matching project.

/**
  \brief Sets the controller value of tracks, which picks the branches their nodes take; a track on a
         channel-branching node switches its channel set at once.
  \param tracks      Tracks to change.
  \param controller  Controller value, 0..127.
  \return            0 if a track was set, kPathErrorNoTrack if none matched (or the value is out of
                     range), kPathErrorLocked if the lock failed.
*/
// 0x83759FC8
int PATH_control(int tracks, unsigned int controller)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    if (controller > 127)
    {
        if (Path::debugchannels & (kPathDebugWarnings | kPathDebugControl))
            PATHI_printf("PATH_control - CONTROLLER VALUE OUT OF RANGE.\n");
    }
    else
    {
        if (Path::debugchannels & kPathDebugControl)
            PATHI_logf("PF_c  ( %8X )  CONTROL level -> %d\n", tracks, controller);

        for (int project = 0; project < kPathMaxProjects; ++project)
        {
            if (!PATHI_switchproject((unsigned char)project, tracks))
                continue;

            for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
            {
                PATHTRACK *track = Path::pfstate->track[trackIndex];
                if (track == NULL || ((1U << trackIndex) & tracks) == 0)
                    continue;

                track->control = controller;
                if (track->node >= 0 && PATHI_getnode(track->node)->channelbranching)
                    PATHI_channelbranch(track);
                result = 0;
            }
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Makes tracks jump to a node: sends each matching project an event whose one action branches
         the tracks there.
  \param trackhandle  Tracks to jump (a tracks mask).
  \param node         The node.
  \return             PATHI_addevent's result for the last project, kPathErrorNoTrack if no project
                      matched, kPathErrorLocked if the lock failed.
*/
// 0x8375A1A8
int PATH_jump(int trackhandle, int node)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;
    PATHEVENT *event = NULL;

    // An event with room for one action, and the action: branch to the node in any section.
    char eventdata[sizeof(PATHEVENT) + sizeof(PATHACTION)];
    PATHACTION action;
    memset(eventdata, 0, sizeof(eventdata));
    memset(&action, 0, sizeof(action));
    PATHEVENT *jumpevent = (PATHEVENT *)eventdata;
    action.track = trackhandle;
    action.sectionID = -1;
    action.type = PATHACTION_BRANCHTO;
    action.act.branch.node = node;
    action.act.branch.ofsection = -1;
    PATHI_addaction(jumpevent, &action);

    // The binary queues the same copy of the event in every matching project.
    for (unsigned int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject((unsigned char)project, trackhandle))
            continue;

        if (event == NULL)
            event = PATHI_copyevent(jumpevent);
        if (event != NULL)
            result = PATHI_addevent(trackhandle, event);
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Sets a track's latency: how long before the end of a node the next node is queued.
  \param trackhandle  The track.
  \param latency      Latency in milliseconds.
  \return             0, or kPathErrorNoTrack for a bad handle.
*/
// 0x83751B18
int PATH_latency(int trackhandle, int latency)
{
    PATHTRACK *track = PATHI_gettrackptr(trackhandle);
    if (track == NULL)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_latency - bad trackhandle %X\n", trackhandle);
        return kPathErrorNoTrack;
    }

    track->latency = latency;
    return 0;
}

/**
  \brief Pauses or resumes tracks.
  \param tracks  Tracks to change; -1 also sets the global pause.
  \param pause   Nonzero to pause, 0 to resume.
  \return        0 if a track was set, kPathErrorNoTrack if none matched, kPathErrorLocked if the lock failed.
*/
// 0x8375A368
int PATH_pause(int tracks, unsigned char pause)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    if (tracks == -1)
        Path::paused = pause;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject((unsigned char)project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track == NULL || ((1U << trackIndex) & tracks) == 0)
                continue;

            Path::IPathTrack *trackimp = track->trackimp;
            result = 0;
            if (trackimp != NULL)
                trackimp->Pause(pause);
            track->paused = pause;
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Returns the play status a track had at its last update.
  \param trackhandle  The track.
  \return             Its status, or PATHTRACK_INVALID for a bad handle.
*/
// 0x83751B90
PATHTRACKPLAYSTATUS PATH_trackstatus(unsigned int trackhandle)
{
    PATHTRACK *track = PATHI_gettrackptr(trackhandle);
    if (track != NULL)
        return track->status;
    return PATHTRACK_INVALID;
}

/**
  \brief Reads a track's status from its implementation.
  \param trackhandle  The track.
  \param psps         Receives the status.
  \return             The implementation's GetPathStatus result, kPathErrorNoImplementation,
                      kPathErrorNoTrack for a bad handle (or a voice that is not playing),
                      kPathErrorLocked if the lock failed.
*/
// 0x8375A508
int PATH_status(int trackhandle, PATHSTATUS *psps)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    PATHTRACK *track = PATHI_gettrackptr(trackhandle);
    if (track == NULL)
    {
        if (Path::debugchannels & (kPathDebugWarnings | kPathDebugTracks))
            PATHI_printf("PATH_status - bad trackhandle %X\n", trackhandle);
    }
    else if (PATHI_switchvoice(trackhandle))
    {
        if (track->trackimp == NULL)
            result = kPathErrorNoImplementation;
        else
            result = track->trackimp->GetPathStatus(psps);
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Reads a track's status from its implementation (without the lock).
  \param track  The track.
  \param psps   Receives the status.
  \return       The implementation's GetPathStatus result, or kPathErrorNoImplementation.
*/
// 0x8374D8D8
int PATHI_status(PATHTRACK *track, PATHSTATUS *psps)
{
    if (track->trackimp == NULL)
        return kPathErrorNoImplementation;
    return track->trackimp->GetPathStatus(psps);
}

/**
  \brief Stops tracks.
  \param tracks  Tracks to stop.
  \return        PATHI_stop's result for the last track stopped, kPathErrorNoTrack if none matched,
                 kPathErrorLocked if the lock failed.
*/
// 0x8375A5F0
int PATH_stop(int tracks)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject(project, tracks))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track != NULL && ((1U << trackIndex) & tracks) != 0)
                result = PATHI_stop(track);
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Stops a track: stops its implementation, tells the game the song stopped and leaves the node.
  \param track  The track.
  \return       0.
*/
// 0x83751BD0
int PATHI_stop(PATHTRACK *track)
{
    if (Path::debugchannels & (track->ramtrack ? kPathDebugBank : kPathDebugStream))
        PATHI_printf("( %.8s )  STOPPED.\n", track->trackname);

    if (track->trackimp != NULL)
        track->trackimp->Stop();

    if (track->node >= 0 && Path::songprogress != NULL)
        Path::songprogress(Path::pfstate->idflags, -1, -1, -1);

    track->node = -1;
    track->nodebeat = -1;
    return 0;
}
