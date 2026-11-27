// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's mixer filter: joins two filter chains by adding their outputs (the counterpart of the splitter,
/// sfsplit.cpp).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code); the three functions
/// sit between sfhpffir8.cpp's and sfsplit.cpp's code in the bulk unit's later filter run, which fits the ALPHA order
/// (UNPROVEN). Names of locals are reconstructions.

#include "../cmn/sndcmn.h"
#include "sfmixer.h"

/// Requester numbers the mixer filter passes to its two inputs.
enum
{
    kMixerFirstInput = 1,
    kMixerSecondInput = 2
};

/**
  \brief Filters frames: the first input fills pdstp, the second the filter's own buffer (grown as needed), which is
         then added to pdstp. Both inputs must be linked.
  \param pstate     The filter's MIXERSTATE.
  \param frames     Frames to filter.
  \param psrcp      Scratch buffer for the inputs.
  \param pdstp      Output frames.
  \param requester  Unused.
  \return           The frames filtered, or an input's result when it gave none.
*/
// 0x83168E00
int SFILTER_mixer(void *pstate, int frames, void *psrcp, void *pdstp, int requester)
{
    MIXERSTATE *pms = (MIXERSTATE *)pstate;
    float *pdst = (float *)pdstp;

    if (frames > pms->tempbufframes)
    {
        if (pms->ptempbuf)
        {
            rw::audio::core::System::GetInstance()->Free(pms->ptempbuf);
        }
        pms->tempbufframes = frames;
        pms->ptempbuf = static_cast<float *>(
            rw::audio::core::System::GetInstance()->Alloc(pms->tempbufframes * sizeof(float), "Mixer Filter Buffer"));
    }

    int result = pms->sfn.pfnnext->filterfn(pms->sfn.pfnnext, frames, psrcp, pdstp, kMixerFirstInput);
    if (result <= 0)
    {
        return result;
    }
    result = pms->sfn.pfnnext2->filterfn(pms->sfn.pfnnext2, frames, psrcp, pms->ptempbuf, kMixerSecondInput);
    if (result <= 0)
    {
        return result;
    }
    for (int i = 0; i < frames; i++)
    {
        pdst[i] = pms->ptempbuf[i] + pdst[i];
    }
    return frames;
}

/**
  \brief Frees the filter's buffer.
  \param pstate  The filter's MIXERSTATE.
*/
// 0x83168FC0
void SFILTER_mixerrestore(void *pstate)
{
    MIXERSTATE *pms = (MIXERSTATE *)pstate;
    if (pms->ptempbuf)
    {
        rw::audio::core::System::GetInstance()->Free(pms->ptempbuf);
    }
}

/**
  \brief Sets up a mixer filter's node (not linked) without a buffer.
  \param pms  The filter's state.
  \return     0.
*/
// 0x83168FF0
int SFILTER_createMIX(MIXERSTATE *pms)
{
    pms->sfn.pfnnext = 0;
    pms->sfn.pfnnext2 = 0;
    pms->sfn.pfnprev1 = 0;
    pms->sfn.pfnprev2 = 0;
    pms->sfn.clean = 0;
    pms->sfn.restorefn = SFILTER_mixerrestore;
    pms->sfn.filterfn = SFILTER_mixer;
    pms->ptempbuf = 0;
    pms->tempbufframes = 0;
    return 0;
}
