// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ComplexRingMod: the complex ring modulator plug-in's processing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and Process's place come from the Skate It and Skate 2 debug info (complexringmodprocess.cpp).
/// Names of locals are reconstructions.

#include <math.h>
#include "rw/audio/core/plugins/complexringmod.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Multiplies the source by a complex oscillator of the attribute's frequency, then swaps the buffers.
  With a two channel (complex) source x + iy, the outputs are y cos(theta) + x sin(theta) and
  x sin(theta) - y cos(theta), which shifts the spectrum by the oscillator frequency; with any other source, channel
  0 is multiplied by sin(theta). The phase runs on from frame to frame and is kept within +-2 pi.
  \param pPlugIn  The ring modulator plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x8315C180
BufferStatus ComplexRingMod::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    ComplexRingMod *pThis = static_cast<ComplexRingMod *>(pPlugIn);
    SampleBuffer *pSrcBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstBuffer = pMixer->GetDstSampleBuffer();

    // Phase step per sample in radians.
    float thetaIncrement = 0.0f;
    if (pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 != 0.0f)
    {
        thetaIncrement = pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 / pMixer->GetOutputSampleRate() * (2.0f * PI);
    }

    // The outputs are __restrict: the binary keeps the last phase in a register across the stores for the wrap
    // below, so the stores cannot alias the plug-in.
    unsigned int samplesLeft = MIXER_FRAME_SIZE;
    float *pSrcReal = pSrcBuffer->LockChannel(0);

    if (pThis->GetInputChannels() == 2)
    {
        float *pSrcImaginary = pSrcBuffer->LockChannel(1);
        float *__restrict pDst0 = pDstBuffer->LockChannel(0);
        float *__restrict pDst1 = pDstBuffer->LockChannel(1);
        do
        {
            float realPart = *pSrcReal * static_cast<float>(sin(pThis->mTheta));
            float imaginaryPart = static_cast<float>(cos(pThis->mTheta)) * *pSrcImaginary;
            pThis->mTheta += thetaIncrement;
            *pDst0 = imaginaryPart + realPart;
            *pDst1 = realPart - imaginaryPart;
            ++pSrcReal;
            ++pSrcImaginary;
            ++pDst0;
            ++pDst1;
        } while (--samplesLeft);
    }
    else
    {
        float *__restrict pDst = pDstBuffer->LockChannel(0);
        do
        {
            *pDst++ = static_cast<float>(sin(pThis->mTheta)) * *pSrcReal++;
            pThis->mTheta += thetaIncrement;
        } while (--samplesLeft);
    }

    // Keep the phase within +-2 pi so it does not lose precision.
    while (pThis->mTheta > 2.0f * PI)
    {
        pThis->mTheta -= 2.0f * PI;
    }
    while (pThis->mTheta < -(2.0f * PI))
    {
        pThis->mTheta += 2.0f * PI;
    }

    pMixer->SwapBuffers();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
