// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Tracks: creating stream and bank tracks and their implementations, finding tracks by handle, the
/// master track, voices of a map loaded more than once, status updates, .mus file verification, and
/// the IPathTrack base class defaults.

#include "pathi.h"

#include <stdio.h>
#include <string.h>

namespace Path {

float mastergain = 1.0f;
int autoverify = 1;

} // namespace Path

/// PATHI_inittrack's result when Path's allocator has no memory for the track (name reconstructed).
enum
{
    kPathErrorNoMemory = -108
};

/// Track names (PATHTRACK::trackname): the instance digit, then the .mus file name, lower case letters
/// and digits only (others become spaces) and at most this many characters with the digit.
enum
{
    kPathTrackNameLength = 11
};

/**
  \brief Creates a stream track (the track state; PATH_createstreamimp creates its implementation).
  \param trackhandle  Handle of the track (instance, project and track bits).
  \param musfilename  The track's .mus file.
  \param latency      How much audio (milliseconds) the track keeps queued.
  \return             The track index, a PATHI_createtrack error, or kPathErrorLocked if the lock failed.
*/
// 0x8375C6C8
int PATH_createstreamtrack(int trackhandle, char *musfilename, int latency)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = PATHI_createtrack(trackhandle, musfilename);
    if (result >= 0)
    {
        PATHTRACK *track = PATHI_gettrackptr(trackhandle);
        if (track == NULL)
        {
#line 46
            PATHI_ASSERT(track);
        }
        else
        {
            track->latency = latency;
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Creates the implementation of a stream track through the sound interface (after verifying
         its .mus file when auto-verify is on) and hands it the track's name, file, map info, gain,
         volume and stream cache.
  \param trackhandle  Handle of the track.
  \param maxrequests  Number of requests the implementation can queue.
  \param buffertime   Buffer length.
  \return             The implementation, NULL if it could not be created or the lock failed.
*/
// 0x83753D10
Path::IPathTrack *PATH_createstreamimp(int trackhandle, int maxrequests, float buffertime)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return NULL;

    Path::IPathTrack *trackimp = NULL;

    if (PATHI_switchvoice(trackhandle))
    {
        PATHTRACK *track = PATHI_gettrackptr(trackhandle);
        if (track != NULL)
        {
            int bytesperms = PATHI_bytesperms(track->trackID);
            int result;
            if (!Path::autoverify || (result = PATHI_verifymusfile(track, -1, track->musicfilename)) >= 0)
                result = Path::IPathToSnd::sndimp->CreateStreamTrack(&trackimp, maxrequests, buffertime, bytesperms);

            if (trackimp != NULL && result >= 0)
            {
                track->trackimp = trackimp;
                trackimp->SetName(track->trackname);
                trackimp->SetFilePath(track->musicfilename);
                trackimp->SetTrackInfo(PATHI_gettrackinfo(track->trackID));
                trackimp->SetGain(track->gain);
                trackimp->SetVolume(track->volume);
                if (track->streamcache != NULL)
                    trackimp->StreamCache(track->streamcache, track->streamcachesize);
            }
        }
    }

    PATHI_unlock();
    return trackimp;
}

/**
  \brief Attaches an existing stream implementation (one detached from another track) to a track.
  \param trackhandle  Handle of the track.
  \param trackimp     The implementation (NULL only clears the track's).
  \return             0 if attached, kPathErrorInvalid for a bad handle, a NULL implementation or a
                      track without map info, kPathErrorLocked if the lock failed.
*/
// 0x83753EE8
int PATH_attachstreamimp(int trackhandle, Path::IPathTrack *trackimp)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorInvalid;

    if (PATHI_switchvoice(trackhandle))
    {
        PATHTRACK *track = PATHI_gettrackptr(trackhandle);
        if (track == NULL)
        {
#line 160
            PATHI_ASSERT(track);
        }
        else
        {
            track->trackimp = trackimp;
            if (trackimp != NULL)
            {
                PATHTRACKINFO *trackinfo = PATHI_gettrackinfo(track->trackID);
                if (trackinfo == NULL)
                {
#line 168
                    PATHI_ASSERT(trackinfo);
                }
                else
                {
                    trackimp->SetName(track->trackname);
                    trackimp->SetFilePath(track->musicfilename);
                    trackimp->SetTrackInfo(trackinfo);
                    trackimp->SetGain(track->gain);
                    trackimp->SetVolume(track->volume);
                    if (track->streamcache != NULL)
                        trackimp->StreamCache(track->streamcache, track->streamcachesize);
                    result = 0;
                }
            }
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Detaches a stream track's implementation so that another track can take it over: the track
         keeps (and then owns) the implementation's stream cache.
  \param trackhandle  Handle of the track.
  \return             The implementation, NULL if the track does not exist or the lock failed.
*/
// 0x837540E0
Path::IPathTrack *PATH_detachstreamimp(int trackhandle)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return NULL;

    PATHTRACK *track = PATHI_gettrackptr(trackhandle);
#line 211
    PATHI_ASSERT(track);

    Path::IPathTrack *trackimp = NULL;
#if defined(SK8_PC)
    if (track != NULL && track->trackimp == NULL)
    {
        // PC: the track has no stream implementation (yet); the console dereferenced it (crash seen once in a
        // loading screen: MusicAcquireStreamTask -> SwitchStreamTrack). The caller retries.
        PATHI_unlock();
        return NULL;
    }
#endif
    if (track != NULL)
    {
        trackimp = track->trackimp;
        track->ownstreamcache = 1;
        track->trackimp = NULL;
        trackimp->GetStreamCache(track->streamcache, track->streamcachesize, track->ownstreamcache);
        trackimp->StreamCache(NULL, -1);
        trackimp->UpdateStatus();
    }

    PATHI_unlock();
    return trackimp;
}

/**
  \brief Creates a bank (RAM) track (the track state; PATH_createbankimp creates its implementation).
  \param trackhandle  Handle of the track.
  \param musfilename  The track's .mus file.
  \param maxsubbanks  Number of sub banks the track can hold at once.
  \return             The track index, a PATHI_createtrack error, or kPathErrorLocked if the lock failed.
*/
// 0x8375C790
int PATH_createbanktrack(int trackhandle, char *musfilename, int maxsubbanks)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = PATHI_createtrack(trackhandle, musfilename);
    if (result >= 0)
    {
        PATHTRACK *track = PATHI_gettrackptr(trackhandle);
        track->maxsubbanks = maxsubbanks;
        track->ramtrack = 1;
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Creates the implementation of a bank track through the sound interface and hands it the
         track's name, file, map info, gain and volume; a bank track's latency is the timer interval.
  \param trackhandle  Handle of the track.
  \return             The implementation, NULL if it could not be created or the lock failed.
*/
// 0x837541F0
Path::IPathTrack *PATH_createbankimp(int trackhandle)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return NULL;

    Path::IPathTrack *trackimp = NULL;

    if (PATHI_switchvoice(trackhandle))
    {
        PATHTRACK *track = PATHI_gettrackptr(trackhandle);
        if (track != NULL)
        {
            Path::IPathToSnd::sndimp->CreateBankTrack(&trackimp, track->maxsubbanks);
            if (trackimp != NULL)
            {
                track->latency = Path::pfstate->timerinterval;
                track->trackimp = trackimp;
                trackimp->SetName(track->trackname);
                trackimp->SetFilePath(track->musicfilename);
                trackimp->SetTrackInfo(PATHI_gettrackinfo(track->trackID));
                trackimp->SetGain(track->gain);
                trackimp->SetVolume(track->volume);
            }
        }
    }

    PATHI_unlock();
    return trackimp;
}

/**
  \brief Creates a track in the project its handle selects.
  \param trackhandle  Handle of the track.
  \param musfilename  The track's .mus file.
  \return             0 if created, a PATHI_inittrack error, kPathErrorInvalid if no project has the
                      handle's voice.
*/
// 0x8375B450
int PATHI_createtrack(int trackhandle, char *musfilename)
{
    if (!PATHI_switchvoice(trackhandle))
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_createtrack - invalid trackhandle (no mapfile added for voice).\n");
        return kPathErrorInvalid;
    }

    int result = PATHI_inittrack(trackhandle, musfilename);
    if (result < 0)
        return result;

    PATHTRACK *track = PATHI_gettrackptr(trackhandle);
    Path::pfstate->track[track->trackID] = track;
    if (Path::debugchannels & kPathDebugTracks)
        PATHI_logf("PF_ct  ( %.8s )  TRACK ID %d: created\n", &track->trackname[1], track->trackID);
    return 0;
}

/**
  \brief Allocates and initializes a track of the current project: defaults for levels, node, fades,
         effects bus, file state and stream cache, main voice for the first instance, its .mus file and
         its name (instance digit and file name).
  \param trackhandle  Handle of the track (must have track, project and instance bits).
  \param musfilename  The track's .mus file.
  \return             The track index, kPathErrorInvalid for a bad handle, kPathErrorFull if the track
                      exists, kPathErrorNoMemory if the allocation failed.
*/
// 0x83754368
int PATHI_inittrack(int trackhandle, char *musfilename)
{
    int trackIndex = 0;

    if ((trackhandle & 0x00FFFFFF) == 0)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_createtrack - invalid trackhandle (no track ID).\n");
        return kPathErrorInvalid;
    }
    if ((trackhandle & kPathProjectBits) == 0)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_createtrack - invalid trackhandle (no project ID).\n");
        return kPathErrorInvalid;
    }
    if (((unsigned int)trackhandle & kPathInstanceBits) == 0)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATH_createtrack - invalid trackhandle (no voice ID).\n");
        return kPathErrorInvalid;
    }

    // The first track bit of the handle.
    for (; trackIndex < kPathMaxTracks; ++trackIndex)
    {
        if ((1 << trackIndex) & trackhandle)
            break;
    }

    int projectflags = trackhandle & (kPathInstanceBits | kPathProjectBits);
    if (Path::pfstate->track[trackIndex] != NULL)
        return kPathErrorFull;

    PATHTRACK *track = (PATHTRACK *)PATHI_memalloc(sizeof(PATHTRACK));
    if (track == NULL)
    {
#line 401
        PATHI_ASSERT(track);
        return kPathErrorNoMemory;
    }

    memset(track, 0, sizeof(PATHTRACK));
    track->trackID = trackIndex;
    track->nobranch = 0;
    track->volume = 127;
    track->gain = Path::mastergain;
    track->node = -1;
    track->nodebeat = -1;
    for (int fadeindex = 0; fadeindex < kPathMaxFades; ++fadeindex)
        track->fades[fadeindex].Reset();
    track->status = PATHTRACK_STOPPED;
    track->newestrequesthandle = -1;
    track->repeatnode = -1;
    track->streamcache = NULL;
    track->streamcachesize = 0;
    track->ownstreamcache = 0;
    track->sfxbus = Path::defaultfxbus;
    track->loadingsubbank = -1;
    track->mainvoice = (projectflags & kPathInstanceBits) == kPathFirstInstanceBit;
    track->fileop = kPathNoFileOp;
    strcpy(track->musicfilename, musfilename);

    // The file name without its directory.
    char *name;
    for (name = musfilename + strlen(musfilename) - 1; name >= musfilename; --name)
    {
        if (*name == '\\' || *name == '/' || *name == ':')
            break;
    }

    int instance;
    for (instance = 0; instance < 4; ++instance)
    {
        if ((1 << (instance + 28)) & projectflags)
            break;
    }

    sprintf(track->trackname, "%x%s", instance + 1, name + 1);

    // Keep letters and digits up to the first other character (or the end), then pad with spaces up to
    // the name length.
    char c = 'a';
    for (char *p = &track->trackname[1]; p < track->trackname + sizeof(track->trackname); ++p)
    {
        if (c != 0 && *p != 0)
            c = *p | 0x20;
        else
            c = 0;

        if ((c < 'a' || c > 'z') && (c < '0' || c > '9'))
        {
            c = 0;
            if (p >= &track->trackname[kPathTrackNameLength + 1])
            {
                *p = 0;
                break;
            }
            *p = ' ';
        }
    }
    track->trackname[kPathTrackNameLength] = 0;

    Path::pfstate->track[trackIndex] = track;
    return trackIndex;
}

