// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ClipFloats: clamps a buffer of float samples to a range (the generic loop; EAAudioCore's later version adds
/// an unrolled one for aligned buffers).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of Skate 2 / Skate It, and the names of the
/// locals are reconstructions.

#include "clipfloats.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Clamps each sample of the buffer to [min, max].
  \param pBuffer    The samples, clamped in place.
  \param min        Lowest value kept.
  \param max        Highest value kept.
  \param numFloats  Number of samples.
*/
// 0x8313DB70
inline void ClipFloatsImplementation(float *pBuffer, float min, float max, int numFloats)
{
    float *pEnd = pBuffer + numFloats;
    while (pBuffer < pEnd)
    {
        if (pBuffer[0] < min)
            pBuffer[0] = min;
        else if (pBuffer[0] > max)
            pBuffer[0] = max;

        pBuffer++;
    }
}

/**
  \brief Clamps each sample of the buffer to [min, max].
  \param pBuffer    The samples, clamped in place.
  \param min        Lowest value kept.
  \param max        Highest value kept.
  \param numFloats  Number of samples.
*/
// 0x8313DBB0
void ClipFloats(float *pBuffer, float min, float max, int numFloats)
{
    ClipFloatsImplementation(pBuffer, min, max, numFloats);
}

} // namespace core
} // namespace audio
} // namespace rw
