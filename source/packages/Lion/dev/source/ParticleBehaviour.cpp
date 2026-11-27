// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleBehaviour: defaults, build (derived colour, fade and radius values, the packed base/variance
/// table), lerp between two behaviours and the wave forms and curves a behaviour owns.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (layout,
/// names of parameters, locals and the file-local cParticleRadiusBuilder are reconstructions).
/// ParticleBehaviour.obj also emitted the inline members of vector.h (operator+, Lerp4), colour.h
/// (operator-=) and particlecurve.h (Init/DeInit) and the implicit operator= of cParticleBehaviour and
/// the curves first.

#include "particlebehaviour.h"
#include "particlecurve.h"
#include "particlewaveform.h"
#include "lionparticleeffectmanager.h"
#include "particlerender/particlerender.h"
#include "ext-include/common/colour.h"
#include "ext-include/maths/vector.h"
#include "ext-include/coreallocator/itaggedallocator.h"
#include "ext-include/maths/inlinemathsutils.h"

#include <stddef.h>

/// Wave form slots of a behaviour (WaveFormAdd / WaveFormRemove), in chunk type order (the same values
/// as LionChunkManager.cpp's).
enum
{
    kBEHAVIOUR_WAVE_ALPHA = 0,
    kBEHAVIOUR_WAVE_RGB = 1,
    kBEHAVIOUR_WAVE_X = 2,
    kBEHAVIOUR_WAVE_Y = 3,
    kBEHAVIOUR_WAVE_Z = 4,
    kBEHAVIOUR_WAVE_COUNT = 5
};

/// cParticleBehaviour::mRGBAVarianceMode that adds a random 0..1 colour weight to the packed table.
#define PARTICLE_RGBA_VARIANCE_RANDOM 2

/// Time step of the radius sampling (BuildRadius): one frame at 60 Hz.
#define PARTICLE_RADIUS_STEP (1.0f / 60.0f)

/// Value of each colour step divisor until BuildColourSteps fills it.
#define PARTICLE_DIVISOR_DEFAULT 1.0e-30f

/// aFrom + (aTo - aFrom) * aWeight for floats (cParticleBehaviour::Lerp).
#define PARTICLE_LERP(aFrom, aTo, aWeight) (((aTo) - (aFrom)) * (aWeight) + (aFrom))

/// Clamps a colour channel value (a float variable) to 0..255.
#define PARTICLE_CLAMP_CHANNEL(aValue) \
    if ((aValue) > 255.0f)             \
    {                                  \
        (aValue) = 255.0f;             \
    }                                  \
    else if ((aValue) < 0.0f)          \
    {                                  \
        (aValue) = 0.0f;               \
    }

/// Sets an entry of a cParticleBehaviourBaseVarianceCompiled table.
#define PARTICLE_PACK(aEntry, aBase, aVariance) \
    (aEntry).base = (aBase);                     \
    (aEntry).variance = (aVariance)

/**
  \brief Sets the defaults: no motion except an upward velocity of 1, a centred pivot, a 0.5 x 0.5 size,
         white colour steps, a life of 1 and 7 emissions, no wave forms or curves.
*/
// 0x831E4978
void cParticleBehaviour::Init()
{
    mAxisBase.Zero();
    mAccBase.Zero();
    mAccVariance.Zero();
    mEndOnScale = 0.0f;
    mEndOnStartAngle = 0.0f;
    mEndOnAlphaFade = 1.0f;
    mEndOnEndAngle = 1.0f;
    mOffsetRotXYZBase.Zero();
    mOffsetRotXYZVariance.Zero();
    mOffsetRotXYZVelBase.Zero();
    mOffsetRotXYZVelVariance.Zero();
    mOffsetRotXYZAccBase.Zero();
    mOffsetRotXYZAccVariance.Zero();
    mPivotPoint.Set(0.5f, 0.5f, 0.5f, 0.0f);
    mRotXYZBase.Zero();
    mRotXYZVariance.Zero();
    mRotXYZVelBase.Zero();
    mRotXYZVelVariance.Zero();
    mRotXYZAccBase.Zero();
    mRotXYZAccVariance.Zero();
    mPosBase.Zero();
    mPosVariance.Zero();
    mRingRadius.Zero();
    mSizeXYZBase.Set(0.5f, 0.5f, 0.0f, 0.0f);
    mSizeXYZVariance.Zero();
    mSizeXYZVelBase.Zero();
    mSizeXYZVelVariance.Zero();
    mSizeXYZAccBase.Zero();
    mSizeXYZAccVariance.Zero();
    mVelBase.Set(0.0f, 1.0f, 0.0f, 0.0f);
    mVelVariance.Zero();

    for (unsigned int step = 0; step < 4; ++step)
    {
        mColourTime[step] = 0.0f;
        mColour[step].SetRGBA(0xFFFFFFFFu);
        mColourStepRGBA[step].SetRGBA(0xFFFFFFFFu);
        mRGBATime[step] = 0.0f;
    }

    mColourSteps = 0;
    mRGBA0.BuildIdentity();
    mRGBA1.BuildIdentity();
    mRGBABase.SetRGBA(0u);
    mRGBAVar.SetRGBA(0u);
    mRGBADiff.Zero();
    mRibbonParticleCount = 0;
    mEmissionCountClamp = 0;
    mAlphaFadeIn = 0.0f;
    mEmissionCountClampVariance = 0;
    mAlphaFadeOut = 1.0f;
    mRGBAVarianceMode = 0;
    mCellSize = 1.0f;
    mFlags = 0;
    mCloneScaleInTime = 0.0f;
    mpWaveFormAlpha = NULL;
    mDragFactorVel = 0.0f;
    mpWaveFormRGB = NULL;
    mDragFactorRot = 0.0f;
    mpWaveFormX = NULL;
    mDragFactorScale = 0.0f;
    mpWaveFormY = NULL;
    mMass = 0.0f;
    mpWaveFormZ = NULL;
    mLifeBase = 1.0f;
    mpEmitCurve = NULL;
    mLifeVariance = 0.0f;
    mpTrajectoryCurve = NULL;
    mEmissionRateBase = 7.0f;
    mpNext = NULL;
    mEmissionRateVariance = 0.0f;
    mEmitterStartWeight = 0.0f;
    mEmitterEndWeight = 1.0f;
    mEmitterVelWeight = 1.0f;
    mScale = 1.0f;
    mTimeScale = 1.0f;
    mTimeScaleVariance = 0.0f;
    mSizeBase = 1.0f;
    mSizeVariance = 0.0f;
    mSizeVelBase = 0.0f;
    mSizeVelVariance = 0.0f;
    mSizeAccBase = 0.0f;
    mSizeAccVariance = 0.0f;
}

