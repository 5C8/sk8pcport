// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path's start-up and global services: the Path lock (PathMutex, PATH_lock / PATHI_lock), init and
/// shutdown, memory, debug channels, map files (projects), named values, callbacks, service intervals
/// and stream cache sizes.

#include "pathi.h"
#include "path/ipathtosnd.h"
#include "eathread/eathread_mutex.h"

#include <string.h>

/// The map file ID (PATHFINDHEADER::id) and the map version this library reads (5.03), a new
/// project's service intervals in milliseconds, and the Path lock's time limits (names reconstructed).
enum
{
    kPathMapFileID = 'PFDx',
    kPathVersionMajor = 5,
    kPathVersionMinor = 3,
    kPathDefaultTaskInterval = 50,
    kPathDefaultTimerInterval = 10,
    kPathLockRelativeTimeoutLimit = 10000,  ///< PATHI_lock timeouts below this are relative to now
    kPathLockReportTime = 1000              ///< a lock held this long is reported to a caller that fails
};

/// How PATH_setdebugchannels changes Path::debugchannels (names reconstructed).
enum
{
    kPathDebugChannelsClear = 0,
    kPathDebugChannelsAdd = 1,
    kPathDebugChannelsSet = 2
};

namespace Path {

PATHFINDERSTATE *pfstates[kPathMaxProjects];
PATHFINDERSTATE *pfstate;
void (*eventaction)(const int, const int, const int);
unsigned char inited;
int defaultfxbus;
void *(*memalloc)(int);
void (*memfree)(void *);
int timercalls;
int timertimespent;
int taskcalls;
int tasktimespent;
int mutexlocktime;
const char *mutexlockers[kPathMaxLockers];

// The source location Path's abort checks store (__FILE__, __LINE__) before calling
// PATHI_abortmessage, and the file system and sound implementations Path routes to (set by
// PATH_vectortorwfilesystem and PATH_vectortorwaudiocore). The PDB gives these no source line; they
// are defined here with Path's other globals (.bss 0x845F1340..0x845F134C).
char *IPathToReal::assertfilename;
int IPathToReal::assertfileline;
IPathToReal *IPathToReal::realimp;
IPathToSnd *IPathToSnd::sndimp;

} // namespace Path

/// The mutex that guards Path's state: PATHI_lock / PATHI_unlock take it around every Path call
/// from the game and the service timer. Allocated from Path's memory (PATHI_memalloc); not copyable.
class PathMutex : public EA::Thread::Mutex
{
public:
    static void *operator new(unsigned int size);

    static void operator delete(void *ptr);

    PathMutex();

private:
    PathMutex(const PathMutex &);

    PathMutex &operator=(const PathMutex &);
};

PathMutex *pathmutex;

/**
  \brief Allocates a PathMutex from Path's memory.
  \param size  Size of the object.
  \return      The memory.
*/
// 0x83752058
void *PathMutex::operator new(unsigned int size)
{
    return PATHI_memalloc(size);
}

/**
  \brief Frees a PathMutex to Path's memory.
  \param ptr  The object's memory.
*/
// 0x83752060
void PathMutex::operator delete(void *ptr)
{
    PATHI_memfree(ptr);
}

/**
  \brief Creates the mutex with the default parameters.
*/
// 0x8374E2D0
PathMutex::PathMutex()
{
}

/**
  \brief Takes the Path lock for the game (see PATHI_lock).
  \param callerIdStr  Name of the caller, kept while it holds the lock.
  \param timeoutms    How long to wait: 0 tries once, below 10000 milliseconds from now, else an
                      absolute time (kPathLockWaitForever).
  \return             Nonzero if the lock was taken.
*/
// 0x8375ADE8
int PATH_lock(const char *callerIdStr, int timeoutms)
{
    return PATHI_lock(callerIdStr, timeoutms);
}

/**
  \brief Releases the Path lock taken with PATH_lock.
*/
// 0x83752068
void PATH_unlock()
{
    PATHI_unlock();
}

