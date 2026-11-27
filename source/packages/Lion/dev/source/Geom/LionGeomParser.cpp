// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomParser: reads the geometry descriptors of a Lion effect's text into a cLionGeomEffect.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the file statics are reconstructions; the token arrays are dumped from the
/// binary in their order, including the repeated ROT_ and SCALE_ trajectory tokens).

#include "liongeomparser.h"
#include "liongeombehaviour.h"
#include "liongeomdescriptor.h"
#include "liongeomeffect.h"
#include "liongeomeffectmanager.h"
#include "liongeomplugin.h"
#include "liongeompluginmanager.h"
#include "lionparticleparser.h"
#include "liontokeniser.h"
#include "particlematerial.h"
#include "particlewaveform.h"
#include "xcore/impl/util.h"

#include <stddef.h>

// The map puts the singleton in LionGeomParser.obj.
cLionGeomParser cLionGeomParser::mSingleton;

/// Names of the waveform types (0x8448A7B8), for the descriptor's "*_WAVE?_TYPE" tokens.
static sKeyString sWaveFormTypeStrings[cParticleWaveForm::eTYPE_LIMIT] =
{
    { cParticleWaveForm::eTYPE_NONE, "NONE", 0 },
    { cParticleWaveForm::eTYPE_NOISE, "NOISE", 0 },
    { cParticleWaveForm::eTYPE_NOISE_SMOOTH, "NOISE_SMOOTH", 0 },
    { cParticleWaveForm::eTYPE_SQUARE, "SQUARE", 0 },
    { cParticleWaveForm::eTYPE_SAWTOOTH, "SAWTOOTH", 0 },
    { cParticleWaveForm::eTYPE_SAWTOOTH_INV, "SAWTOOTH_INV", 0 },
    { cParticleWaveForm::eTYPE_SIN, "SIN", 0 },
    { cParticleWaveForm::eTYPE_TRIANGLE, "TRIANGLE", 0 }
};

/// Key table of sWaveFormTypeStrings (0x8448B69C; its dynamic initializer 0x841F79C8 builds the name
/// hashes and validates it). In the binary it follows all of this file's arrays.
static cKeyStringTable sWaveFormTypeTable(sWaveFormTypeStrings, cParticleWaveForm::eTYPE_LIMIT);

