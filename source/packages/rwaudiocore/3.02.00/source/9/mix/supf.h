// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for one-shot 16-bit PCM samples (supf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\supf.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code. Parameter names of the Skate 2 PDB.

#ifndef SUPF_H
#define SUPF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

/// State of a one-shot 16-bit PCM unpacker: the sample data, the next frame to unpack and the sample's length.
struct UNPACKFSTATE
{
    SFILTERNODE sfn;
    char *psample;
    unsigned int curframe;
    unsigned int totalframes;
};

int SFILTER_unpackfgetframe(void *pstate);
int SFILTER_unpackf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackfinit(void *pupsin, UNPACKINITPARAMS *pupip);

#endif // SUPF_H
