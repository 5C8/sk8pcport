// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pcm16BigDec, the big-endian 16-bit PCM decoder ('P6B0').
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// rwaudiocore 2.11.00's header of the same name (Burnout Headers), the types themselves are the Skate 1 PDB's.

#ifndef RW_AUDIO_CORE_DECODERS_DECPCM16BIG_H
#define RW_AUDIO_CORE_DECODERS_DECPCM16BIG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/// Decoder of big-endian 16-bit PCM data.
class Pcm16BigDec : public Decoder
{
public:
    // In-class values (their storage comes from codegen.obj in the map, the first game unit that uses them): 'P6B0'.
    static const unsigned int GUID = ((static_cast<int>('P') << 24) | (static_cast<int>('6') << 16) | (static_cast<int>('B') << 8) | static_cast<int>('0'));
private:
    static DecoderDesc sDecoderDesc;
    unsigned int mpSrc;
    int mRemainingSamples;

public:
    static DecoderDesc *GetDecoderDesc();

private:
    /**
      \brief Instance size and alignment of the decoder (DecoderDesc::pGetSize).
      \param numChannels  Number of channels (unused).
      \param pAlignment   Receives the alignment of the instance.
      \return             The instance size.
    */
    // 0x83128A30
    static unsigned int GetSize(unsigned int numChannels, unsigned int *pAlignment)
    {
        (void)numChannels;
        *pAlignment = 16;
        return sizeof(Pcm16BigDec);
    }

    static bool CreateInstanceEvent(Decoder *);

    static int GetSeekLeadSamples();

public:
    static int DecodeEvent(Decoder *, SampleBuffer *, int);

private:
    void Reset();

public:
    Pcm16BigDec();

    virtual ~Pcm16BigDec();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODERS_DECPCM16BIG_H
