// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for streamed (packet) MicroTalk (supmutpf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\supmtpf.h, next to supmutpf.cpp); the layout from the Skate 2
/// PDB, checked against the 3.02.00 code. Parameter names of the Skate 2 PDB.

#ifndef SUPMTPF_H
#define SUPMTPF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

namespace Snd { class CMTBLKDecf; }

/// State of a packet MicroTalk unpacker: the current packet's data and length, the packet player it reads from, the
/// frames unpacked since the last call (handed back to the packet player), the frames decoded from the current
/// packet, the platform version, the decoder and the sample channel.
struct UNPACKMTPFSTATE
{
    SFILTERNODE sfn;
    unsigned char *psample;
    int totalframes;
    int packetinstancehandle;
    unsigned int prevframesunpacked;
    unsigned short curframe;
    int platformver;
    Snd::CMTBLKDecf *pDecoder;
    unsigned char samplechan;
    char pad[3];
};

void SFILTER_unpackmtpfrestore(void *pstate);
int SFILTER_unpackmtpf(void *pstate, int framestoup, void *psrcpassed, void *pdstpassed, int requester);
void SFILTER_unpackmtpfinit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SUPMTPF_H
