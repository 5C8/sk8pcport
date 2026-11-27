// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pan2D: the 2D surround panner plug-in's run-time description, creation and speaker set-up (the
/// panning is in pan2dprocess.cpp, the tool-side description in pan2dtoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// No later version has Pan2D (rwaudiocore 4.04.00 keeps only Pan2D1), so the file names are reconstructions
/// (UNPROVEN): the plug-in's code sits in three alphabetical emission runs exactly where pan2d.cpp, pan2dprocess.cpp
/// and pan2dtoolside.cpp sort (before pan2d1.cpp, and between pan2d1toolside.cpp and pause.cpp), and its data
/// likewise (.data 0x8447AEF0-0x8447B013 before Pan2D1's, the tool-side data after Pan2D1's). The code is an earlier
/// form of EAAudioCore's pan2d1.cpp.

#include <math.h>
#include <stddef.h>
#include "rw/audio/core/plugins/pan2d.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Degrees to radians (pi / 180).
#define PAN2D_DEG_TO_RAD 0.017453292f

/// Speaker angles (degrees from straight ahead) used when the plug-in is created without ConstructorParams
/// (file statics: .data 0x8447AEF0/0x8447AEF4, no symbols).
static float sDefaultFrontSpeakerAngle = 45.0f;
static float sDefaultRearSpeakerAngle = 135.0f;

/// Channel configurations: mono in, 2, 4 or 6 channels out.
ChannelMapPair Pan2D::sChannelMaps[] =
{
    { 1, 2 },
    { 1, 4 },
    { 1, 6 },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the constructor parameters (front and rear speaker angles, degrees), then of the
/// attributes (azimuth in degrees, radius, center, main and LFE levels).
ParameterDescRunTime Pan2D::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 1.0, 90.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 91.0, 179.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 360.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 1.0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Pan2D::sPlugInDescRunTime =
{
    "Pan2D",
    Pan2D::GetSize,
    Pan2D::CreateInstance,
    NULL,                   // no pre-process
    Pan2D::Process,
    Pan2D::sChannelMaps,
    Pan2D::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Pan2D::GUID,
    PLUGINTYPE_STANDARD,
    2,                      // constructor parameters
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
// 0x8315DE70
PlugInDescRunTime *Pan2D::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Sets the front speaker angle used by panners created without constructor parameters.
  \param frontAngle  Angle of the front speakers from straight ahead, in degrees.
*/
// 0x8315DE80
void Pan2D::SetDefaultFrontSpeakerAngle(float frontAngle)
{
    sDefaultFrontSpeakerAngle = frontAngle;
}

/**
  \brief Sets the rear speaker angle used by panners created without constructor parameters.
  \param rearAngle  Angle of the rear speakers from straight ahead, in degrees.
*/
// 0x8315DE90
void Pan2D::SetDefaultRearSpeakerAngle(float rearAngle)
{
    sDefaultRearSpeakerAngle = rearAngle;
}

/**
  \brief Computes the transform of one quadrant between two speakers: the inverse of the matrix whose columns are
  the two speakers' unit vectors (sin, cos of their angles), so that a direction in the quadrant maps to the gains of
  its two speakers.
  \param quadrant    Quadrant index (0 front, 1 right, 2 rear, 3 left).
  \param startAngle  Angle of the quadrant's first speaker, in radians.
  \param endAngle    Angle of its second speaker, in radians.
*/
// 0x8315DEA0
void Pan2D::ComputeTransform(int quadrant, float startAngle, float endAngle)
{
    float sinStart = static_cast<float>(sin(startAngle));
    float cosStart = static_cast<float>(cos(startAngle));
    float sinEnd = static_cast<float>(sin(endAngle));
    float cosEnd = static_cast<float>(cos(endAngle));

    float invDeterminant = 1.0f / (cosEnd * sinStart - sinEnd * cosStart);

    mXform[quadrant][0][0] = invDeterminant * cosEnd;
    mXform[quadrant][1][1] = invDeterminant * sinStart;
    mXform[quadrant][0][1] = -(invDeterminant * sinEnd);
    mXform[quadrant][1][0] = -(invDeterminant * cosStart);
}

/**
  \brief Sets up the speakers: the front and rear angles (from the constructor parameters or the defaults), the
  projections used to spread a source with no radius, and the four quadrant transforms.
*/
// 0x8315DF78
void Pan2D::SpeakerConfig()
{
    if (mConstructorPresent)
    {
        mFrontAngle = mConstructorFrontAngle * PAN2D_DEG_TO_RAD;
        mRearAngle = mConstructorRearAngle * PAN2D_DEG_TO_RAD;
    }
    else
    {
        mFrontAngle = sDefaultFrontSpeakerAngle * PAN2D_DEG_TO_RAD;
        mRearAngle = sDefaultRearSpeakerAngle * PAN2D_DEG_TO_RAD;
    }

    mFrontProjection = static_cast<float>(cos(mFrontAngle)) * 2.0f;
    mRearProjection = static_cast<float>(cos(PI - mRearAngle)) * 2.0f;

    ComputeTransform(0, -mFrontAngle, mFrontAngle);
    ComputeTransform(1, mFrontAngle, mRearAngle);
    ComputeTransform(2, mRearAngle, -mRearAngle);
    ComputeTransform(3, -mRearAngle, -mFrontAngle);
}

/**
  \brief Constructs a panner: azimuth 0, radius and levels 1 (LFE 0), the speaker angles from the constructor
  parameters if given.
  \param pPlugIn             The plug-in's memory.
  \param pConstructorParams  A ConstructorParams, or NULL for the default speaker angles.
  \return                    True.
*/
// 0x83182370
bool Pan2D::CreateInstance(PlugIn *pPlugIn, void *pConstructorParams)
{
    Pan2D *pThis = static_cast<Pan2D *>(pPlugIn);
    Initialize(pThis, offsetof(Pan2D, mAttribute));

    ConstructorParams *pParams = static_cast<ConstructorParams *>(pConstructorParams);
    if (pParams)
    {
        float frontAngle = pParams->frontAngle;
        float rearAngle = pParams->rearAngle;
        pThis->mConstructorPresent = true;
        pThis->mConstructorFrontAngle = frontAngle;
        pThis->mConstructorRearAngle = rearAngle;
    }
    else
    {
        pThis->mConstructorPresent = false;
    }

    pThis->mPreviousAzimuth = 0.0f;
    pThis->mAttribute[ATTRIBUTE_SETAZIMUTH].f32 = 0.0f;
    pThis->mPreviousLfeLevel = 0.0f;
    pThis->mAttribute[ATTRIBUTE_SETLFELEVEL].f32 = 0.0f;
    pThis->mPreviousRadius = 1.0f;
    pThis->mAttribute[ATTRIBUTE_SETRADIUS].f32 = 1.0f;
    pThis->mPreviousCenterLevel = 1.0f;
    pThis->mAttribute[ATTRIBUTE_SETCENTERLEVEL].f32 = 1.0f;
    pThis->mPreviousMainLevel = 1.0f;
    pThis->mAttribute[ATTRIBUTE_SETMAINLEVEL].f32 = 1.0f;

    pThis->SpeakerConfig();
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