/**
  \brief Packs the base/variance pairs a new particle draws its random values from into mBVCompiled, in
         the order the particle build reads them: life, position, velocity, acceleration, then the
         optional radial direction, offset rotation, rotation and size parameters the flags enable.
*/
// 0x831E4C50
void cParticleBehaviour::CompileBaseVariance()
{
    sParticleBehaviourBaseVariancePack *pPack = mBVCompiled.aData;

    PARTICLE_PACK(pPack[0], mLifeBase, mLifeVariance);
    ++pPack;

    PARTICLE_PACK(pPack[0], mPosBase.GetX(), mPosVariance.GetX());
    PARTICLE_PACK(pPack[1], mPosBase.GetY(), mPosVariance.GetY());
    PARTICLE_PACK(pPack[2], mPosBase.GetZ(), mPosVariance.GetZ());
    PARTICLE_PACK(pPack[3], mVelBase.GetX(), mVelVariance.GetX());
    PARTICLE_PACK(pPack[4], mVelBase.GetY(), mVelVariance.GetY());
    PARTICLE_PACK(pPack[5], mVelBase.GetZ(), mVelVariance.GetZ());
    PARTICLE_PACK(pPack[6], mAccBase.GetX(), mAccVariance.GetX());
    PARTICLE_PACK(pPack[7], mAccBase.GetY(), mAccVariance.GetY());
    PARTICLE_PACK(pPack[8], mAccBase.GetZ(), mAccVariance.GetZ());
    pPack += 9;

    if (mFlags & (1 << eDO_RADIAL_SHIFT))
    {
        // A random direction: each component in -1..1.
        PARTICLE_PACK(pPack[0], -1.0f, 2.0f);
        PARTICLE_PACK(pPack[1], -1.0f, 2.0f);
        PARTICLE_PACK(pPack[2], -1.0f, 2.0f);
        pPack += 3;
    }

    if (mFlags & (1 << eDO_OFFSETROT_SHIFT))
    {
        PARTICLE_PACK(pPack[0], mOffsetRotXYZBase.GetX(), mOffsetRotXYZVariance.GetX());
        PARTICLE_PACK(pPack[1], mOffsetRotXYZBase.GetY(), mOffsetRotXYZVariance.GetY());
        PARTICLE_PACK(pPack[2], mOffsetRotXYZBase.GetZ(), mOffsetRotXYZVariance.GetZ());
        PARTICLE_PACK(pPack[3], mOffsetRotXYZVelBase.GetX(), mOffsetRotXYZVelVariance.GetX());
        PARTICLE_PACK(pPack[4], mOffsetRotXYZVelBase.GetY(), mOffsetRotXYZVelVariance.GetY());
        PARTICLE_PACK(pPack[5], mOffsetRotXYZVelBase.GetZ(), mOffsetRotXYZVelVariance.GetZ());
        PARTICLE_PACK(pPack[6], mOffsetRotXYZAccBase.GetX(), mOffsetRotXYZAccVariance.GetX());
        PARTICLE_PACK(pPack[7], mOffsetRotXYZAccBase.GetY(), mOffsetRotXYZAccVariance.GetY());
        PARTICLE_PACK(pPack[8], mOffsetRotXYZAccBase.GetZ(), mOffsetRotXYZAccVariance.GetZ());
        pPack += 9;
    }

    if (mFlags & (1 << eDO_ROTATE_SHIFT))
    {
        // Screen-space rotation: only the z angle.
        PARTICLE_PACK(pPack[0], mRotXYZBase.GetZ(), mRotXYZVariance.GetZ());
        PARTICLE_PACK(pPack[1], mRotXYZVelBase.GetZ(), mRotXYZVelVariance.GetZ());
        PARTICLE_PACK(pPack[2], mRotXYZAccBase.GetZ(), mRotXYZAccVariance.GetZ());
        pPack += 3;
    }
    else if (mFlags & (1 << eDO_ROTXYZ_SHIFT))
    {
        PARTICLE_PACK(pPack[0], mRotXYZBase.GetX(), mRotXYZVariance.GetX());
        PARTICLE_PACK(pPack[1], mRotXYZBase.GetY(), mRotXYZVariance.GetY());
        PARTICLE_PACK(pPack[2], mRotXYZBase.GetZ(), mRotXYZVariance.GetZ());
        PARTICLE_PACK(pPack[3], mRotXYZVelBase.GetX(), mRotXYZVelVariance.GetX());
        PARTICLE_PACK(pPack[4], mRotXYZVelBase.GetY(), mRotXYZVelVariance.GetY());
        PARTICLE_PACK(pPack[5], mRotXYZVelBase.GetZ(), mRotXYZVelVariance.GetZ());
        PARTICLE_PACK(pPack[6], mRotXYZAccBase.GetX(), mRotXYZAccVariance.GetX());
        PARTICLE_PACK(pPack[7], mRotXYZAccBase.GetY(), mRotXYZAccVariance.GetY());
        PARTICLE_PACK(pPack[8], mRotXYZAccBase.GetZ(), mRotXYZAccVariance.GetZ());
        pPack += 9;
    }

    if (mFlags & (1 << eDO_SIZEXYZ_SHIFT))
    {
        PARTICLE_PACK(pPack[0], mSizeXYZBase.GetX(), mSizeXYZVariance.GetX());
        PARTICLE_PACK(pPack[1], mSizeXYZBase.GetY(), mSizeXYZVariance.GetY());
        PARTICLE_PACK(pPack[2], mSizeXYZBase.GetZ(), mSizeXYZVariance.GetZ());
        PARTICLE_PACK(pPack[3], mSizeXYZVelBase.GetX(), mSizeXYZVelVariance.GetX());
        PARTICLE_PACK(pPack[4], mSizeXYZVelBase.GetY(), mSizeXYZVelVariance.GetY());
        PARTICLE_PACK(pPack[5], mSizeXYZVelBase.GetZ(), mSizeXYZVelVariance.GetZ());
        PARTICLE_PACK(pPack[6], mSizeXYZAccBase.GetX(), mSizeXYZAccVariance.GetX());
        PARTICLE_PACK(pPack[7], mSizeXYZAccBase.GetY(), mSizeXYZAccVariance.GetY());
        PARTICLE_PACK(pPack[8], mSizeXYZAccBase.GetZ(), mSizeXYZAccVariance.GetZ());
        pPack += 9;
    }
    else
    {
        // Uniform size: the x components only.
        PARTICLE_PACK(pPack[0], mSizeXYZBase.GetX(), mSizeXYZVariance.GetX());
        PARTICLE_PACK(pPack[1], mSizeXYZVelBase.GetX(), mSizeXYZVelVariance.GetX());
        PARTICLE_PACK(pPack[2], mSizeXYZAccBase.GetX(), mSizeXYZAccVariance.GetX());
        pPack += 3;
    }

    if (mRGBAVarianceMode == PARTICLE_RGBA_VARIANCE_RANDOM)
    {
        PARTICLE_PACK(pPack[0], 0.0f, 1.0f);
        ++pPack;
    }

    mBVCompiled.size = pPack - mBVCompiled.aData;
}

