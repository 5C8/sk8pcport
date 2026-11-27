// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for streamed (packet) MPEG layer 3 data (sfupmpgp.cpp): its states and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfupmpgp.h); the layouts from the Skate 2 PDB, checked
/// against the 3.02.00 code. Parameter names follow the other unpackers' (Skate 2 PDB).

#ifndef SFUPMPGP_H
#define SFUPMPGP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

namespace Snd {

class CMpegL3DecF;

} // namespace Snd

/// Decoder of one MPEG stream, shared by the unpackers of a stereo stream's two channels: the CODA decoder, the
/// buffer the left channel's unpacker decodes the right channel into, and the frames each channel has taken
/// (requestdecoded, indexed by SFILTERNODE::requester; both reset once they are equal). refCount counts the
/// unpackers using it. Skate 2 PDB layout (20 bytes).
struct MPEGPDECODESTATE
{
    Snd::CMpegL3DecF *decoder;
    float *pRightBuf;
    int rightBufSize;
    unsigned short requestdecoded[2];
    int refCount;
};

/// State of a packet MPEG unpacker: its decoder, the sample channel and channel count of the stream, the current
/// packet's frames, the frames unpacked since the last call (handed back to the packet player), the packet player
/// and the current packet's data. Skate 2 PDB layout (56 bytes).
struct UNPACKMPEGPSTATE
{
    SFILTERNODE sfn;
    MPEGPDECODESTATE *pmdcs;
    unsigned char samplechan;
    unsigned char numchannels;
    char pad[2];
    int curframe;
    int totalframes;
    int prevframesunpacked;
    int packetinstancehandle;
    void *psample;
};

int SFILTER_unpackmpegp(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackmpegprestore(void *pstate);
void SFILTER_unpackmpegpinit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SFUPMPGP_H
