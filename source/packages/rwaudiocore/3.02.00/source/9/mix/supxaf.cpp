// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for one-shot EA-XA samples: decodes the sample with a CODA EA-XA decoder and pads
/// the end of the sample with silence.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\mix\supxaf.cpp);
/// SFILTER_unpackgetframexaf is emitted at the head of this file's run (UNPROVEN), right before the decoder's
/// deleting destructor.

#include <string.h>
#include "../extern/coda/cmn/codai.h"
#include "supxaf.h"

/**
  \brief The next frame the unpacker will unpack (UNPACKINITPARAMS::unpackgetframe).
  \param pstate  The unpacker's UNPACKXAFSTATE.
  \return        Its current frame.
*/
// 0x8313D5E8
int SFILTER_unpackgetframexaf(void *pstate)
{
    return ((UNPACKXAFSTATE *)pstate)->curframe;
}

/**
  \brief Frees the unpacker's decoder (SFILTERNODE::restorefn).
  \param pstate  The unpacker's UNPACKXAFSTATE.
*/
// 0x8316B458
void SFILTER_unpackxafrestore(void *pstate)
{
    delete ((UNPACKXAFSTATE *)pstate)->pDecoder;
}

/**
  \brief Decodes the next frames of the sample; past the end of the sample the rest is silence.
  \param pstate      The unpacker's UNPACKXAFSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused.
  \return            The frames written (framestoup, or fewer when the sample ended exactly), or -1 once the whole
                     sample was unpacked.
*/
// 0x8317DA60
int SFILTER_unpackxaf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKXAFSTATE *pups = (UNPACKXAFSTATE *)pstate;
    float *ptmpdst = (float *)pdstp;
    if (pups->curframe >= pups->totalframes)
    {
        return -1;
    }

    int frames = pups->pDecoder->Decode(&ptmpdst, framestoup);
    pups->curframe += frames;
    ptmpdst = (float *)pdstp + frames;  // past the decoded frames
    int framesunpacked = frames;
    if (frames < framestoup)
    {
        int silentframes = framestoup - frames;
        memset(ptmpdst, 0, silentframes * sizeof(float));
        framesunpacked += silentframes;
    }
    return framesunpacked;
}

/**
  \brief Sets up a one-shot EA-XA unpacker (sndmix.filterunpackinit): creates its decoder and feeds it the whole
         sample.
  \param pstate  The unpacker's UNPACKXAFSTATE.
  \param pupip   The sample; returns the get-frame function.
*/
// 0x8317DAF0
void SFILTER_unpackxafinit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKXAFSTATE *pups = (UNPACKXAFSTATE *)pstate;
    pups->sfn.filterfn = SFILTER_unpackxaf;
    pups->sfn.restorefn = SFILTER_unpackxafrestore;
    pups->psample = (unsigned char *)pupip->psample;
    pups->totalframes = pupip->totalframes;
    pups->curframe = 0;
    pups->pDecoder = new Snd::CEAXABLKDecf;
    pupip->unpackgetframe = SFILTER_unpackgetframexaf;
    pups->pDecoder->Feed(pups->psample, pups->totalframes * 4, pups->totalframes);
}
