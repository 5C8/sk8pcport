// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's echo filter (sfecho.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfecho.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code.

#ifndef SFECHO_H
#define SFECHO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"

/// State of an echo filter: the filter node, the delay line (16-byte aligned inside its allocation), the current
/// position in it and its length in frames, and the feedback level and its negation (the output's all-pass term).
/// Skate 2 PDB layout (52 bytes).
struct ECHOSTATE
{
    SFILTERNODE sfn;
    float *pdelaybuf;
    float *punaligneddelaybuf;
    int sampleindex;
    int bufsamples;
    float fblevels;
    float fbneglevels;
};

int SFILTER_echo(void *pstate, int frames, void *psrcp, void *pdstp, int requester);
void SFILTER_echorestore(void *pstate);
int SFILTER_createECHO(ECHOSTATE *pes);
void SFILTER_modifyECHO(ECHOSTATE *pes, int *pparams);

#endif // SFECHO_H
