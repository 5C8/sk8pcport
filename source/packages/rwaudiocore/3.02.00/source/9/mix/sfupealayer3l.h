// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for looped EA Layer 3 data (sfupealayer3l.cpp): its states and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfupealayer3l.h); the layouts from the Skate 2 PDB, checked
/// against the 3.02.00 code. Parameter names follow the other unpackers' (Skate 2 PDB).

#ifndef SFUPEALAYER3L_H
#define SFUPEALAYER3L_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

namespace Snd {

class CEALayer3DecF;

} // namespace Snd

/// Decoder of one looped EA Layer 3 sample, shared by the unpackers of a stereo sample's two channels: the CODA
/// decoder, the buffer the left channel's unpacker decodes the right channel into, the frames each channel has
/// taken (requestdecoded, indexed by SFILTERNODE::requester; both reset once they are equal) and the unpackers
/// using it. Skate 2 PDB layout (20 bytes).
struct EALAYER3L_DECODESTATE
{
    Snd::CEALayer3DecF *decoder;
    float *pRightBuf;
    int rightBufSize;
    unsigned short requestdecoded[2];
    int refCount;
};

/// State of a looped EA Layer 3 unpacker: its decode state, the frame position, the channel count, the loop's first
/// and last frame and the loop's data (where the decoder restarts). Skate 2 PDB layout (52 bytes).
struct UNPACKEALAYER3LSTATE
{
    SFILTERNODE sfn;
    EALAYER3L_DECODESTATE *pdecstate;
    int curframe;
    int numchannels;
    int loopstart;
    int loopend;
    unsigned char *ploop;
};

int SFILTER_unpackgetframeealayer3l(void *pstate);
int SFILTER_unpackealayer3l(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackealayer3lrestore(void *pstate);
void SFILTER_unpackealayer3linit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SFUPEALAYER3L_H
