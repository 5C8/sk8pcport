// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for looped MicroTalk samples (supmutlf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\supmtlf.h, next to supmutlf.cpp); the layout from the Skate 2
/// PDB, checked against the 3.02.00 code. Parameter names of the Skate 2 PDB.

#ifndef SUPMTLF_H
#define SUPMTLF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

namespace Snd { class CMTBLKDecf; }

/// State of a looped MicroTalk unpacker: the decoder, the next frame, the loop (first and last frame) and the
/// loop's own encoded data, which the decoder is fed again each time the loop ends.
struct UNPACKMTLFSTATE
{
    SFILTERNODE sfn;
    Snd::CMTBLKDecf *pDecoder;
    int curframe;
    int loopstart;
    int loopend;
    void *ploop;
};

int SFILTER_unpackgetframemtlf(void *pstate);
void SFILTER_unpackmtlfrestore(void *pstate);
int SFILTER_unpackmtlf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackmtlfinit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SUPMTLF_H
