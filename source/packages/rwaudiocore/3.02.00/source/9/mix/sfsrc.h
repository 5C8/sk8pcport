// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's source filter (sfsrc.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfsrc.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code.

#ifndef SFSRC_H
#define SFSRC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"

/// State of a source filter, the input of a software effect graph (sfxrevc.cpp): the filter node and the read
/// position in the effect bus's send buffer. Skate 2 PDB layout (32 bytes).
struct SRCSTATE
{
    SFILTERNODE sfn;
    float *pdata;
};

int SFILTER_src(void *pstate, int frames, void *psrcp, void *pdstp, int requester);
void SFILTER_initSOURCE(SRCSTATE *pss, void *pdata);
int SFILTER_createSOURCE(SRCSTATE *pss);

#endif // SFSRC_H
