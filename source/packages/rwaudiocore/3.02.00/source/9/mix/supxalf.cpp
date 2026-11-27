// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for looped EA-XA samples: decodes the sample up to the loop start with a CODA
/// EA-XA decoder, then feeds it the loop's own data again each time the loop ends.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\mix\supxalf.cpp);
/// SFILTER_unpackgetframexalf and SFILTER_unpackxalfrestore are emitted at the head of this file's run (UNPROVEN;
/// Skate 2 places the restore at supxaf.cpp:74, an identical-code fold).

#include "../extern/coda/cmn/codai.h"
#include "supxalf.h"

/**
  \brief The next frame the unpacker will unpack (UNPACKINITPARAMS::unpackgetframe).
  \param pstate  The unpacker's UNPACKXALFSTATE.
  \return        Its current frame.
*/
// 0x8313D638
int SFILTER_unpackgetframexalf(void *pstate)
{
    return ((UNPACKXALFSTATE *)pstate)->curframe;
}

/**
  \brief Frees the unpacker's decoder (SFILTERNODE::restorefn).
  \param pstate  The unpacker's UNPACKXALFSTATE.
*/
// 0x8313D640
void SFILTER_unpackxalfrestore(void *pstate)
{
    delete ((UNPACKXALFSTATE *)pstate)->pDecoder;
}

/**
  \brief Decodes the next frames of the sample, feeding the decoder the loop's data again whenever it runs out.
  \param pstate      The unpacker's UNPACKXALFSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused.
  \return            The frames unpacked.
*/
// 0x8317DBC0
int SFILTER_unpackxalf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKXALFSTATE *pups = (UNPACKXALFSTATE *)pstate;
    float *pdst = (float *)pdstp;
    float *ptmpdst = pdst;
    int framesunpacked = 0;
    while (framestoup > 0)
    {
        int frames = pups->pDecoder->Decode(&ptmpdst, framestoup);
        framestoup -= frames;
        framesunpacked += frames;
        pdst += frames;
        pups->curframe += frames;
        ptmpdst = pdst;

        // The binary compares the frames decoded with the frames still to do (not with the frames asked for), so a
        // short decode that leaves at most as many frames as it decoded does not restart the loop; kept.
        if (frames < framestoup)
        {
            pups->curframe = pups->loopstart;
            int looplength = pups->loopend - pups->loopstart;
            pups->pDecoder->Feed(pups->ploop, (looplength + 1) * 4, looplength + 1);
        }
    }
    return framesunpacked;
}

/**
  \brief Sets up a looped EA-XA unpacker (sndmix.filterunpackinit) and creates its decoder. Data of platform version
         2 and later is fed up to the loop start now; for older data only the sample and sustain loop are recorded.
  \param pstate  The unpacker's UNPACKXALFSTATE.
  \param pupip   The sample, its loop data and sustain loop and the platform version; returns the get-frame function.
*/
// 0x8317DC78
void SFILTER_unpackxalfinit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKXALFSTATE *pups = (UNPACKXALFSTATE *)pstate;
    pups->sfn.filterfn = SFILTER_unpackxalf;
    pups->sfn.restorefn = SFILTER_unpackxalfrestore;
    pups->ploop = pupip->ploopstart;
    pups->curframe = 0;
    pups->platformver = pupip->platformver;
    pups->loopstart = pupip->sustainstart;
    pups->loopend = pupip->sustainend;
    pups->pDecoder = new Snd::CEAXABLKDecf;
    pupip->unpackgetframe = SFILTER_unpackgetframexalf;
    if (pups->platformver <= 1)
    {
        pups->psample = (unsigned char *)pupip->psample;
        pups->totalframes = pupip->totalframes;
        pups->startblockmet = 0;
        pups->feddatabeforess = 0;
        pups->sustainstart = pupip->sustainstart;
        pups->sustainend = pupip->sustainend;
    }
    else
    {
        pups->pDecoder->Feed(pupip->psample, pups->loopstart * 4, pups->loopstart);
    }
}
