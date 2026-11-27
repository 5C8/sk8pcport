// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleEmitter: a live emitter's update (emission timing, sub-emitters following a parent particle,
/// bucket handling) and the builders that turn particle nuclei into render particles (ParticleBuild one
/// at a time, BuildParticles2 a bucket at a time).
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals, constants and of sParticleTriVec's members are reconstructions).

#include "particleemitter.h"
#include "lionbindings.h"
#include "lionforcemanager.h"
#include "particlebehaviour.h"
#include "particlebucket.h"
#include "particlebucketmanager.h"
#include "particlecurve.h"
#include "particledescriptor.h"
#include "particleemittermanager.h"
#include "particlelocator.h"
#include "particlematerial.h"
#include "particlephysics.h"
#include "particlerandomseed.h"
#include "particlescalermanager.h"
#include "particletriggermanager.h"
#include "particlewaveform.h"
#include "sparticle.h"
#include "ext-include/common/colour.h"
#include "ext-include/maths/vector.h"

#include <stdlib.h>

/// cParticleBehaviour::mFlags bits read here.
enum
{
    kBehaviourRotate = 1 << cParticleBehaviour::eDO_ROTATE_SHIFT,
    kBehaviourReverse = 1 << cParticleBehaviour::eDO_REVERSE_SHIFT,
    kBehaviourRadial = 1 << cParticleBehaviour::eDO_RADIAL_SHIFT,
    kBehaviourOffsetRot = 1 << cParticleBehaviour::eDO_OFFSETROT_SHIFT,
    kBehaviourRotXYZ = 1 << cParticleBehaviour::eDO_ROTXYZ_SHIFT,
    kBehaviourSizeXYZ = 1 << cParticleBehaviour::eDO_SIZEXYZ_SHIFT,
    kBehaviourDrag = 1 << cParticleBehaviour::eDO_DRAG_SHIFT,
    kBehaviourBurst = 1 << cParticleBehaviour::eDO_BURST_SHIFT,
    kBehaviourInheritVel = 1 << cParticleBehaviour::eDO_INHERITVEL_SHIFT,
    kBehaviourWaveAlpha = 1 << cParticleBehaviour::eDO_WAVEALPHA_SHIFT,
    kBehaviourWaveRGB = 1 << cParticleBehaviour::eDO_WAVERGB_SHIFT,
    kBehaviourWaveX = 1 << cParticleBehaviour::eDO_WAVEX_SHIFT,
    kBehaviourWaveY = 1 << cParticleBehaviour::eDO_WAVEY_SHIFT,
    kBehaviourWaveZ = 1 << cParticleBehaviour::eDO_WAVEZ_SHIFT,
    kBehaviourProportionalScale = 1 << cParticleBehaviour::eDO_PROPORTIONAL_SCALE_SHIFT,
    kBehaviourSplineTraj = 1 << cParticleBehaviour::eDO_SPLINE_TRAJ_SHIFT
};

/// cParticleDescriptor::mShape values read here (LionParticleParser.cpp's SHAPE strings).
enum
{
    kShapeSprite = 0,
    kShapeTilt = 3,
    kShapeAxis = 4,
    kShapeRibbonTilt = 6,
    kShapeRibbonAxis = 7,
    kShapeMeshSprites = 9
};

/// cParticleBucketManager::Alloc bucket kinds (static, dynamic without and with per-particle matrices).
enum
{
    kBucketStatic = 0,
    kBucketDynamic = 1,
    kBucketDynamicMatrices = 2
};

/// cParticleBehaviour::mRGBAVarianceMode values (LionParticleParser.cpp's RGBA_VARIANCE_MODE strings).
enum
{
    kRGBAVarianceIndependent = 1,
    kRGBAVarianceLinear = 2
};

/// cParticleMaterial::mAnimTexOptions values (LionParticleParser.cpp's ANIMTEX_OPTION strings).
enum
{
    kAnimTexRandomPlayback = 1,
    kAnimTexPlaybackOnce = 2,
    kAnimTexPlayOverLifetime = 3
};

/// sParticleNucleus::mUVOptions bit set by cParticleBucket::ReleaseParticle.
enum
{
    kUVOptionReleased = 4
};

/// Burst emitters without a count clamp emit at most this many particles per Generate.
enum
{
    kEmissionsPerGenerateMax = 256
};

/// Drag is applied in steps of one frame at 60 Hz (sParticleNucleus::mTimeAdder collects the time).
#define PARTICLE_DRAG_STEP 0.016666668f

/// A tilted particle's second point is its position this far ahead along its velocity (seconds).
#define PARTICLE_TILT_LOOKAHEAD 0.05f

/// Animated frames stop just short of the next frame.
#define PARTICLE_FRAME_BLEND_LIMIT 0.9999f
#define PARTICLE_FRAME_BLEND_MAX 0.999999f

/// The alpha byte of a packed sParticle::mRGBA (the most significant byte: the first one in memory on
/// the big-endian Xbox 360).
#define PARTICLE_ALPHA(apParticle) (((unsigned char *)&(apParticle)->mRGBA)[0])

/// A float's bits as an int: BuildParticles2 tests and flips sign bits without branches.
#define PARTICLE_FLOAT_BITS(aFloat) (*(int *)&(aFloat))

/// Unlinks apBucket from the singly linked bucket list at aHead, linked through mpEmitterNext; a bucket
/// linked to itself ends the walk and is the one unlinked (as ParticleBucketManager.cpp's
/// BUCKET_LIST_UNLINK; the walk is inline in the binary).
#define EMITTER_BUCKET_UNLINK(aHead, apBucket)                                           \
    if ((aHead) != NULL)                                                                 \
    {                                                                                    \
        cParticleBucket **ppLink = &(aHead);                                             \
        cParticleBucket *pLinked;                                                        \
        for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)                      \
        {                                                                                \
            if (pLinked == (apBucket) || pLinked->mpEmitterNext == pLinked)              \
            {                                                                            \
                break;                                                                   \
            }                                                                            \
            ppLink = &pLinked->mpEmitterNext;                                            \
        }                                                                                \
        if (pLinked != NULL)                                                             \
        {                                                                                \
            *ppLink = pLinked->mpEmitterNext;                                            \
            pLinked->mpEmitterNext = NULL;                                               \
        }                                                                                \
    }

/// The three random vectors BuildParticles2 starts each particle from (its position, velocity and
/// acceleration), then integrates in place. 48 bytes per particle (the stack layout of BuildParticles2);
/// the type is local to this file (map: inline constructor emitted in ParticleEmitter.obj).
struct sParticleTriVec
{
    cVector mPos;
    cVector mVel;
    cVector mAcc;

    // 0x831EE638
    sParticleTriVec()
    {
    }
};

// 0x845DF770: the time the particles are built for (SetTimeNow; Update and ParentMatrixCurrentBuild set it).
// Its atexit registration of the (empty) destructor is 0x841F8100.
cTime cParticleEmitter::msNow;

/**
  \brief Returns a unit vector in aVec's direction (x, y, z; a zero vector stays zero, w is not set).
  \param aVec  The vector.
  \return      The normalised copy.
*/
// 0x831EDD78 (map: inline; its home, here or a maths header, is UNPROVEN)
inline cVector Normalised(const cVector &aVec)
{
    const float recip = aVec.RecipLength();
    cVector result;
    result.SetX(aVec.GetX() * recip);
    result.SetY(aVec.GetY() * recip);
    result.SetZ(recip * aVec.GetZ());
    return result;
}

/**
  \brief Clears the emitter: no descriptor, bindings, buckets or parent; force, counters, flags and times
         zero; a new seed.
*/
// 0x831EE1B0
void cParticleEmitter::Init()
{
    mForce.Zero();
    mEmissionCount = 0;
    mFlags = 0;
    mNextEmissionTime = 0;
    mpBindings = NULL;
    mpDescriptor = NULL;
    mpBucket = NULL;
    mPhysicsHandle = 0;
    mpParentEmitter = NULL;
    mParentIndex = 0;
    mEmitterSeed.Init();
    mUpdateLastTime.BuildZero();
    mLastTime.BuildZero();
}

/**
  \brief Returns the emitter's buckets to the bucket manager, then clears the emitter (Init).
*/
// 0x831EE230
void cParticleEmitter::DeInit()
{
    cParticleBucket *pBucket = mpBucket;
    while (pBucket != NULL)
    {
        cParticleBucket *pNext = pBucket->GetpEmitterNext();
        cParticleBucketManager::GetMe()->Free(pBucket, mpBindings->GetWorldIndex());
        pBucket = pNext;
    }
    Init();
}

/**
  \brief Restarts the emission: counters and times zero, not generating.
*/
// 0x831EE288
void cParticleEmitter::Flush()
{
    mEmissionCount = 0;
    mNextEmissionTime = 0;
    mUpdateLastTime.BuildZero();
    mLastTime.BuildZero();
    SetGeneratingFlag(0);
}

