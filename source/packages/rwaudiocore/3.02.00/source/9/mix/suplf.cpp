// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for looped 16-bit PCM samples: converts the sample to float and jumps back to the
/// start of the sustain loop each time its end is passed.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\mix\suplf.cpp);
/// SFILTER_unpacklfgetframe is emitted right before SFILTER_unpacklf (UNPROVEN).

#include "smixer.h"
#include "suplf.h"

/**
  \brief The next frame the unpacker will unpack (UNPACKINITPARAMS::unpackgetframe).
  \param pstate  The unpacker's UNPACKLFSTATE.
  \return        Its current frame.
*/
// 0x8313D2A0
int SFILTER_unpacklfgetframe(void *pstate)
{
    return ((UNPACKLFSTATE *)pstate)->curframe;
}

/**
  \brief Unpacks the next frames of the sample to float, looping the sustain section.
  \param pstate      The unpacker's UNPACKLFSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused.
  \return            1.
*/
// 0x8313D2A8
int SFILTER_unpacklf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKLFSTATE *pups = (UNPACKLFSTATE *)pstate;
    float *pdst = (float *)pdstp;
    while (framestoup > 0)
    {
        // Up to the end of the loop (sustainend is the loop's last frame).
        int frames = pups->sustainend - pups->curframe + 1;
        if (framestoup < frames)
        {
            frames = framestoup;
        }
        sndmix.decode16(frames, (short *)pups->psample + pups->curframe, pdst);
        pups->curframe += frames;
        pdst += frames;
        framestoup -= frames;
        if (pups->curframe > pups->sustainend)
        {
            pups->curframe = pups->sustainstart;
        }
    }
    return 1;
}

/**
  \brief Sets up a looped 16-bit PCM unpacker (sndmix.filterunpackinit). It sets no restore function.
  \param pstate  The unpacker's UNPACKLFSTATE.
  \param pupip   The sample and its sustain loop; returns the get-frame function.
*/
// 0x8313D350
void SFILTER_unpacklfinit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKLFSTATE *pups = (UNPACKLFSTATE *)pstate;
    pups->sfn.filterfn = SFILTER_unpacklf;
    pups->psample = (char *)pupip->psample;
    pups->curframe = 0;
    pups->sustainstart = pupip->sustainstart;
    pups->sustainend = pupip->sustainend;
    pupip->unpackgetframe = SFILTER_unpacklfgetframe;
}
