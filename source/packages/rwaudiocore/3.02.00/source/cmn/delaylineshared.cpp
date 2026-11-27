// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DelayLine members that both the set-up (delayline.cpp) and the processing
/// (delaylineprocess.cpp) use: reset and the pointers into a channel's row of the delay buffer.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of Skate 2 / Skate It, and the names of the
/// locals are reconstructions.

#include "rw/audio/core/private/delayline.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Starts the delay line over: no valid samples written, no cross-fade.
  \param delaySamples  The delay in samples.
*/
// 0x83142038
void DelayLine::Reset(int delaySamples)
{
    mCurrDelaySamples = delaySamples;
    mWrittenSamples = 0;
    mValidSamples = mSize;
    mZeroIndex = mOverflowSize;
    mIsCrossFade = false;
}

/**
  \brief Computes the pointers into one channel's row of the delay buffer.
  \param delayLine  Receives the pointers.
  \param channel    The channel.
  \param advance    Samples the zero-delay point is moved forward by.
*/
// 0x83142060
void DelayLine::CalcChannelPointers(DelayLine::ChannelPointers &delayLine, int channel, int advance)
{
    delayLine.pBegin = mpBuffer + channel * mSize;
    delayLine.pEnd = delayLine.pBegin + mSize;
    delayLine.pOverflow = delayLine.pEnd - mOverflowSize;
    delayLine.pDelayZero = delayLine.pBegin + (mZeroIndex + advance) % mSize + mOverflowSize;
}

/**
  \brief Returns the sample a delay back from the zero-delay point, wrapped into the row (the overflow area is
         not part of the ring).
  \param delayLine     The channel's row.
  \param delaySamples  The delay in samples.
  \return              The sample's address.
*/
// 0x831420E0
float *DelayLine::GetPointerToDelay(DelayLine::ChannelPointers &delayLine, int delaySamples)
{
    float *pDelay = delayLine.pDelayZero - delaySamples;
    if (pDelay < delayLine.pBegin || delayLine.pEnd <= pDelay)
        pDelay += mSize - mOverflowSize;
    return pDelay;
}

} // namespace core
} // namespace audio
} // namespace rw
