// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's splitter filter (sfsplit.cpp): its state and functions.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfsplit.h); the layout from the Skate 2 PDB, checked against
/// the 3.02.00 code.

#ifndef SFSPLIT_H
#define SFSPLIT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfiltmisc.h"

/// State of a splitter filter, which hands its input's frames to two consumers: the filter node, the copy kept for
/// the second consumer and its size in frames, and the flags that pair the two requests (isempty: the next request
/// pulls new frames; mustempty: the copy was taken, so the request after it pulls new frames).
/// Skate 2 PDB layout (40 bytes).
struct SPLITSTATE
{
    SFILTERNODE sfn;
    void *pdatabuf;
    int sizebuf;
    short mustempty;
    short isempty;
};

int SFILTER_splitter(void *pstate, int frames, void *psrcp, void *pdstp, int requester);
void SFILTER_splitrestore(void *pstate);
int SFILTER_createSPLIT(SPLITSTATE *pss);

#endif // SFSPLIT_H
