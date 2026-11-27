// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 voice allocation: reserving voices for a new sound (free voices first, then stealing lower priority
/// ones), freeing them, and mapping sound handles back to their master voice.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// SNDVOICEI_alloc (line 49) and SNDVOICEI_free (line 260) are in the Skate 2 salloc.cpp; SNDVOICEI_isreserved and
/// SNDVOICEI_get were placed here by the bulk unit's emission order (UNPROVEN), as was sndvoicereserved. Names of
/// locals are reconstructions, except the parameters and the static lasthandle (Skate 2 PDB).

#include "snd/sndo.h"
#include "sndcmn.h"

/// Sound handles: the master voice in the low byte, a running count above it, so that a handle stops matching
/// (SNDVOICEI_get) once its voice is reused.
enum
{
    kSndHandleVoiceMask = 0xFF,
    kSndHandleIncrement = 0x100
};

/// Voices of a priority above this are never stolen.
#define SND_PRIORITY_STEALABLE_MAX 100

short sndvoicereserved[6];

/**
  \brief Reserves voices for a new sound: first free voices (the longest unused first), then voices of playing
         sounds with a lower priority (or an equal one when stealequalpriorityvoices is set; the longest playing
         first), whose sounds are stopped. The reserved voices are sorted; the lowest is the master voice, which
         gets the new handle and lists the others as its voices.
  \param voicesneeded  Number of voices of the sound.
  \param priority      Priority of the sound.
  \param phandle       Receives the new sound handle.
  \param minvoicerange First voice that may be used.
  \param maxvoicerange End of the voices that may be used (exclusive).
  \return              The master voice, kSndErrorNoMemory when not enough voices could be found.
*/
// 0x83185A60
int SNDVOICEI_alloc(int voicesneeded, int priority, int *phandle, int minvoicerange, int maxvoicerange)
{
    static int lasthandle;

    int numreserved = 0;
    for (int slot = 0; slot < voicesneeded; ++slot)
    {
        sndvoicereserved[slot] = -1;
    }

    lasthandle += kSndHandleIncrement;
    if (lasthandle < 0)
    {
        lasthandle = 0;
    }

    // Free voices, the one unused longest first.
    for (int pass = 0; pass < voicesneeded; ++pass)
    {
        int bestvoice = -1;
        unsigned int oldest = 0xFFFFFFFF;
        for (int voice = minvoicerange; voice < maxvoicerange; ++voice)
        {
            CHANPUB *pChan = &sndgs.chan[voice];
            if (pChan->status == kChanStatusFree && !SNDVOICEI_isreserved(voice, numreserved) &&
                pChan->timestamp < oldest)
            {
                oldest = pChan->timestamp;
                bestvoice = voice;
            }
        }
        if (bestvoice >= 0)
        {
            sndvoicereserved[numreserved++] = static_cast<short>(bestvoice);
        }
    }

    // Steal the rest: the lowest priority below the sound's (or equal to it), the oldest of those first.
    for (int pass = numreserved; pass < voicesneeded; ++pass)
    {
        int lowestpriority = priority - 1;
        if (sndgs.sso.set.stealequalpriorityvoices)
        {
            lowestpriority = priority;
        }
        int bestvoice = -1;
        unsigned int oldest = 0xFFFFFFFF;
        for (int voice = minvoicerange; voice < maxvoicerange; ++voice)
        {
            CHANPUB *pChan = &sndgs.chan[voice];
            if (!SNDVOICEI_isreserved(voice, numreserved) && pChan->priority < 101)
            {
                if (pChan->priority < lowestpriority)
                {
                    oldest = pChan->timestamp;
                    lowestpriority = pChan->priority;
                    bestvoice = voice;
                }
                else if (pChan->priority == lowestpriority && pChan->timestamp < oldest)
                {
                    oldest = pChan->timestamp;
                    bestvoice = voice;
                }
            }
        }
        if (bestvoice >= 0)
        {
            sndvoicereserved[numreserved++] = static_cast<short>(bestvoice);
            if (numreserved >= voicesneeded)
            {
                break;
            }
        }
    }

    if (numreserved != voicesneeded)
    {
        return kSndErrorNoMemory;
    }

    // Bubble sort, so that the lowest voice becomes the master.
    int sorted;
    do
    {
        sorted = 1;
        for (int slot = 0; slot < voicesneeded - 1; ++slot)
        {
            if (sndvoicereserved[slot] > sndvoicereserved[slot + 1])
            {
                sorted = 0;
                short swap = sndvoicereserved[slot];
                sndvoicereserved[slot] = sndvoicereserved[slot + 1];
                sndvoicereserved[slot + 1] = swap;
            }
        }
    } while (!sorted);

    *phandle = sndvoicereserved[0] | lasthandle;
    int mastervoice = sndvoicereserved[0];

    for (int slot = 0; slot < numreserved; ++slot)
    {
        CHANPUB *pChan = &sndgs.chan[sndvoicereserved[slot]];
        if (pChan->status != kChanStatusFree)
        {
            // A stolen voice: stop its sound (through the master voice's handle for a secondary voice).
            int handle = pChan->handle;
            if (handle < 0)
            {
                handle = sndgs.chan[pChan->masterchan].handle;
            }
            SNDstop(handle);
        }
        pChan->status = kChanStatusPlaying;
        pChan->priority = static_cast<unsigned char>(priority);
        pChan->timestamp = sndgs.audiotick;
    }

    // The master holds the handle and the voice list; the others point back to it.
    sndgs.chan[sndvoicereserved[0]].handle = *phandle;
    sndgs.chan[sndvoicereserved[0]].voices[0] = sndvoicereserved[0];
    sndgs.chan[sndvoicereserved[0]].masterchan = -1;
    for (int slot = 1; slot < numreserved; ++slot)
    {
        sndgs.chan[sndvoicereserved[0]].voices[slot] = sndvoicereserved[slot];
        sndgs.chan[sndvoicereserved[slot]].handle = -1;
        sndgs.chan[sndvoicereserved[slot]].masterchan = sndvoicereserved[0];
    }

    return mastervoice;
}