/**
  \brief Takes the Path lock (created on first use). The lock nests; each level records its caller,
         and the first the time, so that a caller that fails can report who held it too long.
  \param callerIdStr  Name of the caller (the PATH_ functions pass their own).
  \param timeoutms    How long to wait: 0 tries once and fails if anyone holds the lock (even this
                      thread), below 10000 milliseconds from now, else an absolute time.
  \return             1 if the lock was taken, else 0.
*/
// 0x83752070
int PATHI_lock(const char *callerIdStr, int timeoutms)
{
    if (pathmutex == NULL)
        pathmutex = new PathMutex;

    int now = EA::Thread::GetThreadTime();
    if (timeoutms != 0 && timeoutms < kPathLockRelativeTimeoutLimit)
        timeoutms += now;
    EA::Thread::ThreadTime timeout = timeoutms;

    if (timeoutms == 0 && pathmutex->GetLockCount() > 0)
        return 0;

    int heldtime = now - Path::mutexlocktime;
    int result = pathmutex->Lock(timeout) >= 0;
    if (result > 0)
    {
        int lockcount = pathmutex->GetLockCount();
        Path::mutexlockers[lockcount - 1] = callerIdStr;
        if (lockcount == 1)
            Path::mutexlocktime = now;
    }
    else if (heldtime > kPathLockReportTime && heldtime < now)  // the lock time is set
    {
        if (Path::debugchannels & kPathDebugLock)
            PATHI_printf("PATH mutex problem: %s couldn't obtain lock. Lock held %d ms by:\n", callerIdStr, heldtime);

        for (int level = 0; level < pathmutex->GetLockCount(); ++level)
        {
            if (Path::debugchannels & kPathDebugLock)
                PATHI_printf("  %s \n", Path::mutexlockers[level]);
        }
    }

    return result;
}

/**
  \brief Releases one level of the Path lock; releasing the last level also forgets the current
         project (Path::pfstate) and the lock time.
*/
// 0x8374E308
void PATHI_unlock()
{
    if (pathmutex != NULL)
    {
        int lockcount = pathmutex->GetLockCount();
        Path::mutexlockers[lockcount - 1] = NULL;
        if (lockcount == 1)
        {
            Path::pfstate = NULL;
            Path::mutexlocktime = 0;
        }

        pathmutex->Unlock();
    }
}

/**
  \brief Initializes Path's state (no projects, not paused, service statistics cleared) and prints
         the library's version stamp.
  \return  0, kPathErrorAlreadyInited, or kPathErrorLocked if the lock failed.
*/
// 0x83752208
int PATHI_init()
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    // Returns with the lock still held, as the binary does.
    if (Path::inited)
        return kPathErrorAlreadyInited;

    Path::inited = 1;
    for (int project = 0; project < kPathMaxProjects; ++project)
        Path::pfstates[project] = NULL;
    Path::pfstate = NULL;
    Path::paused = 0;
    Path::tasktimespent = 0;
    Path::taskcalls = 0;
    Path::timertimespent = 0;
    Path::timercalls = 0;

    PATHI_printf("%s\n", pathlibauthor);
    PATHI_unlock();
    return 0;
}

/**
  \brief Tells whether Path is initialized.
  \return  Nonzero after PATHI_init (or the first PATH_addmapfile) until PATH_shutdown.
*/
// 0x8374E380
int PATH_inservice()
{
    return Path::inited;
}

/**
  \brief Shuts Path down: frees the projects, deletes the file system and sound implementations and
         the lock. Fails while tracks exist: the projects are destroyed with a handle that selects no
         track, so the game must destroy its tracks first.
  \return  1 once Path is shut down, 0 if tracks remain, kPathErrorLocked if the lock failed.
*/
// 0x8375ADF0
int PATH_shutdown()
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    if (Path::inited)
        PATH_destroy(kPathProjectBits);

    int numtracks = PATH_numtracks(kPathProjectBits);
    if (numtracks != 0)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("Couldn't shut down PATH.lib, %d tracks remain active\n", numtracks);
        PATHI_unlock();
    }
    else
    {
        Path::IPathToReal *realimp = Path::IPathToReal::realimp;
        Path::IPathToReal::realimp = NULL;
        delete realimp;

        Path::IPathToSnd *sndimp = Path::IPathToSnd::sndimp;
        Path::IPathToSnd::sndimp = NULL;
        delete sndimp;

        PATHI_unlock();
        delete pathmutex;
        pathmutex = NULL;
        Path::inited = 0;
    }

    return !Path::inited;
}

/**
  \brief Allocates memory with Path's allocator; aborts without one.
  \param size  Number of bytes.
  \return      The memory, or NULL after the abort message.
*/
// 0x8374E398
void *PATHI_memalloc(int size)
{
    if (Path::memalloc != NULL)
        return Path::memalloc(size);

#line 398
    PATHI_ABORT("PATHI_memalloc - Alloc failed, no allocator.");
    return NULL;
}

