// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleBehaviour: how a Lion particle moves, grows and changes colour over its life.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include "ext-include/common/colour.h"  // cColour8
#include "ext-include/maths/vector.h"  // cVector
class cParticleEmitCurve;
class cParticleTrajectoryCurve;
class cParticleWaveForm;

#ifndef PARTICLEBEHAVIOUR_H
#define PARTICLEBEHAVIOUR_H

#if defined _MSC_VER
    #pragma once
#endif

/// A behaviour parameter: base value and random variance.
struct sParticleBehaviourBaseVariancePack
{
    float base;
    float variance;
};

/// The behaviour parameters (base and variance) packed for the particle build.
class cParticleBehaviourBaseVarianceCompiled
{
public:
    sParticleBehaviourBaseVariancePack aData[47];
    unsigned int size;
    unsigned int dummy;
};

/// Behaviour of a descriptor's particles: eDO_* options and the parameters applied over their life.
class cParticleBehaviour
{
public:
    enum
    {
        eDO_ROTATE_SHIFT = 0,
        eDO_SCALER_SHIFT = 1,
        eDO_SIZE_SHIFT = 2,
        eDO_REVERSE_SHIFT = 3,
        eDO_RADIAL_SHIFT = 4,
        eDO_OFFSETROT_SHIFT = 5,
        eDO_ROTXYZ_SHIFT = 6,
        eDO_SIZEXYZ_SHIFT = 7,
        eDO_DRAG_SHIFT = 8,
        eDO_BURST_SHIFT = 9,
        eDO_SPLINE_SHIFT = 10,
        eDO_INHERITVEL_SHIFT = 11,
        eDO_CLONE_SHIFT = 12,
        eDO_WAVEALPHA_SHIFT = 13,
        eDO_WAVERGB_SHIFT = 14,
        eDO_WAVEX_SHIFT = 15,
        eDO_WAVEY_SHIFT = 16,
        eDO_WAVEZ_SHIFT = 17,
        eDO_COLOURSTEP0_SHIFT = 18,
        eDO_COLOURSTEP1_SHIFT = 19,
        eDO_COLOURSTEP2_SHIFT = 20,
        eDO_COLOURSTEP3_SHIFT = 21,
        eDO_ENDON_ACTIVE_SHIFT = 22,
        eDO_ENDON_SPRITE_SHIFT = 23,
        eDO_PROPORTIONAL_SCALE_SHIFT = 24,
        eDO_EMITTER_WEIGHTING_SHIFT = 25,
        eDO_SPLINE_EMIT_SHIFT = 26,
        eDO_SPLINE_TRAJ_SHIFT = 27,
    };

    cVector mAccBase;
    cVector mAccVariance;
    cVector mAxisBase;
    float mEndOnAlphaFade;
    float mEndOnScale;
    float mEndOnStartAngle;
    float mEndOnEndAngle;
    cVector mOffsetRotXYZBase;
    cVector mOffsetRotXYZVariance;
    cVector mOffsetRotXYZVelBase;
    cVector mOffsetRotXYZVelVariance;
    cVector mOffsetRotXYZAccBase;
    cVector mOffsetRotXYZAccVariance;
    cVector mRotXYZBase;
    cVector mRotXYZVariance;
    cVector mRotXYZVelBase;
    cVector mRotXYZVelVariance;
    cVector mRotXYZAccBase;
    cVector mRotXYZAccVariance;
    cVector mPivotPoint;
    cVector mPosBase;
    cVector mPosVariance;
    cVector mRingRadius;
    cVector mSizeXYZBase;
    cVector mSizeXYZVariance;
    cVector mSizeXYZVelBase;
    cVector mSizeXYZVelVariance;
    cVector mSizeXYZAccBase;
    cVector mSizeXYZAccVariance;
    cVector mVelBase;
    cVector mVelVariance;
    cVector mRGBADiff;
    cVector mColourStepsRGBAv[4];
    float mDivisors[4];
    cColour8 mRGBA0;
    cColour8 mRGBA1;
    cColour8 mRGBABase;
    cColour8 mRGBAVar;
    cColour8 mColour[4];
    float mColourTime[4];
    cColour8 mColourStepRGBA[4];
    float mRGBATime[4];
    unsigned int mColourSteps;
    unsigned int mRGBAVarianceMode;
    float mZero;
    float mAlphaFadeOutPlusInvOneMinusAlphaFadeOut;
    float mAlphaFadeInInv;
    float mNegInvOneMinusAlphaFadeOut;
    float mAlphaFadeIn;
    float mAlphaFadeOut;
    unsigned int mRibbonParticleCount;
    float mCellSize;
    float mCloneScaleInTime;
    float mDragFactorVel;
    float mDragFactorRot;
    float mDragFactorScale;
    float mMass;
    float mSizeBase;
    float mSizeVariance;
    float mSizeVelBase;
    float mSizeVelVariance;
    float mSizeAccBase;
    float mSizeAccVariance;
    float mEmissionRateBase;
    float mEmissionRateVariance;
    float mEmitterStartWeight;
    float mEmitterEndWeight;
    float mEmitterVelWeight;
    float mLifeBase;
    float mLifeVariance;
    cVector mAABBMin;
    cVector mAABBMax;
    float mRadius;
    float mScale;
    float mTimeScale;
    float mTimeScaleVariance;
    unsigned int mEmissionCountClamp;
    unsigned int mEmissionCountClampVariance;
    unsigned int mFlags;
    cParticleWaveForm *mpWaveFormX;
    cParticleWaveForm *mpWaveFormY;
    cParticleWaveForm *mpWaveFormZ;
    cParticleWaveForm *mpWaveFormAlpha;
    cParticleWaveForm *mpWaveFormRGB;
    cParticleEmitCurve *mpEmitCurve;
    cParticleTrajectoryCurve *mpTrajectoryCurve;
    cParticleBehaviour *mpNext;
    cParticleBehaviourBaseVarianceCompiled mBVCompiled;
    unsigned int mPad[1];

    void Init();

    void DeInit();

    void CloneInit(const cParticleBehaviour *);

    void AlphaReScale(const float);

    void RGBReScale(const float);

    void Build();

    void BuildRadius();

    void BuildColourSteps();

    float GetDurationMax() const;

    void Lerp(const cParticleBehaviour *, const cParticleBehaviour *, const float);

    cParticleWaveForm *WaveFormAdd(const unsigned int);

    void WaveFormRemove(const unsigned int);

    cParticleEmitCurve *EmitCurveAdd();

    void EmitCurveRemove();

    cParticleTrajectoryCurve *TrajectoryCurveAdd();

    void TrajectoryCurveRemove();

    void CompileBaseVariance();

    cParticleBehaviour();

    ~cParticleBehaviour();
};

#endif // PARTICLEBEHAVIOUR_H
