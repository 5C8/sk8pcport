// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for one-shot MicroTalk samples (supmutf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\supmtf.h, next to supmutf.cpp); the layout from the Skate 2
/// PDB, checked against the 3.02.00 code. Parameter names of the Skate 2 PDB.

#ifndef SUPMTF_H
#define SUPMTF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

namespace Snd { class CMTBLKDecf; }

/// State of a one-shot MicroTalk unpacker: the sample's length, the next frame, the platform version of the data and
/// the MicroTalk decoder.
struct UNPACKMTFSTATE
{
    SFILTERNODE sfn;
    unsigned int totalframes;
    unsigned int curframe;
    int platformver;
    Snd::CMTBLKDecf *pDecoder;
};

int SFILTER_unpackgetframemtf(void *pstate);
void SFILTER_unpackmtfrestore(void *pstate);
int SFILTER_unpackmtf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackmtfinit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SUPMTF_H
