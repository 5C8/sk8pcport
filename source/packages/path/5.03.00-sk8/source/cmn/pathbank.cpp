// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sub banks of bank tracks: loading a sub bank's .mus file (purging another one first when the track's
/// memory limit or slots are used up), finishing the load, unloading, and the sub bank status.

#include "pathi.h"
#include "path/ipathtoreal.h"

#include <stdio.h>
#include <string.h>

/// How a track makes room for a sub bank (PATHTRACKINFO::purgemode; names reconstructed): not at all,
/// by unloading the sub bank that played longest ago, or the one of lowest priority.
enum
{
    kPathPurgeNone = 0,
    kPathPurgeNeglected = 1,
    kPathPurgeLowestPriority = 2
};

// The map's sub bank infos (PATHSUBBANKINFO) follow each PATHTRACKINFO, one per sub bank.

/**
  \brief Starts loading a sub bank of a bank track.
  \param trackhandle  The track.
  \param subbanknum   The sub bank.
  \return             0 if the load started, a PATHI_loadbank error, kPathErrorNoTrack for a bad handle,
                      or kPathErrorLocked if the lock failed.
*/
// 0x8375D3D0
int PATH_loadbank(int trackhandle, int subbanknum)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    if (PATHI_switchvoice(trackhandle))
    {
        PATHTRACK *track = PATHI_gettrackptr(trackhandle);
        if (track == NULL)
        {
            if (Path::debugchannels & kPathDebugWarnings)
                PATHI_printf("PATH_loadbank bad trackhandle %x\n", trackhandle);
            result = kPathErrorNoTrack;
        }
        else
        {
            result = PATHI_loadbank(track, subbanknum);
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Loads a sub bank of a bank track with the real-time interface in synchronous file mode.
  \param trackhandle  The track.
  \param subbanknum   The sub bank.
  \return             PATH_loadbank's result, or kPathErrorInvalid without a real-time interface.
*/
// 0x8375D488
int PATH_loadbanksync(int trackhandle, int subbanknum)
{
    int result = kPathErrorInvalid;

    if (Path::IPathToReal::realimp != NULL)
    {
        Path::SynchMode synchmode = Path::IPathToReal::realimp->GetSynchMode();
        Path::IPathToReal::realimp->SetSynchMode(Path::FILELOAD_SYNC);
        result = PATH_loadbank(trackhandle, subbanknum);
        Path::IPathToReal::realimp->SetSynchMode(synchmode);
    }

    return result;
}

/**
  \brief Starts loading a sub bank of a track, first making room by the track's purge mode when the
         sub bank would exceed the track's memory limit or no slot is free.
  \param track       The track.
  \param subbanknum  The sub bank.
  \return            0 if the load started; kPathErrorNoImplementation, kPathErrorInvalid (no such sub
                     bank), kPathErrorAlreadyAttached (already loaded), kPathErrorFull (the sub bank
                     itself is the one to purge) or a PATHI_loadbankdata error.
*/
// 0x8375C268
int PATHI_loadbank(PATHTRACK *track, int subbanknum)
{
    if (track->trackimp == NULL)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("( %.8s )  PATH_createbankimp not called yet\n", track->trackname);
        return kPathErrorNoImplementation;
    }

    if (subbanknum >= track->trackimp->GetNumSubBanks())
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("( %.8s )  PATH_loadbank no subbank %d\n", track->trackname, subbanknum);
        return kPathErrorInvalid;
    }

    PATHSUBBANKSTATUS *subbank = track->trackimp->GetSubBankPtr(subbanknum);
    if (subbank != NULL)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("( %.8s )  PATH_loadbank already loaded subbank %d\n", track->trackname, subbanknum);
        return kPathErrorAlreadyAttached;
    }

    PATHTRACKINFO *trackinfo = PATHI_gettrackinfo(track->trackID);
    PATHSUBBANKINFO *subbankinfo = (PATHSUBBANKINFO *)(trackinfo + 1) + subbanknum;
    unsigned int aramuse = subbankinfo->aramsize + track->subbankaramuse;
    unsigned int mramuse = subbankinfo->mramsize + track->subbankmramuse;
    bool purge = trackinfo != NULL && trackinfo->purgemode != kPathPurgeNone;

    // The binary tests the main memory use against maxaram too (not maxmram).
    bool needroom = (trackinfo->maxaram != 0 && aramuse > trackinfo->maxaram)
                    || (trackinfo->maxaram != 0 && mramuse > trackinfo->maxaram)
                    || track->trackimp->GetAvailSubBankPtr() == NULL;

    if (purge && needroom)
    {
        if (trackinfo->purgemode == kPathPurgeLowestPriority)
        {
            // The loaded sub bank of lowest priority; of equal priorities the one played longest ago.
            int lowest = -1;
            int lowestplaytime = 0x7FFFFFFF;
            unsigned int lowestpriority = 0x7FFFFFFF;

            for (int index = 0; index < track->trackimp->GetNumSubBanks(); ++index)
            {
                subbank = track->trackimp->GetSubBankPtr(index);
                if (subbank != NULL && subbank->info.priority <= lowestpriority
                    && (subbank->info.priority < lowestpriority || subbank->lastplaytime < lowestplaytime))
                {
                    lowestplaytime = subbank->lastplaytime;
                    lowestpriority = subbank->info.priority;
                    lowest = index;
                }
            }

            if (lowest == subbanknum)
            {
                // The binary logs the last sub bank pointer the search read as the sub bank number.
                if (Path::debugchannels & kPathDebugWarnings)
                    PATHI_logf("track %s: loading subbank %d failed because memory threshold exceeded, it was lowest priority",
                               track->trackname, subbank);
                return kPathErrorFull;
            }

            if (lowest >= 0)
                PATHI_unloadbank(track, lowest);
        }
        else if (trackinfo->purgemode == kPathPurgeNeglected)
        {
            PATHI_unloadmostneglectedsubbank(track);
        }
    }

    // The info sizes are in kilobytes.
    int result = PATHI_loadbankdata(track, subbanknum, (subbankinfo->aramsize + subbankinfo->mramsize) << 10);
    if (result == 0)
    {
        track->subbankaramuse += subbankinfo->aramsize;
        track->subbankmramuse += subbankinfo->mramsize;
        if (Path::debugchannels & kPathDebugFiles)
            PATHI_logf("track %s: aram=%d mram=%d\n", track->trackname, track->subbankaramuse, track->subbankmramuse);

        subbank = track->trackimp->GetSubBankPtr(subbanknum);
#line 172
        PATHI_ASSERT(subbank);
        if (subbank != NULL)
            subbank->info = *subbankinfo;
    }

    return result;
}

