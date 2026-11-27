// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pcm16LittleDec, the little-endian 16-bit PCM decoder ('P6L0').
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// EAAudioCore's header of the same name, the types themselves are the Skate 1 PDB's.

#ifndef RW_AUDIO_CORE_DECODERS_DECPCM16LITTLE_H
#define RW_AUDIO_CORE_DECODERS_DECPCM16LITTLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/// Decoder of little-endian 16-bit PCM data.
class Pcm16LittleDec : public Decoder
{
public:
    // In-class values (their storage comes from BB_runtime.rwaudiocore.obj in the map: no game unit uses it): 'P6L0'.
    static const unsigned int GUID = ((static_cast<int>('P') << 24) | (static_cast<int>('6') << 16) | (static_cast<int>('L') << 8) | static_cast<int>('0'));
private:
    static DecoderDesc sDecoderDesc;
    unsigned int mpSrc;
    int mRemainingSamples;

public:
    static DecoderDesc *GetDecoderDesc();

    static int DecodeEvent(Decoder *, SampleBuffer *, int);

private:
    /**
      \brief Instance size and alignment of the decoder (DecoderDesc::pGetSize).
      \param numChannels  Number of channels (unused).
      \param pAlignment   Receives the alignment of the instance.
      \return             The instance size.
    */
    // 0x831475B8
    static unsigned int GetSize(unsigned int numChannels, unsigned int *pAlignment)
    {
        (void)numChannels;
        *pAlignment = 16;
        return sizeof(Pcm16LittleDec);
    }

    static bool CreateInstanceEvent(Decoder *);

    // 0x831475C8
    void Reset()
    {
        mpSrc = 0;
        mRemainingSamples = 0;
    }

public:
    Pcm16LittleDec();

    virtual ~Pcm16LittleDec();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODERS_DECPCM16LITTLE_H
