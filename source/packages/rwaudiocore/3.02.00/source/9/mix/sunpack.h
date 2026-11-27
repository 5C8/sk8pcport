// (c) Electronic Arts. All Rights Reserved.

/// \file
/// What the SND9 mixer's unpack (decoder) filters share: the parameters of their init functions, and the sample
/// conversion and mix kernels the mixer calls through sndmix (decode16, mix).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sunpack.h); UNPACKINITPARAMS's layout from the Skate 2 PDB,
/// checked against MIX_playinit and the 3.02.00 unpack inits. Which header declared mixc, decode16x87 and
/// MIXI_interpolatemix is UNPROVEN (Skate 2 has no smixc.h or sx87d16.h). Moved here from smixer.h (strip67).

#ifndef SUNPACK_H
#define SUNPACK_H

#if defined _MSC_VER
    #pragma once
#endif

/// Parameters of an unpack (decoder) filter's init function (MIX_playinit); the init returns the unpacker's
/// get-frame function in unpackgetframe. Layout of the Skate 2 PDB (40 bytes), as MIX_playinit fills it.
struct UNPACKINITPARAMS
{
    void *psample;
    void *ploopstart;
    int numchan;
    int totalframes;
    int sustainstart;
    int sustainend;
    int voice;
    int cpu;
    int platformver;
    int (*unpackgetframe)(void *);
};

extern "C" {

/// Mixes frames of a mono source into a destination with a gain (smixc.cpp).
void mixc(int frames, float gain, void *pSrc, void *pDst);

/// Converts 16-bit samples to float (sx87d16.cpp).
void decode16x87(int frames, short *pSrc, float *pDst);

/// Mixes the 16-frame volume ramp of a voice from one gain to another (smixer.cpp).
void MIXI_interpolatemix(float prevGain, float gain, float *pSrc, float *pDst);

} // extern "C"

#endif // SUNPACK_H