/**
  \brief Picks the descriptor's current behaviour from the bindings' scaler: the integer part selects a
         behaviour, the fraction blends it with the next one into the descriptor's temporary behaviour
         (rebuilt only when the scale changed). Without a scaler the first behaviour is used.
*/
// 0x831EE2B0
void cParticleEmitter::Blend()
{
    mpDescriptor->mpBehaviour = mpDescriptor->mpBehaviours;

    cLionBindings *pBindings = mpBindings;
    if (pBindings != NULL)
    {
        cParticleScaler *pScaler = pBindings->GetpScaler();
        if (pScaler != NULL)
        {
            const float scale = pScaler->GetScale();
            cParticleDescriptor *pDescriptor = mpDescriptor;
            const int index = (int)scale;
            const float weight = scale - (float)index;

            if (pDescriptor->mpBehaviourTemp != NULL && index >= 0)
            {
                if (index + 1 < pDescriptor->mBehaviourCount)
                {
                    if (weight != 0.0f)
                    {
                        if (scale != pDescriptor->mBlendLast)
                        {
                            const cParticleBehaviour *pFrom = pDescriptor->GetpBehaviour(index);
                            const cParticleBehaviour *pTo = mpDescriptor->GetpBehaviour(index + 1);
                            if (pFrom != NULL && pTo != NULL)
                            {
                                mpDescriptor->mpBehaviourTemp->Lerp(pFrom, pTo, weight);
                            }
                        }
                        mpDescriptor->mpBehaviour = mpDescriptor->mpBehaviourTemp;
                    }
                    else
                    {
                        cParticleBehaviour *pBehaviour = pDescriptor->GetpBehaviour(index);
                        if (pBehaviour != NULL)
                        {
                            mpDescriptor->mpBehaviour = pBehaviour;
                        }
                    }
                }
                else if (index < pDescriptor->mBehaviourCount)
                {
                    cParticleBehaviour *pBehaviour = pDescriptor->GetpBehaviour(index);
                    if (pBehaviour != NULL)
                    {
                        mpDescriptor->mpBehaviour = pBehaviour;
                    }
                }
            }

            mpDescriptor->mBlendLast = scale;
        }
    }
}

/**
  \brief Whether the emitter emits between two times: it must be active and its trigger on (or have been
         updated). Counted from the trigger's start, after a random pause, an emitter emits for a random
         life; a repeating one (eDO_REPEAT) restarts every random repeat time while the trigger is on; an
         endless one (mEmitterLifeInfiniteFlag) emits while the trigger is on.
  \param aSeed  Seed of the random pause, life and repeat time (stepped).
  \param aFrom  Start of the interval.
  \param aTo    End of the interval.
  \return       true while emitting.
*/
// 0x831EE400
bool cParticleEmitter::IsGenerating(cParticleRandomSeed &aSeed, const cTime &aFrom, const cTime &aTo)
{
    bool generating = false;
    cParticleTrigger *pTrigger = mpBindings->GetpTrigger();

    if (GetActiveFlag() && pTrigger != NULL && (pTrigger->mValue != 0 || pTrigger->mUpdateTime))
    {
        const float pause = aSeed.Build(mpDescriptor->mPauseTime, mpDescriptor->mPauseTimeVariance);
        const float life = aSeed.Build(mpDescriptor->mEmitterLifeBase, mpDescriptor->mEmitterLifeVariance);
        const float fromTime = aFrom.GetTimeDiffSeconds(pTrigger->mStartTime) - pause;
        const float toTime = aTo.GetTimeDiffSeconds(pTrigger->mStartTime) - pause;

        if (fromTime >= 0.0f)
        {
            if (mpDescriptor->mFlags & cParticleDescriptor::eDO_REPEAT)
            {
                if (pTrigger->mValue == 0)
                {
                    return generating;
                }

                const float repeat = aSeed.Build(mpDescriptor->mRepeatTime, mpDescriptor->mRepeatTimeVariance);
                if (!mLastTime)
                {
                    mLastTime.SetTimeSeconds(pause);
                }
                if (aTo.GetTimeDiffSeconds(mLastTime) > repeat)
                {
                    mLastTime = aTo;
                    return true;
                }
                return aFrom.GetTimeDiffSeconds(mLastTime) < life;
            }

            if (mpDescriptor->mEmitterLifeInfiniteFlag)
            {
                return pTrigger->mValue != 0;
            }

            // Also true when the interval starts exactly at the end of the pause.
            if (fromTime <= life || (fromTime <= 0.0f && toTime >= 0.0f))
            {
                return true;
            }
        }
    }

    return generating;
}

/**
  \brief Unused builder (a stub in the binary: builds nothing).
  \param apBlock  Unused.
  \return         0.
*/
// 0x831EE630
unsigned int cParticleEmitter::BuildParticles(sBuildParticlesParameterBlock *apBlock)
{
    return 0;
}

/**
  \brief Counts the live particles of the emitter's buckets.
  \return  The particle count.
*/
// 0x831EE640
unsigned int cParticleEmitter::GetParticleCount() const
{
    unsigned int count = 0;
    for (cParticleBucket *pBucket = mpBucket; pBucket != NULL; pBucket = pBucket->GetpEmitterNext())
    {
        count += pBucket->GetParticleCount();
    }
    return count;
}

/**
  \brief Starts a sub-emitter for each child descriptor on a particle just emitted.
  \param apBucket  The particle's bucket.
  \param aSlot     The particle's slot + 1 (as ParticleInsert returned it); 0 does nothing.
  \param aSeed     Unused.
  \param aMatrix   Unused.
*/
// 0x831EE698
void cParticleEmitter::SpawnSubEmitter(cParticleBucket *apBucket, const unsigned int aSlot, cParticleRandomSeed &aSeed,
                                       cMatrix &aMatrix)
{
    if (aSlot != 0)
    {
        const unsigned int index = aSlot - 1;
        for (cParticleDescriptor *pChild = mpDescriptor->mpChild; pChild != NULL; pChild = pChild->mpNext)
        {
            cParticleEmitterManager::GetMe()->SubEmitterCreate(pChild, apBucket, index, mpBindings);
        }
    }
}

/**
  \brief Evaluates a cubic Bezier spline: the rows of aMatrix are its four control points, weighted by the
         Bernstein polynomials of aT.
  \param aMatrix  Control points.
  \param aResult  Receives the point.
  \param aT       Spline parameter, 0 to 1.
*/
// 0x831EE700
void cParticleEmitter::SplineEval(const cMatrix &aMatrix, cVector &aResult, const float aT)
{
    const float oneMinusT = 1.0f - aT;
    const float tSquared = aT * aT;
    const float oneMinusTSquared = oneMinusT * oneMinusT;
    cVector weights;
    weights.SetW(tSquared * aT);
    weights.SetZ(tSquared * oneMinusT * 3.0f);
    weights.SetX(oneMinusTSquared * oneMinusT);
    weights.SetY(oneMinusTSquared * aT * 3.0f);
    aMatrix.Apply44(weights, aResult);
}