/**
  \brief Frees memory with Path's deallocator; aborts without one.
  \param pmem  The memory.
*/
// 0x8374E408
void PATHI_memfree(void *pmem)
{
    // The deallocator is tested again after the call, as the binary does.
    if (Path::memfree != NULL)
        Path::memfree(pmem);
    if (Path::memfree == NULL)
#line 406
        PATHI_ABORT("PATHI_memfree - Free failed, no allocator.");
}

/**
  \brief Changes the enabled trace messages.
  \param mode      kPathDebugChannelsClear, kPathDebugChannelsAdd or kPathDebugChannelsSet; other
                   values change nothing.
  \param channels  kPathDebug* bits.
*/
// 0x8374E478
void PATH_setdebugchannels(int mode, int channels)
{
    switch (mode)
    {
    case kPathDebugChannelsClear:
        Path::debugchannels &= ~channels;
        break;

    case kPathDebugChannelsAdd:
        Path::debugchannels |= channels;
        break;

    case kPathDebugChannelsSet:
        Path::debugchannels = channels;
        break;
    }
}

/**
  \brief Returns the enabled trace messages.
  \return  kPathDebug* bits.
*/
// 0x8374E4C0
int PATH_getdebugchannels()
{
    return Path::debugchannels;
}

/**
  \brief Adds a map file as a project, in the first free project slot (initializing Path if needed).
         A map whose project ID is in use can be added again as another instance of the same map
         (same generate ID); its idflags then have the next instance bit.
  \param pmap  The map file in memory (it stays in use).
  \return      The map's project ID, -1 if it could not be added (no free slot, another map with
               that ID, bad file ID or version, no memory), or kPathErrorLocked if the lock failed.
*/
// 0x83752348
int PATH_addmapfile(char *pmap)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    if (!Path::inited)
        PATHI_init();

    PATHFINDHEADER *header = (PATHFINDHEADER *)pmap;
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    // PC: the converter writes the map little-endian (docs/endianness_audit.md); a map still in the console's
    // byte order fails the file ID check below, so say why.
    if (header->id == (int)(((unsigned int)kPathMapFileID >> 24) | (((unsigned int)kPathMapFileID >> 8) & 0xFF00u) |
                            (((unsigned int)kPathMapFileID << 8) & 0xFF0000u) | ((unsigned int)kPathMapFileID << 24)))
        PATHI_printf("PATH_addmapfile - map is big-endian (Xbox data not converted): re-run the data converter.\n");
#endif
    int projectID = header->projectID;
    int freeslot = kPathMaxProjects;
    int result = -1;
    int instance = 0;

    for (int slot = 0; slot < kPathMaxProjects; ++slot)
    {
        if (Path::pfstates[slot] == NULL)
        {
            if (freeslot == kPathMaxProjects)
                freeslot = slot;
        }
        else if (Path::pfstates[slot]->pmap->projectID == projectID)
        {
            if (header->generateID != Path::pfstates[slot]->pmap->generateID)
            {
                if (Path::debugchannels & kPathDebugWarnings)
                    PATHI_printf("PATH_addmapfile - another project already using that ID.");
                goto abort;
            }

            ++instance;
        }
    }

    if (freeslot >= kPathMaxProjects)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_addmapfile - can't add any more projects.");
        goto abort;
    }

    if (header->id != kPathMapFileID)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_addmapfile - PATHFINDER MAP FILE ID IS INCORRECT.\n");
        goto abort;
    }

    if (header->majorRev != kPathVersionMajor || header->minorRev != kPathVersionMinor)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("LIBRARY IS VERSION %d.%d, GENERATED DATA IS VERSION %d.%d.\n", kPathVersionMajor, kPathVersionMinor, header->majorRev, header->minorRev);
        goto abort;
    }

    Path::pfstates[freeslot] = (PATHFINDERSTATE *)PATHI_memalloc(sizeof(PATHFINDERSTATE));
    if (Path::pfstates[freeslot] == NULL)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH.LIB COULD NOT ALLOCATE %d BYTES FOR MAPFILE HEADER.\n", sizeof(PATHFINDERSTATE));
        goto abort;
    }

    memset(Path::pfstates[freeslot], 0, sizeof(PATHFINDERSTATE));
    Path::pfstates[freeslot]->pmap = header;
    Path::pfstates[freeslot]->idflags = (kPathFirstInstanceBit << instance) | (kPathFirstProjectBit << projectID);
    PATHI_switchproject(freeslot, Path::pfstates[freeslot]->idflags);

    // The map's sections, at the byte offsets its header gives.
    Path::pfstate->pnodeoffsets = (short *)(pmap + Path::pfstate->pmap->nodeoffsets);
    Path::pfstate->pnodes = (PATHFINDNODE *)(pmap + Path::pfstate->pmap->nodedata);
    Path::pfstate->peventoffsets = (short *)(pmap + Path::pfstate->pmap->eventoffsets);
    Path::pfstate->pevents = (PATHEVENT *)(pmap + Path::pfstate->pmap->eventdata);
    Path::pfstate->pnamedvars = (PATHNAMEDVAR *)(pmap + Path::pfstate->pmap->namedvars);
    Path::pfstate->prouters = (int *)(pmap + Path::pfstate->pmap->noderouters);
    Path::pfstate->ptrackoffsets = (int *)(pmap + Path::pfstate->pmap->trackoffsets);
    Path::pfstate->ptrackinfos = (PATHTRACKINFO *)(pmap + Path::pfstate->pmap->trackinfos);
    Path::pfstate->psampleoffsets = (PATHFINDSAMPLE *)(pmap + Path::pfstate->pmap->sampleoffsets);

    for (int event = 0; event < kPathMaxQueuedEvents; ++event)
        Path::pfstate->eventqueue[event] = NULL;

    result = projectID;
    Path::pfstate->taskinterval = kPathDefaultTaskInterval;
    Path::pfstate->timerinterval = kPathDefaultTimerInterval;

