// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pcm16BigEnc, the encoder to big-endian 16-bit PCM data: registration record, creation, Encode
/// and Flush.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB names encpcm16big.cpp (rwaudiocore 4.04.00); the code follows EAAudioCore's encpcm16big.cpp
/// (the newer Encode/Flush take an extra numSamplesOut and assert their pointers; this version does not).

#include "rw/audio/core/encoders/encpcm16big.h"
#include "rw/audio/core/system.h"
#include "../extern/endian.h"

namespace rw {
namespace audio {
namespace core {

/// Registration record of the encoder (EncoderRegistry): no latency, no seek data, seekable.
EncoderDesc Pcm16BigEnc::sEncoderDesc =
{
    GUID,
    CreateInstance,
    0,
    // max latency
    0,
    // seek data version
    0,
    // seeking support
    true
};

/**
  \brief Returns the encoder's registration record.
*/
// 0x83159FB8
EncoderDesc *Pcm16BigEnc::GetEncoderDesc()
{
    return &sEncoderDesc;
}

/**
  \brief Creates an encoder instance (EncoderDesc::CreateInstance).
  \param numChannels  Number of interleaved channels.
  \param sampleRate   Sample rate in Hz.
  \param pSystem      The system whose allocator is used.
  \return             The encoder, or NULL when out of memory.
*/
// 0x83181020
Encoder *Pcm16BigEnc::CreateInstance(int numChannels, int sampleRate, System *pSystem)
{
    Pcm16BigEnc *pThis;
    pSystem->New2(&pThis, 0);

    if (!pThis)
        return 0;

    // VBR and CBR do not matter in this encoder; 16-bit samples are 2 bytes each.
    pThis->mAverageDataRate = 2 * static_cast<float>(sampleRate * numChannels);
    pThis->mVbrQuality = 0.0f;
    pThis->mCbrRate = 4000;

    return pThis;
}

/**
  \brief Converts interleaved float samples to interleaved big-endian 16-bit samples (no clipping).
  \param pSrc            Interleaved source samples.
  \param pDst            Receives the 16-bit data.
  \param numSamplesIn    Number of samples per channel.
  \param pBytesEncoded   Receives the number of bytes written.
  \param pSeekData       Not used.
  \param pSeekDataBytes  Receives 0 (no private seek data), if not NULL.
  \return                numSamplesIn.
*/
// 0x831810D8
int Pcm16BigEnc::Encode(float *pSrc, unsigned char *pDst, int numSamplesIn, int *pBytesEncoded, void *,
                        int *pSeekDataBytes)
{
    short *pShortDst = reinterpret_cast<short *>(pDst);
    int totalSamples = GetChannels() * numSamplesIn;

    for (int sample = 0; sample < totalSamples; sample++)
    {
        short value = static_cast<short>(*pSrc++ * 32767.0f);
        ENDIAN::PutB(*pShortDst++, value);
    }

    // Two bytes per sample.
    *pBytesEncoded = 2 * totalSamples;

    // This codec does not produce private seek data.
    if (pSeekDataBytes)
        *pSeekDataBytes = 0;

    return numSamplesIn;
}

/**
  \brief Flushes the encoder: nothing to do, it keeps no residue.
  \param pDst            Not used.
  \param pBytesEncoded   Receives 0.
  \param pSeekData       Not used.
  \param pSeekDataBytes  Receives 0 (no private seek data), if not NULL.
  \return                0 (no samples encoded).
*/
// 0x83159FC8
int Pcm16BigEnc::Flush(unsigned char *, int *pBytesEncoded, void *, int *pSeekDataBytes)
{
    *pBytesEncoded = 0;

    // This codec does not produce private seek data.
    if (pSeekDataBytes)
        *pSeekDataBytes = 0;

    return 0;
}

} // namespace core
} // namespace audio
} // namespace rw