/**
  \brief Builds a bucket's particles at msNow in one pass per feature (the fast path of the bucket
         builder): the closed-form motion of each particle from its seed (position, velocity and
         acceleration drawn again, integrated over the drag-scaled age, plus the emitter's force), with
         offset rotation, waveforms, rotation, size, colour (variance, colour steps, waveforms, alpha fades)
         and the looping animation frame. Dead particles are dropped; the live ones are packed.
  \param apBlock  The bucket's particles: active slots, nuclei, seeds and the matrices; receives the
                  render particles, their matrices and the live count (pParticleCount).
  \return         Bit per live slot (0 when none is alive).
*/
// 0x831EE9E0
unsigned int cParticleEmitter::BuildParticles2(sBuildParticlesParameterBlock *apBlock)
{
    const cParticleDescriptor *pDescriptor = apBlock->apDes;
    unsigned int *pParticleCount = apBlock->pParticleCount;
    const unsigned char *pActive = apBlock->pParticlesActive;
    cParticleRandomSeed *pSeeds = apBlock->pSeeds;
    sParticle *pDest = apBlock->pDestParticles;
    const cParticleBehaviour *pBehaviour = pDescriptor->mpBehaviour;

    sParticleBuildTemp buildTemps[cParticleBucket::ePARTICLE_LIMIT];
    sParticleTriVec triVecs[cParticleBucket::ePARTICLE_LIMIT];
    float stepRecips[4];

    // Each pass walks the live particles with these (n counts down).
    unsigned int n;
    sParticleBuildTemp *pTemp;
    sParticleTriVec *pTriVec;
    sParticle *pParticle;
    cParticleRandomSeed *pSeed;

    // eDO_REVERSE as the float sign bit (reverseSign) and as an all-ones mask (reverseMask).
    const int reverseSign = (pBehaviour->mFlags << (31 - cParticleBehaviour::eDO_REVERSE_SHIFT)) & 0x80000000;
    const int reverseMask = reverseSign >> 31;

    // Ages and lives; the live particles' temps, seeds and matrices are packed to the front.
    unsigned int liveCount = 0;
    unsigned int activeBits = 0;
    {
        const unsigned char *pActiveEnd = pActive + *pParticleCount;
        const sParticleNucleus *pNucleus = apBlock->pParticleNuclei;
        cParticleRandomSeed *pLiveSeed = pSeeds;
        cMatrix **ppMatrix = apBlock->ppDestMatrices;
        pTemp = buildTemps;
        for (pSeed = pSeeds; pActive < pActiveEnd; ++pActive, ++pNucleus, ++pSeed)
        {
            pTemp->lTimeScale = msNow.GetTimeDiffSeconds(pNucleus->mTime);
            pTemp->lLife = pSeed->Build(pBehaviour->mLifeBase, pBehaviour->mLifeVariance);

            // Reversed: age = life - age (negate, add the life masked by the flag).
            float lifeIfReversed;
            PARTICLE_FLOAT_BITS(lifeIfReversed) = reverseMask & PARTICLE_FLOAT_BITS(pTemp->lLife);
            PARTICLE_FLOAT_BITS(pTemp->lTimeScale) ^= reverseSign;
            pTemp->lTimeScale += lifeIfReversed;

            // Alive while neither the age nor the remaining life has its sign bit set.
            float remaining = pTemp->lLife - pTemp->lTimeScale;
            if ((PARTICLE_FLOAT_BITS(pTemp->lTimeScale) | PARTICLE_FLOAT_BITS(remaining)) >= 0)
            {
                const unsigned int slot = *pActive;
                *pLiveSeed = *pSeed;
                pTemp->lTimeScale2 = pTemp->lTimeScale * pTemp->lTimeScale;
                ++liveCount;
                pTemp->lLifeScale = pTemp->lTimeScale / pTemp->lLife;
                ++pTemp;
                ++pLiveSeed;
                activeBits |= 1 << slot;
                *ppMatrix++ = &apBlock->pMatrixBase[slot & apBlock->matrixMask];
            }
        }
    }
    *pParticleCount = liveCount;
    if (activeBits == 0)
    {
        return 0;
    }

    // Drag: the motion runs on a drag-shaped time, t * (1 - factor * t) of the life scale.
    if (pBehaviour->mFlags & kBehaviourDrag)
    {
        const float reverseOffset = (reverseSign < 0) ? 1.0f : 0.0f;
        for (n = liveCount, pTemp = buildTemps; n != 0; --n, ++pTemp)
        {
            pTemp->lDragT = pTemp->lLifeScale - pBehaviour->mDragFactorScale * pTemp->lLifeScale * pTemp->lLifeScale;
            PARTICLE_FLOAT_BITS(pTemp->lDragT) ^= reverseSign;
            pTemp->lDragT += reverseOffset;
            pTemp->lDragT = pTemp->lLife * pTemp->lDragT;
            pTemp->lDragT2 = pTemp->lDragT * pTemp->lDragT;
        }
    }
    else
    {
        for (n = liveCount, pTemp = buildTemps; n != 0; --n, ++pTemp)
        {
            pTemp->lDragT = pTemp->lTimeScale;
            pTemp->lDragT2 = pTemp->lTimeScale2;
        }
    }

    // Start values from the particles' seeds.
    for (n = liveCount, pTriVec = triVecs, pSeed = pSeeds; n != 0; --n, ++pTriVec, ++pSeed)
    {
        pSeed->Build(pTriVec->mPos, pBehaviour->mPosBase, pBehaviour->mPosVariance);
        pSeed->Build(pTriVec->mVel, pBehaviour->mVelBase, pBehaviour->mVelVariance);
        pSeed->Build(pTriVec->mAcc, pBehaviour->mAccBase, pBehaviour->mAccVariance);
    }

    if (pBehaviour->mFlags & kBehaviourInheritVel)
    {
        // The emission matrices carry the emitter's velocity in their w column.
        cMatrix **ppMatrix = apBlock->ppDestMatrices;
        for (n = *pParticleCount, pTriVec = triVecs; n != 0; --n, ++pTriVec, ++ppMatrix)
        {
            pTriVec->mVel.SetZ((*ppMatrix)->GetAxisZ().GetW() + pTriVec->mVel.GetZ());
            pTriVec->mVel.SetX((*ppMatrix)->GetAxisX().GetW() + pTriVec->mVel.GetX());
            pTriVec->mVel.SetY((*ppMatrix)->GetAxisY().GetW() + pTriVec->mVel.GetY());
        }
    }

    if (pBehaviour->mFlags & kBehaviourRadial)
    {
        // Pushes each particle out on its ring along a random direction, scaling velocity and
        // acceleration by that direction.
        for (n = *pParticleCount, pTriVec = triVecs, pSeed = pSeeds; n != 0; --n, ++pTriVec, ++pSeed)
        {
            cVector direction;
            pSeed->Build(direction, cVector(-1.0f, -1.0f, -1.0f, 0.0f), cVector(2.0f, 2.0f, 2.0f, 0.0f));
            direction.Mul(direction, pTriVec->mVel);
            direction.Normalise();
            cVector ringOffset;
            ringOffset.Mul(direction, pBehaviour->mRingRadius);
            pTriVec->mPos += ringOffset;
            pTriVec->mVel.Mul(direction, pTriVec->mVel);
            pTriVec->mAcc.Mul(direction, pTriVec->mAcc);
        }
    }

    if (pDescriptor->mShape == kShapeTilt)
    {
        // The second point: the motion a look-ahead later.
        for (n = *pParticleCount, pTemp = buildTemps, pTriVec = triVecs, pParticle = pDest; n != 0;
             --n, ++pTemp, ++pTriVec, ++pParticle)
        {
            const float tiltTime = pTemp->lDragT + PARTICLE_TILT_LOOKAHEAD;
            const float tiltForceTime = pTemp->lTimeScale + PARTICLE_TILT_LOOKAHEAD;
            pParticle->mPos1 = pTriVec->mPos;
            pParticle->mPos1 += pTriVec->mVel * tiltTime;
            pParticle->mPos1 += pTriVec->mAcc * tiltTime * tiltTime;
            pParticle->mPos1 *= pBehaviour->mScale;
            pParticle->mPos1 += mForce * (tiltForceTime * tiltForceTime);
        }
    }

    // pos + vel * t + acc * t^2 on the drag time, scaled, plus the force over the age squared.
    const unsigned int count = *pParticleCount;
    {
        const float scale = pBehaviour->mScale;
        for (n = count, pTemp = buildTemps, pTriVec = triVecs; n != 0; --n, ++pTemp, ++pTriVec)
        {
            pTriVec->mVel *= pTemp->lDragT;
            pTriVec->mAcc *= pTemp->lDragT2;
            pTriVec->mPos += pTriVec->mVel;
            pTriVec->mPos += pTriVec->mAcc;
            pTriVec->mPos *= scale;
            pTriVec->mPos += mForce * pTemp->lTimeScale2;
        }
    }

    if (pBehaviour->mFlags & kBehaviourOffsetRot)
    {
        for (n = count, pTemp = buildTemps, pTriVec = triVecs, pParticle = pDest, pSeed = pSeeds; n != 0;
             --n, ++pTemp, ++pTriVec, ++pParticle, ++pSeed)
        {
            cVector offsetRot;
            cVector offsetRotVel;
            cVector offsetRotAcc;
            pSeed->Build(offsetRot, pBehaviour->mOffsetRotXYZBase, pBehaviour->mOffsetRotXYZVariance);
            pSeed->Build(offsetRotVel, pBehaviour->mOffsetRotXYZVelBase, pBehaviour->mOffsetRotXYZVelVariance);
            pSeed->Build(offsetRotAcc, pBehaviour->mOffsetRotXYZAccBase, pBehaviour->mOffsetRotXYZAccVariance);

            cMatrix rotation;
            rotation.BuildRotate(offsetRot + offsetRotVel * pTemp->lDragT + offsetRotAcc * pTemp->lDragT2);
            const cVector rotated = rotation.ApplyAxes(pTriVec->mPos);
            pTriVec->mPos.Set(rotated.GetX(), rotated.GetY(), rotated.GetZ());
            if (pDescriptor->mShape == kShapeTilt)
            {
                const cVector rotatedPos1 = rotation.ApplyAxes(pParticle->mPos1);
                pParticle->mPos1.Set(rotatedPos1.GetX(), rotatedPos1.GetY(), rotatedPos1.GetZ());
            }
        }
    }

    if (pBehaviour->mFlags & (kBehaviourWaveX | kBehaviourWaveY | kBehaviourWaveZ))
    {
        if ((pBehaviour->mFlags & kBehaviourWaveX) && pBehaviour->mpWaveFormX != NULL)
        {
            for (n = *pParticleCount, pTemp = buildTemps, pTriVec = triVecs, pParticle = pDest; n != 0;
                 --n, ++pTemp, ++pTriVec, ++pParticle)
            {
                const float wave = pBehaviour->mpWaveFormX->Evaluate(pTemp->lTimeScale);
                pTriVec->mPos.SetX(pTriVec->mPos.GetX() * wave);
                pParticle->mPos1.SetX(wave * pParticle->mPos1.GetX());
            }
        }
        if ((pBehaviour->mFlags & kBehaviourWaveY) && pBehaviour->mpWaveFormY != NULL)
        {
            for (n = *pParticleCount, pTemp = buildTemps, pTriVec = triVecs, pParticle = pDest; n != 0;
                 --n, ++pTemp, ++pTriVec, ++pParticle)
            {
                const float wave = pBehaviour->mpWaveFormY->Evaluate(pTemp->lTimeScale);
                pTriVec->mPos.SetY(pTriVec->mPos.GetY() * wave);
                pParticle->mPos1.SetY(pParticle->mPos1.GetY() * wave);
            }
        }
        if ((pBehaviour->mFlags & kBehaviourWaveZ) && pBehaviour->mpWaveFormZ != NULL)
        {
            for (n = *pParticleCount, pTemp = buildTemps, pTriVec = triVecs, pParticle = pDest; n != 0;
                 --n, ++pTemp, ++pTriVec, ++pParticle)
            {
                const float wave = pBehaviour->mpWaveFormZ->Evaluate(pTemp->lTimeScale);
                pTriVec->mPos.SetZ(pTriVec->mPos.GetZ() * wave);
                pParticle->mPos1.SetZ(pParticle->mPos1.GetZ() * wave);
            }
        }
    }

    if (pDescriptor->mShape == kShapeAxis)
    {
        for (n = *pParticleCount, pTriVec = triVecs, pParticle = pDest; n != 0; --n, ++pTriVec, ++pParticle)
        {
            pParticle->mPos1 = pTriVec->mPos + pBehaviour->mAxisBase;
        }
    }

    for (n = *pParticleCount, pTriVec = triVecs, pParticle = pDest; n != 0; --n, ++pTriVec, ++pParticle)
    {
        pParticle->mPos = pTriVec->mPos;
    }

    if (pBehaviour->mFlags & (kBehaviourRotate | kBehaviourRotXYZ))
    {
        if (pBehaviour->mFlags & kBehaviourRotate)
        {
            // Rotation about the view axis only.
            for (n = *pParticleCount, pTemp = buildTemps, pParticle = pDest, pSeed = pSeeds; n != 0;
                 --n, ++pTemp, ++pParticle, ++pSeed)
            {
                const float rot = pSeed->Build(pBehaviour->mRotXYZBase.GetZ(), pBehaviour->mRotXYZVariance.GetZ());
                const float rotVel = pSeed->Build(pBehaviour->mRotXYZVelBase.GetZ(), pBehaviour->mRotXYZVelVariance.GetZ());
                const float rotAcc = pSeed->Build(pBehaviour->mRotXYZAccBase.GetZ(), pBehaviour->mRotXYZAccVariance.GetZ());
                pParticle->mRot.Set(0.0f, 0.0f, rotAcc * pTemp->lDragT2 + (rotVel * pTemp->lDragT + rot), 0.0f);
            }
        }
        else
        {
            for (n = *pParticleCount, pTemp = buildTemps, pParticle = pDest, pSeed = pSeeds; n != 0;
                 --n, ++pTemp, ++pParticle, ++pSeed)
            {
                cVector rot;
                cVector rotVel;
                cVector rotAcc;
                pSeed->Build(rot, pBehaviour->mRotXYZBase, pBehaviour->mRotXYZVariance);
                pSeed->Build(rotVel, pBehaviour->mRotXYZVelBase, pBehaviour->mRotXYZVelVariance);
                pSeed->Build(rotAcc, pBehaviour->mRotXYZAccBase, pBehaviour->mRotXYZAccVariance);
                rotVel *= pTemp->lDragT;
                rotAcc *= pTemp->lDragT2;
                rot += rotVel;
                rot += rotAcc;
                pParticle->mRot = rot;
            }
        }
    }
    else
    {
        for (n = *pParticleCount, pParticle = pDest; n != 0; --n, ++pParticle)
        {
            pParticle->mRot.Set(0.0f, 0.0f, 0.0f, 0.0f);
        }
    }

    if (pBehaviour->mFlags & kBehaviourSizeXYZ)
    {
        for (n = *pParticleCount, pTemp = buildTemps, pParticle = pDest, pSeed = pSeeds; n != 0;
             --n, ++pTemp, ++pParticle, ++pSeed)
        {
            cVector size;
            cVector sizeVel;
            cVector sizeAcc;
            pSeed->Build(size, pBehaviour->mSizeXYZBase, pBehaviour->mSizeXYZVariance);
            pSeed->Build(sizeVel, pBehaviour->mSizeXYZVelBase, pBehaviour->mSizeXYZVelVariance);
            pSeed->Build(sizeAcc, pBehaviour->mSizeXYZAccBase, pBehaviour->mSizeXYZAccVariance);
            pParticle->mSize = (size + sizeVel * pTemp->lTimeScale + sizeAcc * pTemp->lTimeScale2) * pBehaviour->mScale;
        }
    }
    else
    {
        // Uniform size from the x components.
        for (n = *pParticleCount, pTemp = buildTemps, pParticle = pDest, pSeed = pSeeds; n != 0;
             --n, ++pTemp, ++pParticle, ++pSeed)
        {
            const float size = pSeed->Build(pBehaviour->mSizeXYZBase.GetX(), pBehaviour->mSizeXYZVariance.GetX());
            const float sizeVel = pSeed->Build(pBehaviour->mSizeXYZVelBase.GetX(), pBehaviour->mSizeXYZVelVariance.GetX());
            const float sizeAcc = pSeed->Build(pBehaviour->mSizeXYZAccBase.GetX(), pBehaviour->mSizeXYZAccVariance.GetX());
            const float scaledSize = (sizeAcc * pTemp->lTimeScale2 + (sizeVel * pTemp->lTimeScale + size)) * pBehaviour->mScale;
            pParticle->mSize.Set(scaledSize, scaledSize, scaledSize);
        }
    }

    if (pBehaviour->mRGBAVarianceMode == kRGBAVarianceIndependent)
    {
        // Each channel varies by its own byte of the seed.
        for (n = *pParticleCount, pParticle = pDest, pSeed = pSeeds; n != 0; --n, ++pParticle, ++pSeed)
        {
            cColour8 seedColour;
            seedColour.SetRGBA(pSeed->Get());
            cColour8 colour = pBehaviour->mRGBAVar * seedColour;
            colour += pBehaviour->mRGBABase;
            pParticle->mRGBA = colour.GetRGBA();
        }
    }
    else if (pBehaviour->mRGBAVarianceMode == kRGBAVarianceLinear)
    {
        // One random weight for all channels. Binary bug, kept: alpha adds its full difference instead of
        // the weighted one (ParticleBuild weights it).
        for (n = *pParticleCount, pParticle = pDest, pSeed = pSeeds; n != 0; --n, ++pParticle, ++pSeed)
        {
            const float weight = pSeed->Build(0.0f, 1.0f);
            const cColour8 &base = pBehaviour->mRGBA0;
            const cColour8 colour((unsigned char)(base.GetR() + pBehaviour->mRGBADiff.GetX() * weight),
                                  (unsigned char)(base.GetG() + pBehaviour->mRGBADiff.GetY() * weight),
                                  (unsigned char)(base.GetB() + pBehaviour->mRGBADiff.GetZ() * weight),
                                  (unsigned char)(base.GetA() + pBehaviour->mRGBADiff.GetW()));
            pParticle->mRGBA = colour.GetRGBA();
        }
    }
    else
    {
        for (n = *pParticleCount, pParticle = pDest; n != 0; --n, ++pParticle)
        {
            pParticle->mRGBA = pBehaviour->mRGBA0.GetRGBA();
        }
    }

    const unsigned int stepCount = pBehaviour->mColourSteps;
    if (stepCount != 0)
    {
        // Colour steps over the life: the reciprocal step lengths first, then per particle the blend of
        // the two steps around its life scale, modulating its colour.
        unsigned int step;
        for (step = 1; step < stepCount; ++step)
        {
            stepRecips[step] = 1.0f / (pBehaviour->mRGBATime[step] - pBehaviour->mRGBATime[step - 1]);
        }

        for (n = *pParticleCount, pTemp = buildTemps, pParticle = pDest; n != 0; --n, ++pTemp, ++pParticle)
        {
            const unsigned int steps = pBehaviour->mColourSteps;
            step = 0;
            while (step < steps && pBehaviour->mRGBATime[step] < pTemp->lLifeScale)
            {
                ++step;
            }

            cColour8 stepColour;
            if (step == 0)
            {
                stepColour = pBehaviour->mColourStepRGBA[0];
            }
            else if (step < steps)
            {
                stepColour.Lerp(pBehaviour->mColourStepRGBA[step - 1], pBehaviour->mColourStepRGBA[step],
                                (pTemp->lLifeScale - pBehaviour->mRGBATime[step - 1]) * stepRecips[step]);
            }
            else
            {
                stepColour = pBehaviour->mColourStepRGBA[steps - 1];
            }

            cColour8 particleColour;
            particleColour.SetRGBA(pParticle->mRGBA);
            stepColour *= particleColour;
            pParticle->mRGBA = stepColour.GetRGBA();
        }
    }

    if ((pBehaviour->mFlags & kBehaviourWaveRGB) && pBehaviour->mpWaveFormRGB != NULL)
    {
        // The waveform scales the base colour; alpha stays the base alpha.
        for (n = *pParticleCount, pTemp = buildTemps, pParticle = pDest; n != 0; --n, ++pTemp, ++pParticle)
        {
            const float wave = pBehaviour->mpWaveFormRGB->Evaluate(pTemp->lTimeScale);
            pParticle->mRGBA = (pBehaviour->mRGBA0.GetA() << 24) | ((pBehaviour->mRGBA0 * wave).GetRGBA() & 0x00FFFFFF);
        }
    }

    const unsigned int alphaCount = *pParticleCount;
    for (n = alphaCount, pTemp = buildTemps, pParticle = pDest; n != 0; --n, ++pTemp, ++pParticle)
    {
        pTemp->lAlpha = PARTICLE_ALPHA(pParticle);
    }

    if ((pBehaviour->mFlags & kBehaviourWaveAlpha) && pBehaviour->mpWaveFormAlpha != NULL)
    {
        for (n = alphaCount, pTemp = buildTemps, pParticle = pDest; n != 0; --n, ++pTemp, ++pParticle)
        {
            const float wave = pBehaviour->mpWaveFormAlpha->Evaluate(pTemp->lTimeScale);
            pTemp->lAlpha = (int)(wave * (float)pTemp->lAlpha);
            PARTICLE_ALPHA(pParticle) = (unsigned char)pTemp->lAlpha;
        }
    }

    // Alpha fades without branches on the side: before the fade in the weight is
    // (lifeScale - mZero) * mAlphaFadeInInv, after the fade out
    // (lifeScale - mAlphaFadeOutPlusInvOneMinusAlphaFadeOut) * mNegInvOneMinusAlphaFadeOut; the members after
    // mZero and mAlphaFadeInInv hold the fade out's values.
    for (n = *pParticleCount, pTemp = buildTemps, pParticle = pDest; n != 0; --n, ++pTemp, ++pParticle)
    {
        const float lifeScale = pTemp->lLifeScale;
        float sinceFadeIn = lifeScale - pBehaviour->mAlphaFadeIn;
        float untilFadeOut = pBehaviour->mAlphaFadeOut - lifeScale;
        if ((PARTICLE_FLOAT_BITS(untilFadeOut) | PARTICLE_FLOAT_BITS(sinceFadeIn)) < 0)
        {
            const unsigned int fadingOut = (unsigned int)PARTICLE_FLOAT_BITS(untilFadeOut) >> 31;
            PARTICLE_ALPHA(pParticle) = (unsigned char)(int)((lifeScale - (&pBehaviour->mZero)[fadingOut]) *
                                                             (&pBehaviour->mAlphaFadeInInv)[fadingOut] *
                                                             (float)pTemp->lAlpha);
        }
    }

    if (!(pDescriptor->mpMaterial->mFlags & cParticleMaterial::eFLAG_MULTIFRAME))
    {
        for (n = *pParticleCount, pParticle = pDest; n != 0; --n, ++pParticle)
        {
            pParticle->mFrame = 0.0f;
        }
        return activeBits;
    }

    // Looping animation from a random start frame.
    for (n = *pParticleCount, pTemp = buildTemps, pParticle = pDest, pSeed = pSeeds; n != 0;
         --n, ++pTemp, ++pParticle, ++pSeed)
    {
        const int startFrame = pSeed->Build(pDescriptor->mpMaterial->mFrameBase, pDescriptor->mpMaterial->mFrameVariance);
        const float frame = pDescriptor->mpMaterial->mFPS * pTemp->lTimeScale + (float)startFrame;
        const int frameCount = pDescriptor->mpMaterial->mFrameCount;
        const int loops = (int)(frame / (float)frameCount);
        pParticle->mFrame = frame - (float)(loops * frameCount);
    }
    return activeBits;
}

