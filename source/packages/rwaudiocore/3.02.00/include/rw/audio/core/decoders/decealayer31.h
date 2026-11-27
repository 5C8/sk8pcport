// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::EaLayer31Dec, the EA Layer 3 (version 3.1) decoder ('EL31') on the mpegcommon core.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from the
/// Skate 1 and Skate 2 PDB module file lists, the contents from rwaudiocore 2.11.00's header of the same name
/// (Burnout Headers); the types themselves are the Skate 1 PDB's.

#ifndef RW_AUDIO_CORE_DECODERS_DECEALAYER31_H
#define RW_AUDIO_CORE_DECODERS_DECEALAYER31_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/private/mpegcommon.h"

namespace rw {
namespace audio {
namespace core {

/// Decoder of EA layer 3 version 1 data (one EALayer3Core per channel pair).
class EaLayer31Dec : public Decoder
{
public:
    // In-class values (sDecoderDesc is static data built from them): 'EL31', and the samples of one granule.
    static const unsigned int GUID = ((static_cast<int>('E') << 24) | (static_cast<int>('L') << 16) | (static_cast<int>('3') << 8) | static_cast<int>('1'));
private:
    static const unsigned short EALAYER3_BLOCKSAMPLES = 576;
    static DecoderDesc sDecoderDesc;
    EALayer3Core *mpLoadedEALayer3Core;
    unsigned char *mpEncodedSample;
    EALayer3Core **mppEaLayer3Core;
    int mRemainingSamples;
    int mTotalChannels;
    int mNumEaLayer3CoreInstances;
    int mLatency;
    int mSkipSamples;
    bool mNewFeed;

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

    void SkipBlocks();

    int DecodeSpecialBlock(unsigned char *, float **, EALayer3Core *);

    int DecodeGranule(unsigned char *, float **, EALayer3Core *, int *, int *, int *);

    EALayer3Core *LoadEALayer3Core(void *, void *, int);

    void SaveEALayer3Core(void *, void *, int);

public:
    EaLayer31Dec();

    virtual ~EaLayer31Dec();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODERS_DECEALAYER31_H
