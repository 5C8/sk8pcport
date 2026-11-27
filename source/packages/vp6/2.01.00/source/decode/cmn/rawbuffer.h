// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 raw bit buffer (RAW_BUFFER) the Huffman partition is written to and read from.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (28 vp6
/// modules include it), the layout is Skate 2's (vp6 2.02.01); it also declares the encoder's writer functions
/// (RawBuffer.c; that they were declared here is UNPROVEN).

#ifndef VP6_RAWBUFFER_H
#define VP6_RAWBUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

/// A bit buffer (16 bytes): byte position, bit offset in the current byte, the word being assembled and the data.
struct RAW_BUFFER
{
    unsigned int pos;
    int byte_bit_offset;
    unsigned int DataBlock;
    unsigned char *Buffer;
};

// RawBuffer.c (encoder): the raw bit writer.
void InitAddRawBitsToBuffer(RAW_BUFFER *buf, unsigned char *Buffer);
void AddRawBitsToBuffer(RAW_BUFFER *buf, UINT32 data, UINT32 bits);
void EndAddRawBitsToBuffer(RAW_BUFFER *buf);

#endif // VP6_RAWBUFFER_H
