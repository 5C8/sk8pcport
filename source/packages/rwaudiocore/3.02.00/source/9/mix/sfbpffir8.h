// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's 8-tap FIR band-pass filter (sfbpffir8.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfbpffir8.h); the layout from the Skate 2 PDB, checked
/// against the 3.02.00 code.

#ifndef SFBPFFIR8_H
#define SFBPFFIR8_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sfir.h"

/// State of an FIR band-pass filter: the filter node and the FIR filter. Skate 2 PDB layout (88 bytes).
struct BPFSTATE
{
    SFILTERNODE sfn;
    SNDFIRSTATE fir;
};

int SFILTER_bpfFIR8(void *pstate, int frames, void *psrcp, void *pdstp, int requester);
int SFILTER_createBPFFIR8(BPFSTATE *pbs);
void SFILTER_modifyBPFFIR8(BPFSTATE *pbs, int *pparams);

#endif // SFBPFFIR8_H
