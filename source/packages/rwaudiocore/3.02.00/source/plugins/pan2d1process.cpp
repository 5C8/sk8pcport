// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pan2D1: the 2D multi-channel panner plug-in's emitter placement, level computation and
/// processing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB names pan2d1process.cpp (rwaudiocore 4.04.00); the code follows EAAudioCore's pan2d1process.cpp
/// and pan2dkernelprocess.cpp (3.02 always has five directional speakers and emitters, no 7.1, no LFE pass-through).
/// Levels are mLevel[emitter][speaker], speakers in 5.1 order (front left, center, front right, rear left, rear
/// right); a quad output uses all but the center.

#include <math.h>
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"
#include "../cmn/copywithgain.h"
#include "../cmn/mixwithgain.h"

namespace rw {
namespace audio {
namespace core {

/// Degrees to radians, negated (pan angles grow clockwise, speaker angles counter-clockwise), and 1 / (2 pi).
#define PAN2D1_NEG_DEG_TO_RAD -0.017453292f
#define PAN2D1_INV_TWO_PI 0.15915494f

/// Speaker (and level) indexes, and their count.
enum
{
    kPan2D1FrontLeft = 0,
    kPan2D1Center = 1,
    kPan2D1FrontRight = 2,
    kPan2D1RearLeft = 3,
    kPan2D1RearRight = 4,
    kPan2D1MaxSpeakers = 5
};

/// Index of the LFE channel in 5.1 sample buffers.
#define PAN2D1_LFE_CHANNEL 5

/**
  \brief Places an emitter, pulling it back onto the unit circle when it lies outside.
  \param _x  Position across (sin of the direction).
  \param _y  Position ahead (cos of the direction).
*/
// 0x8315E3A0
void Pan2D1::Emitter::Set(float _x, float _y)
{
    x = _x;
    y = _y;
    float distSquared = _x * _x + _y * _y;
    dist = distSquared;

    if (distSquared > 1.0f)
    {
        dist = 1.0f;
        float scale = 1.0f / sqrtf(distSquared);
        x = scale * _x;
        y = scale * _y;
    }
}

/**
  \brief Computes the emitter's direction from its position.
*/
// 0x8315E3E8
void Pan2D1::Emitter::ComputeAngle()
{
    angle = static_cast<float>(atan2(y, x));
}

/**
  \brief Places the emitters from the pan attributes: the pan point at the pan angle and distance, then one emitter
  per input channel around it on a circle of the pan size, turned by the twist (one emitter sits on the pan point;
  two straddle it; four or five copy the speaker layout, the fifth in the center).
*/
// 0x8315E428
void Pan2D1::EmitterConfig()
{
    float panAngle = mAttribute[ATTRIBUTE_SETPANANGLE].f32 * PAN2D1_NEG_DEG_TO_RAD;
    float panTwist = mAttribute[ATTRIBUTE_SETPANTWIST].f32 * PAN2D1_NEG_DEG_TO_RAD;
    float panDistance = mAttribute[ATTRIBUTE_SETPANDISTANCE].f32;
    float panSize = mAttribute[ATTRIBUTE_SETPANSIZE].f32;

    float centerX = static_cast<float>(cos(panAngle)) * panDistance;
    float centerY = static_cast<float>(sin(panAngle)) * panDistance;

    switch (mNumEmitters)
    {
    case 1:
        mEmitters[0].Set(centerX, centerY);

        // The direction is the pan angle itself (turned round when the distance is negative or 0).
        if (!(panDistance > 0.0f))
            panAngle += PI;
        mEmitters[0].angle = panAngle;
        break;

    case 2:
    {
        // A stereo pair across the pan direction.
        float angle = panTwist + panAngle + PI * 0.5f;
        float offsetX = static_cast<float>(cos(angle)) * panSize;
        float offsetY = static_cast<float>(sin(angle)) * panSize;

        mEmitters[0].Set(offsetX + centerX, offsetY + centerY);
        mEmitters[0].ComputeAngle();
        mEmitters[1].Set(centerX - offsetX, centerY - offsetY);
        mEmitters[1].ComputeAngle();
        break;
    }

    case 5:
    {
        // The center emitter, then as for quad.
        float angle = panTwist + panAngle;
        mEmitters[kPan2D1Center].Set(static_cast<float>(cos(angle)) * panSize + centerX,
            static_cast<float>(sin(angle)) * panSize + centerY);
        mEmitters[kPan2D1Center].ComputeAngle();
    }
        // fall through

    case 4:
    {
        int frontRight;
        int rearLeft;
        int rearRight;
        if (mNumEmitters == 4)
        {
            frontRight = 1;
            rearLeft = 2;
            rearRight = 3;
        }
        else
        {
            frontRight = kPan2D1FrontRight;
            rearLeft = kPan2D1RearLeft;
            rearRight = kPan2D1RearRight;
        }

        float angle = panTwist + panAngle + mConstructorFrontAngle;
        mEmitters[kPan2D1FrontLeft].Set(static_cast<float>(cos(angle)) * panSize + centerX,
            static_cast<float>(sin(angle)) * panSize + centerY);
        mEmitters[kPan2D1FrontLeft].ComputeAngle();

        float twistedAngle = panTwist + panAngle;
        angle = twistedAngle - mConstructorFrontAngle;
        mEmitters[frontRight].Set(static_cast<float>(cos(angle)) * panSize + centerX,
            static_cast<float>(sin(angle)) * panSize + centerY);
        mEmitters[frontRight].ComputeAngle();

        angle = mConstructorRearAngle + panTwist + panAngle;
        mEmitters[rearLeft].Set(static_cast<float>(cos(angle)) * panSize + centerX,
            static_cast<float>(sin(angle)) * panSize + centerY);
        mEmitters[rearLeft].ComputeAngle();

        angle = twistedAngle - mConstructorRearAngle;
        mEmitters[rearRight].Set(static_cast<float>(cos(angle)) * panSize + centerX,
            static_cast<float>(sin(angle)) * panSize + centerY);
        mEmitters[rearRight].ComputeAngle();
        break;
    }

    default:
        break;
    }
}

/**
  \brief Computes an emitter's interior (diffuse) term: each speaker gets a level falling off with its distance from
  the emitter, the front speakers sharing the power (1 + x) / 2 and the rear ones the rest, all scaled by
  sqrt(1 - dist^2) so that an emitter on the circle has no interior term.
  \param emitter  Index of the emitter.
*/
// 0x8315E908
void Pan2D1::ComputeInteriorTerm(int emitter)
{
    Emitter &e = mEmitters[emitter];

    float dx = mSpeakers[kPan2D1FrontLeft].x - e.x;
    float dy = mSpeakers[kPan2D1FrontLeft].y - e.y;
    float frontLeftLevel = 1.0f - 0.5f * sqrtf(dx * dx + dy * dy);

    dx = mSpeakers[kPan2D1FrontRight].x - e.x;
    dy = mSpeakers[kPan2D1FrontRight].y - e.y;
    float frontRightLevel = 1.0f - 0.5f * sqrtf(dx * dx + dy * dy);

    dx = mSpeakers[kPan2D1RearLeft].x - e.x;
    dy = mSpeakers[kPan2D1RearLeft].y - e.y;
    float rearLeftLevel = 1.0f - 0.5f * sqrtf(dx * dx + dy * dy);

    dx = mSpeakers[kPan2D1RearRight].x - e.x;
    dy = mSpeakers[kPan2D1RearRight].y - e.y;
    float rearRightLevel = 1.0f - 0.5f * sqrtf(dx * dx + dy * dy);

    // Clamp the powers to prevent precision problems with sqrt.
    float powerFront = (e.x + 1.0f) * 0.5f;
    if (fabs(powerFront) < 0.0005f)
        powerFront = 0.0f;

    float powerRear = 1.0f - powerFront;
    if (fabs(powerRear) < 0.0005f)
        powerRear = 0.0f;

    float centerLevel = 0.0f;
    if (mNumSpeakers == kPan2D1MaxSpeakers)
    {
        dx = mSpeakers[kPan2D1Center].x - e.x;
        dy = mSpeakers[kPan2D1Center].y - e.y;
        centerLevel = (1.0f - 0.5f * sqrtf(dx * dx + dy * dy)) * mAttribute[ATTRIBUTE_SETCENTERLEVEL].f32;

        float frontScale = sqrtf(powerFront / (frontLeftLevel * frontLeftLevel + frontRightLevel * frontRightLevel
            + centerLevel * centerLevel));
        frontLeftLevel *= frontScale;
        frontRightLevel *= frontScale;
        centerLevel *= frontScale;
    }
    else
    {
        float frontScale = sqrtf(powerFront / (frontLeftLevel * frontLeftLevel + frontRightLevel * frontRightLevel));
        frontLeftLevel *= frontScale;
        frontRightLevel *= frontScale;
    }

    float rearScale = sqrtf(powerRear / (rearLeftLevel * rearLeftLevel + rearRightLevel * rearRightLevel));

    float scale = sqrtf(1.0f - e.dist * e.dist);
    mLevel[emitter][kPan2D1FrontLeft] = scale * frontLeftLevel;
    mLevel[emitter][kPan2D1FrontRight] = scale * frontRightLevel;
    mLevel[emitter][kPan2D1Center] = scale * centerLevel;
    mLevel[emitter][kPan2D1RearLeft] = rearScale * rearLeftLevel * scale;
    mLevel[emitter][kPan2D1RearRight] = rearScale * rearRightLevel * scale;
}

/**
  \brief Adds an emitter's perimeter (directional) term: its direction is panned between the two speakers of its
  arc (in the front arc with a center speaker, the center takes the common part of the front pair, scaled by the
  center level), at a power of the emitter's distance.
  \param emitter  Index of the emitter.
*/
// 0x8315EAF8
void Pan2D1::ComputePerimeterTerm(int emitter)
{
    Emitter &e = mEmitters[emitter];

    // The direction measured from the front left speaker, wrapped to [0, 2 pi), then back relative to straight ahead.
    float azimuth = (e.angle + mConstructorFrontAngle) * PAN2D1_INV_TWO_PI;
    azimuth = (azimuth - static_cast<float>(floor(azimuth))) * (2.0f * PI) - mConstructorFrontAngle;
    float x = static_cast<float>(sin(azimuth));
    float y = static_cast<float>(cos(azimuth));

    if (azimuth < mConstructorFrontAngle)
    {
        // Front: front right and front left, with the center between them.
        float g1 = mFrontXForm[0][0] * x + mFrontXForm[0][1] * y;
        float g2 = mFrontXForm[1][0] * x + mFrontXForm[1][1] * y;
        float gc = 0.0f;

        if (mNumSpeakers == kPan2D1MaxSpeakers)
        {
            float smallest = (g1 < g2) ? g1 : g2;
            float toCenter = mAttribute[ATTRIBUTE_SETCENTERLEVEL].f32 * smallest;
            g1 -= toCenter;
            g2 -= toCenter;
            gc = mFrontProjection * toCenter;
        }

        float scale = e.dist / sqrtf(g2 * g2 + gc * gc + g1 * g1);
        mLevel[emitter][kPan2D1FrontLeft] += g2 * scale;
        mLevel[emitter][kPan2D1FrontRight] += g1 * scale;
        mLevel[emitter][kPan2D1Center] += gc * scale;
    }
    else if (azimuth < mConstructorRearAngle)
    {
        // Left: front left and rear left.
        float g1 = mLeftXForm[0][0] * x + mLeftXForm[0][1] * y;
        float g2 = mLeftXForm[1][0] * x + mLeftXForm[1][1] * y;
        float scale = e.dist / sqrtf(g1 * g1 + g2 * g2);
        mLevel[emitter][kPan2D1FrontLeft] += g1 * scale;
        mLevel[emitter][kPan2D1RearLeft] += g2 * scale;
    }
    else if (azimuth < 2.0f * PI - mConstructorRearAngle)
    {
        // Rear: rear left and rear right.
        float g1 = mRearXForm[0][0] * x + mRearXForm[0][1] * y;
        float g2 = mRearXForm[1][0] * x + mRearXForm[1][1] * y;
        float scale = e.dist / sqrtf(g1 * g1 + g2 * g2);
        mLevel[emitter][kPan2D1RearLeft] += g1 * scale;
        mLevel[emitter][kPan2D1RearRight] += g2 * scale;
    }
    else
    {
        // Right: rear right and front right.
        float g1 = mRightXForm[0][0] * x + mRightXForm[0][1] * y;
        float g2 = mRightXForm[1][0] * x + mRightXForm[1][1] * y;
        float scale = e.dist / sqrtf(g1 * g1 + g2 * g2);
        mLevel[emitter][kPan2D1RearRight] += g1 * scale;
        mLevel[emitter][kPan2D1FrontRight] += g2 * scale;
    }
}

/**
  \brief Computes every emitter's speaker levels, normalized to unit power and scaled by the normalization factor and
  the main level. Stereo pans each emitter between the two speakers by its position across; otherwise the levels are
  the sum of the interior and perimeter terms. The LFE level is the LFE attribute.
*/
// 0x8315EDC8
void Pan2D1::ComputeLevels()
{
    float mainLevel = mAttribute[ATTRIBUTE_SETMAINLEVEL].f32;
    mLFELevel = mAttribute[ATTRIBUTE_SETLFELEVEL].f32;

    if (mNumSpeakers == 2)
    {
        for (int emitter = 0; emitter < mNumEmitters; emitter++)
        {
            float powerLeft = (mEmitters[emitter].y + 1.0f) * 0.5f;
            mLevel[emitter][0] = powerLeft;
            float powerRight = 1.0f - powerLeft;
            mLevel[emitter][1] = powerRight;

            float scale = 1.0f / sqrtf(powerRight * powerRight + powerLeft * powerLeft);
            scale = scale * mNormalizationFactor * mainLevel;
            mLevel[emitter][0] = scale * powerLeft;
            mLevel[emitter][1] = powerRight * scale;
        }
        return;
    }

    for (int emitter = 0; emitter < mNumEmitters; emitter++)
    {
        ComputeInteriorTerm(emitter);
        ComputePerimeterTerm(emitter);

        float scale = 1.0f / sqrtf(mLevel[emitter][kPan2D1FrontLeft] * mLevel[emitter][kPan2D1FrontLeft]
                                   + mLevel[emitter][kPan2D1Center] * mLevel[emitter][kPan2D1Center]
                                   + mLevel[emitter][kPan2D1FrontRight] * mLevel[emitter][kPan2D1FrontRight]
                                   + mLevel[emitter][kPan2D1RearLeft] * mLevel[emitter][kPan2D1RearLeft]
                                   + mLevel[emitter][kPan2D1RearRight] * mLevel[emitter][kPan2D1RearRight]);
        scale = scale * mNormalizationFactor * mainLevel;

        mLevel[emitter][kPan2D1FrontLeft] *= scale;
        mLevel[emitter][kPan2D1Center] *= scale;
        mLevel[emitter][kPan2D1FrontRight] *= scale;
        mLevel[emitter][kPan2D1RearLeft] *= scale;
        mLevel[emitter][kPan2D1RearRight] *= scale;
    }
}

/**
  \brief Pans every source channel (emitter) into the output channels, each level ramping from its old value over
  the declick frame (the first emitter copies, the others mix in); with 5.1 output the LFE ramps too, from the source
  LFE channel when there is one, else from every emitter.
  \param pDstSampleBuffer  The destination buffer.
  \param pSrcSampleBuffer  The source buffer.
  \param oldLevels         The levels of the previous frame.
  \param oldLFELevel       The LFE level of the previous frame.
*/
// 0x8315EF40
void Pan2D1::RampPanOutput(SampleBuffer *pDstSampleBuffer, SampleBuffer *pSrcSampleBuffer, float oldLevels[5][5],
                           float oldLFELevel)
{
    float increment[kPan2D1MaxSpeakers][kPan2D1MaxSpeakers];

    for (int emitter = 0; emitter < mNumEmitters; emitter++)
    {
        for (int speaker = 0; speaker < kPan2D1MaxSpeakers; speaker++)
        {
            increment[emitter][speaker] = (mLevel[emitter][speaker] - oldLevels[emitter][speaker])
                * (1.0f / static_cast<float>(GAIN_DECLICK_FRAME_SIZE));
        }
    }

    float lfeIncrement = (mLFELevel - oldLFELevel) * (1.0f / static_cast<float>(GAIN_DECLICK_FRAME_SIZE));

    // The level index feeding each output channel (quad has no center).
    int levelIndex[kPan2D1MaxSpeakers];
    levelIndex[0] = kPan2D1FrontLeft;
    if (mNumSpeakers == 4)
    {
        levelIndex[1] = kPan2D1FrontRight;
        levelIndex[2] = kPan2D1RearLeft;
        levelIndex[3] = kPan2D1RearRight;
    }
    else
    {
        levelIndex[1] = kPan2D1Center;
        levelIndex[2] = kPan2D1FrontRight;
        levelIndex[3] = kPan2D1RearLeft;
        levelIndex[4] = kPan2D1RearRight;
    }

    // The first emitter replaces the output, the others mix into it.
    float *pSrc = pSrcSampleBuffer->LockChannel(0);
    for (unsigned int channel = 0; channel < static_cast<unsigned int>(mNumSpeakers); channel++)
    {
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(channel), pSrc, oldLevels[0][levelIndex[channel]],
            increment[0][levelIndex[channel]], MIXER_FRAME_SIZE);
    }

