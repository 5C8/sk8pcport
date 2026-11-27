// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's one-pole (RC) low-pass filter: a voice's low-pass (MIX_setlowpass) and a software effect filter.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// SFILTER_lpfRC and SFILTER_modifyLPFRC are in the Skate 2 sflpf.cpp (lines 10 and 75; parameter names of the
/// Skate 2 PDB), SFILTER_createLPFRC sits between them. The FIR low-pass and resonance filters that follow in the
/// binary are in sflpffir8.cpp and sfreson.cpp (Skate 2 file names, ALPHA order). Names of locals are
/// reconstructions.

#include "sflpf.h"

/// Scale of the gain parameter (1/256: 256 is unity gain).
#define LPFRC_GAIN_SCALE 0.00390625f

/**
  \brief Filters frames: the rest of the chain fills psrcp (pdstp as its scratch buffer), then the one-pole
         low-pass filters them into pdstp.
  \param pstate        The filter's LPFRCSTATE.
  \param outputframes  Frames to filter.
  \param psrcp         Input frames (filled by the next filter, if any).
  \param pdstp         Output frames.
  \param requester     Unused (the node's own requester is passed on).
  \return              outputframes, or the next filter's result when it gave none.
*/
// 0x8313B430
int SFILTER_lpfRC(void *pstate, int outputframes, void *psrcp, void *pdstp, int requester)
{
    LPFRCSTATE *pls = (LPFRCSTATE *)pstate;
    if (pls->sfn.pfnnext)
    {
        int frames = pls->sfn.pfnnext->filterfn(pls->sfn.pfnnext, outputframes, pdstp, psrcp, pls->sfn.requester);
        if (frames <= 0)
        {
            return frames;
        }
    }

    float *psrc = (float *)psrcp;
    float *pdst = (float *)pdstp;
    LPFRC *plpf = &pls->lpf;
    for (int i = 0; i < outputframes; i++)
    {
        plpf->accumulator = psrc[i] * plpf->inverse + plpf->leakage * plpf->accumulator;
        pdst[i] = plpf->accumulator;
    }
    return outputframes;
}

/**
  \brief Sets up an RC low-pass filter's node (no restore function, not linked) and clears its output.
  \param pls  The filter's state.
  \return     0.
*/
// 0x8313B590
int SFILTER_createLPFRC(LPFRCSTATE *pls)
{
    pls->lpf.accumulator = 0.0f;
    pls->sfn.pfnnext = 0;
    pls->sfn.pfnnext2 = 0;
    pls->sfn.pfnprev1 = 0;
    pls->sfn.pfnprev2 = 0;
    pls->sfn.clean = 0;
    pls->sfn.restorefn = 0;
    pls->sfn.filterfn = SFILTER_lpfRC;
    return 0;
}

/**
  \brief Sets the cut-off frequency and the gain.
  \param pls      The filter's state.
  \param pparams  pparams[0]: the cut-off frequency, pparams[1]: the sample rate (both in the same unit),
                  pparams[2]: the gain (256 = unity).
*/
// 0x8313B5D0
void SFILTER_modifyLPFRC(LPFRCSTATE *pls, int *pparams)
{
    pls->lpf.inverse = (float)pparams[0] * 2.0f / (float)pparams[1];
    pls->lpf.leakage = 1.0f - pls->lpf.inverse;
    pls->lpf.inverse = (float)pparams[2] * pls->lpf.inverse * LPFRC_GAIN_SCALE;
    pls->lpf.leakage = (float)pparams[2] * pls->lpf.leakage * LPFRC_GAIN_SCALE;
}
