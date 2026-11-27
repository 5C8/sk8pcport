// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's 8-tap FIR low-pass filter: a software effect filter (sfxrevc.cpp) that low-passes its input.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code); the three functions
/// sit between sflpf.cpp's and sfreson.cpp's code, which fits the ALPHA order (UNPROVEN). Names of locals are
/// reconstructions.

#include "sflpffir8.h"
#include "sfir8.h"

/**
  \brief Filters frames: the rest of the chain fills psrcp (pdstp as its scratch buffer), then the FIR filter
         low-passes them into pdstp.
  \param pstate     The filter's LPFSTATE.
  \param frames     Frames to filter.
  \param psrcp      Input frames (filled by the next filter, if any).
  \param pdstp      Output frames.
  \param requester  Unused (the node's own requester is passed on).
  \return           frames, or the next filter's result when it gave none.
*/
// 0x8313B680
int SFILTER_lpfFIR8(void *pstate, int frames, void *psrcp, void *pdstp, int requester)
{
    LPFSTATE *pls = (LPFSTATE *)pstate;
    if (pls->sfn.pfnnext)
    {
        int result = pls->sfn.pfnnext->filterfn(pls->sfn.pfnnext, frames, pdstp, psrcp, pls->sfn.requester);
        if (result <= 0)
        {
            return result;
        }
    }
    SNDI_fir8(&pls->fir, frames, psrcp, pdstp);
    return frames;
}

/**
  \brief Sets up a low-pass filter's node (no restore function, not linked) and clears its history.
  \param pls  The filter's state.
  \return     0.
*/
// 0x8313B6F0
int SFILTER_createLPFFIR8(LPFSTATE *pls)
{
    pls->sfn.filterfn = SFILTER_lpfFIR8;
    pls->sfn.pfnnext = 0;
    pls->sfn.pfnnext2 = 0;
    pls->sfn.pfnprev1 = 0;
    pls->sfn.pfnprev2 = 0;
    pls->sfn.clean = 0;
    pls->sfn.restorefn = 0;
    SNDI_fir8init(&pls->fir);
    return 0;
}

/**
  \brief Sets the cut-off frequency and designs the coefficients.
  \param pls      The filter's state.
  \param pparams  pparams[0] >> 8: the cut-off frequency, pparams[1] >> 8: the sample rate.
*/
// 0x8313B750
void SFILTER_modifyLPFFIR8(LPFSTATE *pls, int *pparams)
{
    int cutoff = pparams[0] >> 8;
    int samplerate = pparams[1] >> 8;
    // A fraction of the Nyquist rate.
    pls->fir.cutHigh = (float)cutoff * 2.0f / (float)samplerate;
    calcFIRCoeffs(&pls->fir, kFirLowPass);
}
