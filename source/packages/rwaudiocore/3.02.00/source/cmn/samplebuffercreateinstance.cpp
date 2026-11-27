// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SampleBuffer::GetSize and CreateInstance: placement of a sample buffer in caller-supplied memory.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the parameter names come from samplebuffer.h (2.11.00 reference); file name from the Skate It 4.04.00 tree.

#include "rw/audio/core/samplebuffer.h"

namespace rw {
namespace audio {
namespace core {

/// Alignment CreateInstance needs for the SampleBuffer object itself.
enum { kSampleBufferAlignment = 16 };

/**
  \brief Returns the memory CreateInstance needs for the SampleBuffer object (the sample storage is passed in
         separately; 3.02 has no lock slots, so maxLocks is unused).
  \param numChannels  Number of channels (unused).
  \param maxLocks     Maximum simultaneous channel locks (unused).
  \param maxSamples   Samples per channel (unused).
  \param pAlignment   Receives the alignment the object memory needs.
  \param pSystem      Owning audio system (unused).
  \return             Size of the object in bytes.
*/
// 0x83147998
unsigned int SampleBuffer::GetSize(unsigned int numChannels, unsigned int maxLocks, unsigned int maxSamples, unsigned int *pAlignment, System *pSystem)
{
    (void)numChannels;
    (void)maxLocks;
    (void)maxSamples;
    (void)pSystem;
    *pAlignment = kSampleBufferAlignment;
    return sizeof(SampleBuffer);
}

/**
  \brief Builds an empty sample buffer in pMem over the caller's sample storage. mpTempStore is left as it is.
  \param numChannels  Number of channels.
  \param maxLocks     Maximum simultaneous channel locks (unused in 3.02).
  \param maxSamples   Samples per channel.
  \param pMem         Memory for the object (GetSize bytes, aligned as GetSize says).
  \param pStorage     Sample storage, CalculateStorageSize(numChannels, maxSamples) bytes.
  \param pSystem      Owning audio system.
  \return             The new buffer (pMem).
*/
// 0x831479A8
SampleBuffer *SampleBuffer::CreateInstance(unsigned int numChannels, unsigned int maxLocks, unsigned int maxSamples, void *pMem, void *pStorage, System *pSystem)
{
    (void)maxLocks;
    SampleBuffer *pThis = static_cast<SampleBuffer *>(pMem);
    // Store order as in DecoderExtended::CreateInstance, which inlines this function.
    pThis->mpSystem = pSystem;
    pThis->mNumSamples = 0;
    pThis->mMaxSamples = static_cast<unsigned short>(maxSamples);
    pThis->mNumChannels = static_cast<unsigned char>(numChannels);
    pThis->mpStorage = static_cast<float *>(pStorage);
    return pThis;
}

} // namespace core
} // namespace audio
} // namespace rw