/**
  \brief Unloads a sub bank of a bank track.
  \param trackhandle  The track.
  \param subbank      The sub bank.
  \return             PATHI_unloadbank's result, kPathErrorNoTrack for a bad handle, or kPathErrorLocked
                      if the lock failed.
*/
// 0x8375C658
int PATH_unloadbank(int trackhandle, int subbank)
{
    int result = kPathErrorNoTrack;

    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    PATHTRACK *track = PATHI_gettrackptr(trackhandle);
    if (track != NULL)
        result = PATHI_unloadbank(track, subbank);

    PATHI_unlock();
    return result;
}

/**
  \brief Tells whether a sub bank of a bank track is loaded.
  \param trackhandle  The track.
  \param subbanknum   The sub bank.
  \return             0 if it is loaded, kPathErrorNotReady while it loads, kPathErrorNotAttached if it is
                      not loaded, kPathErrorFull for a bad sub bank number, kPathErrorNoTrack for a bad
                      handle or a track without implementation, kPathErrorLocked if the lock failed.
*/
// 0x83759BF8
int PATH_subbankstatus(int trackhandle, int subbanknum)
{
    int result = kPathErrorNoTrack;

    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    if (PATHI_switchvoice(trackhandle))
    {
        PATHTRACK *track = PATHI_gettrackptr(trackhandle);
        if (track != NULL && track->trackimp != NULL)
        {
            if (subbanknum < 0 || subbanknum >= track->trackimp->GetNumSubBanks())
            {
                result = kPathErrorFull;
            }
            else
            {
                PATHSUBBANKSTATUS *subbank = track->trackimp->GetSubBankPtr(subbanknum);
                if (subbank == NULL)
                    result = kPathErrorNotAttached;
                else
                    result = subbank->ready ? 0 : kPathErrorNotReady;
            }
        }
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Finishes loading a sub bank: once its file has loaded hands it to the track implementation,
         then, once the implementation has taken it, detaches the header and marks the sub bank ready.
  \param track       The track.
  \param subbanknum  The sub bank.
  \return            0 when the sub bank is ready, kPathErrorNotReady while it still loads,
                     kPathErrorNoImplementation, or kPathErrorInvalid (bad or unloaded sub bank).
*/
// 0x83751698
int PATHI_subbankready(PATHTRACK *track, int subbanknum)
{
    if (track->trackimp == NULL)
        return kPathErrorNoImplementation;
    if (subbanknum < 0 || subbanknum >= track->trackimp->GetNumSubBanks())
        return kPathErrorInvalid;

    PATHSUBBANKSTATUS *subbank = track->trackimp->GetSubBankPtr(subbanknum);
    if (subbank == NULL || subbank->filedata == NULL)
        return kPathErrorInvalid;

    if (track->loadingfile)
    {
        if (!Path::IPathToReal::realimp->LoadFileDone(track->fileop, subbank->filedata))
            return kPathErrorNotReady;

        track->fileop = kPathNoFileOp;
        track->freeable = track->trackimp->AddSubBank(subbanknum, subbank->filedata);
        track->loadingfile = 0;
    }

    if (track->loadingsubbank >= 0)
    {
        if (!track->trackimp->AddSubBankDone(subbanknum))
            return kPathErrorNotReady;

        track->trackimp->DetachSubBankHeader(subbanknum, track->freeable);
        track->freeable = 0;
        track->loadingsubbank = -1;
        if (Path::debugchannels & kPathDebugFiles)
            PATHI_printf("PATHI_subbankready subbank %d now loaded\n", subbanknum);
    }

    subbank->subbanknum = subbanknum;
    subbank->ready = 1;
    return 0;
}

/**
  \brief Takes a free sub bank slot and starts loading the sub bank's .mus file (the track's music file
         name with the sub bank number before the extension).
  \param track        The track.
  \param subbanknum   The sub bank.
  \param subbanksize  Bytes to load.
  \return             0 if the load started; kPathErrorNoImplementation, kPathErrorInvalid (bad sub bank),
                      kPathErrorNotReady (another sub bank is loading), kPathErrorAlreadyAttached,
                      kPathErrorFull (no free slot), kPathErrorNoFile, or kPathErrorLoadFailed.
*/
// 0x83751828
int PATHI_loadbankdata(PATHTRACK *track, int subbanknum, int subbanksize)
{
    if (track->trackimp == NULL)
        return kPathErrorNoImplementation;

    if (subbanknum < 0 || subbanknum >= track->trackimp->GetNumSubBanks())
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("( %.8s )  PATHI_loadbank bad subbank %d, track subbanks = %d\n", track->trackname, subbanknum,
                         track->trackimp->GetNumSubBanks());
        return kPathErrorInvalid;
    }

    if (track->loadingsubbank >= 0)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("can't load subbank %d, busy loading subbank %d\n", subbanknum, track->loadingsubbank);
        return kPathErrorNotReady;
    }

    if (track->trackimp->GetSubBankPtr(subbanknum) != NULL)
        return kPathErrorAlreadyAttached;

    PATHSUBBANKSTATUS *subbank = track->trackimp->GetAvailSubBankPtr();
    if (subbank == NULL)
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATHI_loadbankdata max subbanks of %d already reached.\n", track->trackimp->GetMaxSubBanks());
        return kPathErrorFull;
    }

    subbank->subbanknum = subbanknum;
    subbank->ready = 0;

    // The music file name without its ".mus", then the sub bank number.
    char newpath[512] = "";
    sprintf(newpath, "%.*s%d.mus", strlen(track->musicfilename) - 4, track->musicfilename, subbanknum);

    if (Path::autoverify)
    {
        if (!Path::IPathToReal::realimp->FileExists(newpath))
        {
            if (Path::debugchannels & kPathDebugFiles)
                PATHI_printf("PATHI_loadbankdata no such file %s\n", newpath);
            return kPathErrorNoFile;
        }

        if (PATHI_verifymusfile(track, subbanknum, newpath) < 0)
            return kPathErrorNoFile;
    }

    int fileop = kPathNoFileOp;
    subbank->filedata = Path::IPathToReal::realimp->LoadFile(newpath, fileop, subbanksize);
    if (subbank->filedata == NULL)
        return kPathErrorLoadFailed;

    if (Path::debugchannels & kPathDebugFiles)
        PATHI_printf("PATHI_loadbankdata loading subbank %d size %d\n", subbanknum, subbanksize);
    track->loadingsubbank = subbanknum;
    track->fileop = fileop;
    track->loadingfile = 1;

    // A synchronous load is finished already.
    PATHI_subbankready(track, subbanknum);
    return 0;
}

