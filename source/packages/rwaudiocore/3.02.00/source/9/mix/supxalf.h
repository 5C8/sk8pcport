// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for looped EA-XA samples (supxalf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\supxalf.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code. Parameter names of the Skate 2 PDB.

#ifndef SUPXALF_H
#define SUPXALF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

namespace Snd { class CEAXABLKDecf; }

/// State of a looped EA-XA unpacker: the decoder, the next frame, the loop (first and last frame) and its encoded
/// data, the platform version of the data, and the sample and sustain bookkeeping of data before platform version 2
/// (filled by SFILTER_unpackxalfinit, not read by the 3.02.00 unpacker).
struct UNPACKXALFSTATE
{
    SFILTERNODE sfn;
    Snd::CEAXABLKDecf *pDecoder;
    int curframe;
    int loopstart;
    int loopend;
    void *ploop;
    int platformver;
    unsigned char *psample;
    int totalframes;
    int startblockmet;
    int feddatabeforess;
    int sustainstart;
    int sustainend;
    float sustainstarts1;
    float sustainstarts2;
};

int SFILTER_unpackgetframexalf(void *pstate);
void SFILTER_unpackxalfrestore(void *pstate);
int SFILTER_unpackxalf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackxalfinit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SUPXALF_H
