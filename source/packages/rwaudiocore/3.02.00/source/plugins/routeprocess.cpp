// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Route: the route plug-in's processing (mixes a range of the voice's channels into a submix).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB file list (rwaudiocore 4.04.00).

#include "rw/audio/core/plugins/route.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"
#include "../cmn/mixwithgain.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Mixes the routed source channels into the connected submix's buffer (one mixer frame per channel from the
  target channel on), keeping each channel's last sample as its declick value. The signal itself passes unchanged.
  \param pPlugIn  The route plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x831612A8
BufferStatus Route::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    Route *pThis = static_cast<Route *>(pPlugIn);

    if (pThis->mSubMixConnector.GetNumSubMixChannels())
    {
        SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
        float *pDst = pThis->mSubMixConnector.GetSubMixBuffer() + pThis->mTargetStartChannel * MIXER_FRAME_SIZE;

        for (unsigned int i = 0; i < pThis->mNumChannels; i++)
        {
            float *pSrc = pSrcSampleBuffer->LockChannel(pThis->mSourceStartChannel + i);
            MixWithGain(pDst, pSrc, 1.0f, MIXER_FRAME_SIZE);
            pDst += MIXER_FRAME_SIZE;
            pThis->mDeClickValue[pThis->mTargetStartChannel + i] = pSrc[MIXER_FRAME_SIZE - 1];
        }
    }

    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