/**
  \brief Collects the enabled colour steps (eDO_COLOURSTEP0..3) and their times into mColourStepRGBA /
         mRGBATime, counting them in mColourSteps.
*/
// 0x831E5880
void cParticleBehaviour::BuildColourSteps()
{
    mColourSteps = 0;

    if (mFlags & (1 << eDO_COLOURSTEP0_SHIFT))
    {
        mColourStepRGBA[mColourSteps] = mColour[0];
        mRGBATime[mColourSteps++] = mColourTime[0];
    }

    if (mFlags & (1 << eDO_COLOURSTEP1_SHIFT))
    {
        mColourStepRGBA[mColourSteps] = mColour[1];
        mRGBATime[mColourSteps++] = mColourTime[1];
    }

    if (mFlags & (1 << eDO_COLOURSTEP2_SHIFT))
    {
        mColourStepRGBA[mColourSteps] = mColour[2];
        mRGBATime[mColourSteps++] = mColourTime[2];
    }

    if (mFlags & (1 << eDO_COLOURSTEP3_SHIFT))
    {
        mColourStepRGBA[mColourSteps] = mColour[3];
        mRGBATime[mColourSteps++] = mColourTime[3];
    }
}

/// Extent of a particle's motion p + v t + a t^2 / 2 over its life, for base and base + variance of
/// each of p, v and a (BuildRadius); local to this file.
class cParticleRadiusBuilder
{
public:
    cVector mMin;   ///< Smallest position per axis (Build with vectors).
    cVector mMax;   ///< Largest position per axis.
    float mCurMin;  ///< Smallest position of the axis being sampled.
    float mCurMax;  ///< Largest position of the axis being sampled.

    // 0x831E5990
    cParticleRadiusBuilder()
    {
    }

    void Build(const float &aPos, const float &aPosVariance, const float &aVel, const float &aVelVariance,
               const float &aAcc, const float &aAccVariance, float aTime);

    void Build(const cVector &aPos, const cVector &aPosVariance, const cVector &aVel, const cVector &aVelVariance,
               const cVector &aAcc, const cVector &aAccVariance, float aTime);
};

/**
  \brief Longest life a particle can have.
  \return mLifeBase + mLifeVariance.
*/
// 0x831E5998
float cParticleBehaviour::GetDurationMax() const
{
    return mLifeBase + mLifeVariance;
}

/**
  \brief Frees one of the behaviour's wave forms.
  \param aWave  Which one (kBEHAVIOUR_WAVE_*); other values do nothing.
*/
// 0x831E59A8
void cParticleBehaviour::WaveFormRemove(const unsigned int aWave)
{
    switch (aWave)
    {
    case kBEHAVIOUR_WAVE_ALPHA:
        if (mpWaveFormAlpha != NULL)
        {
            cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(mpWaveFormAlpha, 0);
            mpWaveFormAlpha = NULL;
        }
        break;

    case kBEHAVIOUR_WAVE_RGB:
        if (mpWaveFormRGB != NULL)
        {
            cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(mpWaveFormRGB, 0);
            mpWaveFormRGB = NULL;
        }
        break;

    case kBEHAVIOUR_WAVE_X:
        if (mpWaveFormX != NULL)
        {
            cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(mpWaveFormX, 0);
            mpWaveFormX = NULL;
        }
        break;

    case kBEHAVIOUR_WAVE_Y:
        if (mpWaveFormY != NULL)
        {
            cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(mpWaveFormY, 0);
            mpWaveFormY = NULL;
        }
        break;

    case kBEHAVIOUR_WAVE_Z:
        if (mpWaveFormZ != NULL)
        {
            cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(mpWaveFormZ, 0);
            mpWaveFormZ = NULL;
        }
        break;
    }
}

/**
  \brief Unregisters the emission curve from the renderer and frees it.
*/
// 0x831E5B48
void cParticleBehaviour::EmitCurveRemove()
{
    if (mpEmitCurve != NULL)
    {
        cParticleRender::GetMe()->GetpRenderer()->CurveUnRegister(mpEmitCurve);
        mpEmitCurve->DeInit();
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(mpEmitCurve, 0);
        mpEmitCurve = NULL;
    }
}

/**
  \brief Unregisters the trajectory curve from the renderer and frees it.
*/
// 0x831E5BC8
void cParticleBehaviour::TrajectoryCurveRemove()
{
    if (mpTrajectoryCurve != NULL)
    {
        cParticleRender::GetMe()->GetpRenderer()->CurveUnRegister(mpTrajectoryCurve);
        mpTrajectoryCurve->DeInit();
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(mpTrajectoryCurve, 0);
        mpTrajectoryCurve = NULL;
    }
}

