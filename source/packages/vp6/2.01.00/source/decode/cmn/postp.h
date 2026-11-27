// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 post-processing interface shared by the decoder and the encoder: so far the frame geometry
/// (FRAMEINFO_INSTANCE) and the border extension of borders.c.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (29 vp6
/// modules include it, borders.c and the callers of UpdateUMVBorder among them); which of postp.h and codec_common.h
/// (both included by borders.c) held FRAMEINFO_INSTANCE is UNPROVEN. The layout is Skate 2's (vp6 2.02.01), which
/// matches the member offsets UpdateUMVBorder uses.

#ifndef VP6_POSTP_H
#define VP6_POSTP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

/// Geometry of a reconstructed frame buffer (32 bytes): the byte offsets of the three planes' first visible pixel,
/// the frame size in 8x8 luma fragments, the plane strides and the width of the border around each plane (luma; the
/// chroma border is half of it) that UpdateUMVBorder fills so motion vectors may point outside the picture.
struct FRAMEINFO_INSTANCE
{
    unsigned int ReconYDataOffset;
    unsigned int ReconUDataOffset;
    unsigned int ReconVDataOffset;
    unsigned int HFragments;
    unsigned int VFragments;
    int YStride;
    int UVStride;
    unsigned int MVBorder;
};

void UpdateUMVBorder(FRAMEINFO_INSTANCE *pbi, unsigned char *DestReconPtr);

#endif // VP6_POSTP_H
