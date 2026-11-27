// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pan2D: the 2D surround panner plug-in's level computation and processing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name is a reconstruction (UNPROVEN, see pan2d.cpp): this code follows pan2d1toolside.cpp's in the
/// alphabetical emission run. The levels are kept in the order FL, FR, RL, RR, C, LFE; the output channels are FL, FR
/// (stereo), FL, FR, RL, RR (quad) or FL, C, FR, RL, RR, LFE (5.1).

#include <math.h>
#include "rw/audio/core/plugins/pan2d.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"
#include "../cmn/copywithgain.h"

namespace rw {
namespace audio {
namespace core {

/// Degrees to radians (pi / 180), and 1 / (2 pi).
#define PAN2D_DEG_TO_RAD 0.017453292f
#define PAN2D_INV_TWO_PI 0.15915494f

/// Indexes of mLevel / mR0Level.
enum
{
    kPan2DFrontLeft = 0,
    kPan2DFrontRight = 1,
    kPan2DRearLeft = 2,
    kPan2DRearRight = 3,
    kPan2DCenter = 4,
    kPan2DLfe = 5
};

/**
  \brief Computes the speaker levels of a source with no radius (heard evenly from all around): the front pair, the
  rear pair and, with 5.1 output, the center, normalized to unit power.
*/
// 0x8315F658
void Pan2D::ComputeZeroRadiusLevels()
{
    float center = 0.0f;
    if (GetOutputChannels() == 6)
        center = mAttribute[ATTRIBUTE_SETCENTERLEVEL].f32;

    float front = (1.0f - center) / mFrontProjection;
    float rear = 1.0f / mRearProjection;
    float normalization = 1.0f / sqrtf(front * front * 2.0f + rear * rear * 2.0f + center * center);

    mR0Level[kPan2DFrontRight] = normalization * front;
    mR0Level[kPan2DFrontLeft] = normalization * front;
    mR0Level[kPan2DRearRight] = normalization * rear;
    mR0Level[kPan2DCenter] = normalization * center;
    mR0Level[kPan2DRearLeft] = normalization * rear;
}

/**
  \brief Computes the speaker levels from the attributes. Stereo pans with a sine law. Otherwise the source is a mix
  of the zero radius levels (weight sqrt(1 - radius^2)) and of the two speakers of its quadrant (weight radius; in the
  front quadrant with 5.1 output the center takes the common part of the front pair, scaled by the center level), and
  the result is normalized to unit power and scaled by the main level.
*/
// 0x8315F6D8
void Pan2D::ComputeLevels()
{
    unsigned int numChannels = GetOutputChannels();
    float azimuth = mAttribute[ATTRIBUTE_SETAZIMUTH].f32 * PAN2D_DEG_TO_RAD;
    float radius = mAttribute[ATTRIBUTE_SETRADIUS].f32;
    float centerLevel = mAttribute[ATTRIBUTE_SETCENTERLEVEL].f32;
    float mainLevel = mAttribute[ATTRIBUTE_SETMAINLEVEL].f32;
    float lfeLevel = mAttribute[ATTRIBUTE_SETLFELEVEL].f32;

    if (numChannels == 2)
    {
        float pan = (static_cast<float>(sin(azimuth)) + 1.0f) * 0.5f;
        mLevel[kPan2DFrontLeft] = sqrtf(1.0f - pan) * mainLevel;
        mLevel[kPan2DFrontRight] = sqrtf(pan) * mainLevel;
        return;
    }

    mLevel[kPan2DLfe] = lfeLevel;

    // The diffuse part.
    float diffuse = sqrtf(1.0f - radius * radius);
    mLevel[kPan2DFrontLeft] = mR0Level[kPan2DFrontLeft] * diffuse;
    mLevel[kPan2DFrontRight] = mR0Level[kPan2DFrontRight] * diffuse;
    mLevel[kPan2DRearLeft] = mR0Level[kPan2DRearLeft] * diffuse;
    mLevel[kPan2DRearRight] = mR0Level[kPan2DRearRight] * diffuse;
    mLevel[kPan2DCenter] = mR0Level[kPan2DCenter] * diffuse;

    // The direction measured from the front left speaker, wrapped to [0, 2 pi), then back relative to straight ahead.
    float turns = (azimuth + mFrontAngle) * PAN2D_INV_TWO_PI;
    float angle = (turns - static_cast<float>(floor(turns))) * (2.0f * PI) - mFrontAngle;
    float sinAngle = static_cast<float>(sin(angle));
    float cosAngle = static_cast<float>(cos(angle));

    if (angle < mFrontAngle)
    {
        // Front quadrant: front left and front right, with the center between them.
        float left = mXform[0][0][0] * sinAngle + mXform[0][0][1] * cosAngle;
        float right = mXform[0][1][0] * sinAngle + mXform[0][1][1] * cosAngle;
        float center = 0.0f;

        if (numChannels == 6)
        {
            center = (left < right ? left : right) * centerLevel;
            left -= center;
            right -= center;
            center = mFrontProjection * center;
        }

        float normalization = 1.0f / sqrtf(right * right + center * center + left * left);
        right *= normalization;
        left *= normalization;
        center *= normalization;

        mLevel[kPan2DFrontLeft] += left * radius;
        mLevel[kPan2DFrontRight] += right * radius;
        mLevel[kPan2DCenter] += center * radius;
    }
    else if (angle < mRearAngle)
    {
        // Right quadrant: front right and rear right.
        float start = mXform[1][0][0] * sinAngle + mXform[1][0][1] * cosAngle;
        float end = mXform[1][1][0] * sinAngle + mXform[1][1][1] * cosAngle;
        float normalization = 1.0f / sqrtf(start * start + end * end);

        mLevel[kPan2DFrontRight] += start * normalization * radius;
        mLevel[kPan2DRearRight] += end * normalization * radius;
    }
    else if (angle < 2.0f * PI - mRearAngle)
    {
        // Rear quadrant: rear right and rear left.
        float start = mXform[2][0][0] * sinAngle + mXform[2][0][1] * cosAngle;
        float end = mXform[2][1][0] * sinAngle + mXform[2][1][1] * cosAngle;
        float normalization = 1.0f / sqrtf(start * start + end * end);

        mLevel[kPan2DRearRight] += start * normalization * radius;
        mLevel[kPan2DRearLeft] += end * normalization * radius;
    }
    else
    {
        // Left quadrant: rear left and front left.
        float start = mXform[3][0][0] * sinAngle + mXform[3][0][1] * cosAngle;
        float end = mXform[3][1][0] * sinAngle + mXform[3][1][1] * cosAngle;
        float normalization = 1.0f / sqrtf(start * start + end * end);

        mLevel[kPan2DRearLeft] += start * normalization * radius;
        mLevel[kPan2DFrontLeft] += end * normalization * radius;
    }

    // Unit power, then the main level.
    float normalization = 1.0f / sqrtf(mLevel[kPan2DCenter] * mLevel[kPan2DCenter]
                                       + mLevel[kPan2DRearRight] * mLevel[kPan2DRearRight]
                                       + mLevel[kPan2DFrontRight] * mLevel[kPan2DFrontRight]
                                       + mLevel[kPan2DFrontLeft] * mLevel[kPan2DFrontLeft]
                                       + mLevel[kPan2DRearLeft] * mLevel[kPan2DRearLeft]);
    normalization *= mainLevel;

    mLevel[kPan2DFrontRight] *= normalization;
    mLevel[kPan2DFrontLeft] *= normalization;
    mLevel[kPan2DRearLeft] *= normalization;
    mLevel[kPan2DRearRight] *= normalization;
    mLevel[kPan2DCenter] *= normalization;
}

/**
  \brief Copies the mono source into the output channels, each ramping from its old level to its new one over the
  declick frame.
  \param pDstSampleBuffer  The destination buffer.
  \param pSrcSampleBuffer  The mono source buffer.
  \param oldLevels         The levels of the previous frame (mLevel's order).
*/
// 0x8315FA40
void Pan2D::RampPanOutput(SampleBuffer *pDstSampleBuffer, SampleBuffer *pSrcSampleBuffer, float oldLevels[])
{
    unsigned int numChannels = GetOutputChannels();
    float increment[6];

    for (unsigned int i = 0; i < numChannels; i++)
        increment[i] = (mLevel[i] - oldLevels[i]) * (1.0f / static_cast<float>(GAIN_DECLICK_FRAME_SIZE));

    float *pSrc = pSrcSampleBuffer->LockChannel(0);

    if (numChannels == 6)
    {
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(0), pSrc, oldLevels[kPan2DFrontLeft],
            increment[kPan2DFrontLeft], MIXER_FRAME_SIZE);
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(1), pSrc, oldLevels[kPan2DCenter],
            increment[kPan2DCenter], MIXER_FRAME_SIZE);
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(2), pSrc, oldLevels[kPan2DFrontRight],
            increment[kPan2DFrontRight], MIXER_FRAME_SIZE);
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(3), pSrc, oldLevels[kPan2DRearLeft],
            increment[kPan2DRearLeft], MIXER_FRAME_SIZE);
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(4), pSrc, oldLevels[kPan2DRearRight],
            increment[kPan2DRearRight], MIXER_FRAME_SIZE);
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(5), pSrc, oldLevels[kPan2DLfe],
            increment[kPan2DLfe], MIXER_FRAME_SIZE);
    }
    else if (numChannels == 4)
    {
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(0), pSrc, oldLevels[kPan2DFrontLeft],
            increment[kPan2DFrontLeft], MIXER_FRAME_SIZE);
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(1), pSrc, oldLevels[kPan2DFrontRight],
            increment[kPan2DFrontRight], MIXER_FRAME_SIZE);
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(2), pSrc, oldLevels[kPan2DRearLeft],
            increment[kPan2DRearLeft], MIXER_FRAME_SIZE);
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(3), pSrc, oldLevels[kPan2DRearRight],
            increment[kPan2DRearRight], MIXER_FRAME_SIZE);
    }
    else
    {
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(0), pSrc, oldLevels[kPan2DFrontLeft],
            increment[kPan2DFrontLeft], MIXER_FRAME_SIZE);
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(1), pSrc, oldLevels[kPan2DFrontRight],
            increment[kPan2DFrontRight], MIXER_FRAME_SIZE);
    }
}