/**
  \brief Whether a voice is already reserved.
  \param voice        The voice.
  \param numreserved  Number of valid entries in sndvoicereserved.
  \return             1 when the voice is among them, else 0.
*/
// 0x8312A2D8
int SNDVOICEI_isreserved(int voice, int numreserved)
{
    for (int slot = 0; slot < numreserved; ++slot)
    {
        if (sndvoicereserved[slot] == voice)
        {
            return 1;
        }
    }
    return 0;
}

/**
  \brief Frees a voice. Sounds can share a patch key (the master voices of sounds with the same nonzero
         CHANPUB::patchkey, one of them marked ismaster): freeing that master while others of its key play only
         marks it kChanStatusFreePending, and freeing the last other one then frees the master too.
  \param voice  The voice.
*/
// 0x8312A320
void SNDVOICEI_free(int voice)
{
    int mastervoice = -1;
    int numplaying = 0;
    CHANPUB *pChan = &sndgs.chan[voice];

    if (pChan->patchkey != 0)
    {
        // Count the sounds playing with this patch key and find their master.
        for (int other = 0; other < sndgs.voicestotal; ++other)
        {
            CHANPUB *pOther = &sndgs.chan[other];
            if (pOther->patchkey == pChan->patchkey && pOther->handle >= 0 && pOther->status != kChanStatusFree)
            {
                ++numplaying;
                if (pOther->ismaster)
                {
                    mastervoice = other;
                }
            }
        }

        if (numplaying != 1)
        {
            if (sndgs.chan[mastervoice].status == kChanStatusFreePending && voice != mastervoice && numplaying == 2)
            {
                // The last sound besides the pending master: free both.
                pChan->status = kChanStatusFree;
                pChan->patchkey = 0;
                pChan->ismaster = 0;
                pChan->timestamp = sndgs.audiotick;
                sndgs.chan[mastervoice].status = kChanStatusFree;
                sndgs.chan[mastervoice].patchkey = 0;
                sndgs.chan[mastervoice].ismaster = 0;
                sndgs.chan[mastervoice].timestamp = sndgs.audiotick;
                return;
            }
            if (sndgs.chan[mastervoice].status == kChanStatusPlaying && voice == mastervoice)
            {
                sndgs.chan[mastervoice].status = kChanStatusFreePending;
                return;
            }
        }
    }

    pChan->status = kChanStatusFree;
    pChan->patchkey = 0;
    pChan->ismaster = 0;
    pChan->timestamp = sndgs.audiotick;
}

/**
  \brief Finds the master voice of a sound handle.
  \param handle  The sound handle.
  \return        The master voice, kSndErrorParam when the handle is negative or its voice is free or has been
                 reused by another sound.
*/
// 0x8312A468
int SNDVOICEI_get(int handle)
{
    if (handle < 0)
    {
        return kSndErrorParam;
    }
    int voice = handle & kSndHandleVoiceMask;
    if (voice >= sndgs.voicestotal)
    {
        return kSndErrorParam;
    }
    if (sndgs.chan[voice].status == kChanStatusFree || sndgs.chan[voice].handle != handle)
    {
        voice = kSndErrorParam;
    }
    return voice;
}