abort:
    PATHI_unlock();
    return result;
}

/**
  \brief Sets the game's callbacks.
  \param progresscb  Song progress (Path::songprogress).
  \param eventcb     Called when an event is released (Path::eventrelease).
  \param actioncb    Called for map actions (Path::eventaction).
*/
// 0x8374E4D0
void PATH_callbacks(void (*progresscb)(int, int, int, int), void (*eventcb)(void *, PATHEVENTRESULT), void (*actioncb)(const int, const int, const int))
{
    Path::songprogress = progresscb;
    Path::eventrelease = eventcb;
    Path::eventaction = actioncb;
}

/**
  \brief Destroys tracks (their implementations and stream caches) and frees the projects left
         without tracks.
  \param trackhandle  Projects and tracks to destroy, as PATHI_switchproject matches them.
  \return             Number of tracks destroyed (0 before Path is initialized), or
                      kPathErrorLocked if the lock failed.
*/
// 0x83752690
int PATH_destroy(int trackhandle)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    // Returns with the lock still held, as the binary does.
    if (!Path::inited)
        return 0;

    int numdestroyed = 0;
    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        // The binary passes the project index truncated to 8 bits here.
        if (PATHI_switchproject((unsigned char)project, trackhandle))
        {
            for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
            {
                PATHTRACK *track = Path::pfstate->track[trackIndex];
                if (track != NULL && ((1U << trackIndex) & trackhandle) != 0)
                {
                    Path::pfstate->track[trackIndex] = NULL;
                    if (Path::debugchannels & kPathDebugTracks)
                        PATHI_logf("PF_dt  ( %.8s )  TRACK DESTROY.\n", track->trackname);

                    delete track->trackimp;
                    track->trackimp = NULL;
                    if (track->ownstreamcache)
                        PATHI_memfree(track->streamcache);
                    PATHI_memfree(track);
                    ++numdestroyed;
                }
            }

            if (PATH_numtracks(kPathFirstProjectBit << project) == 0)
            {
                PATHI_memfree(Path::pfstate);
                Path::pfstates[project] = NULL;
            }
        }
    }

    PATHI_sortprojects();
    PATHI_unlock();
    return numdestroyed;
}

/**
  \brief Sets a named value of the map of the given projects. Names compare in lower case (the
         first 16 characters).
  \param projects  Projects to search (project bits).
  \param name      Name of the value.
  \param value     The new value.
  \return          0 if the name was found, else kPathErrorInvalid.
*/
// 0x8374E4F0
int PATH_setnamedvalue(int projects, char *name, int value)
{
    char str[16];

#line 719
    PATHI_ASSERT(name);
    if (name == NULL)
        return kPathErrorInvalid;

    int result = kPathErrorInvalid;

    // Lower-case copy (bit 5 set). A name of 16 characters or more is not terminated: the binary
    // compares on past the copy then.
    for (int i = 0; i < (int)sizeof(str); ++i)
    {
        str[i] = name[i];
        if (str[i] == 0)
            break;
        str[i] |= 0x20;
    }

    int projectbits = projects & kPathProjectBits;
    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (Path::pfstates[project] == NULL || Path::pfstates[project]->pmap == NULL
            || (Path::pfstates[project]->idflags & projectbits) == 0)
            continue;

        for (int var = 0; var < Path::pfstates[project]->pmap->numnamedvars; ++var)
        {
            PATHNAMEDVAR *namedvar = &Path::pfstates[project]->pnamedvars[var];
            if (namedvar->name[0] != 0 && strcmp(str, namedvar->name) == 0)
            {
                result = 0;
                namedvar->value = value;
            }
        }
    }

    return result;
}

