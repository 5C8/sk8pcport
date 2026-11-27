// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Constants of the EA XMA data format (block headers, XMA packets and frames) that EaXmaDec decodes.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name and the
/// constants come from rwaudiocore 2.11.00's header of the same name (Burnout Headers); EaXmaDec uses the same values.

#ifndef RW_AUDIO_CORE_DECODERS_EAXMAFILEFORMAT_H
#define RW_AUDIO_CORE_DECODERS_EAXMAFILEFORMAT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

// Each stereo pair's data in an EA XMA block starts with a 32-bit header word: the size of the pair's data
// including the header in the upper bits, the XMA decoder table in the low EAXMA_HEADER_DECODER_TABLE_BITS.
static const int EAXMA_HEADER_DECODER_TABLE_BITS = 2;
static const int EAXMA_HEADER_DECODER_TABLE_BITMASK = 0x03;

static const int EAXMA_TARGET_NUM_FRAMES_IN_A_CHUNK = 10;

// XMA packet header fields.
static const int XMA_PACKET_HEADER_BITS_AFTER_FRAMESEEK = 11;
static const int XMA_PACKET_HEADER_FRAMESIZE_BITS = 15;
static const int XMA_PACKET_HEADER_SIZE_BITS = 32;

static const int XMA_PACKET_SIZE_BYTES = 2048;

static const int XMA_NUM_SAMPLES_PER_FRAME = 512;
static const int XMA_NUM_SAMPLES_PER_SUBFRAME = 128;

// The XMA decoder outputs this many invalid samples at the start of a stream.
static const int XMA_INVALID_SAMPLES = 384;

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODERS_EAXMAFILEFORMAT_H
