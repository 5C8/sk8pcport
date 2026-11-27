// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's 8-tap FIR high-pass filter: a user filter (SNDFILTERDEF) that high-passes a voice's frames.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and parameter names come from the Skate 2 PDB (rwaudiocore 4.04.00 source\9\mix\sfhpffir8.cpp has
/// SFILTER_hpfFIR8 and SFILTER_modifyHPFFIR8); SFILTER_createHPFFIR8 sits between them in the binary. Names of locals
/// are reconstructions.

#include "sfhpffir8.h"
#include "sfir8.h"

/**
  \brief Filters frames: the rest of the chain fills psrcp (pdstp as its scratch buffer), then the FIR filter
         high-passes them into pdstp.
  \param pstate     The filter's HPFSTATE.
  \param frames     Frames to filter.
  \param psrcp      Input frames (filled by the next filter, if any).
  \param pdstp      Output frames.
  \param requester  Unused (the node's own requester is passed on).
  \return           The frames filtered, or the next filter's result when it gave none.
*/
// 0x83168CC8
int SFILTER_hpfFIR8(void *pstate, int frames, void *psrcp, void *pdstp, int requester)
{
    HPFSTATE *phs = (HPFSTATE *)pstate;
    if (phs->sfn.pfnnext)
    {
        frames = phs->sfn.pfnnext->filterfn(phs->sfn.pfnnext, frames, pdstp, psrcp, phs->sfn.requester);
        if (frames <= 0)
        {
            return frames;
        }
    }
    SNDI_fir8(&phs->fir, frames, psrcp, pdstp);
    return frames;
}

/**
  \brief Sets up a high-pass filter's node (no restore function, not linked) and clears its history.
  \param phs  The filter's state.
  \return     0.
*/
// 0x83168D30
int SFILTER_createHPFFIR8(HPFSTATE *phs)
{
    phs->sfn.pfnnext = 0;
    phs->sfn.pfnnext2 = 0;
    phs->sfn.pfnprev1 = 0;
    phs->sfn.pfnprev2 = 0;
    phs->sfn.clean = 0;
    phs->sfn.restorefn = 0;
    phs->sfn.filterfn = SFILTER_hpfFIR8;
    SNDI_fir8init(&phs->fir);
    return 0;
}

/**
  \brief Sets the cut-off frequency and designs the coefficients.
  \param phs      The filter's state.
  \param pparams  The filter parameters: the cut-off (pparams[0] >> 7) as a fraction of pparams[1] >> 8.
*/
// 0x83168D90
void SFILTER_modifyHPFFIR8(HPFSTATE *phs, int *pparams)
{
    int cutoff = pparams[0] >> 7;
    int nyquist = pparams[1] >> 8;
    phs->fir.cutLow = (float)cutoff / (float)nyquist;
    calcFIRCoeffs(&phs->fir, kFirHighPass);
}
