// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for one-shot MicroTalk samples: decodes the sample with a CODA MicroTalk decoder
/// and pads the end of the sample with silence.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\mix\supmutf.cpp);
/// SFILTER_unpackgetframemtf is emitted at the head of this file's run (UNPROVEN), right before the decoder's
/// deleting destructor.

#include <string.h>
#include "../extern/coda/cmn/codai.h"
#include "supmtf.h"

/**
  \brief The next frame the unpacker will unpack (UNPACKINITPARAMS::unpackgetframe).
  \param pstate  The unpacker's UNPACKMTFSTATE.
  \return        Its current frame.
*/
// 0x8313D390
int SFILTER_unpackgetframemtf(void *pstate)
{
    return ((UNPACKMTFSTATE *)pstate)->curframe;
}

/**
  \brief Frees the unpacker's decoder (SFILTERNODE::restorefn).
  \param pstate  The unpacker's UNPACKMTFSTATE.
*/
// 0x8316B438
void SFILTER_unpackmtfrestore(void *pstate)
{
    delete ((UNPACKMTFSTATE *)pstate)->pDecoder;
}

/**
  \brief Decodes the next frames of the sample; past the end of the sample the rest is silence.
  \param pstate      The unpacker's UNPACKMTFSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused.
  \return            1, or -1 once the whole sample was unpacked.
*/
// 0x83191F50
int SFILTER_unpackmtf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKMTFSTATE *pups = (UNPACKMTFSTATE *)pstate;
    float *pdst = (float *)pdstp;
    if (pups->curframe >= pups->totalframes)
    {
        return -1;
    }

    int frames = pups->pDecoder->Decode(&pdst, framestoup);
    pups->curframe += frames;
    pdst = (float *)pdstp + frames;
    if (frames < framestoup)
    {
        memset(pdst, 0, (framestoup - frames) * sizeof(float));
    }
    return 1;
}

/**
  \brief Sets up a one-shot MicroTalk unpacker (sndmix.filterunpackinit): creates its decoder and feeds it the
         whole sample.
  \param pstate  The unpacker's UNPACKMTFSTATE.
  \param pupip   The sample; returns the get-frame function.
*/
// 0x83191FD8
void SFILTER_unpackmtfinit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKMTFSTATE *pups = (UNPACKMTFSTATE *)pstate;
    pups->sfn.filterfn = SFILTER_unpackmtf;
    pups->totalframes = pupip->totalframes;
    pups->curframe = 0;
    pups->platformver = pupip->platformver;
    pupip->unpackgetframe = SFILTER_unpackgetframemtf;
    pups->sfn.restorefn = SFILTER_unpackmtfrestore;
    pups->pDecoder = new Snd::CMTBLKDecf;

    // Start decoding with a whole initialisation of the MicroTalk state.
    Snd::MTFSTATE mts = pups->pDecoder->GetState();
    mts.doWholeInit = 1;
    pups->pDecoder->SetState(&mts, 0);
    pups->pDecoder->SetCodecVersion(1);
    pups->pDecoder->Feed(pupip->psample, pups->totalframes * 4, pups->totalframes);
}