/**
  \brief Finds a track by handle: the first project whose ID flags share the handle's instance and
         project bits, then its track of the handle's first track bit.
  \param trackhandle  Handle of the track.
  \return             The track (NULL if that project has no such track), NULL if no project matches.
*/
// 0x8374F1E0
PATHTRACK *PATHI_gettrackptr(unsigned int trackhandle)
{
    unsigned int instancebits = trackhandle & kPathInstanceBits;
    unsigned int projectbits = trackhandle & kPathProjectBits;
    unsigned int trackbits = trackhandle & 0x00FFFFFF;

    for (int p = 0; p < kPathMaxProjects; ++p)
    {
        PATHFINDERSTATE *state = Path::pfstates[p];
        if (state == NULL || (state->idflags & instancebits) == 0 || (state->idflags & projectbits) == 0)
            continue;

        for (unsigned int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            if ((1 << trackIndex) & trackbits)
                return Path::pfstates[p]->track[trackIndex];
        }
    }

    return NULL;
}

/**
  \brief Picks the current project's master track: the playing, unpaused track with the longest
         latency; the beat synchronization of the other tracks follows it.
*/
// 0x8374F278
void PATHI_getmastertrack()
{
    Path::pfstate->masterlatency = 0;
    Path::pfstate->mastertrack = -1;
    Path::pfstate->mastersection = 0;

    for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
    {
        PATHTRACK *track = Path::pfstate->track[trackIndex];
        if (track == NULL || track->paused)
            continue;

        char playing = track->node >= 0 && track->entryinfo != NULL;
        if (playing && Path::pfstate->masterlatency < track->latency)
        {
            Path::pfstate->masterlatency = track->latency;
            Path::pfstate->mastertrack = trackIndex;
            Path::pfstate->mastersection = track->entryinfo->sectionID;
        }
    }
}

