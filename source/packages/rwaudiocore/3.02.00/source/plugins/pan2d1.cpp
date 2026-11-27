// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pan2D1: the 2D multi-channel panner plug-in's run-time description, creation and speaker set-up
/// (the emitter placement, levels and panning are in pan2d1process.cpp, the tool-side description in
/// pan2d1toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB names pan2d1.cpp (rwaudiocore 4.04.00, which moved the speaker and emitter code to
/// cmn\pan2dkernel*.cpp); the code follows EAAudioCore's pan2d1.cpp and pan2dkernel.cpp. The split between this file
/// and pan2d1process.cpp mirrors pan2dkernel.cpp / pan2dkernelprocess.cpp (UNPROVEN: Speaker::Set heads the plug-in's
/// first emission run, the speaker code ends before Emitter::Set). Speakers and levels are in 5.1 order: front left,
/// center, front right, rear left, rear right (LFE separate).

#include <float.h>
#include <math.h>
#include <stddef.h>
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Degrees to radians (pi / 180).
#define PAN2D1_DEG_TO_RAD 0.017453292f

/**
  \brief Places a speaker on the unit circle.
  \param angle  Angle from straight ahead, in radians (positive to the left).
*/
// 0x8315E098
void Pan2D1::Speaker::Set(float angle)
{
    x = static_cast<float>(cos(angle));
    y = static_cast<float>(sin(angle));
}

/// Constructor parameters used when the plug-in is created without them (degrees, NormalizationMode).
float Pan2D1::mDefaultConstructorFrontAngle = 45.0f;
float Pan2D1::mDefaultConstructorRearAngle = 135.0f;
float Pan2D1::mDefaultConstructorNormMode = NORMALIZATIONMODE_SQRT_NUM_INPUT_CHANNELS;

