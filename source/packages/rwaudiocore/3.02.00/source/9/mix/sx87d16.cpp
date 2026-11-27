// (c) Electronic Arts. All Rights Reserved.

/// \file
/// decode16x87: the SND9 mixer's portable 16-bit sample conversion (sndmix.decode16), from 16-bit PCM to float.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and parameter names come from the Skate 2 PDB (rwaudiocore 4.04.00 source\9\mix\sx87d16.cpp:81; the
/// x87 assembler versions that came before it in the PC file have no Xenon code).

#include "sunpack.h"

/**
  \brief Converts 16-bit samples to float (same scale: -32768..32767).
  \param frames  Samples to convert.
  \param psrc    Source samples.
  \param pdst    Destination.
*/
// 0x8313D680
extern "C" void decode16x87(int frames, short *psrc, float *pdst)
{
    for (int i = 0; i < frames; i++)
    {
        pdst[i] = (float)psrc[i];
    }
}
