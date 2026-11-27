// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Types the VP6 decoder and encoder interfaces share: the frame configuration and the description of a
/// decoded (reconstructed) YUV 4:2:0 frame.
/// The vp6 libraries shipped without debug info, so this header was rebuilt from the binary and the Skate 2 PDB
/// (vp6 2.02.01): which public header held each type is an inference (UNPROVEN): these two are used by both the
/// decoder (PB_INSTANCE, VP6_GetYUVConfig) and the encoder (CP_INSTANCE).

#ifndef VP6_CODEC_COMMON_INTERFACE_H
#define VP6_CODEC_COMMON_INTERFACE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

/// Size and layout of the coded frames: PB_INSTANCE::Configuration (0x1B0 in this version: VP6_StartDecoder
/// stores the image width and height in the first two members; VP6_GetYUVConfig asserts Interlaced is clear).
struct CONFIG_TYPE
{
    unsigned int VideoFrameWidth;
    unsigned int VideoFrameHeight;
    int YStride;
    int UVStride;
    unsigned int Interlaced;
};

/// A YUV 4:2:0 frame buffer (40 bytes): plane sizes and strides (the chroma planes half the luma size in each
/// direction), the first visible pixel of each plane and the start of the luma allocation, borders included.
/// VP6_GetYUVConfig fills it for the last decoded frame.
struct YUV_BUFFER_CONFIG
{
    int YWidth;
    int YHeight;
    int YStride;
    int UVWidth;
    int UVHeight;
    int UVStride;
    char *YBuffer;
    char *UBuffer;
    char *VBuffer;
    char *YBufferStart;
};

#endif // VP6_CODEC_COMMON_INTERFACE_H
