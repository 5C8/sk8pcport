// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's resample filter (sfrsf.cpp): its state and functions, and the two resample loops it picks from
/// (scrsfc.cpp cubic, scrsfl.cpp linear).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfrsf.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code (SFILTER_rsfinit, SFILTER_rsf). That the resample loops are declared here is UNPROVEN (Skate 2
/// lists no scrsf*.h).

#ifndef SFRSF_H
#define SFRSF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"

/// State of a voice's resample filter: the source step and position per output frame (16.16 fixed point), the
/// resample loop (rsfcc or rsflc), whether the history is primed, how many history frames lead the source (the
/// cubic loop reads one frame back and two ahead) and the last source frames kept for the next call.
/// Skate 2 PDB layout (60 bytes).
struct RSFSTATE
{
    SFILTERNODE sfn;
    unsigned int incr16_16;
    unsigned int acc16_16;
    void (*rsf)(int, float *, float *, unsigned int *, unsigned int *, unsigned int, unsigned int);
    short firstdone;
    short centersample;
    float history[4];
};

extern "C" {

/// Resamples frames with cubic (Catmull-Rom) interpolation (scrsfc.cpp).
void rsfcc(int frames, float *psrc, float *pdst, unsigned int *paccwhole, unsigned int *paccfrac,
           unsigned int incwhole, unsigned int incfrac);

/// Resamples frames with linear interpolation (scrsfl.cpp).
void rsflc(int frames, float *psrc, float *pdst, unsigned int *paccwhole, unsigned int *paccfrac,
           unsigned int incwhole, unsigned int incfrac);

} // extern "C"

void SFILTER_rsfsetpitch(RSFSTATE *prs, int pitchmult);
int SFILTER_rsf(void *pstate, int outputframes, void *psrcp, void *pdstp, int requester);
void SFILTER_rsfinit(RSFSTATE *prs, int pitchmult, int cubic);

#endif // SFRSF_H