/**
  \brief Reads a named value of the map of the given projects. Names compare in lower case (the
         first 16 characters); the search in a map ends at an empty name.
  \param projects  Projects to search (project bits).
  \param name      Name of the value.
  \param value     Receives the value of the first match of each project searched.
  \return          0 if the name was found, else kPathErrorInvalid.
*/
// 0x8374E660
int PATH_getnamedvalue(int projects, char *name, int *value)
{
    char str[16];

#line 785
    PATHI_ASSERT(name);
    PATHI_ASSERT(value);
    if (name == NULL || value == NULL)
        return kPathErrorInvalid;

    int result = kPathErrorInvalid;

    // Lower-case copy as in PATH_setnamedvalue.
    for (int i = 0; i < (int)sizeof(str); ++i)
    {
        str[i] = name[i];
        if (str[i] == 0)
            break;
        str[i] |= 0x20;
    }

    int projectbits = projects & kPathProjectBits;
    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (Path::pfstates[project] == NULL || Path::pfstates[project]->pmap == NULL
            || (Path::pfstates[project]->idflags & projectbits) == 0)
            continue;

        for (int var = 0; var < Path::pfstates[project]->pmap->numnamedvars
                          && Path::pfstates[project]->pnamedvars[var].name[0] != 0; ++var)
        {
            if (strcmp(str, Path::pfstates[project]->pnamedvars[var].name) == 0)
            {
                result = 0;
                *value = Path::pfstates[project]->pnamedvars[var].value;
                break;
            }
        }
    }

    return result;
}

/**
  \brief Sets the effects bus new tracks send to.
  \param fxbus  The bus.
  \return       0, or kPathErrorLocked if the lock failed.
*/
// 0x837528A0
int PATH_defaultfxbus(int fxbus)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    Path::defaultfxbus = fxbus;
    PATHI_unlock();
    return 0;
}

/**
  \brief Returns the implementation of a track.
  \param trackhandle  The track.
  \return             Its IPathTrack, or NULL for an invalid handle.
*/
// 0x83752910
Path::IPathTrack *PATH_gettrackimp(int trackhandle)
{
    PATHTRACK *track = PATHI_gettrackptr(trackhandle);
    if (track == NULL)
        return NULL;
    return track->trackimp;
}

/**
  \brief Returns how many bytes of stream data a track plays in a given time, at its highest data
         rate (PATHI_bytesperms).
  \param trackhandle  The track: its lowest track bit in any project.
  \param ms           Time in milliseconds.
  \return             The number of bytes; 0 for no track (both such returns keep the lock, as the
                      binary does); kPathErrorLocked if the lock failed.
*/
// 0x83752950
int PATH_overheadbuffer(int trackhandle, int ms)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    if (!PATHI_switchvoice(trackhandle | kPathProjectBits))
        return 0;

    unsigned int trackID;
    for (trackID = 0; trackID < kPathMaxTracks; ++trackID)
    {
        if ((1 << trackID) & trackhandle)
            break;
    }

    // The binary lets trackID == numtracks through.
    if (trackID > Path::pfstate->pmap->numtracks)
        return 0;

    float bytesperms = (float)PATHI_bytesperms(trackID);
    if (bytesperms == 0.0f && (Path::debugchannels & kPathDebugWarnings))
        PATHI_printf("Could not calculate byte rate for track ID %d\n", trackID);

    PATHI_unlock();
    return (unsigned int)(ms * bytesperms + 0.5);
}

