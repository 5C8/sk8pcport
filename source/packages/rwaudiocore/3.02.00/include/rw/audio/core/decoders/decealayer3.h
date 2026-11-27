// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::EaLayer3Dec, the EA Layer 3 (version 3.0) decoder ('EL30'), which decodes through the
/// HELPER_ copy of the CODA MPEG decoder (private/coda_ealayer30.h).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from the
/// Skate 1 and Skate 2 PDB module file lists, the contents from rwaudiocore 2.11.00's header of the same name
/// (Burnout Headers); the types themselves are the Skate 1 PDB's.

#ifndef RW_AUDIO_CORE_DECODERS_DECEALAYER3_H
#define RW_AUDIO_CORE_DECODERS_DECEALAYER3_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/// Decoder of EA layer 3 data (through a helper decoder).
class EaLayer3Dec : public Decoder
{
public:
    // In-class values (their storage comes from the first game unit that uses them, codegen.obj in the map): 'EL30',
    // and the samples of one granule.
    static const unsigned int GUID = ((static_cast<int>('E') << 24) | (static_cast<int>('L') << 16) | (static_cast<int>('3') << 8) | static_cast<int>('0'));
private:
    static const unsigned short EALAYER3_BLOCKSAMPLES = 576;
    static DecoderDesc sDecoderDesc;
    void *mpHelperDecoder;
    unsigned char *mpEncodedSample;
    int mRemainingSamples;

public:
    static DecoderDesc *GetDecoderDesc();

private:
    static unsigned int GetSize(unsigned int, unsigned int *);

    static bool CreateInstanceEvent(Decoder *);

    static void ReleaseEvent(Decoder *);

public:
    static int DecodeEvent(Decoder *, SampleBuffer *, int);

private:
    void Reset();

public:
    EaLayer3Dec();

    virtual ~EaLayer3Dec();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODERS_DECEALAYER3_H
