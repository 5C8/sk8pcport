// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's 8-tap FIR low-pass filter (sflpffir8.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sflpffir8.h); the layout from the Skate 2 PDB, checked
/// against the 3.02.00 code.

#ifndef SFLPFFIR8_H
#define SFLPFFIR8_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sfir.h"

/// State of an FIR low-pass filter: the filter node and the FIR filter. Skate 2 PDB layout (88 bytes).
struct LPFSTATE
{
    SFILTERNODE sfn;
    SNDFIRSTATE fir;
};

int SFILTER_lpfFIR8(void *pstate, int frames, void *psrcp, void *pdstp, int requester);
int SFILTER_createLPFFIR8(LPFSTATE *pls);
void SFILTER_modifyLPFFIR8(LPFSTATE *pls, int *pparams);

#endif // SFLPFFIR8_H
