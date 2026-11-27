// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's time-stretch filter (stretch.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfstrtch.h); the layout from the Skate 2 PDB, checked
/// against the 3.02.00 code (SFILTER_timestretchinit, the 6196-byte allocation in MIX_playinit). Parameter names
/// of the Skate 2 PDB. Moved here from smixer.h (strip64).

#ifndef SFSTRTCH_H
#define SFSTRTCH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"

/// SFILTERNODE::priority of the time-stretch filter in the voice's chain (MIX_playinit; stretch.cpp passes it as a
/// frame count too). One definition for smixer.cpp and stretch.cpp, which the bulk unit compiles together.
enum
{
    kTimeStretchPriority = 200
};

/// State of a voice's time-stretch filter: the sample's side band data (window positions), the packet player the
/// voice belongs to (or -1), the stretch ratio and its accumulated error, the window size and the frames left in
/// the side band, the input and output windows with their fill levels, and a growable source buffer.
struct TIMESTRETCHSTATE
{
    SFILTERNODE sfn;
    unsigned char *psideband;
    int packetinstancehandle;
    float stretchratio;
    float sampleerror;
    int windowsize;
    int framesleft;
    int inputsamples;
    int outputsamples;
    int outputstart;
    float input[510];
    float output[1020];
    float *plocalsrc;
    int srcBufSize;
    int staticPingPongBufSize;
};

int SFILTER_timestretch(void *pstate, int outputframes, void *psrcpassed, void *pdstpassed, int);
void SFILTER_timestretchrestore(void *pstate);

/// Sets up a time-stretch filter on a sample's side band data.
int SFILTER_timestretchinit(TIMESTRETCHSTATE *ptss, unsigned char *psideband, int voice);

/// Sets the stretch ratio (0x1000 = 1.0).
void SFILTER_timestretchsetratio(TIMESTRETCHSTATE *ptss, int ratio);

#endif // SFSTRTCH_H
