// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path's service: the timer and task passes that run the event queues, fades, pauses and bank loads
/// and queue each track's next node, and the project and voice selection the PATH_ calls use.

#include "pathi.h"

#include <string.h>

namespace Path {

char bankservice = 32;
unsigned char paused;
int lasttimercb;

} // namespace Path

/// The kind of service pass, kept in Path::bankservice (names reconstructed; the queue traces print the
/// character): the task pass, which also runs the event queues and bank loads, and the timer pass,
/// which services the bank (RAM) tracks.
enum
{
    kPathTaskService = ' ',
    kPathTimerService = 'B'
};

/**
  \brief Gives the real-time interface's clock.
  \return  Milliseconds, 0 without a real-time implementation.
*/
// 0x8374EFA8
int PATH_milliseconds()
{
    int ms = 0;
    if (Path::IPathToReal::realimp != NULL)
        ms = Path::IPathToReal::realimp->GetMilliseconds();
    return ms;
}

/**
  \brief Makes a project the current one (Path::pfstate) if a tracks mask or handle selects it: its
         instance bits (if any are given) and its project bits must match the project's ID flags.
  \param p        Project index.
  \param idflags  Tracks mask or track handle.
  \return         The project's ID flags, 0 if the mask does not select it.
*/
// 0x8374EFD8
int PATHI_switchproject(int p, int idflags)
{
    if (p < 0 || p >= kPathMaxProjects)
        return 0;

    PATHFINDERSTATE *state = Path::pfstates[p];
    if (state == NULL || state->pmap == NULL)
        return 0;

    int instancebits = idflags & kPathInstanceBits;
    if (instancebits != 0 && (state->idflags & instancebits) == 0)
        return 0;
    if ((state->idflags & idflags & kPathProjectBits) == 0)
        return 0;

    Path::pfstate = Path::pfstates[p];
    return state->idflags;
}

/**
  \brief Makes the first project a track handle selects the current one; a handle without project bits
         is tried with each project's bit in turn.
  \param trackhandle  Track handle.
  \return             1 if a project was selected, else 0.
*/
// 0x8374F050
int PATHI_switchvoice(int voiceflags)
{
    int hasproject = (voiceflags & kPathProjectBits) != 0;

    for (int p = 0; p < kPathMaxProjects; ++p)
    {
        int projectbit = 0;
        if (!hasproject)
            projectbit = kPathFirstProjectBit << p;

        if (PATHI_switchproject(p, projectbit | voiceflags))
            return 1;
    }

    return 0;
}

/**
  \brief Sorts the loaded projects by their ID flags, lowest first. The states themselves are swapped
         (their contents are copied), so the queued events of a moved project still point into the
         event heap of its old slot (as in the original).
*/
// 0x8374F128
void PATHI_sortprojects()
{
    for (int p = 0; p < kPathMaxProjects; ++p)
    {
        if (Path::pfstates[p] == NULL)
            continue;

        for (int other = p + 1; other < kPathMaxProjects; ++other)
        {
            if (Path::pfstates[other] != NULL && Path::pfstates[p]->idflags > Path::pfstates[other]->idflags)
            {
                PATHFINDERSTATE pfstate1 = *Path::pfstates[p];
                *Path::pfstates[p] = *Path::pfstates[other];
                *Path::pfstates[other] = pfstate1;
            }
        }
    }
}

/**
  \brief Services the current project's tracks: fades, scheduled pauses and resumes, sub bank loads
         (task pass), and queues the next node of each track of this pass (bank tracks on the timer pass,
         stream tracks on the task pass) when its implementation is ready and the queued audio runs
         short or the track's beat time has come. The task pass also runs the event queue, before the
         tracks and then until no action finishes.
*/
// 0x8375D730
void PATHI_serviceproject()
{
    int timerpass = Path::bankservice == kPathTimerService;
    unsigned int interval = timerpass ? Path::pfstate->timerinterval : Path::pfstate->taskinterval;

    if (!timerpass)
        PATHI_serviceeventqueue();

    for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
    {
        PATHTRACK *track = Path::pfstate->track[trackIndex];
        if (track == NULL || track->trackimp == NULL)
            continue;

        char playing = track->node >= 0 && track->entryinfo != NULL;
        if (playing)
        {
            for (int fadeindex = 0; fadeindex < kPathMaxFades; ++fadeindex)
            {
                if (track->fades[fadeindex].fadenum >= 0)
                    PATHI_updatefade(track, fadeindex);
            }
        }

        // Pauses and resumes are due within half a pass interval.
        if (track->pauseat != 0 && track->pauseat <= Path::milliseconds + interval / 2)
        {
            track->trackimp->Pause(1);
            track->pauseat = 0;
            track->paused = 1;
        }
        if (track->resumeat != 0 && track->resumeat <= Path::milliseconds + interval / 2)
        {
            track->trackimp->Pause(0);
            track->resumeat = 0;
            track->paused = 0;
        }

        if (!timerpass && track->loadingsubbank >= 0)
            PATHI_subbankready(track, track->loadingsubbank);

        if ((track->ramtrack != 0) == timerpass && playing && !track->paused && track->loadingsubbank < 0 &&
            track->trackimp != NULL && track->trackimp->ReadyForNewRequest())
        {
            int remaining = PATHI_timeremaining(track);

            // A track waiting for a beat goes on at its beat time, the others when less than their
            // latency is left.
            bool due;
            if (track->nextbeattime != 0)
                due = track->nextbeattime <= Path::milliseconds;
            else
                due = remaining < (int)track->latency;

            if (due)
            {
                if (Path::debugchannels & kPathDebugTracks)
                    PATHI_printf("( %.8s )  Current buffer ends %.3f, seek next\n", track->trackname,
                                 ((float)Path::milliseconds + (float)remaining) * 0.001f);
                PATHI_seeknextnode(track);
            }
        }
    }

    if (!timerpass)
    {
        while (PATHI_serviceeventqueue() != 0)
        {
        }
    }
}

/**
  \brief Runs one service pass over every loaded project, between the implementations' status updates.
  \param isbankservice  The pass kind (kPathTaskService or kPathTimerService).
*/
// 0x8375D9F0
void PATHI_service(char isbankservice)
{
    Path::bankservice = isbankservice;

    unsigned int now = 0;
    if (Path::IPathToReal::realimp != NULL)
        now = Path::IPathToReal::realimp->GetMilliseconds();
    Path::milliseconds = now;

    PATHI_statusall(0);

    for (unsigned char p = 0; p < kPathMaxProjects; ++p)
    {
        if (PATHI_switchproject(p, kPathInstanceBits | kPathProjectBits))
        {
            PATHI_getmastertrack();
            PATHI_serviceproject();
        }
    }

    PATHI_statusall(1);
}

/**
  \brief The task service (from the service thread): one task pass, unless Path is paused or the lock
         is taken.
*/
// 0x8375DAC8
void PATHI_servicetask()
{
    if (!Path::paused && PATHI_lock(__FUNCTION__, 0))
    {
        PATHI_service(kPathTaskService);
        PATHI_unlock();
    }
}

/**
  \brief The timer service: one timer pass, unless Path is paused or the lock is taken; records the
         time to 10 milliseconds.
*/
// 0x8375DB18
void PATHI_servicetimer()
{
    if (!Path::paused && PATHI_lock(__FUNCTION__, 0))
    {
        int now = 0;
        if (Path::IPathToReal::realimp != NULL)
            now = Path::IPathToReal::realimp->GetMilliseconds();
        Path::lasttimercb = now / 10 * 10;

        PATHI_service(kPathTimerService);
        PATHI_unlock();
    }
}
