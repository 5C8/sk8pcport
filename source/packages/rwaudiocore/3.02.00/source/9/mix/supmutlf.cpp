// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for looped MicroTalk samples: decodes the sample up to the loop start with a CODA
/// MicroTalk decoder, then feeds it the loop's own data again each time the loop ends.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\mix\supmutlf.cpp);
/// SFILTER_unpackgetframemtlf and SFILTER_unpackmtlfrestore are emitted at the head of this file's run (UNPROVEN;
/// Skate 2 places the restore at supxaf.cpp:74, an identical-code fold).

#include "../extern/coda/cmn/codai.h"
#include "supmtlf.h"

/**
  \brief The next frame the unpacker will unpack (UNPACKINITPARAMS::unpackgetframe).
  \param pstate  The unpacker's UNPACKMTLFSTATE.
  \return        Its current frame.
*/
// 0x8313D3E0
int SFILTER_unpackgetframemtlf(void *pstate)
{
    return ((UNPACKMTLFSTATE *)pstate)->curframe;
}

/**
  \brief Frees the unpacker's decoder (SFILTERNODE::restorefn).
  \param pstate  The unpacker's UNPACKMTLFSTATE.
*/
// 0x8313D3E8
void SFILTER_unpackmtlfrestore(void *pstate)
{
    delete ((UNPACKMTLFSTATE *)pstate)->pDecoder;
}

/**
  \brief Decodes the next frames of the sample, restarting the decoder on the loop's data whenever it runs out.
  \param pstate      The unpacker's UNPACKMTLFSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused.
  \return            1.
*/
// 0x831920B0
int SFILTER_unpackmtlf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKMTLFSTATE *pups = (UNPACKMTLFSTATE *)pstate;
    float *ptmpdst = (float *)pdstp;
    float *pdst = ptmpdst;
    while (framestoup > 0)
    {
        int frames = pups->pDecoder->Decode(&pdst, framestoup);
        framestoup -= frames;
        ptmpdst += frames;
        pups->curframe += frames;
        pdst = ptmpdst;

        // The binary compares the frames decoded with the frames still to do (not with the frames asked for), so a
        // short decode that leaves at most as many frames as it decoded does not restart the loop; kept.
        if (frames < framestoup)
        {
            pups->curframe = pups->loopstart;

            // Restart the MicroTalk state with a whole initialisation and feed it the loop.
            Snd::MTFSTATE mts = { 0, 0, 1 };
            pups->pDecoder->SetState(&mts, 0);
            int looplength = pups->loopend - pups->loopstart;
            pups->pDecoder->Feed(pups->ploop, (looplength + 1) * 4, looplength + 1);
        }
    }
    return 1;
}

/**
  \brief Sets up a looped MicroTalk unpacker (sndmix.filterunpackinit): creates its decoder and feeds it the sample
         up to the loop start.
  \param pstate  The unpacker's UNPACKMTLFSTATE.
  \param pupip   The sample, its loop data and sustain loop; returns the get-frame function.
*/
// 0x831921B8
void SFILTER_unpackmtlfinit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKMTLFSTATE *pups = (UNPACKMTLFSTATE *)pstate;
    pups->sfn.filterfn = SFILTER_unpackmtlf;
    pups->sfn.restorefn = SFILTER_unpackmtlfrestore;
    pups->ploop = pupip->ploopstart;
    pups->curframe = 0;
    pups->loopstart = pupip->sustainstart;
    pups->loopend = pupip->sustainend;
    pups->pDecoder = new Snd::CMTBLKDecf;

    Snd::MTFSTATE mts = pups->pDecoder->GetState();
    mts.doWholeInit = 1;
    pups->pDecoder->SetState(&mts, 0);
    pups->pDecoder->Feed(pupip->psample, pups->loopstart * 4, pups->loopstart);
    pupip->unpackgetframe = SFILTER_unpackgetframemtlf;
}
