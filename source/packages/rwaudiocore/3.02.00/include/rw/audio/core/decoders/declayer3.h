// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Layer3Dec, the MPEG layer 3 decoder ('MP30').
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from the
/// Skate 1 and Skate 2 PDB module file lists, the contents from rwaudiocore 2.11.00's header of the same name
/// (Burnout Headers); the types themselves are the Skate 1 PDB's.

#ifndef RW_AUDIO_CORE_DECODERS_DECLAYER3_H
#define RW_AUDIO_CORE_DECODERS_DECLAYER3_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/private/mpeg.h"

namespace rw {
namespace audio {
namespace core {

/// Decoder of MPEG layer 3 data.
class Layer3Dec : public Decoder, private CMpegLayer3Base
{
public:
    // In-class values (their storage comes from the first game unit that uses them, codegen.obj in the map): 'MP30',
    // and the samples of an MPEG-1 frame (sDecoderDesc's largest block).
    static const unsigned int GUID = ((static_cast<int>('M') << 24) | (static_cast<int>('P') << 16) | (static_cast<int>('3') << 8) | static_cast<int>('0'));
private:
    static const unsigned short LAYER3_BLOCKSAMPLES = 1152;
    static DecoderDesc sDecoderDesc;
    // 16-byte aligned (the reference's attribute), which makes Layer3Dec 12080 bytes as in the PDB.
    __declspec(align(16)) float mFrameBuf[2304];
    Bit_Reserve br;
    unsigned char *mpEncodedSample;
    int mRemainingSamples;
    unsigned char mReset;
    static float sLayer3SharedMemory[];

public:
    Layer3Dec(int);

    Layer3Dec();

    // 0x8317FA80
    virtual ~Layer3Dec()
    {
    }

    int Open(void *, int);

    static DecoderDesc *GetDecoderDesc();

private:
    /**
      \brief Instance size and alignment of the decoder (DecoderDesc::pGetSize).
      \param numChannels  Number of channels (unused).
      \param pAlignment   Receives the alignment of the instance.
      \return             The instance size.
    */
    // 0x83128A20
    static unsigned int GetSize(unsigned int numChannels, unsigned int *pAlignment)
    {
        (void)numChannels;
        *pAlignment = 16;
        return sizeof(Layer3Dec);
    }

    static bool CreateInstanceEvent(Decoder *);

    static void ReleaseEvent(Decoder *);

public:
    static int DecodeEvent(Decoder *, SampleBuffer *, int);

private:
    int Decode(float *);

    int OpenLayer();

    bool GetSideInfo();

    void GetScaleFactors(unsigned int, unsigned int);

    void GetLsfScaleData(int, int, unsigned char []);

    void GetLsfScaleFactors(int, int);

    void DecodeHuffman(int, int, float [], int);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODERS_DECLAYER3_H
