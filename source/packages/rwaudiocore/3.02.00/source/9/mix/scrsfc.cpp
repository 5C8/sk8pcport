// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's cubic resample loop (the C version; rsfcc): resamples a block of float frames with Catmull-Rom
/// interpolation at a 16.16 fixed-point step.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and parameter names come from the Skate 2 PDB (rwaudiocore 4.04.00 source\9\mix\scrsfc.cpp, same
/// code); locals are reconstructions.

#include "sfrsf.h"

/// Scale of a 16-bit position fraction to [0, 1): the binary's literal is 0.000015258f (a rounded 1/65536).
#define RSF_FRACTION_SCALE 0.000015258f

/**
  \brief Resamples frames with cubic interpolation. The position is kept as a whole frame index and a fraction;
         each output frame interpolates the four source frames around the position (one before, two after), then
         the position moves on by the step.
  \param frames     Output frames to make.
  \param psrc       Source frames (psrc[-1] up to two frames past the last position must be readable).
  \param pdst       Output frames.
  \param paccwhole  Source position, whole frames (updated).
  \param paccfrac   Source position, fraction in the upper 16 bits (updated).
  \param incwhole   Step per output frame, whole frames.
  \param incfrac    Step per output frame, fraction in the upper 16 bits.
*/
// 0x83139E00
extern "C" void rsfcc(int frames, float *psrc, float *pdst, unsigned int *paccwhole, unsigned int *paccfrac,
                      unsigned int incwhole, unsigned int incfrac)
{
    unsigned int inc16_16 = (incwhole << 16) | (incfrac >> 16);

    // The fraction is worked on as the low 16 bits of a 16.16 value while looping.
    *paccfrac >>= 16;
    for (int i = 0; i < frames; i++)
    {
        float t = (float)*paccfrac * RSF_FRACTION_SCALE;
        unsigned int whole = *paccwhole;

        // Catmull-Rom coefficients of the frames whole - 1 .. whole + 2 (read from psrc each time: copying them into
        // locals first changes the binary's register allocation).
        float a = ((psrc[whole] - psrc[whole + 1]) * 3.0f - psrc[whole - 1] + psrc[whole + 2]) * 0.5f;
        float b = (psrc[whole + 1] * 2.0f + psrc[whole - 1]) - (psrc[whole] * 5.0f + psrc[whole + 2]) * 0.5f;
        float c = (psrc[whole + 1] - psrc[whole - 1]) * 0.5f;
        float x0 = psrc[whole];
        float t2 = t * t;
        float t3 = t2 * t;
        pdst[i] = a * t3 + b * t2 + c * t + x0;

        *paccfrac += inc16_16;
        *paccwhole += *paccfrac >> 16;
        *paccfrac &= 0xFFFF;
    }
    *paccfrac <<= 16;
}