/// Channel configurations: any standard input, 2, 4 or 6 channels out.
ChannelMapPair Pan2D1::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, 2 },
    { CHANNELMAPVALUE_STANDARD, 4 },
    { CHANNELMAPVALUE_STANDARD, 6 },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the constructor parameters (front and rear speaker angles in degrees, normalization
/// mode), then of the attributes (pan angle, distance, size, twist, center, main and LFE levels).
ParameterDescRunTime Pan2D1::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 1.0, 89.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 91.0, 179.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, NORMALIZATIONMODE_MAX - 1, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -FLT_MAX, FLT_MAX, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -FLT_MAX, FLT_MAX, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, FLT_MAX, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -FLT_MAX, FLT_MAX, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 1.0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Pan2D1::sPlugInDescRunTime =
{
    "Pan2D1",
    Pan2D1::GetSize,
    Pan2D1::CreateInstance,
    NULL,                   // no pre-process
    Pan2D1::Process,
    Pan2D1::sChannelMaps,
    Pan2D1::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Pan2D1::GUID,
    PLUGINTYPE_STANDARD,
    3,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315E0F0
PlugInDescRunTime *Pan2D1::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Sets the front speaker angle used by panners created without constructor parameters.
  \param frontAngle  Angle of the front speakers from straight ahead, in degrees.
*/
// 0x8315E100
void Pan2D1::SetDefaultFrontSpeakerAngle(float frontAngle)
{
    mDefaultConstructorFrontAngle = frontAngle;
}

/**
  \brief Sets the rear speaker angle used by panners created without constructor parameters.
  \param rearAngle  Angle of the rear speakers from straight ahead, in degrees.
*/
// 0x8315E110
void Pan2D1::SetDefaultRearSpeakerAngle(float rearAngle)
{
    mDefaultConstructorRearAngle = rearAngle;
}

/**
  \brief Sets the normalization mode used by panners created without constructor parameters.
  \param normMode  A NormalizationMode (as a float, like the constructor parameter).
*/
// 0x8315E120
void Pan2D1::SetDefaultNormalizationMode(float normMode)
{
    mDefaultConstructorNormMode = normMode;
}

/**
  \brief Computes the transform of the arc between two speakers: the inverse of the matrix whose columns are the two
  speakers' (y, x), so that a direction (sin, cos of its angle) maps to the gains of the two speakers.
  \param xform         Receives the transform.
  \param startSpeaker  The arc's first speaker.
  \param endSpeaker    Its second speaker.
*/
// 0x8315E130
void Pan2D1::ComputeTransform(float xform[2][2], Pan2D1::Speaker &startSpeaker, Pan2D1::Speaker &endSpeaker)
{
    // Compute the matrix that converts gains to a direction vector.
    float v1x = startSpeaker.y;
    float v1y = startSpeaker.x;
    float v2x = endSpeaker.y;
    float v2y = endSpeaker.x;

    // Invert it to convert a direction vector into gains.
    float scale = 1.0f / (v1x * v2y - v1y * v2x);
    xform[0][0] = v2y * scale;
    xform[0][1] = -v2x * scale;
    xform[1][0] = -v1y * scale;
    xform[1][1] = v1x * scale;
}

/**
  \brief Places the five speakers (front pair at +/- the front angle, rear pair at +/- the rear angle, center straight
  ahead) and computes the transforms of the four arcs between them.
*/
// 0x8315E180
void Pan2D1::SpeakerConfig()
{
    // Factor converting the front pair's gains to the center's.
    mFrontProjection = static_cast<float>(cos(mConstructorFrontAngle)) * 2.0f;

    mSpeakers[0].Set(mConstructorFrontAngle);    // front left
    mSpeakers[2].Set(-mConstructorFrontAngle);   // front right
    mSpeakers[3].Set(mConstructorRearAngle);     // rear left
    mSpeakers[4].Set(-mConstructorRearAngle);    // rear right

    // The center speaker (no trigonometry needed).
    mSpeakers[1].x = 1.0f;
    mSpeakers[1].y = 0.0f;

    ComputeTransform(mFrontXForm, mSpeakers[2], mSpeakers[0]);
    ComputeTransform(mLeftXForm, mSpeakers[0], mSpeakers[3]);
    ComputeTransform(mRearXForm, mSpeakers[3], mSpeakers[4]);
    ComputeTransform(mRightXForm, mSpeakers[4], mSpeakers[2]);
}

/**
  \brief Constructs a panner: one emitter per input channel and one directional speaker per output channel (the LFE
  of 5.1 not counted), the speaker angles and normalization from the constructor parameters or the defaults, the pan
  at distance, size, center and main level 1 (angle, twist and LFE 0).
  \param pPlugIn             The plug-in's memory.
  \param pConstructorParams  A ConstructorParams, or NULL for the defaults.
  \return                    True.
*/
// 0x83182410
bool Pan2D1::CreateInstance(PlugIn *pPlugIn, void *pConstructorParams)
{
    Pan2D1 *pThis = static_cast<Pan2D1 *>(pPlugIn);
    Initialize(pThis, offsetof(Pan2D1, mAttribute));

    // The directional speakers and emitters (an LFE channel is neither).
    pThis->mNumEmitters = (pThis->GetInputChannels() == 6) ? 5 : pThis->GetInputChannels();
    pThis->mNumSpeakers = (pThis->GetOutputChannels() == 6) ? 5 : pThis->GetOutputChannels();

    float normMode;
    ConstructorParams *pParams = static_cast<ConstructorParams *>(pConstructorParams);
    if (pParams)
    {
        pThis->mConstructorFrontAngle = pParams->frontAngle * PAN2D1_DEG_TO_RAD;
        pThis->mConstructorRearAngle = pParams->rearAngle * PAN2D1_DEG_TO_RAD;
        normMode = pParams->normalizationMode;
    }
    else
    {
        pThis->mConstructorFrontAngle = mDefaultConstructorFrontAngle * PAN2D1_DEG_TO_RAD;
        pThis->mConstructorRearAngle = mDefaultConstructorRearAngle * PAN2D1_DEG_TO_RAD;
        normMode = mDefaultConstructorNormMode;
    }

    // Compute the normalization factor.
    if (normMode == NORMALIZATIONMODE_UNIT)
        pThis->mNormalizationFactor = 1.0f;
    else if (normMode == NORMALIZATIONMODE_NUM_INPUT_CHANNELS)
        pThis->mNormalizationFactor = 1.0f / static_cast<float>(pThis->mNumEmitters);
    else if (normMode == NORMALIZATIONMODE_SQRT_NUM_INPUT_CHANNELS)
        pThis->mNormalizationFactor = 1.0f / sqrtf(static_cast<float>(pThis->mNumEmitters));

    pThis->mPreviousPanAngle = 0.0f;
    pThis->mAttribute[ATTRIBUTE_SETPANANGLE].f32 = 0.0f;
    pThis->mPreviousPanDistance = 1.0f;
    pThis->mAttribute[ATTRIBUTE_SETPANDISTANCE].f32 = 1.0f;
    pThis->mPreviousPanSize = 1.0f;
    pThis->mAttribute[ATTRIBUTE_SETPANSIZE].f32 = 1.0f;
    pThis->mPreviousPanTwist = 0.0f;
    pThis->mAttribute[ATTRIBUTE_SETPANTWIST].f32 = 0.0f;
    pThis->mPreviousCenterLevel = 1.0f;
    pThis->mAttribute[ATTRIBUTE_SETCENTERLEVEL].f32 = 1.0f;
    pThis->mPreviousMainLevel = 1.0f;
    pThis->mAttribute[ATTRIBUTE_SETMAINLEVEL].f32 = 1.0f;
    pThis->mPreviousLfeLevel = 0.0f;
    pThis->mAttribute[ATTRIBUTE_SETLFELEVEL].f32 = 0.0f;

    pThis->SpeakerConfig();
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