/**
  \brief Widens mCurMin / mCurMax by the positions p + v t + a t^2 / 2 at time aTime, for p, v and a each at
         base and base + variance, and by the turning points of those paths before aTime.
  \param aPos          Position base.
  \param aPosVariance  Position variance.
  \param aVel          Velocity base.
  \param aVelVariance  Velocity variance.
  \param aAcc          Acceleration base.
  \param aAccVariance  Acceleration variance.
  \param aTime         Time to sample.
*/
// 0x831E5C48
void cParticleRadiusBuilder::Build(const float &aPos, const float &aPosVariance, const float &aVel, const float &aVelVariance,
                                   const float &aAcc, const float &aAccVariance, float aTime)
{
    float vel[2];
    float pos[2];
    float acc[2];

    vel[0] = aVel;
    vel[1] = aVel + aVelVariance;
    pos[0] = aPos;
    pos[1] = aPos + aPosVariance;
    acc[0] = aAcc;
    acc[1] = aAcc + aAccVariance;

    mCurMin = (mCurMin < pos[1]) ? mCurMin : pos[1];
    mCurMax = (mCurMax > pos[1]) ? mCurMax : pos[1];

    const float timeSquared = aTime * aTime;

    for (unsigned int p = 0; p < 2; ++p)
    {
        for (unsigned int v = 0; v < 2; ++v)
        {
            for (unsigned int a = 0; a < 2; ++a)
            {
                const float position = pos[p] + vel[v] * aTime + timeSquared * acc[a] * 0.5f;

                mCurMin = (mCurMin < position) ? mCurMin : position;
                mCurMax = (mCurMax > position) ? mCurMax : position;
            }
        }
    }

    for (unsigned int a = 0; a < 2; ++a)
    {
        for (unsigned int v = 0; v < 2; ++v)
        {
            for (unsigned int p = 0; p < 2; ++p)
            {
                if (acc[a] != 0.0f && vel[v] != 0.0f)
                {
                    // The path turns where its velocity v + a t is zero.
                    const float negVel = -vel[v];
                    const float turnTime = negVel / (acc[a] * 2.0f);

                    if (turnTime > 0.0f && turnTime < aTime)
                    {
                        const float velOffset = vel[v] * turnTime;
                        const float position = acc[a] * turnTime * turnTime * 0.5f + velOffset + pos[p];

                        mCurMin = (mCurMin < position) ? mCurMin : position;
                        mCurMax = (mCurMax > position) ? mCurMax : position;
                    }
                }
            }
        }
    }
}

/**
  \brief Builds mMin / mMax, the per-axis extent of the motion over aTime, sampling each axis every frame.
  \param aPos          Position base.
  \param aPosVariance  Position variance.
  \param aVel          Velocity base.
  \param aVelVariance  Velocity variance.
  \param aAcc          Acceleration base.
  \param aAccVariance  Acceleration variance.
  \param aTime         Time span (the longest particle life).
*/
// 0x831E5E70
void cParticleRadiusBuilder::Build(const cVector &aPos, const cVector &aPosVariance, const cVector &aVel, const cVector &aVelVariance,
                                   const cVector &aAcc, const cVector &aAccVariance, float aTime)
{
    float time;

    mCurMin = aPos.GetX();
    mCurMax = aPos.GetX();

    for (time = 0.0f; time <= aTime; time += PARTICLE_RADIUS_STEP)
    {
        Build(aPos.GetX(), aPosVariance.GetX(), aVel.GetX(), aVelVariance.GetX(), aAcc.GetX(), aAccVariance.GetX(), time);
    }

    mMin.SetX(mCurMin);
    mMax.SetX(mCurMax);
    mCurMin = aPos.GetY();
    mCurMax = aPos.GetY();

    for (time = 0.0f; time <= aTime; time += PARTICLE_RADIUS_STEP)
    {
        Build(aPos.GetY(), aPosVariance.GetY(), aVel.GetY(), aVelVariance.GetY(), aAcc.GetY(), aAccVariance.GetY(), time);
    }

    mMin.SetY(mCurMin);
    mMax.SetY(mCurMax);
    mCurMin = aPos.GetZ();
    mCurMax = aPos.GetZ();

    for (time = 0.0f; time <= aTime; time += PARTICLE_RADIUS_STEP)
    {
        Build(aPos.GetZ(), aPosVariance.GetZ(), aVel.GetZ(), aVelVariance.GetZ(), aAcc.GetZ(), aAccVariance.GetZ(), time);
    }

    mMin.SetZ(mCurMin);
    mMax.SetZ(mCurMax);
}

/**
  \brief Frees the behaviour's wave forms and curves.
*/
// 0x831E6098
void cParticleBehaviour::DeInit()
{
    for (unsigned int wave = 0; wave < kBEHAVIOUR_WAVE_COUNT; ++wave)
    {
        WaveFormRemove(wave);
    }

    EmitCurveRemove();
    TrajectoryCurveRemove();
}

