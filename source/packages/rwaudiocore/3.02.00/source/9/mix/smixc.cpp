// (c) Electronic Arts. All Rights Reserved.

/// \file
/// mixc: the SND9 mixer's portable mix kernel (sndmix.mix), which adds a voice's frames into a mix buffer with a gain.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and parameter names come from the Skate 2 PDB (rwaudiocore 4.04.00 source\9\mix\smixc.cpp:7).

#include "sunpack.h"

/**
  \brief Mixes frames into a buffer: each destination frame gets the source frame times the gain added.
  \param frames  Frames to mix.
  \param gain    Gain applied to the source.
  \param psrcp   Source frames (float).
  \param pdstp   Destination (mix buffer) frames (float).
*/
// 0x8313C1A8
extern "C" void mixc(int frames, float gain, void *psrcp, void *pdstp)
{
    float *psrc = (float *)psrcp;
    float *pdst = (float *)pdstp;
    for (int i = 0; i < frames; i++)
    {
        pdst[i] += psrc[i] * gain;
    }
}
