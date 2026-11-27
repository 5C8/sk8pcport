// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's amplifier filter: a user filter (SNDFILTERDEF) that scales a voice's frames by a gain.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code); the three functions
/// sit between scrsfl.cpp's and sfecho.cpp's code, which fits the ALPHA order (UNPROVEN). Parameter names follow the
/// other filters' (Skate 2 PDB); locals are reconstructions.

#include "sfamplf.h"

/// Scale of the gain parameter (1/256: 256 is unity gain).
#define AMPLF_GAIN_SCALE 0.00390625f

/**
  \brief Filters frames: the rest of the chain fills psrcp (pdstp as its scratch buffer), then the frames are scaled
         by the gain into pdstp.
  \param pstate     The filter's AMPLFSTATE.
  \param frames     Frames to filter.
  \param psrcp      Input frames (filled by the next filter, if any).
  \param pdstp      Output frames.
  \param requester  Unused (the node's own requester is passed on).
  \return           The frames filtered, or the next filter's result when it gave none.
*/
// 0x8313A400
int SFILTER_amplf(void *pstate, int frames, void *psrcp, void *pdstp, int requester)
{
    AMPLFSTATE *pas = (AMPLFSTATE *)pstate;
    float *psrc = (float *)psrcp;
    float *pdst = (float *)pdstp;

    if (pas->sfn.pfnnext)
    {
        int result = pas->sfn.pfnnext->filterfn(pas->sfn.pfnnext, frames, pdstp, psrcp, pas->sfn.requester);
        if (result <= 0)
        {
            return result;
        }
    }
    for (int i = 0; i < frames; i++)
    {
        pdst[i] = psrc[i] * pas->gain;
    }
    return frames;
}

/**
  \brief Sets up an amplifier filter's node (no restore function, not linked) with a gain of 0.
  \param pas  The filter's state.
  \return     0.
*/
// 0x8313A510
int SFILTER_createAMPLF(AMPLFSTATE *pas)
{
    pas->gain = 0.0f;
    pas->sfn.filterfn = SFILTER_amplf;
    pas->sfn.pfnnext = 0;
    pas->sfn.pfnnext2 = 0;
    pas->sfn.pfnprev1 = 0;
    pas->sfn.pfnprev2 = 0;
    pas->sfn.clean = 0;
    pas->sfn.restorefn = 0;
    return 0;
}

/**
  \brief Sets the gain.
  \param pas      The filter's state.
  \param pparams  pparams[0]: the gain, 256 = unity.
*/
// 0x8313A550
void SFILTER_modifyAMPLF(AMPLFSTATE *pas, int *pparams)
{
    pas->gain = (float)pparams[0] * AMPLF_GAIN_SCALE;
}