/**
  \brief Builds one render particle from its nucleus at msNow and advances the nucleus: position (or the
         locator's position evaluator), trajectory curve, offset rotation, waveforms, rotation, size, drag,
         colour (variance, colour steps, waveforms, alpha fades, ribbon fade) and animation frame.
  \param apParticle    Receives the render particle.
  \param apMatrix      The emission matrix; its w column holds the emitter velocity (eDO_INHERITVEL).
  \param aSeed         Seed of the particle's random values (stepped).
  \param aNucleus      The particle's nucleus (advanced to msNow).
  \param apDescriptor  The particle's descriptor.
  \return              1 when built, 0 when the particle is dead (or not born yet).
*/
// 0x831F0A78
unsigned int cParticleEmitter::ParticleBuild(sParticle *apParticle, cMatrix *apMatrix, cParticleRandomSeedHW &aSeed,
                                             sParticleNucleus &aNucleus, const cParticleDescriptor *apDescriptor)
{
    const float life = aNucleus.mLife;
    float deltaTime = msNow.GetTimeDiffSeconds(aNucleus.mLastSimTime);
    float age = msNow.GetTimeDiffSeconds(aNucleus.mTime);
    aNucleus.mTimeAdder += deltaTime;
    aNucleus.mLastSimTime = msNow;

    const cParticleBehaviour *pBehaviour = apDescriptor->mpBehaviour;

    if (apDescriptor->mFlags & cParticleDescriptor::eDO_RIBBON)
    {
        // A ribbon particle outlives its life by one emission period (the ribbon's tail); until it is
        // released it stays at its start and only its U coordinate moves.
        const float period = 1.0f / (pBehaviour->mEmissionRateBase + pBehaviour->mEmissionRateVariance);
        if (age > period + life)
        {
            return 0;
        }
        if (age < 0.0f)
        {
            return 0;
        }
        if (age > life)
        {
            age = life;
        }
        if (!(aNucleus.mUVOptions & kUVOptionReleased))
        {
            age = 0.0f;
            deltaTime = 0.0f;
            apParticle->mUScale = (msNow.GetTimeSeconds() - aNucleus.mTime.GetTimeSeconds()) / period;
        }
    }
    else if (life < age || age < 0.0f)
    {
        return 0;
    }

    if (pBehaviour->mFlags & kBehaviourReverse)
    {
        age = life - age;
    }

    const float lifeScale = age / life;
    apParticle->mLifeScale = lifeScale;
    const float timeScale = aSeed.Build(pBehaviour->mTimeScale, pBehaviour->mTimeScaleVariance);
    const float scaledAge = timeScale * age;
    apParticle->mTimeScale = scaledAge;
    const float scaledDelta = timeScale * deltaTime;
    apParticle->mDeltaTime = scaledDelta;
    apParticle->mLocatorVel = aNucleus.mLocatorVel;
    apParticle->mMeshHandle = aNucleus.mMeshHandle;
    apParticle->mEmitNumber = aNucleus.mEmissionNumber;
    apParticle->mUVOptions = aNucleus.mUVOptions;
    apParticle->mBumpScale = aNucleus.mBumpScale;

    cVector pos = aNucleus.mPos;
    cVector vel = aNucleus.mVel;
    cVector acc = aNucleus.mAcc;

    if (pBehaviour->mFlags & kBehaviourInheritVel)
    {
        // The emission matrix carries the emitter's velocity in its w column.
        vel.SetX(apMatrix->GetAxisX().GetW() + vel.GetX());
        vel.SetY(apMatrix->GetAxisY().GetW() + vel.GetY());
        vel.SetZ(apMatrix->GetAxisZ().GetW() + vel.GetZ());
    }

    if (pBehaviour->mFlags & kBehaviourRadial)
    {
        // Pushes the particle out on its ring along a random direction, scaling velocity and acceleration
        // by that direction.
        cVector direction;
        aSeed.Build(direction, cVector(-1.0f, -1.0f, -1.0f, 0.0f), cVector(2.0f, 2.0f, 2.0f, 0.0f));
        direction.Mul(direction, vel);
        direction.Normalise();
        cVector ringOffset;
        ringOffset.Mul(direction, pBehaviour->mRingRadius);
        vel.Mul(direction, vel);
        acc.Mul(direction, acc);
        pos += ringOffset;
    }

    iLionPosEvaluator *pEvaluator = mpBindings->GetpLocator()->GetpPosEvaluator();
    if (pEvaluator != NULL)
    {
        pEvaluator->Evaluate(pos, vel, acc, scaledAge, lifeScale);
    }
    else
    {
        pos += vel * scaledDelta * pBehaviour->mScale;
        vel = vel + acc * scaledDelta;
    }

    if ((pBehaviour->mFlags & kBehaviourSplineTraj) && pBehaviour->mpTrajectoryCurve != NULL)
    {
        // The curve is an offset from the integrated position: move by its change since the last build.
        const cVector trajectory = pBehaviour->mpTrajectoryCurve->Evaluate(lifeScale);
        pos += trajectory - aNucleus.mTrajectoryOffset;
        aNucleus.mTrajectoryOffset = trajectory;
    }

    const unsigned int shape = apDescriptor->mShape;
    if (shape == kShapeTilt || shape == kShapeRibbonTilt)
    {
        // The second point of a tilted particle: a little ahead along its velocity (straight up when it
        // does not move).
        if (vel.SquaredLength() == 0.0f)
        {
            apParticle->mPos1.Set(pos.GetX(), pos.GetY() + 1.0f, pos.GetZ());
        }
        else
        {
            apParticle->mPos1 = pos + vel * PARTICLE_TILT_LOOKAHEAD;
        }
    }

    if (apDescriptor->mpMaterial->mFlags & cParticleMaterial::eFLAG_WARPFACTORENABLE)
    {
        // mWarpFactor holds the value (x), its rate (y) and the rate's rate (z).
        apParticle->mWarpFactor = aNucleus.mWarpFactor.GetY() * scaledDelta * pBehaviour->mScale + aNucleus.mWarpFactor.GetX();
        aNucleus.mWarpFactor.SetY(aNucleus.mWarpFactor.GetZ() * scaledDelta + aNucleus.mWarpFactor.GetY());
        aNucleus.mWarpFactor.SetX(apParticle->mWarpFactor);
    }
    else
    {
        apParticle->mWarpFactor = 1.0f;
    }

    // The position the particle is drawn at; the offset rotation and the waveforms change only this one.
    cVector renderPos = pos;
    if (pBehaviour->mFlags & kBehaviourOffsetRot)
    {
        cVector offsetRot = aNucleus.mOffsetRot;
        offsetRot += aNucleus.mOffsetRotVel * scaledDelta;
        const cVector offsetRotVel = aNucleus.mOffsetRotVel + aNucleus.mOffsetRotAcc * scaledDelta;

        cMatrix rotation;
        rotation.BuildRotate(offsetRot);
        renderPos = rotation.ApplyAxes(pos);
        if (shape == kShapeTilt || shape == kShapeRibbonTilt)
        {
            // The second point turns with the rotation a look-ahead later.
            rotation.BuildRotate(offsetRot + offsetRotVel * PARTICLE_TILT_LOOKAHEAD);
            apParticle->mPos1 = rotation.ApplyAxes(apParticle->mPos1);
        }

        aNucleus.mOffsetRot = offsetRot;
        aNucleus.mOffsetRotVel = offsetRotVel;
    }

    if ((pBehaviour->mFlags & kBehaviourWaveX) && pBehaviour->mpWaveFormX != NULL)
    {
        const float wave = pBehaviour->mpWaveFormX->Evaluate(scaledAge);
        renderPos.SetX(pos.GetX() * wave);
        apParticle->mPos1.SetX(apParticle->mPos1.GetX() * wave);
    }
    if ((pBehaviour->mFlags & kBehaviourWaveY) && pBehaviour->mpWaveFormY != NULL)
    {
        const float wave = pBehaviour->mpWaveFormY->Evaluate(scaledAge);
        renderPos.SetY(pos.GetY() * wave);
        apParticle->mPos1.SetY(apParticle->mPos1.GetY() * wave);
    }
    if ((pBehaviour->mFlags & kBehaviourWaveZ) && pBehaviour->mpWaveFormZ != NULL)
    {
        const float wave = pBehaviour->mpWaveFormZ->Evaluate(scaledAge);
        renderPos.SetZ(pos.GetZ() * wave);
        apParticle->mPos1.SetZ(apParticle->mPos1.GetZ() * wave);
    }

    if (shape == kShapeAxis || shape == kShapeRibbonAxis)
    {
        apParticle->mPos1 = pos + pBehaviour->mAxisBase;
    }

    if (pBehaviour->mFlags & kBehaviourRotate)
    {
        // Rotation about the view axis only.
        const float angle = aNucleus.mRotVel.GetZ() * scaledDelta + aNucleus.mRot.GetZ();
        apParticle->mRot.Set(0.0f, 0.0f, angle, 0.0f);
        aNucleus.mRotVel.SetZ(aNucleus.mRotAcc.GetZ() * scaledDelta + aNucleus.mRotVel.GetZ());
        aNucleus.mRot.SetZ(angle);
    }
    else if (pBehaviour->mFlags & kBehaviourRotXYZ)
    {
        cVector rot = aNucleus.mRot;
        rot += aNucleus.mRotVel * scaledDelta;
        apParticle->mRot = rot;
        aNucleus.mRot = rot;
        aNucleus.mRotVel = aNucleus.mRotVel + aNucleus.mRotAcc * scaledDelta;
    }
    else
    {
        apParticle->mRot.Zero();
    }

    if (pBehaviour->mFlags & kBehaviourSizeXYZ)
    {
        cVector size = aNucleus.mSize;
        size += aNucleus.mSizeVel * scaledDelta;
        apParticle->mSize = size * pBehaviour->mScale;
        aNucleus.mSize = size;
        aNucleus.mSizeVel = aNucleus.mSizeVel + aNucleus.mSizeAcc * scaledDelta;
    }
    else
    {
        // Uniform size from the x components; proportional scaling keeps the base size's aspect.
        const float size = aNucleus.mSizeVel.GetX() * scaledDelta + aNucleus.mSize.GetX();
        const float scaledSize = pBehaviour->mScale * size;
        if (!(pBehaviour->mFlags & kBehaviourProportionalScale))
        {
            apParticle->mSize.Set(scaledSize, scaledSize, scaledSize);
        }
        else
        {
            const float aspectY = pBehaviour->mSizeXYZBase.GetY() / pBehaviour->mSizeXYZBase.GetX();
            const float aspectZ = pBehaviour->mSizeXYZBase.GetZ() / pBehaviour->mSizeXYZBase.GetX();
            apParticle->mSize.Set(scaledSize, scaledSize * aspectY, scaledSize * aspectZ);
        }
        aNucleus.mSize.SetX(size);
        aNucleus.mSizeVel.SetX(aNucleus.mSizeAcc.GetX() * scaledDelta + aNucleus.mSizeVel.GetX());
    }

    if ((pBehaviour->mFlags & kBehaviourDrag) && aNucleus.mTimeAdder >= PARTICLE_DRAG_STEP)
    {
        // Each step takes a fraction (factor * speed squared, at most all) off the velocity, rotation
        // speed and growth.
        do
        {
            float velDrag = vel.SquaredLength() * pBehaviour->mDragFactorVel;
            if (velDrag > 1.0f)
            {
                velDrag = 1.0f;
            }
            const float velRecip = vel.RecipLength();
            vel -= vel * velRecip * velDrag;

            if (pBehaviour->mFlags & kBehaviourRotate)
            {
                const float rotSpeed = aNucleus.mRotVel.GetZ();
                float rotDrag = (rotSpeed >= 0.0f ? rotSpeed : -rotSpeed) * pBehaviour->mDragFactorRot;
                if (rotDrag > 1.0f)
                {
                    rotDrag = 1.0f;
                }
                aNucleus.mRotVel.SetZ(aNucleus.mRotVel.GetZ() - aNucleus.mRotVel.GetZ() * rotDrag);
            }
            else if (pBehaviour->mFlags & kBehaviourRotXYZ)
            {
                cVector rotVel = aNucleus.mRotVel;
                float rotDrag = rotVel.SquaredLength() * pBehaviour->mDragFactorRot;
                if (rotDrag > 1.0f)
                {
                    rotDrag = 1.0f;
                }
                rotVel -= Normalised(rotVel) * rotDrag;
                aNucleus.mRotVel = rotVel;
            }

            if (pBehaviour->mFlags & kBehaviourSizeXYZ)
            {
                cVector sizeVel = aNucleus.mSizeVel;
                float sizeDrag = sizeVel.SquaredLength() * pBehaviour->mDragFactorScale;
                if (sizeDrag > 1.0f)
                {
                    sizeDrag = 1.0f;
                }
                const float sizeRecip = sizeVel.RecipLength();
                sizeVel -= sizeVel * sizeRecip * sizeDrag;
                aNucleus.mSizeVel = sizeVel;
            }
            else
            {
                const float growth = aNucleus.mSizeVel.GetX();
                float sizeDrag = (growth >= 0.0f ? growth : -growth) * pBehaviour->mDragFactorScale;
                if (sizeDrag > 1.0f)
                {
                    sizeDrag = 1.0f;
                }
                aNucleus.mSizeVel.SetX(aNucleus.mSizeVel.GetX() - aNucleus.mSizeVel.GetX() * sizeDrag);
            }

            aNucleus.mTimeAdder -= PARTICLE_DRAG_STEP;
        } while (aNucleus.mTimeAdder >= PARTICLE_DRAG_STEP);
    }

    aNucleus.mVel = vel;
    aNucleus.mPos = pos;
    if (pBehaviour->mFlags & (kBehaviourOffsetRot | kBehaviourWaveX | kBehaviourWaveY | kBehaviourWaveZ))
    {
        apParticle->mPos = renderPos;
    }
    else
    {
        apParticle->mPos = pos;
    }

    cColour8 colour;
    switch (pBehaviour->mRGBAVarianceMode)
    {
    case kRGBAVarianceIndependent:
    {
        // Each channel varies by its own byte of the seed.
        cColour8 seedColour;
        seedColour.SetRGBA(aSeed.Get());
        colour = pBehaviour->mRGBAVar * seedColour;
        colour += pBehaviour->mRGBABase;
        break;
    }
    case kRGBAVarianceLinear:
    {
        // One random weight for all channels.
        const float weight = aSeed.Build(0.0f, 1.0f);
        colour.SetRGBA(cVector(pBehaviour->mRGBA0.GetR() + pBehaviour->mRGBADiff.GetX() * weight,
                               pBehaviour->mRGBA0.GetG() + pBehaviour->mRGBADiff.GetY() * weight,
                               pBehaviour->mRGBA0.GetB() + pBehaviour->mRGBADiff.GetZ() * weight,
                               pBehaviour->mRGBA0.GetA() + pBehaviour->mRGBADiff.GetW() * weight));
        break;
    }
    default:
        colour = pBehaviour->mRGBA0;
        break;
    }
    apParticle->mRGBA = colour.GetRGBA();

    const unsigned int stepCount = pBehaviour->mColourSteps;
    if (stepCount != 0)
    {
        // Colour steps over the life: blend the two steps around the life scale, modulate the colour.
        cColour8 stepColour;
        unsigned int step = 0;
        while (step < stepCount && pBehaviour->mRGBATime[step] < lifeScale)
        {
            ++step;
        }

        if (step == 0)
        {
            stepColour = pBehaviour->mColourStepRGBA[0];
        }
        else if (step < stepCount)
        {
            stepColour.Lerp(pBehaviour->mColourStepRGBA[step - 1], pBehaviour->mColourStepRGBA[step],
                            (lifeScale - pBehaviour->mRGBATime[step - 1]) /
                                (pBehaviour->mRGBATime[step] - pBehaviour->mRGBATime[step - 1]));
        }
        else
        {
            stepColour = pBehaviour->mColourStepRGBA[stepCount - 1];
        }

        cColour8 particleColour;
        particleColour.SetRGBA(apParticle->mRGBA);
        stepColour *= particleColour;
        apParticle->mRGBA = stepColour.GetRGBA();
    }

    if ((pBehaviour->mFlags & kBehaviourWaveRGB) && pBehaviour->mpWaveFormRGB != NULL)
    {
        // The waveform scales the base colour; alpha stays the base alpha.
        const float wave = pBehaviour->mpWaveFormRGB->Evaluate(scaledAge);
        apParticle->mRGBA = (pBehaviour->mRGBA0.GetA() << 24) | ((pBehaviour->mRGBA0 * wave).GetRGBA() & 0x00FFFFFF);
    }

    int alpha = PARTICLE_ALPHA(apParticle);
    if ((pBehaviour->mFlags & kBehaviourWaveAlpha) && pBehaviour->mpWaveFormAlpha != NULL)
    {
        const float wave = pBehaviour->mpWaveFormAlpha->Evaluate(scaledAge);
        alpha = (int)(wave * (float)alpha);
        PARTICLE_ALPHA(apParticle) = (unsigned char)alpha;
    }

    if (lifeScale < pBehaviour->mAlphaFadeIn)
    {
        alpha = (int)(lifeScale / pBehaviour->mAlphaFadeIn * (float)alpha);
        PARTICLE_ALPHA(apParticle) = (unsigned char)alpha;
    }
    else if (lifeScale > pBehaviour->mAlphaFadeOut)
    {
        alpha = (int)((1.0f - (lifeScale - pBehaviour->mAlphaFadeOut) / (1.0f - pBehaviour->mAlphaFadeOut)) * (float)alpha);
        PARTICLE_ALPHA(apParticle) = (unsigned char)alpha;
    }

    if (apDescriptor->mFlags & cParticleDescriptor::eDO_RIBBON)
    {
        // The first particles of a ribbon fade in by emission number.
        const unsigned int ribbonCount = pBehaviour->mRibbonParticleCount;
        const unsigned int emitNumber = apParticle->mEmitNumber;
        const int ribbonAlpha = PARTICLE_ALPHA(apParticle);
        float faded;
        if (emitNumber > ribbonCount)
        {
            faded = (float)ribbonAlpha;
        }
        else
        {
            faded = (float)(emitNumber - 1) / (float)ribbonCount * (float)ribbonAlpha;
        }
        PARTICLE_ALPHA(apParticle) = (unsigned char)(int)faded;
    }

    const cParticleMaterial *pMaterial = apDescriptor->mpMaterial;
    if (!(pMaterial->mFlags & cParticleMaterial::eFLAG_MULTIFRAME))
    {
        apParticle->mFrame = 0.0f;
        return 1;
    }

    float nextFrame = 0.0f;
    const float fps = aSeed.Build(pMaterial->mFPS, pMaterial->mFPSVariance);

    if (pMaterial->mAnimTexOptions == kAnimTexRandomPlayback)
    {
        // A random frame at each frame time; with inter-frame blending the next one is drawn ahead.
        aNucleus.mFrameTime += scaledDelta;
        if (aNucleus.mFrameTime >= 1.0f / fps)
        {
            aNucleus.mFrameTime -= 1.0f / fps;
            if (pMaterial->mFlags & cParticleMaterial::eFLAG_INTERFRAMEBLEND)
            {
                aNucleus.mFrame = aNucleus.mFrameNext;
                aNucleus.mFrameNext = (float)(rand() % pMaterial->mFrameCount);
            }
            else
            {
                aNucleus.mFrame = (float)(rand() % pMaterial->mFrameCount);
            }
        }

        float blend = aNucleus.mFrameTime * fps;
        if (blend >= PARTICLE_FRAME_BLEND_LIMIT)
        {
            blend = PARTICLE_FRAME_BLEND_MAX;
        }
        apParticle->mFrame = aNucleus.mFrame + blend;
        apParticle->mFrameNext = aNucleus.mFrameNext + blend;
        return 1;
    }

    const int startFrame = aSeed.Build(pMaterial->mFrameBase, pMaterial->mFrameVariance);
    float frame = fps * scaledAge + (float)startFrame;

    if (pMaterial->mAnimTexOptions == kAnimTexPlaybackOnce)
    {
        // Plays once and holds the last frame.
        nextFrame = frame + 1.0f;
        const float frameCount = (float)pMaterial->mFrameCount;
        if (frame >= frameCount)
        {
            frame = (float)pMaterial->mFrameCount - 1.0f;
        }
        if (nextFrame >= frameCount)
        {
            apParticle->mFrame = frame;
            apParticle->mFrameNext = (float)pMaterial->mFrameCount - 1.0f;
            return 1;
        }
    }
    else if (pMaterial->mAnimTexOptions == kAnimTexPlayOverLifetime)
    {
        // All frames once over the particle's life.
        aNucleus.mFrameTime += scaledDelta;
        const float frameTime = life / (float)pMaterial->mFrameCount;
        if (aNucleus.mFrameTime >= frameTime)
        {
            aNucleus.mFrameTime -= frameTime;
            aNucleus.mFrame += 1.0f;
        }

        float blend = aNucleus.mFrameTime / frameTime;
        if (blend >= PARTICLE_FRAME_BLEND_LIMIT)
        {
            blend = PARTICLE_FRAME_BLEND_MAX;
        }
        frame = blend + aNucleus.mFrame;
        nextFrame = aNucleus.mFrame + 1.0f;

        const float frameCount = (float)pMaterial->mFrameCount;
        if (frame >= frameCount)
        {
            frame = (float)pMaterial->mFrameCount - 1.0f;
        }
        if (nextFrame >= frameCount)
        {
            apParticle->mFrame = frame;
            apParticle->mFrameNext = (float)pMaterial->mFrameCount - 1.0f;
            return 1;
        }
    }
    else
    {
        // Loops.
        const int loops = (int)(frame / (float)pMaterial->mFrameCount);
        frame -= (float)(loops * pMaterial->mFrameCount);
    }

    apParticle->mFrame = frame;
    apParticle->mFrameNext = nextFrame;
    return 1;
}