/**
  \brief Derives the values the particle update reads from the edited ones: colour difference, base and
         variance of the start colours, colour steps and their divisors, fade factors; registers the
         curves with the renderer and packs the base/variance table.
*/
// 0x831E6258
void cParticleBehaviour::Build()
{
    cVector rgba0;
    cVector rgba1;

    rgba0.FromU32(mRGBA0.GetRGBA());
    rgba1.FromU32(mRGBA1.GetRGBA());
    mRGBADiff.Sub4(rgba1, rgba0);

    // Base = the smaller of the two start colours, variance = the larger (minus the base below), per
    // channel.
    if (mRGBA0.GetR() > mRGBA1.GetR())
    {
        mRGBABase.SetR(mRGBA1.GetR());
        mRGBAVar.SetR(mRGBA0.GetR());
    }
    else
    {
        mRGBABase.SetR(mRGBA0.GetR());
        mRGBAVar.SetR(mRGBA1.GetR());
    }

    if (mRGBA0.GetG() > mRGBA1.GetG())
    {
        mRGBABase.SetG(mRGBA1.GetG());
        mRGBAVar.SetG(mRGBA0.GetG());
    }
    else
    {
        mRGBABase.SetG(mRGBA0.GetG());
        mRGBAVar.SetG(mRGBA1.GetG());
    }

    if (mRGBA0.GetB() > mRGBA1.GetB())
    {
        mRGBABase.SetB(mRGBA1.GetB());
        mRGBAVar.SetB(mRGBA0.GetB());
    }
    else
    {
        mRGBABase.SetB(mRGBA0.GetB());
        mRGBAVar.SetB(mRGBA1.GetB());
    }

    if (mRGBA0.GetA() > mRGBA1.GetA())
    {
        mRGBABase.SetA(mRGBA1.GetA());
        mRGBAVar.SetA(mRGBA0.GetA());
    }
    else
    {
        mRGBABase.SetA(mRGBA0.GetA());
        mRGBAVar.SetA(mRGBA1.GetA());
    }

    mRGBAVar -= mRGBABase;

    BuildColourSteps();

    mZero = 0.0f;
    mAlphaFadeInInv = (mAlphaFadeIn != 0.0f) ? (1.0f / mAlphaFadeIn) : 1.0f;

    const float oneMinusAlphaFadeOut = 1.0f - mAlphaFadeOut;

    // As shipped: mAlphaFadeOut plus 1 - mAlphaFadeOut (always 1), not plus its inverse as the name says.
    mAlphaFadeOutPlusInvOneMinusAlphaFadeOut = mAlphaFadeOut + oneMinusAlphaFadeOut;
    mNegInvOneMinusAlphaFadeOut = -((oneMinusAlphaFadeOut != 0.0f) ? (1.0f / oneMinusAlphaFadeOut) : 1.0f);

    mDivisors[0] = mDivisors[1] = mDivisors[2] = mDivisors[3] = PARTICLE_DIVISOR_DEFAULT;

    for (unsigned int step = 0; step < mColourSteps; ++step)
    {
        mColourStepsRGBAv[step].FromU32(mColourStepRGBA[step].GetRGBA());

        if (step != 0)
        {
            // Reciprocal of the time from the previous step to this one.
            const float span = mRGBATime[step] - mRGBATime[step - 1];

            mDivisors[step - 1] = (span == 0.0f) ? 1.0f : (1.0f / span);
        }
    }

    if (mpEmitCurve != NULL)
    {
        cParticleRender::GetMe()->GetpRenderer()->CurveRegister(mpEmitCurve, mpEmitCurve->mpSplineName);
    }

    if (mpTrajectoryCurve != NULL)
    {
        cParticleRender::GetMe()->GetpRenderer()->CurveRegister(mpTrajectoryCurve, mpTrajectoryCurve->mpSplineName);
    }

    CompileBaseVariance();
}

/**
  \brief Builds the bounds of everything a particle can cover over its longest life (mAABBMin/mAABBMax,
         grown by half the smallest/largest particle size) and mRadius, the scaled distance of the
         farther corner.
*/
// 0x831E6650
void cParticleBehaviour::BuildRadius()
{
    float size;
    float sizeVariance;
    float sizeVel;
    float sizeVelVariance;
    float sizeAcc;
    float sizeAccVariance;

    if (mFlags & (1 << eDO_SIZEXYZ_SHIFT))
    {
        size = mSizeXYZBase.Length();
        sizeVariance = mSizeXYZVariance.Length();
        sizeVel = mSizeXYZVelBase.Length();
        sizeVelVariance = mSizeXYZVelVariance.Length();
        sizeAcc = mSizeXYZAccBase.Length();
        sizeAccVariance = mSizeXYZAccVariance.Length();
    }
    else
    {
        size = mSizeXYZBase.GetX();
        sizeVariance = mSizeXYZVariance.GetX();
        sizeVel = mSizeXYZVelBase.GetX();
        sizeVelVariance = mSizeXYZVelVariance.GetX();
        sizeAcc = mSizeXYZAccBase.GetX();
        sizeAccVariance = mSizeXYZAccVariance.GetX();
    }

    const float life = GetDurationMax();
    cParticleRadiusBuilder posBuilder;
    cParticleRadiusBuilder sizeBuilder;

    posBuilder.Build(mPosBase, mPosVariance, mVelBase, mVelVariance, mAccBase, mAccVariance, life);

    sizeBuilder.mCurMin = size;
    sizeBuilder.mCurMax = size;

    for (float time = 0.0f; time <= life; time += PARTICLE_RADIUS_STEP)
    {
        sizeBuilder.Build(size, sizeVariance, sizeVel, sizeVelVariance, sizeAcc, sizeAccVariance, time);
    }

    const float halfMinSize = sizeBuilder.mCurMin * 0.5f;
    const float halfMaxSize = sizeBuilder.mCurMax * 0.5f;

    const cVector halfMin(halfMinSize, halfMinSize, halfMinSize, 0.0f);
    const cVector halfMax(halfMaxSize, halfMaxSize, halfMaxSize, 0.0f);
    const cVector aabbMin = posBuilder.mMin - halfMin;
    const cVector aabbMax = posBuilder.mMax + halfMax;

    mAABBMin = aabbMin;
    mAABBMax = aabbMax;

    const float minLength = aabbMin.Length();
    const float maxLength = aabbMax.Length();

    mRadius = mScale * ((minLength > maxLength) ? minLength : maxLength);
}

