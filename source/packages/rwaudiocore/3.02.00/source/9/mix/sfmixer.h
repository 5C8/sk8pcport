// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's mixer filter (sfmixer.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfmixer.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code.

#ifndef SFMIXER_H
#define SFMIXER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"

/// State of a mixer filter, which adds the outputs of its two inputs (pfnnext and pfnnext2): the filter node and
/// the buffer the second input is filtered into. Skate 2 PDB layout (36 bytes).
struct MIXERSTATE
{
    SFILTERNODE sfn;
    float *ptempbuf;
    int tempbufframes;
};

int SFILTER_mixer(void *pstate, int frames, void *psrcp, void *pdstp, int requester);
void SFILTER_mixerrestore(void *pstate);
int SFILTER_createMIX(MIXERSTATE *pms);

#endif // SFMIXER_H