/**
  \brief Makes this emitter a sub-emitter that follows a particle of its parent: takes the particle's
         seed, nucleus and matrix (or, for a physics parent, its physics matrix as a point).
  \param apBucket  The parent particle's bucket.
  \param aIndex    The parent particle's slot.
*/
// 0x831F2010
void cParticleEmitter::SubEmitterInit(cParticleBucket *apBucket, const unsigned int aIndex)
{
    SetSubEmitterFlag(1);
    apBucket->GetRandomSeed(aIndex, mParentRandomSeed);
    mParentEmitterNucleus = *apBucket->GetpNucleus(aIndex);
    mNextEmissionTime = mParentEmitterNucleus.mLastSimTime.GetTimeMilliSeconds();

    if (mpDescriptor->mpParent->mFlags & cParticleDescriptor::eDO_PHYSICS)
    {
        mpParentEmitter = apBucket->GetpEmitter();
        mParentBaseMatrix = cParticlePhysics::GetMe()->GetMatrix(mpParentEmitter, aIndex);
        mParentIndex = aIndex;
        mParentBaseMatrix.SetTrans(mParentBaseMatrix.GetAxisW());
    }
    else
    {
        apBucket->GetpMatrix(aIndex, &mParentBaseMatrix);
    }
}

/**
  \brief Builds the matrix of the parent particle a sub-emitter follows, at aTime: the physics matrix of a
         physics parent, else the parent particle rebuilt from its nucleus, facing along its velocity (a
         tilted parent: from its position to its second point) and placed in the parent's base matrix.
         Collects the forces on the parent first.
  \param aMatrix  Receives the matrix.
  \param aTime    Time to build for (becomes msNow).
*/
// 0x831F2170
void cParticleEmitter::ParentMatrixCurrentBuild(cMatrix &aMatrix, const cTime &aTime)
{
    cLionForceManager::GetMe()->CollectForces(mpBindings->GetpLocator()->GetMat().GetAxisW(),
                                              mpDescriptor->mpParent->mpBehaviour->mMass, mForce);
    SetTimeNow(aTime);

    const cParticleDescriptor *pParent = mpDescriptor->mpParent;
    cParticleRandomSeedHW seed;
    seed.Init(mParentRandomSeed);

    if (pParent->mFlags & cParticleDescriptor::eDO_PHYSICS)
    {
        aMatrix = cParticlePhysics::GetMe()->GetMatrix(mpParentEmitter, mParentIndex);
    }
    else
    {
        sParticle parent;
        ParticleBuild(&parent, &mParentBaseMatrix, seed, mParentEmitterNucleus, pParent);

        cVector direction;
        if (mpDescriptor->mpParent->mShape == kShapeTilt)
        {
            direction = parent.mPos1 - parent.mPos;
        }
        else
        {
            direction = mParentEmitterNucleus.mVel;
        }
        direction.Normalise();

        // z along the direction, x perpendicular to it and to world up, y from the two (in up's place).
        cVector axisY(0.0f, 1.0f, 0.0f);
        cVector axisX;
        axisX.Cross(direction, axisY);
        axisX.Normalise();
        axisY.Cross(axisX, direction);

        aMatrix.SetAxisX(axisX);
        aMatrix.SetAxisY(axisY);
        aMatrix.SetAxisZ(direction);
        aMatrix.SetTrans(parent.mPos);
        aMatrix.Mul(aMatrix, mParentBaseMatrix);
    }
}

