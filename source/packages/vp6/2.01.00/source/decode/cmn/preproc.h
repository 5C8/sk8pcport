// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's input pre-processor (PreProcInstance): temporal and spatial noise filters applied to the source
/// frames before they are coded (preproc.c).
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it
/// (source\decode\cmn\preproc.h, listed by 15 vp6encode modules), the layout is Skate 2's (vp6 2.02.01; CP_INSTANCE
/// embeds it, at the same place in Skate 1); which functions it declared is UNPROVEN.

#ifndef VP6_PREPROC_H
#define VP6_PREPROC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

/// The pre-processor's state (20 bytes): the averaged previous frame, the count of frames filtered so far and the
/// reciprocal table that divides by the number of averaged frames (each with its unaligned allocation).
struct PreProcInstance
{
    unsigned char *frameBuffer;
    int frame;
    unsigned int *fixedDivide;
    unsigned char *frameBufferAlloc;
    unsigned int *fixedDivideAlloc;
};

/// The temporal filter in use (tempFilter_c).
extern void (*tempFilter)(PreProcInstance *ppi, unsigned char *s, unsigned char *d, int bytes, int strength);

void tempFilter_c(PreProcInstance *ppi, unsigned char *s, unsigned char *d, int bytes, int strength);
void DeletePreProc(PreProcInstance *ppi);
int InitPreProc(PreProcInstance *ppi, int FrameSize);
void spatialFilter_c(PreProcInstance *ppi, unsigned char *s, unsigned char *d, int width, int height, int pitch,
                     int strength);

#endif // VP6_PREPROC_H