/**
  \brief Unloads a sub bank of a track (stopping the track first if it plays from it) and takes its size
         off the track's memory use.
  \param track       The track.
  \param subbanknum  The sub bank.
  \return            The implementation's RemoveSubBank result, kPathErrorNoImplementation, or
                     kPathErrorInvalid (bad or unloaded sub bank).
*/
// 0x83759CF8
int PATHI_unloadbank(PATHTRACK *track, int subbanknum)
{
    if (track->trackimp == NULL)
        return kPathErrorNoImplementation;

    if (subbanknum < 0 || subbanknum >= track->trackimp->GetNumSubBanks())
    {
        if (Path::debugchannels & kPathDebugWarnings)
            PATHI_printf("PATHI_unloadbank bad subbank %d, track subbanks = %d\n", subbanknum,
                         track->trackimp->GetNumSubBanks());
        return kPathErrorInvalid;
    }

    PATHSUBBANKSTATUS *subbank = track->trackimp->GetSubBankPtr(subbanknum);
    if (subbank == NULL)
    {
#line 441
        PATHI_ASSERT(subbank);
        return kPathErrorInvalid;
    }

    // The slot is released by RemoveSubBank; keep its sizes.
    PATHSUBBANKSTATUS copybankinfo = *subbank;

    // The sub bank number is the high half of a node's sample offset.
    if (track->node >= 0 && (unsigned short)((int)PATHI_sampleoffset(track->node) >> 16) == subbanknum)
        PATHI_stop(track);

    int result = track->trackimp->RemoveSubBank(subbanknum);
    track->subbankaramuse -= copybankinfo.info.aramsize;
    track->subbankmramuse -= copybankinfo.info.mramsize;
    if (track->loadingsubbank == subbanknum)
        track->loadingsubbank = -1;

    if (Path::debugchannels & kPathDebugFiles)
        PATHI_printf("PATHI_unloadbank unloaded subbank %d, track subbanks = %d, now aram=%d mram=%d\n", subbanknum,
                     track->trackimp->GetNumSubBanks(), track->subbankaramuse, track->subbankmramuse);
    return result;
}

/**
  \brief Unloads the loaded sub bank of a track that played longest ago (sub banks never played, with
         a negative play time, are left).
  \param track  The track.
  \return       PATHI_unloadbank's result, 0 if there was none to unload, or kPathErrorNoImplementation.
*/
// 0x83759EF0
int PATHI_unloadmostneglectedsubbank(PATHTRACK *track)
{
    int oldest = -1;
    int oldestplaytime = 0x7FFFFFF;

    if (track->trackimp == NULL)
        return kPathErrorNoImplementation;

    for (int index = 0; index < track->trackimp->GetNumSubBanks(); ++index)
    {
        PATHSUBBANKSTATUS *subbank = track->trackimp->GetSubBankPtr(index);
        if (subbank != NULL && subbank->lastplaytime >= 0 && subbank->lastplaytime < oldestplaytime)
        {
            oldestplaytime = subbank->lastplaytime;
            oldest = index;
        }
    }

    if (oldest == -1)
        return 0;
    return PATHI_unloadbank(track, oldest);
}
