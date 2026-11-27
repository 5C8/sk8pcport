// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's 8-tap FIR filter loop, shared by the low-pass, high-pass and band-pass FIR filters.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// SNDI_fir8 is in the Skate 2 sfir8.cpp (line 59; parameter names of the Skate 2 PDB). Names of locals are
/// reconstructions.

#include "sfir8.h"

/**
  \brief Filters frames with the 9-tap symmetric FIR filter (the frame and the eight history frames), then shifts
         the frame into the history.
  \param pfir    The filter.
  \param frames  Frames to filter.
  \param psrcp   Input frames (float).
  \param pdstp   Output frames (float).
*/
// 0x8313B0B0
void SNDI_fir8(SNDFIRSTATE *pfir, int frames, void *psrcp, void *pdstp)
{
    float *psrc = (float *)psrcp;
    float *pdst = (float *)pdstp;
    for (int i = 0; i < frames; i++)
    {
        pdst[i] = (pfir->history[7] + psrc[i]) * pfir->coef[0] + (pfir->history[0] + pfir->history[6]) * pfir->coef[1] +
                  (pfir->history[5] + pfir->history[1]) * pfir->coef[2] +
                  (pfir->history[4] + pfir->history[2]) * pfir->coef[3] + pfir->history[3] * pfir->coef[4];

        pfir->history[7] = pfir->history[6];
        pfir->history[6] = pfir->history[5];
        pfir->history[5] = pfir->history[4];
        pfir->history[4] = pfir->history[3];
        pfir->history[3] = pfir->history[2];
        pfir->history[2] = pfir->history[1];
        pfir->history[1] = pfir->history[0];
        pfir->history[0] = psrc[i];
    }
}
