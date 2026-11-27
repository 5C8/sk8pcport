// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's resonance (two-pole band-pass) filter (sfreson.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfreson.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code.

#ifndef SFRESON_H
#define SFRESON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"

/// State of a resonance filter: the filter node, the sample rate, the resonance frequency and band width (Hz), the
/// pole radius r, the pole angle term (2r / (1 + r^2)) cos(theta), the input gain a0, and the last input (unused)
/// and outputs. Skate 2 PDB layout (64 bytes).
struct RESONSTATE
{
    SFILTERNODE sfn;
    int samplerate;
    float resonfreq;
    float bw;
    float r;
    float costheta;
    float a0;
    float xn;
    float ynminus1;
    float ynminus2;
};

void resonx87(RESONSTATE *prs, int frames, void *psrcp, void *pdstp);
int SFILTER_reson(void *pstate, int frames, void *psrcp, void *pdstp, int requester);
int SFILTER_createRESON(RESONSTATE *prs);
void SFILTER_modifyRESON(RESONSTATE *prs, int *pparams);

#endif // SFRESON_H
