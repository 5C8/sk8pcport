// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for streamed (packet) 16-bit PCM (suppf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\suppf.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code. Parameter names of the Skate 2 PDB.

#ifndef SUPPF_H
#define SUPPF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

/// State of a packet 16-bit PCM unpacker: the current packet's data, length and next frame, the packet player and
/// sample channel it reads from, and the frames unpacked since the last call (handed back to the packet player).
struct UNPACKPFSTATE
{
    SFILTERNODE sfn;
    signed char *psample;
    int totalframes;
    int curframe;
    int packetinstancehandle;
    unsigned int prevframesunpacked;
    unsigned char samplechan;
    char pad[3];
};

int SFILTER_unpackpf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackpfinit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SUPPF_H