/**
  \brief Blends two behaviours: continuous values are interpolated, counts, flags, modes, wave forms and
         curves taken from the nearer one; then builds the result.
  \param apFrom   Behaviour at weight 0.
  \param apTo     Behaviour at weight 1.
  \param aWeight  Blend weight 0..1.
*/
// 0x831E68A8
void cParticleBehaviour::Lerp(const cParticleBehaviour *apFrom, const cParticleBehaviour *apTo, const float aWeight)
{
    mAccBase.Lerp(apFrom->mAccBase, apTo->mAccBase, aWeight);
    mAccVariance.Lerp(apFrom->mAccVariance, apTo->mAccVariance, aWeight);
    mAxisBase.Lerp(apFrom->mAxisBase, apTo->mAxisBase, aWeight);
    mEndOnAlphaFade = PARTICLE_LERP(apFrom->mEndOnAlphaFade, apTo->mEndOnAlphaFade, aWeight);
    mEndOnScale = PARTICLE_LERP(apFrom->mEndOnScale, apTo->mEndOnScale, aWeight);
    mEndOnStartAngle = PARTICLE_LERP(apFrom->mEndOnStartAngle, apTo->mEndOnStartAngle, aWeight);
    mEndOnEndAngle = PARTICLE_LERP(apFrom->mEndOnEndAngle, apTo->mEndOnEndAngle, aWeight);
    mOffsetRotXYZBase.Lerp(apFrom->mOffsetRotXYZBase, apTo->mOffsetRotXYZBase, aWeight);
    mOffsetRotXYZVariance.Lerp(apFrom->mOffsetRotXYZVariance, apTo->mOffsetRotXYZVariance, aWeight);
    mOffsetRotXYZVelBase.Lerp(apFrom->mOffsetRotXYZVelBase, apTo->mOffsetRotXYZVelBase, aWeight);
    mOffsetRotXYZVelVariance.Lerp(apFrom->mOffsetRotXYZVelVariance, apTo->mOffsetRotXYZVelVariance, aWeight);
    mOffsetRotXYZAccBase.Lerp(apFrom->mOffsetRotXYZAccBase, apTo->mOffsetRotXYZAccBase, aWeight);
    mOffsetRotXYZAccVariance.Lerp(apFrom->mOffsetRotXYZAccVariance, apTo->mOffsetRotXYZAccVariance, aWeight);
    mPivotPoint.Lerp(apFrom->mPivotPoint, apTo->mPivotPoint, aWeight);
    mRotXYZBase.Lerp(apFrom->mRotXYZBase, apTo->mRotXYZBase, aWeight);
    mRotXYZVariance.Lerp(apFrom->mRotXYZVariance, apTo->mRotXYZVariance, aWeight);
    mRotXYZVelBase.Lerp(apFrom->mRotXYZVelBase, apTo->mRotXYZVelBase, aWeight);
    mRotXYZVelVariance.Lerp(apFrom->mRotXYZVelVariance, apTo->mRotXYZVelVariance, aWeight);
    mRotXYZAccBase.Lerp(apFrom->mRotXYZAccBase, apTo->mRotXYZAccBase, aWeight);
    mRotXYZAccVariance.Lerp(apFrom->mRotXYZAccVariance, apTo->mRotXYZAccVariance, aWeight);
    mPosBase.Lerp(apFrom->mPosBase, apTo->mPosBase, aWeight);
    mPosVariance.Lerp(apFrom->mPosVariance, apTo->mPosVariance, aWeight);
    mRingRadius.Lerp(apFrom->mRingRadius, apTo->mRingRadius, aWeight);
    mSizeXYZBase.Lerp(apFrom->mSizeXYZBase, apTo->mSizeXYZBase, aWeight);
    mSizeXYZVariance.Lerp(apFrom->mSizeXYZVariance, apTo->mSizeXYZVariance, aWeight);
    mSizeXYZVelBase.Lerp(apFrom->mSizeXYZVelBase, apTo->mSizeXYZVelBase, aWeight);
    mSizeXYZVelVariance.Lerp(apFrom->mSizeXYZVelVariance, apTo->mSizeXYZVelVariance, aWeight);
    mSizeXYZAccBase.Lerp(apFrom->mSizeXYZAccBase, apTo->mSizeXYZAccBase, aWeight);
    mSizeXYZAccVariance.Lerp(apFrom->mSizeXYZAccVariance, apTo->mSizeXYZAccVariance, aWeight);
    mVelBase.Lerp(apFrom->mVelBase, apTo->mVelBase, aWeight);
    mVelVariance.Lerp(apFrom->mVelVariance, apTo->mVelVariance, aWeight);
    mAABBMin.Lerp(apFrom->mAABBMin, apTo->mAABBMin, aWeight);
    mAABBMax.Lerp(apFrom->mAABBMax, apTo->mAABBMax, aWeight);
    mRGBATime[0] = PARTICLE_LERP(apFrom->mRGBATime[0], apTo->mRGBATime[0], aWeight);
    mRGBATime[1] = PARTICLE_LERP(apFrom->mRGBATime[1], apTo->mRGBATime[1], aWeight);
    mRGBATime[2] = PARTICLE_LERP(apFrom->mRGBATime[2], apTo->mRGBATime[2], aWeight);
    mRGBATime[3] = PARTICLE_LERP(apFrom->mRGBATime[3], apTo->mRGBATime[3], aWeight);
    mAlphaFadeIn = PARTICLE_LERP(apFrom->mAlphaFadeIn, apTo->mAlphaFadeIn, aWeight);
    mAlphaFadeOut = PARTICLE_LERP(apFrom->mAlphaFadeOut, apTo->mAlphaFadeOut, aWeight);
    mCellSize = PARTICLE_LERP(apFrom->mCellSize, apTo->mCellSize, aWeight);
    mDragFactorVel = PARTICLE_LERP(apFrom->mDragFactorVel, apTo->mDragFactorVel, aWeight);
    mDragFactorRot = PARTICLE_LERP(apFrom->mDragFactorRot, apTo->mDragFactorRot, aWeight);
    mDragFactorScale = PARTICLE_LERP(apFrom->mDragFactorScale, apTo->mDragFactorScale, aWeight);
    mSizeBase = PARTICLE_LERP(apFrom->mSizeBase, apTo->mSizeBase, aWeight);
    mSizeVariance = PARTICLE_LERP(apFrom->mSizeVariance, apTo->mSizeVariance, aWeight);
    mSizeVelBase = PARTICLE_LERP(apFrom->mSizeVelBase, apTo->mSizeVelBase, aWeight);
    mSizeVelVariance = PARTICLE_LERP(apFrom->mSizeVelVariance, apTo->mSizeVelVariance, aWeight);
    mSizeAccBase = PARTICLE_LERP(apFrom->mSizeAccBase, apTo->mSizeAccBase, aWeight);
    mSizeAccVariance = PARTICLE_LERP(apFrom->mSizeAccVariance, apTo->mSizeAccVariance, aWeight);
    mEmissionRateBase = PARTICLE_LERP(apFrom->mEmissionRateBase, apTo->mEmissionRateBase, aWeight);
    mEmissionRateVariance = PARTICLE_LERP(apFrom->mEmissionRateVariance, apTo->mEmissionRateVariance, aWeight);
    mEmitterStartWeight = PARTICLE_LERP(apFrom->mEmitterStartWeight, apTo->mEmitterStartWeight, aWeight);
    mEmitterEndWeight = PARTICLE_LERP(apFrom->mEmitterEndWeight, apTo->mEmitterEndWeight, aWeight);
    mEmitterVelWeight = PARTICLE_LERP(apFrom->mEmitterVelWeight, apTo->mEmitterVelWeight, aWeight);
    mLifeBase = PARTICLE_LERP(apFrom->mLifeBase, apTo->mLifeBase, aWeight);
    mLifeVariance = PARTICLE_LERP(apFrom->mLifeVariance, apTo->mLifeVariance, aWeight);

    // As shipped, the drag factors are blended a second time (same result).
    mDragFactorVel = PARTICLE_LERP(apFrom->mDragFactorVel, apTo->mDragFactorVel, aWeight);
    mDragFactorRot = PARTICLE_LERP(apFrom->mDragFactorRot, apTo->mDragFactorRot, aWeight);
    mDragFactorScale = PARTICLE_LERP(apFrom->mDragFactorScale, apTo->mDragFactorScale, aWeight);

    mMass = PARTICLE_LERP(apFrom->mMass, apTo->mMass, aWeight);
    mScale = PARTICLE_LERP(apFrom->mScale, apTo->mScale, aWeight);
    mTimeScale = PARTICLE_LERP(apFrom->mTimeScale, apTo->mTimeScale, aWeight);
    mTimeScaleVariance = PARTICLE_LERP(apFrom->mTimeScaleVariance, apTo->mTimeScaleVariance, aWeight);

    for (unsigned int step = 0; step < 4; ++step)
    {
        mColour[step].Lerp(apFrom->mColour[step], apTo->mColour[step], aWeight);
        mColourTime[step] = PARTICLE_LERP(apFrom->mColourTime[step], apTo->mColourTime[step], aWeight);
    }

    mRGBADiff.Lerp4(apFrom->mRGBADiff, apTo->mRGBADiff, aWeight);
    mRGBA0.Lerp(apFrom->mRGBA0, apTo->mRGBA0, aWeight);
    mRGBA1.Lerp(apFrom->mRGBA1, apTo->mRGBA1, aWeight);
    mRGBAVar.Lerp(apFrom->mRGBAVar, apTo->mRGBAVar, aWeight);

    mRibbonParticleCount = (aWeight < 0.5f) ? apFrom->mRibbonParticleCount : apTo->mRibbonParticleCount;
    mColourSteps = (aWeight < 0.5f) ? apFrom->mColourSteps : apTo->mColourSteps;
    mEmissionCountClamp = (aWeight < 0.5f) ? apFrom->mEmissionCountClamp : apTo->mEmissionCountClamp;
    mEmissionCountClampVariance = (aWeight < 0.5f) ? apFrom->mEmissionCountClampVariance : apTo->mEmissionCountClampVariance;
    mFlags = (aWeight < 0.5f) ? apFrom->mFlags : apTo->mFlags;
    mRGBAVarianceMode = (aWeight < 0.5f) ? apFrom->mRGBAVarianceMode : apTo->mRGBAVarianceMode;
    mpWaveFormX = (aWeight < 0.5f) ? apFrom->mpWaveFormX : apTo->mpWaveFormX;
    mpWaveFormY = (aWeight < 0.5f) ? apFrom->mpWaveFormY : apTo->mpWaveFormY;
    mpWaveFormZ = (aWeight < 0.5f) ? apFrom->mpWaveFormZ : apTo->mpWaveFormZ;
    mpWaveFormAlpha = (aWeight < 0.5f) ? apFrom->mpWaveFormAlpha : apTo->mpWaveFormAlpha;
    mpWaveFormRGB = (aWeight < 0.5f) ? apFrom->mpWaveFormRGB : apTo->mpWaveFormRGB;
    mpEmitCurve = (aWeight < 0.5f) ? apFrom->mpEmitCurve : apTo->mpEmitCurve;
    mpTrajectoryCurve = (aWeight < 0.5f) ? apFrom->mpTrajectoryCurve : apTo->mpTrajectoryCurve;

    Build();
}