/**
  \brief Counts the tracks of the projects selected.
  \param projects  Project bits.
  \return          The number of tracks.
*/
// 0x8374F4D8
int PATH_numtracks(unsigned int projects)
{
    int numtracks = 0;

    for (int p = 0; p < kPathMaxProjects; ++p)
    {
        if (((kPathFirstProjectBit << p) & projects) == 0 || Path::pfstates[p] == NULL)
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            if (Path::pfstates[p]->track[trackIndex] != NULL)
                ++numtracks;
        }
    }

    return numtracks;
}

/**
  \brief Counts the loaded projects.
  \return  The number of projects with a map.
*/
// 0x8374F5A0
int PATH_numprojects()
{
    int numprojects = 0;

    for (int p = 0; p < kPathMaxProjects; ++p)
    {
        if (Path::pfstates[p] != NULL && Path::pfstates[p]->pmap != NULL)
            ++numprojects;
    }

    return numprojects;
}

/**
  \brief Finds which of the first two instances of a track is playing, the second first.
  \param projectID  Project index.
  \param trackID    Track index.
  \return           The handle of the playing instance, 0 if neither plays.
*/
// 0x8375B520
int PATHI_playingtrackhandle(int projectID, int trackID)
{
    PATHSTATUS status;

    for (int instance = 1; instance >= 0; --instance)
    {
        int trackhandle = ((kPathFirstInstanceBit << instance) | (kPathFirstProjectBit << projectID)) + (1 << trackID);
        PATH_status(trackhandle, &status);
        if (status.playingnode >= 0)
            return trackhandle;
    }

    return 0;
}