    for (unsigned int emitter = 1; emitter < static_cast<unsigned int>(mNumEmitters); emitter++)
    {
        pSrc = pSrcSampleBuffer->LockChannel(emitter);
        for (unsigned int channel = 0; channel < static_cast<unsigned int>(mNumSpeakers); channel++)
        {
            MixWithGainRamp(pDstSampleBuffer->LockChannel(channel), pSrc, oldLevels[emitter][levelIndex[channel]],
                increment[emitter][levelIndex[channel]], MIXER_FRAME_SIZE);
        }
    }

    if (GetOutputChannels() == 6)
    {
        if (GetInputChannels() == 6)
        {
            CopyWithGainRamp(pDstSampleBuffer->LockChannel(PAN2D1_LFE_CHANNEL),
                pSrcSampleBuffer->LockChannel(PAN2D1_LFE_CHANNEL), oldLFELevel, lfeIncrement, MIXER_FRAME_SIZE);
        }
        else
        {
            float *pLfe = pDstSampleBuffer->LockChannel(PAN2D1_LFE_CHANNEL);
            CopyWithGainRamp(pLfe, pSrcSampleBuffer->LockChannel(0), oldLFELevel, lfeIncrement, MIXER_FRAME_SIZE);
            for (unsigned int emitter = 1; emitter < static_cast<unsigned int>(mNumEmitters); emitter++)
            {
                MixWithGainRamp(pLfe, pSrcSampleBuffer->LockChannel(emitter), oldLFELevel, lfeIncrement,
                    MIXER_FRAME_SIZE);
            }
        }
    }
}

/**
  \brief Pans every source channel (emitter) into the output channels with the current levels (the first emitter
  copies, the others mix in); with 5.1 output the LFE too, from the source LFE channel when there is one, else from
  every emitter.
  \param pDstSampleBuffer  The destination buffer.
  \param pSrcSampleBuffer  The source buffer.
*/
// 0x8315F240
void Pan2D1::PanOutput(SampleBuffer *pDstSampleBuffer, SampleBuffer *pSrcSampleBuffer)
{
    // The level index feeding each output channel (quad has no center).
    int levelIndex[kPan2D1MaxSpeakers];
    levelIndex[0] = kPan2D1FrontLeft;
    if (mNumSpeakers == 4)
    {
        levelIndex[1] = kPan2D1FrontRight;
        levelIndex[2] = kPan2D1RearLeft;
        levelIndex[3] = kPan2D1RearRight;
    }
    else
    {
        levelIndex[1] = kPan2D1Center;
        levelIndex[2] = kPan2D1FrontRight;
        levelIndex[3] = kPan2D1RearLeft;
        levelIndex[4] = kPan2D1RearRight;
    }

    // The first emitter replaces the output, the others mix into it.
    float *pSrc = pSrcSampleBuffer->LockChannel(0);
    for (unsigned int channel = 0; channel < static_cast<unsigned int>(mNumSpeakers); channel++)
        CopyWithGain(pDstSampleBuffer->LockChannel(channel), pSrc, mLevel[0][levelIndex[channel]], MIXER_FRAME_SIZE);

    for (unsigned int emitter = 1; emitter < static_cast<unsigned int>(mNumEmitters); emitter++)
    {
        pSrc = pSrcSampleBuffer->LockChannel(emitter);
        for (unsigned int channel = 0; channel < static_cast<unsigned int>(mNumSpeakers); channel++)
        {
            MixWithGain(pDstSampleBuffer->LockChannel(channel), pSrc, mLevel[emitter][levelIndex[channel]],
                MIXER_FRAME_SIZE);
        }
    }

    if (GetOutputChannels() == 6)
    {
        if (GetInputChannels() == 6)
        {
            CopyWithGain(pDstSampleBuffer->LockChannel(PAN2D1_LFE_CHANNEL),
                pSrcSampleBuffer->LockChannel(PAN2D1_LFE_CHANNEL), mLFELevel, MIXER_FRAME_SIZE);
        }
        else
        {
            float *pLfe = pDstSampleBuffer->LockChannel(PAN2D1_LFE_CHANNEL);
            CopyWithGain(pLfe, pSrcSampleBuffer->LockChannel(0), mLFELevel, MIXER_FRAME_SIZE);
            for (unsigned int emitter = 1; emitter < static_cast<unsigned int>(mNumEmitters); emitter++)
                MixWithGain(pLfe, pSrcSampleBuffer->LockChannel(emitter), mLFELevel, MIXER_FRAME_SIZE);
        }
    }
}

/**
  \brief Pans the source channels into the output channels. Unchanged attributes pan with the current levels
  (recomputed first on a discontinuity); changed ones recompute the emitters and levels and ramp to them (or jump on
  a discontinuity).
  \param pPlugIn        The panner plug-in.
  \param pMixer         The mixer running the voice.
  \param discontinuity  True on the first frame after a discontinuity.
  \return               BUFFERSTATUS_AVAILABLE.
*/
// 0x8315F468
BufferStatus Pan2D1::Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity)
{
    Pan2D1 *pThis = static_cast<Pan2D1 *>(pPlugIn);

    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

    float panAngle = pThis->mAttribute[ATTRIBUTE_SETPANANGLE].f32;
    float panDistance = pThis->mAttribute[ATTRIBUTE_SETPANDISTANCE].f32;
    float panSize = pThis->mAttribute[ATTRIBUTE_SETPANSIZE].f32;
    float panTwist = pThis->mAttribute[ATTRIBUTE_SETPANTWIST].f32;
    float centerLevel = pThis->mAttribute[ATTRIBUTE_SETCENTERLEVEL].f32;
    float mainLevel = pThis->mAttribute[ATTRIBUTE_SETMAINLEVEL].f32;
    float lfeLevel = pThis->mAttribute[ATTRIBUTE_SETLFELEVEL].f32;

    // If one or more values have changed, compute new levels and ramp to them.
    if ((panAngle != pThis->mPreviousPanAngle) ||
        (panDistance != pThis->mPreviousPanDistance) ||
        (panSize != pThis->mPreviousPanSize) ||
        (panTwist != pThis->mPreviousPanTwist) ||
        (centerLevel != pThis->mPreviousCenterLevel) ||
        (mainLevel != pThis->mPreviousMainLevel) ||
        (lfeLevel != pThis->mPreviousLfeLevel))
    {
        // Save the old levels and compute new ones.
        float oldLevels[kPan2D1MaxSpeakers][kPan2D1MaxSpeakers];
        float oldLFELevel = pThis->mLFELevel;

        for (int emitter = 0; emitter < pThis->mNumEmitters; ++emitter)
        {
            for (int speaker = 0; speaker < kPan2D1MaxSpeakers; ++speaker)
                oldLevels[emitter][speaker] = pThis->mLevel[emitter][speaker];
        }

        pThis->EmitterConfig();
        pThis->ComputeLevels();

        // Record the changed attributes.
        pThis->mPreviousPanAngle = panAngle;
        pThis->mPreviousPanDistance = panDistance;
        pThis->mPreviousPanSize = panSize;
        pThis->mPreviousPanTwist = panTwist;
        pThis->mPreviousCenterLevel = centerLevel;
        pThis->mPreviousMainLevel = mainLevel;
        pThis->mPreviousLfeLevel = lfeLevel;

        // Without a discontinuity, ramp from the old levels.
        if (discontinuity)
            pThis->PanOutput(pDstSampleBuffer, pSrcSampleBuffer);
        else
            pThis->RampPanOutput(pDstSampleBuffer, pSrcSampleBuffer, oldLevels, oldLFELevel);
    }
    else
    {
        if (discontinuity)
        {
            pThis->EmitterConfig();
            pThis->ComputeLevels();
        }

        pThis->PanOutput(pDstSampleBuffer, pSrcSampleBuffer);
    }

    pMixer->SwapBuffers();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
