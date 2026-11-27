// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's one-pole (RC) low-pass filter (sflpf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sflpf.h); the layouts from the Skate 2 PDB, checked against
/// the 3.02.00 code.

#ifndef SFLPF_H
#define SFLPF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"

/// One-pole low-pass: out = in * inverse + leakage * accumulator (the last output). Skate 2 PDB layout (12 bytes).
struct LPFRC
{
    float accumulator;
    float leakage;
    float inverse;
};

/// State of an RC low-pass filter (a voice's low-pass, MIX_setlowpass, or an effect filter): the filter node and
/// the filter. Skate 2 PDB layout (40 bytes).
struct LPFRCSTATE
{
    SFILTERNODE sfn;
    LPFRC lpf;
};

int SFILTER_lpfRC(void *pstate, int outputframes, void *psrcp, void *pdstp, int requester);
int SFILTER_createLPFRC(LPFRCSTATE *pls);
void SFILTER_modifyLPFRC(LPFRCSTATE *pls, int *pparams);

#endif // SFLPF_H
