// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's amplifier filter (sfamplf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfamplf.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code.

#ifndef SFAMPLF_H
#define SFAMPLF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"

/// State of an amplifier filter: the filter node and the gain. Skate 2 PDB layout (32 bytes).
struct AMPLFSTATE
{
    SFILTERNODE sfn;
    float gain;
};

int SFILTER_amplf(void *pstate, int frames, void *psrcp, void *pdstp, int requester);
int SFILTER_createAMPLF(AMPLFSTATE *pas);
void SFILTER_modifyAMPLF(AMPLFSTATE *pas, int *pparams);

#endif // SFAMPLF_H
