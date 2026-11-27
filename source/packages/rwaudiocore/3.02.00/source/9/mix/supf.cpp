// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for one-shot 16-bit PCM samples: converts the sample to float frame by frame and
/// pads the end of the sample with silence.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\mix\supf.cpp).

#include <string.h>
#include "smixer.h"
#include "supf.h"

/**
  \brief The next frame the unpacker will unpack (UNPACKINITPARAMS::unpackgetframe).
  \param pstate  The unpacker's UNPACKFSTATE.
  \return        Its current frame.
*/
// 0x8313D1A0
int SFILTER_unpackfgetframe(void *pstate)
{
    return ((UNPACKFSTATE *)pstate)->curframe;
}

/**
  \brief Unpacks the next frames of the sample to float; past the end of the sample the rest is silence.
  \param pstate      The unpacker's UNPACKFSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused.
  \return            1, or -1 once the whole sample was unpacked.
*/
// 0x8313D1A8
int SFILTER_unpackf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKFSTATE *pups = (UNPACKFSTATE *)pstate;
    unsigned int curframe = pups->curframe;
    if (curframe >= pups->totalframes)
    {
        return -1;
    }

    pups->curframe = curframe + framestoup;
    if (curframe + framestoup < pups->totalframes)
    {
        sndmix.decode16(framestoup, (short *)pups->psample + curframe, (float *)pdstp);
    }
    else
    {
        int frames = pups->totalframes - curframe;
        sndmix.decode16(frames, (short *)pups->psample + curframe, (float *)pdstp);
        memset((float *)pdstp + frames, 0, (framestoup - frames) * sizeof(float));
    }
    return 1;
}

/**
  \brief Sets up a one-shot 16-bit PCM unpacker (sndmix.filterunpackinit).
  \param pupsin  The unpacker's UNPACKFSTATE.
  \param pupip   The sample; returns the get-frame function.
*/
// 0x8313D268
void SFILTER_unpackfinit(void *pupsin, UNPACKINITPARAMS *pupip)
{
    UNPACKFSTATE *pups = (UNPACKFSTATE *)pupsin;
    pups->sfn.filterfn = SFILTER_unpackf;
    pups->psample = (char *)pupip->psample;
    pups->curframe = 0;
    pups->totalframes = pupip->totalframes;
    pupip->unpackgetframe = SFILTER_unpackfgetframe;
    pups->sfn.restorefn = 0;
}
