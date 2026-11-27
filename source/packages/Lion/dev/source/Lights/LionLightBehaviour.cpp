// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightBehaviour: one key frame of a Lion light: its defaults, copy, blend and token table.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the token arrays are dumped from the
/// binary). LionLightBehaviour.obj also emitted the compiler-generated operator= (0x831E3B48).

#include "lionlightbehaviour.h"
#include "liontokeniser.h"

#include <stddef.h>

/// Names of the waveform types (0x8448C6E0).
sKeyString gLionLightBehaviourWaveTypeStrings[8] =
{
    { cParticleWaveForm::eTYPE_NONE, "NONE", 0 },
    { cParticleWaveForm::eTYPE_NOISE, "NOISE", 0 },
    { cParticleWaveForm::eTYPE_NOISE_SMOOTH, "NOISE_SMOOTH", 0 },
    { cParticleWaveForm::eTYPE_SAWTOOTH, "SAW", 0 },
    { cParticleWaveForm::eTYPE_SAWTOOTH_INV, "SAW_INV", 0 },
    { cParticleWaveForm::eTYPE_SQUARE, "SQUARE", 0 },
    { cParticleWaveForm::eTYPE_SIN, "SIN", 0 },
    { cParticleWaveForm::eTYPE_TRIANGLE, "TRIANGLE", 0 }
};

/// Members of a light behaviour the text sets (0x8448C740).
sLionMemberToken gLionLightBehaviourTokens[23] =
{
    { eLMT_VECTOR, NULL, offsetof(cLionLightBehaviour, mDir), "DIR", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionLightBehaviour, mPos), "POS", 0 },
    { eLMT_RGBA, NULL, offsetof(cLionLightBehaviour, mRGBA0), "RGBA0", 0 },
    { eLMT_RGBA, NULL, offsetof(cLionLightBehaviour, mRGBA1), "RGBA1", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mInnerSize), "INNERSIZE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mOuterSize), "OUTERSIZE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mConeAngle), "CONEANGLE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mIntensityBase), "INTENSITY_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mIntensityVariance), "INTENSITY_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mAmp), "AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mBase), "BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mClampMin), "CLAMP_MIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mClampMax), "CLAMP_MAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mFreq), "FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mPhase), "PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mAmpVariance), "AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mBaseVariance), "BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mClampMinVariance), "CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mClampMaxVariance), "CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mFreqVariance), "FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightBehaviour, mWave.mPhaseVariance), "PHASE_VARIANCE", 0 },
    { eLMT_U32, &gLionLightBehaviourWaveTypeTokenTable, offsetof(cLionLightBehaviour, mWave.mType), "TYPE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Key table of gLionLightBehaviourWaveTypeStrings (0x8448C90C; dynamic initializer 0x841F8078).
cKeyStringTable gLionLightBehaviourWaveTypeTokenTable(gLionLightBehaviourWaveTypeStrings, 8);

/// Token table of gLionLightBehaviourTokens (0x8448C914; dynamic initializer 0x841F80B8).
static cLionTokenTable sLionLightBehaviourTokenTable(gLionLightBehaviourTokens);

/**
  \brief Sets the defaults: pointing down (-y) from the origin, black, a point of outer size 1 and no
         intensity; the waveform's defaults. The blended colour mRGBA is left as it is.
*/
// 0x831E3AA8
void cLionLightBehaviour::Init()
{
    mDir.Set(0.0f, -1.0f, 0.0f, 0.0f);
    mPos.Set(0.0f, 0.0f, 0.0f, 0.0f);
    mRGBA0.SetRGBA(0);
    mRGBA1.SetRGBA(0);
    mConeAngle = 0.0f;
    mInnerSize = 0.0f;
    mOuterSize = 1.0f;
    mIntensityBase = 0.0f;
    mIntensityVariance = 0.0f;
    mWave.Init();
    mpNext = NULL;
}

// 0x831E3B40
void cLionLightBehaviour::DeInit()
{
}

// 0x831E3C18
unsigned int cLionLightBehaviour::GetSize()
{
    return sizeof(cLionLightBehaviour);
}

/**
  \brief Draws the light: does nothing in this build (lights are rendered through iParticleRender).
  \param apDescriptor  The descriptor of the light.
*/
// 0x831E3C20
void cLionLightBehaviour::Render(cLionLightDescriptor *apDescriptor)
{
}

// 0x831E3C28
const cLionTokenTable *cLionLightBehaviour::GetpTokenTable()
{
    return &sLionLightBehaviourTokenTable;
}

/**
  \brief Makes this behaviour a copy of another, unlinked; without a source, the defaults (Init).
  \param apSource  The behaviour to copy, or NULL.
*/
// 0x831E3C38
void cLionLightBehaviour::CloneInit(const cLionLightBehaviour *apSource)
{
    if (apSource != NULL)
    {
        *this = *apSource;
        mpNext = NULL;
    }
    else
    {
        Init();
    }
}

/**
  \brief Sets this behaviour to the blend of two others: direction, position, the two colours (by
         byte weights), the sizes, the intensity and the waveform. The cone angle and mRGBA are left
         as they are.
  \param aFrom    Behaviour at weight 0.
  \param aTo      Behaviour at weight 1.
  \param aWeight  Blend weight, 0 to 1.
*/
// 0x831E3C90
void cLionLightBehaviour::Lerp(const cLionLightBehaviour &aFrom, const cLionLightBehaviour &aTo, float aWeight)
{
    const unsigned char weight = (unsigned char)(aWeight * 255.0f);

    mDir.Lerp(aFrom.mDir, aTo.mDir, aWeight);
    mPos.Lerp(aFrom.mPos, aTo.mPos, aWeight);
    mRGBA0 = cColour8(aFrom.mRGBA0) * (unsigned char)(255 - weight) + cColour8(aTo.mRGBA0) * weight;
    mRGBA1 = cColour8(aFrom.mRGBA1) * (unsigned char)(255 - weight) + cColour8(aTo.mRGBA1) * weight;

    mInnerSize = aFrom.mInnerSize;
    mInnerSize += (aTo.mInnerSize - aFrom.mInnerSize) * aWeight;
    mOuterSize = aFrom.mOuterSize;
    mOuterSize += (aTo.mOuterSize - aFrom.mOuterSize) * aWeight;
    mIntensityBase = aFrom.mIntensityBase;
    mIntensityBase += (aTo.mIntensityBase - aFrom.mIntensityBase) * aWeight;
    mIntensityVariance = aFrom.mIntensityVariance;
    mIntensityVariance += (aTo.mIntensityVariance - aFrom.mIntensityVariance) * aWeight;

    mWave.Lerp(aFrom.mWave, aTo.mWave, aWeight);
}
