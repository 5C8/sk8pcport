// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Private Refpack constants shared by the rwcodec sources: the stream signature, the header flags
/// and the back-reference window limits.

#ifndef RW_CORE_CODEC_REFPACK_INTERNAL_H
#define RW_CORE_CODEC_REFPACK_INTERNAL_H

#ifdef _MSC_VER
#pragma once
#endif

// Refpack file signature
const unsigned short REF_SIG = 0x10fb;
const unsigned short REF_SIG_MASK = 0x3eff;
// Only short references (offsets below 16K) were used when compressing this data: streamed
// decompression needs a 16K window instead of 128K.
const unsigned short REF_HEADER_FLAG_SHORT_REFS = 0x4000;
// input file size is larger than 2^24; sizeof(size) field is 32 bits.
const unsigned short REF_HEADER_FLAG_SIZE32 = 0x8000;

const int MAX_LOOKBACK_SHORT = (16*1024)-1;
const int MAX_LOOKBACK_LONG = (128*1024)-1;

#endif
