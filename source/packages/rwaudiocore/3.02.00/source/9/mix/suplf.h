// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for looped 16-bit PCM samples (suplf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\suplf.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code. Parameter names of the Skate 2 PDB.

#ifndef SUPLF_H
#define SUPLF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

/// State of a looped 16-bit PCM unpacker: the sample data, the next frame to unpack and the sustain loop (first
/// and last frame) it repeats.
struct UNPACKLFSTATE
{
    SFILTERNODE sfn;
    char *psample;
    unsigned int curframe;
    unsigned int sustainstart;
    unsigned int sustainend;
};

int SFILTER_unpacklfgetframe(void *pstate);
int SFILTER_unpacklf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpacklfinit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SUPLF_H
