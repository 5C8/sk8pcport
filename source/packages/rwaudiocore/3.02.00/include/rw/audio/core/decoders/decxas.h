// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::XasDec, the EA XAS ADPCM decoder ('Xas0').
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// rwaudiocore 2.11.00's header of the same name (Burnout Headers), the types themselves are the Skate 1 PDB's.

#ifndef RW_AUDIO_CORE_DECODERS_DECXAS_H
#define RW_AUDIO_CORE_DECODERS_DECXAS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/// Decoder of EA XAS ADPCM data.
class XasDec : public Decoder
{
public:
    // In-class values (their storage comes from codegen.obj in the map, the first game unit that uses them): 'Xas0' and the block sizes.
    static const unsigned int GUID = ((static_cast<int>('X') << 24) | (static_cast<int>('a') << 16) | (static_cast<int>('s') << 8) | static_cast<int>('0'));
private:
    static const unsigned char XAS_BLOCKSAMPLES = 32;
    static const unsigned char XAS_BLOCKBYTES = 19;
    static DecoderDesc sDecoderDesc;
    static const float sShiftMulLut[13];
    static const float sFilterPairs[4][2];
    unsigned char *mpEncodedSample;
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
    // 0x83128A60
    static unsigned int GetSize(unsigned int numChannels, unsigned int *pAlignment)
    {
        (void)numChannels;
        *pAlignment = sizeof(void *);
        return sizeof(XasDec);
    }

    static bool CreateInstanceEvent(Decoder *);

    static Decoder *CreateInstance(int, int *);

public:
    static int DecodeEvent(Decoder *, SampleBuffer *, int);

private:
    void Reset();

public:
    XasDec();

    virtual ~XasDec();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODERS_DECXAS_H
