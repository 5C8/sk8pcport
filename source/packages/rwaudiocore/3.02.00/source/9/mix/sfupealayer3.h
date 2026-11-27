// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for one-shot EA Layer 3 data (sfupealayer3.cpp): its states and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfupealayer3.h); the layouts from the Skate 2 PDB, checked
/// against the 3.02.00 code. Parameter names follow the other unpackers' (Skate 2 PDB).

#ifndef SFUPEALAYER3_H
#define SFUPEALAYER3_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

namespace Snd {

class CEALayer3DecF;

} // namespace Snd

/// Decoder of one one-shot EA Layer 3 sample, shared by the unpackers of a stereo sample's two channels: the CODA
/// decoder, the buffer the left channel's unpacker decodes the right channel into, the frames each channel has
/// taken (requestdecoded, indexed by SFILTERNODE::requester; both reset once they are equal), the sample's position
/// and length in frames, its channel count and the unpackers using it. Skate 2 PDB layout (28 bytes).
struct EALAYER3_DECODESTATE
{
    Snd::CEALayer3DecF *decoder;
    float *pRightBuf;
    int rightBufSize;
    unsigned short requestdecoded[2];
    int curframe;
    int totalframes;
    unsigned char numchannels;
    unsigned char refCount;
};

/// State of a one-shot EA Layer 3 unpacker: its filter node and the shared decode state. Skate 2 PDB layout
/// (32 bytes).
struct UNPACKEALAYER3STATE
{
    SFILTERNODE sfn;
    EALAYER3_DECODESTATE *pdecstate;
};

int SFILTER_unpackgetframeealayer3(void *pstate);
int SFILTER_unpackealayer3(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackealayer3restore(void *pstate);
void SFILTER_unpackealayer3init(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SFUPEALAYER3_H
