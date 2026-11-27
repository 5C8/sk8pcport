// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SndPlayer1: the code the sample player's run-time and processing files share (moving on to the
/// next request).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and AdvanceCurrentRequest's place come from the Skate 2 PDB (rwaudiocore 4.04.00,
/// sndplayer1shared.cpp:15); the code follows EAAudioCore's (sndplayer1process.cpp there).

#include "rw/audio/core/plugins/sndplayer1.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Moves on to the next request in the circular request array and resets the playback status to it (to an
  empty status when that request is not active).
*/
// 0x831623F0
void SndPlayer1::AdvanceCurrentRequest()
{
    mCurrentRequest++;

    if (mCurrentRequest == mMaxRequests)
        mCurrentRequest = 0;

    RequestInternal *pRequest = GetRequestInternal(mCurrentRequest);

    mCurrentRequestSamplesPlayed = 0;
    mCurrentRequestNumSamples = 0;

    if (IsRequestActive(pRequest->state))
    {
        mCurrentRequestSamplesPlayed = 0;
        mCurrentRequestHandle = pRequest->requestHandle;
        mCurrentRequestSampleRate = pRequest->sampleRate;
        mCurrentRequestNumSamples = pRequest->numSamples;
    }
}

} // namespace core
} // namespace audio
} // namespace rw