/// Members of a geometry effect the text sets (0x8448A818). No code reads its table.
static sLionMemberToken sGeomEffectTokens[2] =
{
    { eLMT_U32, NULL, offsetof(cLionGeomEffect, mRenderGroup), "RENDER_GROUP", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Members of a geometry descriptor the text sets (0x8448A840).
static sLionMemberToken sGeomDescriptorTokens[177] =
{
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mDotProdAdd), "DOTPROD_ADD", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mDotProdBase), "DOTPROD_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mDotProdMax), "DOTPROD_MAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mDotProdMin), "DOTPROD_MIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mDotProdMul), "DOTPROD_MUL", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mDuration), "DURATION", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mFadeInTime), "FADE_IN_TIME", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mFadeOutTime), "FADE_OUT_TIME", 0 },
    { eLMT_U32, NULL, offsetof(cLionGeomDescriptor, mFrameLerpMode), "FRAME_LERP_MODE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mLoopTime), "LOOP_TIME", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPauseTime), "PAUSE_TIME", 0 },
    { eLMT_S32, NULL, offsetof(cLionGeomDescriptor, mPriority), "PRIORITY", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_AXIS, offsetof(cLionGeomDescriptor, mFlags), "FLAG_AXIS", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_CAMFACE, offsetof(cLionGeomDescriptor, mFlags), "FLAG_CAMFACE", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_DISABLED, offsetof(cLionGeomDescriptor, mFlags), "FLAG_DISABLED", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_DOTPROD, offsetof(cLionGeomDescriptor, mFlags), "FLAG_DOTPROD", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_INFINITE, offsetof(cLionGeomDescriptor, mFlags), "FLAG_INFINITE", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_LIT, offsetof(cLionGeomDescriptor, mFlags), "FLAG_LIT", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_PIVOT, offsetof(cLionGeomDescriptor, mFlags), "FLAG_PIVOT", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_REPEAT, offsetof(cLionGeomDescriptor, mFlags), "FLAG_REPEAT", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_TRAJ_POS, offsetof(cLionGeomDescriptor, mFlags), "FLAG_TRAJ_POS", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_TRAJ_ROT, offsetof(cLionGeomDescriptor, mFlags), "FLAG_TRAJ_ROT", 0 },
    { eLMT_FLAG, (void *)cLionGeomDescriptor::eFLAG_TRAJ_SCALE, offsetof(cLionGeomDescriptor, mFlags), "FLAG_TRAJ_SCALE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mPosition.mBase), "POS_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mPosition.mVariance), "POS_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mPosition.mVelBase), "POS_VEL_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mPosition.mVelVariance), "POS_VEL_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mPosition.mAccBase), "POS_ACC_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mPosition.mAccVariance), "POS_ACC_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mAmp), "POS_WAVEX_AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mBase), "POS_WAVEX_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mClampMin), "POS_WAVEX_CLAMPMIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mClampMax), "POS_WAVEX_CLAMPMAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mFreq), "POS_WAVEX_FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mPhase), "POS_WAVEX_PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mAmpVariance), "POS_WAVEX_AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mBaseVariance), "POS_WAVEX_BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mClampMinVariance), "POS_WAVEX_CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mClampMaxVariance), "POS_WAVEX_CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mFreqVariance), "POS_WAVEX_FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mPhaseVariance), "POS_WAVEX_PHASE_VARIANCE", 0 },
    { eLMT_U32, &sWaveFormTypeTable, offsetof(cLionGeomDescriptor, mPosition.mWaveX.mType), "POS_WAVEX_TYPE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mAmp), "POS_WAVEY_AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mBase), "POS_WAVEY_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mClampMin), "POS_WAVEY_CLAMPMIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mClampMax), "POS_WAVEY_CLAMPMAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mFreq), "POS_WAVEY_FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mPhase), "POS_WAVEY_PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mAmpVariance), "POS_WAVEY_AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mBaseVariance), "POS_WAVEY_BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mClampMinVariance), "POS_WAVEY_CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mClampMaxVariance), "POS_WAVEY_CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mFreqVariance), "POS_WAVEY_FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mPhaseVariance), "POS_WAVEY_PHASE_VARIANCE", 0 },
    { eLMT_U32, &sWaveFormTypeTable, offsetof(cLionGeomDescriptor, mPosition.mWaveY.mType), "POS_WAVEY_TYPE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mAmp), "POS_WAVEZ_AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mBase), "POS_WAVEZ_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mClampMin), "POS_WAVEZ_CLAMPMIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mClampMax), "POS_WAVEZ_CLAMPMAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mFreq), "POS_WAVEZ_FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mPhase), "POS_WAVEZ_PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mAmpVariance), "POS_WAVEZ_AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mBaseVariance), "POS_WAVEZ_BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mClampMinVariance), "POS_WAVEZ_CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mClampMaxVariance), "POS_WAVEZ_CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mFreqVariance), "POS_WAVEZ_FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mPhaseVariance), "POS_WAVEZ_PHASE_VARIANCE", 0 },
    { eLMT_U32, &sWaveFormTypeTable, offsetof(cLionGeomDescriptor, mPosition.mWaveZ.mType), "POS_WAVEZ_TYPE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mBase), "ROT_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mVariance), "ROT_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mVelBase), "ROT_VEL_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mVelVariance), "ROT_VEL_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mAccBase), "ROT_ACC_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mAccVariance), "ROT_ACC_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mBase), "ROT_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mVariance), "ROT_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mVelBase), "ROT_VEL_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mVelVariance), "ROT_VEL_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mAccBase), "ROT_ACC_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mRotation.mAccVariance), "ROT_ACC_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mAmp), "ROT_WAVEX_AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mBase), "ROT_WAVEX_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mClampMin), "ROT_WAVEX_CLAMPMIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mClampMax), "ROT_WAVEX_CLAMPMAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mFreq), "ROT_WAVEX_FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mPhase), "ROT_WAVEX_PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mAmpVariance), "ROT_WAVEX_AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mBaseVariance), "ROT_WAVEX_BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mClampMinVariance), "ROT_WAVEX_CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mClampMaxVariance), "ROT_WAVEX_CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mFreqVariance), "ROT_WAVEX_FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mPhaseVariance), "ROT_WAVE_PHASE_VARIANCE", 0 },
    { eLMT_U32, &sWaveFormTypeTable, offsetof(cLionGeomDescriptor, mRotation.mWaveX.mType), "ROT_WAVEX_TYPE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mAmp), "ROT_WAVEY_AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mBase), "ROT_WAVEY_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mClampMin), "ROT_WAVEY_CLAMPMIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mClampMax), "ROT_WAVEY_CLAMPMAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mFreq), "ROT_WAVEY_FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mPhase), "ROT_WAVEY_PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mAmpVariance), "ROT_WAVEY_AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mBaseVariance), "ROT_WAVEY_BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mClampMinVariance), "ROT_WAVEY_CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mClampMaxVariance), "ROT_WAVEY_CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mFreqVariance), "ROT_WAVEY_FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mPhaseVariance), "ROT_WAVE_PHASE_VARIANCE", 0 },
    { eLMT_U32, &sWaveFormTypeTable, offsetof(cLionGeomDescriptor, mRotation.mWaveY.mType), "ROT_WAVEY_TYPE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mAmp), "ROT_WAVEZ_AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mBase), "ROT_WAVEZ_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mClampMin), "ROT_WAVEZ_CLAMPMIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mClampMax), "ROT_WAVEZ_CLAMPMAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mFreq), "ROT_WAVEZ_FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mPhase), "ROT_WAVEZ_PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mAmpVariance), "ROT_WAVEZ_AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mBaseVariance), "ROT_WAVEZ_BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mClampMinVariance), "ROT_WAVEZ_CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mClampMaxVariance), "ROT_WAVEZ_CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mFreqVariance), "ROT_WAVEZ_FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mPhaseVariance), "ROT_WAVE_PHASE_VARIANCE", 0 },
    { eLMT_U32, &sWaveFormTypeTable, offsetof(cLionGeomDescriptor, mRotation.mWaveZ.mType), "ROT_WAVEZ_TYPE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mBase), "SCALE_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mVariance), "SCALE_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mVelBase), "SCALE_VEL_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mVelVariance), "SCALE_VEL_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mAccBase), "SCALE_ACC_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mAccVariance), "SCALE_ACC_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mBase), "SCALE_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mVariance), "SCALE_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mVelBase), "SCALE_VEL_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mVelVariance), "SCALE_VEL_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mAccBase), "SCALE_ACC_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mAccVariance), "SCALE_ACC_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mBase), "SCALE_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mVariance), "SCALE_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mVelBase), "SCALE_VEL_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mVelVariance), "SCALE_VEL_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mAccBase), "SCALE_ACC_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cLionGeomDescriptor, mScale.mAccVariance), "SCALE_ACC_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mAmp), "SCALE_WAVEX_AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mBase), "SCALE_WAVEX_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mClampMin), "SCALE_WAVEX_CLAMPMIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mClampMax), "SCALE_WAVEX_CLAMPMAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mFreq), "SCALE_WAVEX_FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mPhase), "SCALE_WAVEX_PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mAmpVariance), "SCALE_WAVEX_AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mBaseVariance), "SCALE_WAVEX_BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mClampMinVariance), "SCALE_WAVEX_CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mClampMaxVariance), "SCALE_WAVEX_CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mFreqVariance), "SCALE_WAVEX_FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveX.mPhaseVariance), "SCALE_WAVE_PHASE_VARIANCE", 0 },
    { eLMT_U32, &sWaveFormTypeTable, offsetof(cLionGeomDescriptor, mScale.mWaveX.mType), "SCALE_WAVEX_TYPE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mAmp), "SCALE_WAVEY_AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mBase), "SCALE_WAVEY_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mClampMin), "SCALE_WAVEY_CLAMPMIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mClampMax), "SCALE_WAVEY_CLAMPMAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mFreq), "SCALE_WAVEY_FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mPhase), "SCALE_WAVEY_PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mAmpVariance), "SCALE_WAVEY_AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mBaseVariance), "SCALE_WAVEY_BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mClampMinVariance), "SCALE_WAVEY_CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mClampMaxVariance), "SCALE_WAVEY_CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mFreqVariance), "SCALE_WAVEY_FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveY.mPhaseVariance), "SCALE_WAVE_PHASE_VARIANCE", 0 },
    { eLMT_U32, &sWaveFormTypeTable, offsetof(cLionGeomDescriptor, mScale.mWaveY.mType), "SCALE_WAVEY_TYPE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mAmp), "SCALE_WAVEZ_AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mBase), "SCALE_WAVEZ_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mClampMin), "SCALE_WAVEZ_CLAMPMIN", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mClampMax), "SCALE_WAVEZ_CLAMPMAX", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mFreq), "SCALE_WAVEZ_FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mPhase), "SCALE_WAVEZ_PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mAmpVariance), "SCALE_WAVEZ_AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mBaseVariance), "SCALE_WAVEZ_BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mClampMinVariance), "SCALE_WAVEZ_CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mClampMaxVariance), "SCALE_WAVEZ_CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mFreqVariance), "SCALE_WAVEZ_FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mPhaseVariance), "SCALE_WAVE_PHASE_VARIANCE", 0 },
    { eLMT_U32, &sWaveFormTypeTable, offsetof(cLionGeomDescriptor, mScale.mWaveZ.mType), "SCALE_WAVEZ_TYPE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// The words of the geometry chunks (0x8448B618). No code reads its table.
static sKeyString sGeomKeywordStrings[11] =
{
    { 0, "null", 0 },
    { 1, "<", 0 },
    { 2, ">", 0 },
    { 3, "{", 0 },
    { 4, "}", 0 },
    { 5, "=", 0 },
    { 6, "LION_GEOM_ANIM", 0 },
    { 7, "LION_GEOM_BEHAVIOUR", 0 },
    { 8, "LION_GEOM_CHANNEL", 0 },
    { 9, "LION_GEOM_EFFECT", 0 },
    { 10, "LION_GEOM_DESCRIPTOR", 0 }
};

/// Key table of sGeomKeywordStrings (0x8448B6A4; dynamic initializer 0x841F7A08).
static cKeyStringTable sGeomKeywordTable(sGeomKeywordStrings, 11);

/// Token table of sGeomDescriptorTokens (0x8448B6AC; dynamic initializer 0x841F7A48).
static cLionTokenTable sGeomDescriptorTokenTable(sGeomDescriptorTokens);

/// Token table of sGeomEffectTokens (0x8448B6B0; dynamic initializer 0x841F7A80).
static cLionTokenTable sGeomEffectTokenTable(sGeomEffectTokens);

// 0x831D5DA0
void cLionGeomParser::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x831D5DA8
void cLionGeomParser::AppDeInit()
{
}

/**
  \brief Builds a geometry effect from the LION_GEOM_DESCRIPTOR chunks of an effect's text.

         Each descriptor chunk names its shape plugin (fifth argument of the header; chunks of
         unknown shapes, and other chunks, are skipped); its member lines go through the descriptor
         token table, and its LION_GEOM_BEHAVIOUR / LION_GEOM_MATERIAL chunks add a behaviour (read
         through the plugin's token table) and the material. The parse ends at the end of the text or
         when the block it started in closes.

  \param apText  The effect's text.
  \param aEnd    End offset of the text.
  \param aPos    Offset to read from; advanced past the lines read.
  \param apName  The effect's name.
  \return        The effect (made before the text is read, so possibly empty).
*/
// 0x831D5DB0
cLionGeomEffect *cLionGeomParser::TextLoad(const char *apText, const unsigned int aEnd, unsigned int &aPos, const char *apName)
{
    enum
    {
        kMODE_FIND,             // looking for a LION_GEOM_DESCRIPTOR chunk
        kMODE_DESCRIPTOR_READ,  // inside a descriptor's block
        kMODE_BEHAVIOUR_READ,   // inside a descriptor's LION_GEOM_BEHAVIOUR block
        kMODE_MATERIAL_READ     // inside a descriptor's LION_GEOM_MATERIAL block
    };

    cLionArgsParser args;
    cLionGeomBehaviour *pBehaviour = NULL;
    cLionGeomDescriptor *pDescriptor = NULL;
    cParticleMaterial *pMaterial = NULL;
    unsigned int done = false;
    unsigned int depth = 0;
    unsigned int mode = kMODE_FIND;
    cLionGeomEffect *pEffect = cLionGeomEffectManager::GetMe()->EffectCreate(apName);

    while (aPos < aEnd && !done)
    {
        aPos = args.BuildArgs(apText, aPos, aEnd);

        switch (mode)
        {
        case kMODE_FIND:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp("LION_GEOM_DESCRIPTOR", args.GetpArg(1)) == 0
                        && cLionGeomPluginManager::GetMe()->GetpPlugin(args.GetpArg(4)) != NULL)
                    {
                        pDescriptor = pEffect->DescriptorAdd(args.GetpArg(4));
                        mode = kMODE_DESCRIPTOR_READ;
                    }
                    else
                    {
                        aPos = args.ChunkSkip(apText, aPos, aEnd);
                    }
                }
                else
                {
                    // Braces outside the descriptors: the parse ends when the enclosing block closes.
                    const char token = args.GetpArg(0)[0];

                    if (token == '{')
                    {
                        ++depth;
                    }
                    else if (token == '}')
                    {
                        if (--depth == 0)
                        {
                            done = true;
                        }
                    }
                }
            }
            break;

        case kMODE_DESCRIPTOR_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp("LION_GEOM_BEHAVIOUR", args.GetpArg(1)) == 0)
                    {
                        pBehaviour = pDescriptor->BehaviourAdd();
                        mode = kMODE_BEHAVIOUR_READ;
                    }
                    else if (xcore::stricmp("LION_GEOM_MATERIAL", args.GetpArg(1)) == 0)
                    {
                        pMaterial = pDescriptor->MaterialAdd();
                        mode = kMODE_MATERIAL_READ;
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    mode = kMODE_FIND;
                }
                else
                {
                    sGeomDescriptorTokenTable.MemberBuild(args, pDescriptor, NULL);
                }
            }
            break;

        case kMODE_BEHAVIOUR_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    mode = kMODE_DESCRIPTOR_READ;
                }
                else
                {
                    pDescriptor->mpPlugin->GetpTokenTable()->MemberBuild(args, pBehaviour, NULL);
                }
            }
            break;

        case kMODE_MATERIAL_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    // The material draws in its descriptor's render group.
                    mode = kMODE_DESCRIPTOR_READ;
                    pMaterial->mLayer = pDescriptor->mRenderGroup;
                    pMaterial->Build();
                }
                else
                {
                    cLionParticleParser::GetMe()->GetpMaterialTokenTable()->MemberBuild(args, pMaterial, mpAllocator);
                }
            }
            break;
        }
    }

    return pEffect;
}

/**
  \brief The token table of a geometry descriptor's members.
*/
// 0x831D6078
cLionTokenTable *cLionGeomParser::GetpDescriptorTokenTable()
{
    return &sGeomDescriptorTokenTable;
}
