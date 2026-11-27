// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's 8-tap FIR band-pass filter: a software effect filter (sfxrevc.cpp) that band-passes its input.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code); the three functions
/// head the bulk unit's later filter run, before sfecho.cpp's, which fits the ALPHA order (UNPROVEN). Names of
/// locals are reconstructions.

#include "sfbpffir8.h"
#include "sfir8.h"

/**
  \brief Filters frames: the rest of the chain fills psrcp (pdstp as its scratch buffer), then the FIR filter
         band-passes them into pdstp.
  \param pstate     The filter's BPFSTATE.
  \param frames     Frames to filter.
  \param psrcp      Input frames (filled by the next filter, if any).
  \param pdstp      Output frames.
  \param requester  Unused (the node's own requester is passed on).
  \return           The frames filtered, or the next filter's result when it gave none.
*/
// 0x831689B8
int SFILTER_bpfFIR8(void *pstate, int frames, void *psrcp, void *pdstp, int requester)
{
    BPFSTATE *pbs = (BPFSTATE *)pstate;
    if (pbs->sfn.pfnnext)
    {
        frames = pbs->sfn.pfnnext->filterfn(pbs->sfn.pfnnext, frames, pdstp, psrcp, pbs->sfn.requester);
        if (frames <= 0)
        {
            return frames;
        }
    }
    SNDI_fir8(&pbs->fir, frames, psrcp, pdstp);
    return frames;
}

/**
  \brief Sets up a band-pass filter's node (no restore function, not linked) and clears its history.
  \param pbs  The filter's state.
  \return     0.
*/
// 0x83168A20
int SFILTER_createBPFFIR8(BPFSTATE *pbs)
{
    pbs->sfn.filterfn = SFILTER_bpfFIR8;
    pbs->sfn.pfnnext = 0;
    pbs->sfn.pfnnext2 = 0;
    pbs->sfn.pfnprev1 = 0;
    pbs->sfn.pfnprev2 = 0;
    pbs->sfn.clean = 0;
    pbs->sfn.restorefn = 0;
    SNDI_fir8init(&pbs->fir);
    return 0;
}

/**
  \brief Sets the band and designs the coefficients.
  \param pbs      The filter's state.
  \param pparams  pparams[0] >> 8, pparams[1] >> 8: the band's low and high frequency; pparams[2] >> 8: the sample
                  rate (the band edges become fractions of the Nyquist rate).
*/
// 0x83168A80
void SFILTER_modifyBPFFIR8(BPFSTATE *pbs, int *pparams)
{
    int low = pparams[0] >> 7;
    int high = pparams[1] >> 7;
    int samplerate = pparams[2] >> 8;
    pbs->fir.cutLow = (float)low / (float)samplerate;
    pbs->fir.cutHigh = (float)high / (float)samplerate;
    calcFIRCoeffs(&pbs->fir, kFirBandPass);
}
