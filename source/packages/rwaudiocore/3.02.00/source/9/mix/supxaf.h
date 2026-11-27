// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for one-shot EA-XA samples (supxaf.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\supxaf.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code. Parameter names of the Skate 2 PDB.

#ifndef SUPXAF_H
#define SUPXAF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"
#include "sunpack.h"

namespace Snd { class CEAXABLKDecf; }

/// State of a one-shot EA-XA unpacker: the decoder, the sample data, its length and the next frame.
struct UNPACKXAFSTATE
{
    SFILTERNODE sfn;
    Snd::CEAXABLKDecf *pDecoder;
    unsigned char *psample;
    int totalframes;
    int curframe;
};

int SFILTER_unpackgetframexaf(void *pstate);
void SFILTER_unpackxafrestore(void *pstate);
int SFILTER_unpackxaf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester);
void SFILTER_unpackxafinit(void *pstate, UNPACKINITPARAMS *pupip);

#endif // SUPXAF_H