/**
  \brief Emits one particle at aTime: from the parent particle's matrix (sub-emitter) or the locator's,
         moved on by the parent's or locator's velocity to aTime. Fills the newest bucket, else takes a
         new one from the bucket manager (a ribbon keeps its buckets in emission order and releases the
         particle before the new one); then starts the descriptor's sub-emitters on the new particle.
  \param aSeed  Seed of the particle's random values (stepped).
  \param aTime  Emission time.
*/
// 0x831F23E8
void cParticleEmitter::Emit(cParticleRandomSeed &aSeed, const cTime &aTime)
{
    cMatrix emitMatrix;

    ++mEmissionCount;
    if (GetSubEmitterFlag())
    {
        ParentMatrixCurrentBuild(emitMatrix, aTime);
        emitMatrix.SetTrans(emitMatrix.GetAxisW() + mParentVel * aTime.GetTimeDiffSeconds(mParentTime));
    }
    else
    {
        emitMatrix = mpBindings->GetpLocator()->GetMat();
        const float sinceUpdate = aTime.GetTimeDiffSeconds(mpBindings->GetpLocator()->GetTime());
        emitMatrix.SetTrans(mpBindings->GetpLocator()->GetVel() * sinceUpdate + emitMatrix.GetAxisW());
    }

    if (mpDescriptor->mFlags & cParticleDescriptor::eDO_RIBBON)
    {
        // A ribbon's oldest bucket goes back once it is empty.
        cParticleBucket *pOldest = mpBucket;
        if (pOldest != NULL && pOldest->IsEmpty())
        {
            cParticleBucket *pNext = pOldest->GetpEmitterNext();
            cParticleBucketManager::GetMe()->Free(pOldest, mpBindings->GetWorldIndex());
            mpBucket = pNext;
        }
    }

    cParticleBucket *pFullBucket = NULL;
    cParticleBucket *pBucket = mpBucket;
    unsigned int slot = 0;
    if (pBucket != NULL && !pBucket->IsFull())
    {
        slot = pBucket->ParticleInsert(&emitMatrix, aTime, aSeed, mEmissionCount);
        if (slot != 0)
        {
            if ((mpDescriptor->mFlags & cParticleDescriptor::eDO_RIBBON) && slot > 1)
            {
                pBucket->ReleaseParticle(slot - 1, aTime);
            }
        }
        else
        {
            pFullBucket = pBucket;
        }
    }
    if (slot == 0)
    {
        // No room: a new bucket.
        unsigned int bucketKind = kBucketStatic;
        const unsigned int flags = mpDescriptor->mFlags;
        if (flags & cParticleDescriptor::eDO_DYNAMICPLACE)
        {
            switch (mpDescriptor->mShape)
            {
            case kShapeSprite:
            case kShapeTilt:
            case kShapeAxis:
            case kShapeMeshSprites:
                bucketKind = kBucketDynamic;
                break;
            default:
                bucketKind = kBucketDynamicMatrices;
                break;
            }
            if (flags & cParticleDescriptor::eDO_USE_MATRICES)
            {
                bucketKind = kBucketDynamicMatrices;
            }
        }

        pBucket = cParticleBucketManager::GetMe()->Alloc(mpBindings->GetWorldIndex(), mpDescriptor->mLodGroup, aTime, bucketKind);
        if (pBucket == NULL)
        {
            return;
        }

        // The bucket may have been taken from another emitter: unlink it there.
        cParticleEmitter *pOwner = pBucket->GetpEmitter();
        if (pOwner != NULL)
        {
            EMITTER_BUCKET_UNLINK(pOwner->mpBucket, pBucket)
        }

        if (mpDescriptor->mFlags & cParticleDescriptor::eDO_RIBBON)
        {
            cParticleBucket **ppLink = &mpBucket;
            for (cParticleBucket *pLinked = mpBucket; pLinked != NULL; pLinked = pLinked->GetpEmitterNext())
            {
                ppLink = &pLinked->mpEmitterNext;
            }
            *ppLink = pBucket;
        }
        else
        {
            pBucket->SetpEmitterNext(mpBucket);
            mpBucket = pBucket;
        }

        pBucket->SetpEmitter(this);
        pBucket->SetActiveBits(0);
        pBucket->SetActiveRibbonBits(0);
        slot = pBucket->ParticleInsert(&emitMatrix, aTime, aSeed, mEmissionCount);
        if ((mpDescriptor->mFlags & cParticleDescriptor::eDO_RIBBON) && pFullBucket != NULL)
        {
            // The full bucket's last particle precedes the new one.
            pFullBucket->ReleaseParticle(cParticleBucket::ePARTICLE_LIMIT, aTime);
        }
    }

    SpawnSubEmitter(pBucket, slot, aSeed, emitMatrix);
}