/**
  \brief Returns the highest data rate of a track of the current project: the largest stream data
         distance between two consecutive samples of the track over the first one's duration.
  \param trackID  Track of the map.
  \return         Bytes per millisecond, rounded; 0 for a bad track ID.
*/
// 0x8374E820
int PATHI_bytesperms(int trackID)
{
    PATHFINDSAMPLE *endsample = NULL;
    float maxrate = 0.0f;

    PATHTRACKINFO *trackinfo = PATHI_gettrackinfo(trackID);
#line 948
    PATHI_ASSERT(trackinfo);
    if (trackinfo == NULL)
        return 0;

    PATHFINDSAMPLE *sample = &Path::pfstate->psampleoffsets[trackinfo->startingsample];

    // The track's samples end where the next track's start; the last track's run to the end of the
    // map. Without the next track's info the binary goes on with no end.
    if (trackID + 1 < Path::pfstate->pmap->numtracks)
    {
        PATHTRACKINFO *nexttrackinfo = PATHI_gettrackinfo(trackID + 1);
#line 957
        PATHI_ASSERT(nexttrackinfo);
        if (nexttrackinfo != NULL)
            endsample = &Path::pfstate->psampleoffsets[nexttrackinfo->startingsample];
    }
    else
    {
        endsample = (PATHFINDSAMPLE *)((char *)Path::pfstate->pmap + Path::pfstate->pmap->mapfilelen);
    }

    for (; sample < endsample - 1; ++sample)
    {
        if (sample[1].offset > sample[0].offset)
        {
            unsigned int bytes = (sample[1].offset - sample[0].offset) << kPathSampleOffsetShift;
            float rate = (float)bytes / (float)sample[0].duration;
            if (maxrate < rate)
                maxrate = rate;
        }
    }

    return (int)(maxrate + 0.5);
}

/**
  \brief Gives a stream track the memory to cache its stream data in.
  \param trackhandle  The track.
  \param mem          The cache memory.
  \param bytes        Its size; 0 or less: the track's maximum stream memory (its track info's
                      maxaram).
  \return             0, kPathErrorNoTrack for an invalid handle, a bank track or a track without
                      implementation, or kPathErrorLocked if the lock failed.
*/
// 0x83752A88
int PATH_cachestreamdata(int trackhandle, char *mem, int bytes)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;
    PATHTRACK *track = PATHI_gettrackptr(trackhandle);
    if (track == NULL)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_cachestreamdata invalid trackhandle %x\n", trackhandle);
    }
    else if (track->ramtrack)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_cachestreamdata only for stream tracks\n");
    }
    else if (track->trackimp == NULL)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("No track implementation attached to trackhandle %x\n", trackhandle);
    }
    else
    {
        result = 0;
        if (bytes <= 0)
        {
            for (int project = 0; project < kPathMaxProjects; ++project)
            {
                if (PATHI_switchproject(project, trackhandle))
                {
                    bytes = PATHI_gettrackinfo(track->trackID)->maxaram;
                    break;
                }
            }
        }

        track->streamcache = mem;
        track->streamcachesize = bytes;
        if (track->trackimp != NULL)
            track->trackimp->StreamCache(mem, bytes);
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Returns the stream cache size a stream track needs: its track info's maxaram.
  \param trackhandle  The track.
  \return             The size, 0 for an invalid handle, a bank track or a track without
                      implementation, or kPathErrorLocked if the lock failed.
*/
// 0x83752C40
int PATH_getmincachesize(int trackhandle)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int cachesize = 0;
    PATHTRACK *track = PATHI_gettrackptr(trackhandle);
    if (track == NULL)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_getmincachesize invalid trackhandle %x\n", trackhandle);
    }
    else if (track->ramtrack)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_getmincachesize only for stream tracks\n");
    }
    else if (track->trackimp == NULL)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_createtrackimp not called for trackhandle %x\n", trackhandle);
    }
    else if (PATHI_switchvoice(trackhandle))
    {
        cachesize = PATHI_gettrackinfo(track->trackID)->maxaram;
    }

    PATHI_unlock();
    return cachesize;
}

/**
  \brief Sets how often Path's service task and timer run for the given projects.
  \param projects       Projects to change (project bits).
  \param taskinterval   Task interval in milliseconds.
  \param timerinterval  Timer interval in milliseconds.
*/
// 0x83752DA0
void PATH_serviceinterval(int projects, int taskinterval, int timerinterval)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return;

    int projectbits = projects & kPathProjectBits;
    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (Path::pfstates[project] != NULL && Path::pfstates[project]->pmap != NULL
            && (Path::pfstates[project]->idflags & projectbits) != 0)
        {
            Path::pfstates[project]->taskinterval = taskinterval;
            Path::pfstates[project]->timerinterval = timerinterval;
        }
    }

    PATHI_unlock();
}

/**
  \brief Returns the library's author and version stamp.
  \return  pathlibauthor.
*/
// 0x8374EB58
char *PATH_version()
{
    return pathlibauthor;
}