/**
  \brief Gives the behaviour a new wave form (replacing the old one).
  \param aWave  Which one (kBEHAVIOUR_WAVE_*).
  \return       The wave form, initialised.
*/
// 0x831E7768
cParticleWaveForm *cParticleBehaviour::WaveFormAdd(const unsigned int aWave)
{
    WaveFormRemove(aWave);

    cParticleWaveForm *pWaveForm = static_cast<cParticleWaveForm *>(
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleWaveForm), "Lion::WaveForm::", 0, 16, 0));

    pWaveForm->Init();

    switch (aWave)
    {
    case kBEHAVIOUR_WAVE_ALPHA:
        mpWaveFormAlpha = pWaveForm;
        break;

    case kBEHAVIOUR_WAVE_RGB:
        mpWaveFormRGB = pWaveForm;
        break;

    case kBEHAVIOUR_WAVE_X:
        mpWaveFormX = pWaveForm;
        break;

    case kBEHAVIOUR_WAVE_Y:
        mpWaveFormY = pWaveForm;
        break;

    case kBEHAVIOUR_WAVE_Z:
        mpWaveFormZ = pWaveForm;
        break;
    }

    return pWaveForm;
}

/**
  \brief Gives the behaviour a new emission curve (replacing the old one).
  \return The curve, initialised.
*/
// 0x831E7840
cParticleEmitCurve *cParticleBehaviour::EmitCurveAdd()
{
    EmitCurveRemove();

#line 1031 // the binary's allocation line
    cParticleEmitCurve *pCurve = static_cast<cParticleEmitCurve *>(cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleEmitCurve), __FILE__, __LINE__));

    pCurve->Init();
    mpEmitCurve = pCurve;
    return pCurve;
}

