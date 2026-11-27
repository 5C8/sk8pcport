// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for streamed (packet) EA Layer 3 data (sfupealayer3p.cpp): its states and
/// functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfupealayer3p.h); the layouts from the Skate 2 PDB, checked
/// against the 3.02.00 code. Parameter names follow the other unpackers' (Skate 2 PDB).

#ifndef SFUPEALAYER3P_H
#define SFUPEALAYER3P_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

namespace Snd {

class CEALayer3DecF;

} // namespace Snd

/// Decoder of one EA Layer 3 stream, shared by the unpackers of a stereo stream's two channels: the CODA decoder,
/// the buffer the left channel's unpacker decodes the right channel into, the frames each channel has taken
/// (requestdecoded, indexed by SFILTERNODE::requester; both reset once the first two are equal) and the unpackers
/// using it. Skate 2 PDB layout (28 bytes).
struct EALAYER3P_DECODESTATE
{
    Snd::CEALayer3DecF *decoder;
    float *pRightBuf;
    int rightBufSize;
    unsigned short requestdecoded[6];
    int refCount;
};

/// State of a packet EA Layer 3 unpacker: its decode state, the current packet's frames, the frames unpacked since
/// the last call (handed back to the packet player), the packet player, the current packet's data, and the channel
/// count and sample channel of the stream. Skate 2 PDB layout (56 bytes).
struct UNPACKEALAYER3PSTATE
{
    SFILTERNODE sfn;
    EALAYER3P_DECODESTATE *pdecstate;
    int totalframes;
    int curframe;
    int prevframesunpacked;
    int packetinstancehandle;
    unsigned char *psample;
    unsigned char numchannels;
    unsigned char samplechan;
    char pad[2];
};

int SFILTER_unpackealayer3p(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackealayer3prestore(void *pstate);
void SFILTER_unpackealayer3pinit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SFUPEALAYER3P_H