/**
  \brief Makes a track the main voice of its track index (or not), and the same track index of the
         other loaded projects the opposite: when the track gives up the main voice, the first other
         one takes it.
  \param track      The track.
  \param mainvoice  Positive to make the track the main voice; 0 to give it up; negative to give it up
                    to the first other instance while the track also keeps the flag (as the original).
*/
// 0x8374F620
void PATHI_mainvoice(PATHTRACK *track, int mainvoice)
{
    int trackID = track->trackID;
    int mainassigned = mainvoice > 0;
    track->mainvoice = mainvoice != 0;

    for (int p = 0; p < kPathMaxProjects; ++p)
    {
        if (Path::pfstates[p] == NULL)
            continue;

        PATHTRACK *other = Path::pfstates[p]->track[trackID];
        if (other != NULL && other != track)
        {
            other->mainvoice = !mainassigned;
            mainassigned = 1;
        }
    }

    // No other instance took the main voice: the track keeps it.
    if (!mainassigned)
        track->mainvoice = 1;
}

/**
  \brief Updates the status of every track implementation of every loaded project, around a service
         pass.
  \param clear  Nonzero: IPathTrack::UpdateStatus (after the pass); 0: IPathTrack::CheckStatus (before
                it).
*/
// 0x8374F770
void PATHI_statusall(int clear)
{
    for (int p = 0; p < kPathMaxProjects; ++p)
    {
        if (Path::pfstates[p] == NULL || !PATHI_switchproject(p, kPathInstanceBits | kPathProjectBits))
            continue;

        for (int trackIndex = 0; trackIndex < kPathMaxTracks; ++trackIndex)
        {
            PATHTRACK *track = Path::pfstate->track[trackIndex];
            if (track == NULL || track->trackimp == NULL)
                continue;

            if (clear)
                track->trackimp->UpdateStatus();
            else
                track->trackimp->CheckStatus();
        }
    }
}

