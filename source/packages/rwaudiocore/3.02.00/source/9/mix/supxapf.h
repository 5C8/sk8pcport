// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for streamed (packet) EA-XA (supxapf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\supxapf.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code. Parameter names of the Skate 2 PDB.

#ifndef SUPXAPF_H
#define SUPXAPF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

namespace Snd { class CEAXABLKDecf; }

/// State of a packet EA-XA unpacker: the decoder, the current packet's data, length and next frame, the platform
/// version, the packet player it reads from, the frames unpacked since the last call (handed back to the packet
/// player) and the sample channel.
struct UNPACKXAPFSTATE
{
    SFILTERNODE sfn;
    Snd::CEAXABLKDecf *pDecoder;
    unsigned char *psample;
    int totalframes;
    int curframe;
    int platformver;
    int packetinstancehandle;
    unsigned int prevframesunpacked;
    unsigned char samplechan;
    char pad[2];
};

void SFILTER_unpackxapfrestore(void *pstate);
int SFILTER_unpackxapf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackxapfinit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SUPXAPF_H