/**
  \brief Emits the particles due by aTime while the emitter is generating: a burst emitter (eDO_BURST) its
         clamped count once per generation, others at a random rate (at least 0.1 per second) from their
         next emission time, up to the clamped count (eDO_PREFORM starts one particle life early). Stops
         generating when IsGenerating says so.
  \param aTime  Current time.
*/
// 0x831F2840
void cParticleEmitter::Generate(const cTime &aTime)
{
    if (mpDescriptor->mpBehaviour == NULL)
    {
        return;
    }

    // The rate and the generation test use a copy of the seed: the emitter's seed is stepped by the
    // emissions only.
    cParticleRandomSeed seed = mEmitterSeed;
    cTime emitTime;
    float rate = seed.Build(mpDescriptor->mpBehaviour->mEmissionRateBase, mpDescriptor->mpBehaviour->mEmissionRateVariance);
    if (rate < 0.1f)
    {
        rate = 0.1f;
    }
    const float period = 1000.0f / rate;

    if (!IsGenerating(seed, mUpdateLastTime, aTime))
    {
        SetGeneratingFlag(0);
        mEmissionCount = 0;
        mNextEmissionTime = aTime.GetTimeMilliSeconds();
        return;
    }

    Blend();

    const cParticleBehaviour *pBehaviour = mpDescriptor->mpBehaviour;
    if (pBehaviour->mFlags & kBehaviourBurst)
    {
        if (!GetGeneratingFlag())
        {
            emitTime = aTime;
            int count = seed.Build((int)pBehaviour->mEmissionCountClamp, (int)pBehaviour->mEmissionCountClampVariance) -
                        mEmissionCount;
            if (mpDescriptor->mFlags & cParticleDescriptor::eDO_PHYSICS)
            {
                cParticlePhysics::GetMe()->AllocateParticles(count, mPhysicsHandle);
            }
            for (; count > 0; --count)
            {
                Emit(mEmitterSeed, emitTime);
            }
            SetGeneratingFlag(1);
        }
        mNextEmissionTime = aTime.GetTimeMilliSeconds();
        return;
    }

    if ((mpDescriptor->mFlags & cParticleDescriptor::eDO_PREFORM) && !GetGeneratingFlag())
    {
        // Preformed: start as if the emitter had run for a particle life already.
        mNextEmissionTime = aTime.GetTimeMilliSeconds() -
                            (unsigned int)((pBehaviour->mLifeBase + pBehaviour->mLifeVariance) * 1000.0f);
    }

    const int startTime = mNextEmissionTime;
    unsigned int remaining = kEmissionsPerGenerateMax;
    float elapsed = 0.0f;
    const int now = aTime.GetTimeMilliSeconds();

    if (mpDescriptor->mpBehaviour->mEmissionCountClamp != 0)
    {
        remaining = seed.Build((int)mpDescriptor->mpBehaviour->mEmissionCountClamp,
                               (int)mpDescriptor->mpBehaviour->mEmissionCountClampVariance) -
                    mEmissionCount;
        if ((int)remaining <= 0)
        {
            return;
        }
    }

    while (now > mNextEmissionTime && remaining != 0)
    {
        emitTime.SetTimeMilliSeconds(mNextEmissionTime);
        Emit(mEmitterSeed, emitTime);
        elapsed += period;
        --remaining;
        mNextEmissionTime = (unsigned int)elapsed + startTime;
    }
    if (remaining == 0)
    {
        mNextEmissionTime = now;
    }
    SetGeneratingFlag(1);
}