/**
  \brief Sets whether sub bank and stream .mus files are verified against the map before they load.
  \param setauto  Nonzero to verify.
*/
// 0x8374F850
void PATH_setautoverify(int setauto)
{
    Path::autoverify = setauto;
}

/**
  \brief Verifies a track's .mus file (or one of its sub banks') against the map's checksum.
  \param trackhandle  Handle of the track.
  \param subbanknum   Sub bank, -1 for the track's own file.
  \param musfilepath  The file.
  \return             PATHI_verifymusfile's result, kPathErrorNoFile for a bad handle, kPathErrorLocked
                      if the lock failed.
*/
// 0x83754710
int PATH_verifymusfile(int trackhandle, int subbanknum, char *musfilepath)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoFile;

    if (PATHI_switchvoice(trackhandle))
    {
        PATHTRACK *track = PATHI_gettrackptr(trackhandle);
        if (track == NULL)
        {
#line 749
            PATHI_ASSERT(track);
        }
        else
        {
            result = PATHI_verifymusfile(track, subbanknum, musfilepath);
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Loads a .mus file's header and compares its checksum with the map's for the track (or the sub
         bank); a mismatch is fatal.
  \param track        The track (of the current project).
  \param subbanknum   Sub bank, -1 for the track's own file.
  \param musfilepath  The file.
  \return             0 if the checksums match, else kPathErrorNoFile (also when the file cannot be
                      loaded).
*/
// 0x8374F860
int PATHI_verifymusfile(PATHTRACK *track, int subbanknum, char *musfilepath)
{
    int result = kPathErrorNoFile;

    if (Path::IPathToReal::realimp != NULL)
    {
        char *pmem = Path::IPathToReal::realimp->LoadFileSync(musfilepath, sizeof(PATHMUSHEADER));
        if (pmem != NULL)
        {
            unsigned int filechecksum = ((PATHMUSHEADER *)pmem)->checksum;

            // The track's map info is not checked for NULL (as in the original); the sub bank infos
            // follow it.
            PATHTRACKINFO *trackinfo = PATHI_gettrackinfo(track->trackID);
            unsigned int mapchecksum;
            if (subbanknum >= 0)
                mapchecksum = ((PATHSUBBANKINFO *)(trackinfo + 1))[subbanknum].muschecksum;
            else
                mapchecksum = trackinfo->muschecksum;

            if (mapchecksum == filechecksum)
            {
                result = 0;
                PATHI_memfree(pmem);
            }
            else
            {
                // The message names the map's checksum as the file's and the file's as the map's
                // (as the original).
#line 785
                PATHI_ABORT("PATHI_verifymusfile - file %s (checksum 0x%X does not match .mpf data (checksum 0x%X).\n",
                            musfilepath, mapchecksum, filechecksum);
                PATHI_memfree(pmem);
            }
        }
    }

    return result;
}

/**
  \brief Makes a track the main voice of its track index, or gives it up (see PATHI_mainvoice).
  \param trackhandle  Handle of the track.
  \param mainvoice    Positive for main voice, 0 to give it up.
  \return             0 if set, kPathErrorNoFile (the code the binary returns) for a bad handle,
                      kPathErrorLocked if the lock failed.
*/
// 0x837547E0
int PATH_mainvoice(int trackhandle, int mainvoice)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoFile;
    PATHTRACK *track = PATHI_gettrackptr(trackhandle);
    if (track != NULL)
    {
        PATHI_mainvoice(track, mainvoice);
        result = 0;
    }

    PATHI_unlock();
    return result;
}

namespace Path {

/**
  \brief Sets the base defaults of a track implementation: full dry level and volume, one request, no
         track info, play options or sub banks, status updates on (the gain is left unset, as in the
         original).
*/
// 0x8374F968
IPathTrack::IPathTrack()
{
    // Assigned in the body: the binary stores them in this order, not in declaration order.
    mDryLevel = 127;
    mHandle = 0;
    mStatusCode = 0;
    mFXSendLevel = 0;
    mVolume = 127;
    mMaxRequests = 1;
    mActiveRequests = 0;
    mTrackInfo = NULL;
    mPlayOpts = NULL;
    mSubBanks = NULL;
    mMaxSubBanks = 0;
    mUpdateStatus = 1;
    mStatus.timeremaining = -1;
}

// 0x8374FA00
IPathTrack::~IPathTrack()
{
}

/**
  \brief Gives the number of sub banks the track's map info lists.
  \return  The number of sub banks, 0 without track info.
*/
// 0x8374FA10
int IPathTrack::GetNumSubBanks()
{
    PATHTRACKINFO *trackInfo = mTrackInfo;
    if (trackInfo != NULL)
        return trackInfo->numsubbanks;
    else
        return 0;
}

// 0x8374FA30
int IPathTrack::GetMaxSubBanks()
{
    return mMaxSubBanks;
}

// The sub bank functions below are for bank tracks; the base class (stream tracks) has none.

// 0x8374FA38
PATHSUBBANKSTATUS *IPathTrack::GetSubBankPtr(int subbanknum)
{
    return NULL;
}

// 0x8374FA40
PATHSUBBANKSTATUS *IPathTrack::GetAvailSubBankPtr()
{
    return NULL;
}

// 0x8374FA48
int IPathTrack::AddSubBank(int subbanknum, void *pbank)
{
    return kPathErrorInvalid;
}

// 0x8374FA50
int IPathTrack::AddSubBankDone(int subbanknum)
{
    return kPathErrorInvalid;
}

// 0x8374FA58
int IPathTrack::DetachSubBankHeader(int subbanknum, int status)
{
    return kPathErrorInvalid;
}

// 0x8374FA60
int IPathTrack::RemoveSubBank(int subbanknum)
{
    return kPathErrorInvalid;
}

} // namespace Path