/**
  \brief Pans the mono source into the output channels. Unchanged attributes copy with the current levels; changed
  ones recompute the levels (and the zero radius levels when the center level changed) and ramp to them.
  \param pPlugIn        The panner plug-in.
  \param pMixer         The mixer running the voice.
  \param discontinuity  True on the first frame after a discontinuity: the levels are recomputed first.
  \return               BUFFERSTATUS_AVAILABLE.
*/
// 0x8315FCD0
BufferStatus Pan2D::Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity)
{
    Pan2D *pThis = static_cast<Pan2D *>(pPlugIn);

    if (discontinuity)
    {
        pThis->ComputeZeroRadiusLevels();
        pThis->ComputeLevels();
    }

    unsigned int numChannels = pThis->GetOutputChannels();
    float azimuth = pThis->mAttribute[ATTRIBUTE_SETAZIMUTH].f32 * PAN2D_DEG_TO_RAD;
    float radius = pThis->mAttribute[ATTRIBUTE_SETRADIUS].f32;
    float centerLevel = pThis->mAttribute[ATTRIBUTE_SETCENTERLEVEL].f32;
    float mainLevel = pThis->mAttribute[ATTRIBUTE_SETMAINLEVEL].f32;
    float lfeLevel = pThis->mAttribute[ATTRIBUTE_SETLFELEVEL].f32;
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

    if (azimuth == pThis->mPreviousAzimuth && radius == pThis->mPreviousRadius
        && centerLevel == pThis->mPreviousCenterLevel && mainLevel == pThis->mPreviousMainLevel
        && lfeLevel == pThis->mPreviousLfeLevel)
    {
        // Nothing changed: copy with the current levels.
        float *pSrc = pSrcSampleBuffer->LockChannel(0);

        if (numChannels == 6)
        {
            CopyWithGain(pDstSampleBuffer->LockChannel(0), pSrc, pThis->mLevel[kPan2DFrontLeft], MIXER_FRAME_SIZE);
            CopyWithGain(pDstSampleBuffer->LockChannel(1), pSrc, pThis->mLevel[kPan2DCenter], MIXER_FRAME_SIZE);
            CopyWithGain(pDstSampleBuffer->LockChannel(2), pSrc, pThis->mLevel[kPan2DFrontRight], MIXER_FRAME_SIZE);
            CopyWithGain(pDstSampleBuffer->LockChannel(3), pSrc, pThis->mLevel[kPan2DRearLeft], MIXER_FRAME_SIZE);
            CopyWithGain(pDstSampleBuffer->LockChannel(4), pSrc, pThis->mLevel[kPan2DRearRight], MIXER_FRAME_SIZE);
            CopyWithGain(pDstSampleBuffer->LockChannel(5), pSrc, pThis->mLevel[kPan2DLfe], MIXER_FRAME_SIZE);
        }
        else if (numChannels == 4)
        {
            CopyWithGain(pDstSampleBuffer->LockChannel(0), pSrc, pThis->mLevel[kPan2DFrontLeft], MIXER_FRAME_SIZE);
            CopyWithGain(pDstSampleBuffer->LockChannel(1), pSrc, pThis->mLevel[kPan2DFrontRight], MIXER_FRAME_SIZE);
            CopyWithGain(pDstSampleBuffer->LockChannel(2), pSrc, pThis->mLevel[kPan2DRearLeft], MIXER_FRAME_SIZE);
            CopyWithGain(pDstSampleBuffer->LockChannel(3), pSrc, pThis->mLevel[kPan2DRearRight], MIXER_FRAME_SIZE);
        }
        else
        {
            CopyWithGain(pDstSampleBuffer->LockChannel(0), pSrc, pThis->mLevel[kPan2DFrontLeft], MIXER_FRAME_SIZE);
            CopyWithGain(pDstSampleBuffer->LockChannel(1), pSrc, pThis->mLevel[kPan2DFrontRight], MIXER_FRAME_SIZE);
        }
    }
    else
    {
        if (centerLevel != pThis->mPreviousCenterLevel)
            pThis->ComputeZeroRadiusLevels();

        float oldLevels[6];
        for (unsigned int i = 0; i < numChannels; i++)
            oldLevels[i] = pThis->mLevel[i];

        pThis->ComputeLevels();

        pThis->mPreviousAzimuth = azimuth;
        pThis->mPreviousRadius = radius;
        pThis->mPreviousCenterLevel = centerLevel;
        pThis->mPreviousMainLevel = mainLevel;
        pThis->mPreviousLfeLevel = lfeLevel;

        pThis->RampPanOutput(pDstSampleBuffer, pSrcSampleBuffer, oldLevels);
    }

    pMixer->SwapBuffers();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