/**
  \brief Gives the behaviour a new trajectory curve (replacing the old one).
  \return The curve, initialised.
*/
// 0x831E78D0
cParticleTrajectoryCurve *cParticleBehaviour::TrajectoryCurveAdd()
{
    TrajectoryCurveRemove();

    cParticleTrajectoryCurve *pCurve = static_cast<cParticleTrajectoryCurve *>(
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleTrajectoryCurve), "Lion::TrajectoryCurve::", 0, 16, 0));

    pCurve->Init();
    mpTrajectoryCurve = pCurve;
    return pCurve;
}

/**
  \brief Scales the alpha of the start colours and the colour steps (clamped to 0..255), then rebuilds.
  \param aScale  Scale; 1 does nothing.
*/
// 0x831E7950
void cParticleBehaviour::AlphaReScale(const float aScale)
{
    if (aScale != 1.0f)
    {
        float alpha;

        alpha = (float)mRGBA0.GetA() * aScale;
        PARTICLE_CLAMP_CHANNEL(alpha);
        mRGBA0.SetA((unsigned char)alpha);

        // As shipped, mRGBA1's alpha is mRGBA0's (just scaled) scaled again, not its own.
        alpha = (float)mRGBA0.GetA() * aScale;
        PARTICLE_CLAMP_CHANNEL(alpha);
        mRGBA1.SetA((unsigned char)alpha);

        alpha = (float)mColour[0].GetA() * aScale;
        PARTICLE_CLAMP_CHANNEL(alpha);
        mColour[0].SetA((unsigned char)alpha);
        alpha = (float)mColour[1].GetA() * aScale;
        PARTICLE_CLAMP_CHANNEL(alpha);
        mColour[1].SetA((unsigned char)alpha);
        alpha = (float)mColour[2].GetA() * aScale;
        PARTICLE_CLAMP_CHANNEL(alpha);
        mColour[2].SetA((unsigned char)alpha);
        alpha = (float)mColour[3].GetA() * aScale;
        PARTICLE_CLAMP_CHANNEL(alpha);
        mColour[3].SetA((unsigned char)alpha);

        Build();
    }
}

/**
  \brief Scales the red, green and blue of the start colours (clamped to 0..255), then rebuilds.
  \param aScale  Scale; 1 does nothing.
*/
// 0x831E7B58
void cParticleBehaviour::RGBReScale(const float aScale)
{
    if (aScale != 1.0f)
    {
        float channel;

        channel = (float)mRGBA0.GetR() * aScale;
        PARTICLE_CLAMP_CHANNEL(channel);
        mRGBA0.SetR((unsigned char)channel);
        channel = (float)mRGBA0.GetG() * aScale;
        PARTICLE_CLAMP_CHANNEL(channel);
        mRGBA0.SetG((unsigned char)channel);
        channel = (float)mRGBA0.GetB() * aScale;
        PARTICLE_CLAMP_CHANNEL(channel);
        mRGBA0.SetB((unsigned char)channel);

        channel = (float)mRGBA1.GetR() * aScale;
        PARTICLE_CLAMP_CHANNEL(channel);
        mRGBA1.SetR((unsigned char)channel);
        channel = (float)mRGBA1.GetG() * aScale;
        PARTICLE_CLAMP_CHANNEL(channel);
        mRGBA1.SetG((unsigned char)channel);
        channel = (float)mRGBA1.GetB() * aScale;
        PARTICLE_CLAMP_CHANNEL(channel);
        mRGBA1.SetB((unsigned char)channel);

        Build();
    }
}

/**
  \brief Makes the behaviour a copy of another, with its own copies of the wave forms and curves (no
         next link); without a source, the defaults.
  \param apSource  Behaviour to copy, or NULL.
*/
// 0x831E7DA0
void cParticleBehaviour::CloneInit(const cParticleBehaviour *apSource)
{
    if (apSource != NULL)
    {
        *this = *apSource;

        // The copy shares the source's wave forms and curves: clear each pointer before adding a new one, so
        // that the Add does not free the source's.
        if (mpWaveFormX != NULL)
        {
            mpWaveFormX = NULL;
            WaveFormAdd(kBEHAVIOUR_WAVE_X);
            *mpWaveFormX = *apSource->mpWaveFormX;
        }

        if (mpWaveFormY != NULL)
        {
            mpWaveFormY = NULL;
            WaveFormAdd(kBEHAVIOUR_WAVE_Y);
            *mpWaveFormY = *apSource->mpWaveFormY;
        }

        if (mpWaveFormZ != NULL)
        {
            mpWaveFormZ = NULL;
            WaveFormAdd(kBEHAVIOUR_WAVE_Z);
            *mpWaveFormZ = *apSource->mpWaveFormZ;
        }

        if (mpWaveFormAlpha != NULL)
        {
            mpWaveFormAlpha = NULL;
            WaveFormAdd(kBEHAVIOUR_WAVE_ALPHA);
            *mpWaveFormAlpha = *apSource->mpWaveFormAlpha;
        }

        if (mpWaveFormRGB != NULL)
        {
            mpWaveFormRGB = NULL;
            WaveFormAdd(kBEHAVIOUR_WAVE_RGB);
            *mpWaveFormRGB = *apSource->mpWaveFormRGB;
        }

        if (mpEmitCurve != NULL)
        {
            mpEmitCurve = NULL;
            mpEmitCurve = EmitCurveAdd();
            *mpEmitCurve = *apSource->mpEmitCurve;
        }

        if (mpTrajectoryCurve != NULL)
        {
            mpTrajectoryCurve = NULL;
            mpTrajectoryCurve = TrajectoryCurveAdd();
            *mpTrajectoryCurve = *apSource->mpTrajectoryCurve;
        }

        mpNext = NULL;
    }
    else
    {
        Init();
    }
}