/**
  \brief Updates the emitter at aTime: a sub-emitter first rebuilds its parent particle (placing the
         parent's base matrix at the locator unless it is dynamically placed; a dead parent ends the update
         with the remaining particle count); then the forces are collected and an active, visible emitter
         generates.
  \param aTime  Current time.
  \return       1, or the particle count when the parent particle is dead.
*/
// 0x831F2B60
unsigned int cParticleEmitter::Update(const cTime &aTime)
{
    if (!GetCloneFlag())
    {
        if (GetSubEmitterFlag())
        {
            cParticleRandomSeed parentSeed = mParentRandomSeed;
            const cParticleDescriptor *pParent = mpDescriptor->mpParent;
            if (!(pParent->mFlags & cParticleDescriptor::eDO_DYNAMICPLACE))
            {
                if (pParent->mFlags & cParticleDescriptor::eDO_IGNOREROT)
                {
                    mParentBaseMatrix.BuildIdentity();
                    mParentBaseMatrix.SetAxisW(mpBindings->GetpLocator()->GetMat().GetAxisW());
                }
                else
                {
                    mParentBaseMatrix = mpBindings->GetpLocator()->GetMat();
                }
            }

            cLionForceManager::GetMe()->CollectForces(mpBindings->GetpLocator()->GetMat().GetAxisW(),
                                                      pParent->mpBehaviour->mMass, mForce);
            SetTimeNow(aTime);

            cParticleRandomSeedHW seed;
            seed.Init(parentSeed);
            sParticle parent;
            // ParticleBuild returns 0 (dead) or 1 (built).
            switch (ParticleBuild(&parent, &mParentBaseMatrix, seed, mParentEmitterNucleus, mpDescriptor->mpParent))
            {
            case 0:
            case 2:
                return GetParticleCount();
            case 1:
                mParentVel.Zero();
                mParentTime = aTime;
                break;
            default:
                break;
            }
        }

        cLionForceManager::GetMe()->CollectForces(mpBindings->GetpLocator()->GetMat().GetAxisW(),
                                                  mpDescriptor->mpBehaviour->mMass, mForce);
        if (GetActiveFlag() && GetVisibleFlag())
        {
            Generate(aTime);
        }
        else
        {
            SetGeneratingFlag(0);
        }
    }

    mUpdateLastTime = aTime;
    return 1;
}
