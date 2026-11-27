// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's 8-tap FIR high-pass filter (sfhpffir8.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfhpffir8.h); the layout from the Skate 2 PDB, checked
/// against the 3.02.00 code.

#ifndef SFHPFFIR8_H
#define SFHPFFIR8_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sfir.h"

/// State of an FIR high-pass filter: the filter node and the FIR filter. Skate 2 PDB layout (88 bytes).
struct HPFSTATE
{
    SFILTERNODE sfn;
    SNDFIRSTATE fir;
};

int SFILTER_hpfFIR8(void *pstate, int frames, void *psrcp, void *pdstp, int requester);
int SFILTER_createHPFFIR8(HPFSTATE *phs);
void SFILTER_modifyHPFFIR8(HPFSTATE *phs, int *pparams);

#endif // SFHPFFIR8_H
