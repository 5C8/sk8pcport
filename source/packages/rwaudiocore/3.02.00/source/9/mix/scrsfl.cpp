// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's linear resample loop (the C version; rsflc): resamples a block of float frames with linear
/// interpolation at a 16.16 fixed-point step.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and parameter names come from the Skate 2 PDB (rwaudiocore 4.04.00 source\9\mix\scrsfl.cpp, same
/// code); locals are reconstructions.

#include "sfrsf.h"

/// Scale of a 16-bit position fraction to [0, 1): the binary's literal is 0.000015258f (a rounded 1/65536).
#define RSF_FRACTION_SCALE 0.000015258f

/**
  \brief Resamples frames with linear interpolation between the source frame at the position and the next one;
         the position moves on by the step after each output frame.
  \param frames     Output frames to make.
  \param psrc       Source frames.
  \param pdst       Output frames.
  \param paccwhole  Source position, whole frames (updated).
  \param paccfrac   Source position, fraction in the upper 16 bits (updated).
  \param incwhole   Step per output frame, whole frames.
  \param incfrac    Step per output frame, fraction in the upper 16 bits.
*/
// 0x8313A1B8
extern "C" void rsflc(int frames, float *psrc, float *pdst, unsigned int *paccwhole, unsigned int *paccfrac,
                      unsigned int incwhole, unsigned int incfrac)
{
    unsigned int inc16_16 = (incwhole << 16) | (incfrac >> 16);

    // The fraction is worked on as the low 16 bits of a 16.16 value while looping.
    *paccfrac >>= 16;
    for (int i = 0; i < frames; i++)
    {
        float t = (float)*paccfrac * RSF_FRACTION_SCALE;
        float *pframe = psrc + *paccwhole;
        pdst[i] = (pframe[1] - pframe[0]) * t + pframe[0];

        *paccfrac += inc16_16;
        *paccwhole += *paccfrac >> 16;
        *paccfrac &= 0xFFFF;
    }
    *paccfrac <<= 16;
}
