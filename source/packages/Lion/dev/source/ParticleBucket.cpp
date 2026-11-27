// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleBucket: an emitter's particles in groups of eight (insertion, release, ageing) and the
/// per-world scratch sets the renderer walks them through (GetFirst/GetNext, GetAll).
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and constants are reconstructions; the allocations sit on the lines the binary
/// passes, through #line). The definition order follows the allocation lines and the compiler's emission
/// runs, not the code addresses.

#include "particlebucket.h"
#include "lionbindings.h"
#include "particlebehaviour.h"
#include "particlecurve.h"
#include "particledescriptor.h"
#include "particleemitter.h"
#include "particlelocator.h"
#include "particlematerial.h"
#include "particlephysics.h"
#include "particlerandomseed.h"
#include "sparticle.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stdlib.h>

/// Allocations of the bucket sets: the debug name is the file, the flags are the line.
#define PARTICLEBUCKET_ALLOC(size) mpAllocator->Alloc((size), __FILE__, __LINE__)
#define PARTICLEBUCKET_FREE(pointer) mpAllocator->Free((pointer), 0)

enum
{
    /// AppInit makes this many scratch sets per render group (the sets are indexed by world).
    kSETS_PER_GROUP = 3,
    /// Nuclei and seeds of each scratch set (a bucket fills at most ePARTICLE_LIMIT of them).
    kPARTICLE_SET_SIZE = 32
};

/// cParticleBehaviour::mFlags bits read here.
enum
{
    kBehaviourEmitterWeighting = 1 << cParticleBehaviour::eDO_EMITTER_WEIGHTING_SHIFT,
    kBehaviourSplineEmit = 1 << cParticleBehaviour::eDO_SPLINE_EMIT_SHIFT
};

/// cParticleMaterial::mAnimTexOptions value whose particles start on a random frame (see
/// lionrecbuilder.cpp for the others).
enum
{
    kAnimTexRandomPlayback = 1
};

/// sParticleNucleus::mUVOptions bits (lionrecbuilder.cpp reads them back from sParticle).
enum
{
    kUVOptionFlipU = 1,
    kUVOptionFlipV = 2,
    /// Set by ReleaseParticle; the ribbon builder takes such a particle's U from its emission number.
    kUVOptionReleased = 4
};

sParticleNucleus **cParticleBucket::masParticleSet;
cParticleRandomSeed **cParticleBucket::masSeeds;
cParticleRandomSeed **cParticleBucket::mpsSeedEnd;
unsigned char **cParticleBucket::masIterators;
unsigned char **cParticleBucket::mpsIteratorEnd;
cMatrix **cParticleBucket::mpsMat;
cMatrix *cParticleBucket::mParentMat;
cMatrix **cParticleBucket::mBatchMats;
cParticleRandomSeed **cParticleBucket::mpsCurrSeed;
unsigned char **cParticleBucket::mpsCurrIterator;
cMatrix ***cParticleBucket::mapsMatrices;
cMatrix ***cParticleBucket::mppsCurrMtx;
unsigned int cParticleBucket::mGroupCount;
EA::Allocator::ITaggedAllocator *cParticleBucket::mpAllocator;

/// Debug counters of GetNext: particles that died while being built, and particles handed out.
unsigned int retiredCount;
unsigned int stillActiveCount;

/// Debug switches nothing in the binary reads.
int forceToFF;
int ignoreStaticMtxEntries;
int onlyStaticMtxEntries;

/// Set bits of each 4-bit value (GetParticleCount).
static char sNibbleBitCount[16] = { 0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4 };

// 0x831EB610
void cParticleBucket::Init()
{
    mActiveBits = 0;
    mActiveRibbonBits = 0;
    mpEmitter = NULL;
    mpEmitterNext = NULL;
    mpManagerNext = NULL;
    mpMatrices = NULL;
    mpVectors = NULL;
    mBlocked = false;
    mRandomSeed.Init();
}

// 0x831EB648
void cParticleBucket::DeInit()
{
}

/**
  \brief Starts a particle in the first free slot: its nucleus gets random values from the emitter's
         behaviour and material, its matrix (or position) comes from aMatrix.
  \param aMatrix          Emission matrix.
  \param aTime            Birth time.
  \param aSeed            Seed the particle's random values come from (stepped).
  \param aEmissionNumber  The particle's emission number.
  \return                 The slot + 1, or 0 when the bucket is full (or a ribbon bucket is blocked).
*/
// 0x831EB650
unsigned int cParticleBucket::ParticleInsert(cMatrix *aMatrix, const cTime &aTime, cParticleRandomSeed &aSeed, const unsigned int &aEmissionNumber)
{
    cParticleEmitter *pEmitter = mpEmitter;
    const unsigned int activeBits = mActiveBits;
    cParticleDescriptor *pDescriptor = pEmitter->GetpDescriptor();
    if (IsEmpty())
    {
        mBlocked = false;
    }

    // A ribbon keeps its slots until the ribbon releases them, and once its bucket has filled up it
    // stays blocked until the bucket is empty again.
    if (IsFull() || IsRibbonFull())
    {
        if (pDescriptor->mFlags & cParticleDescriptor::eDO_RIBBON)
        {
            mBlocked = true;
        }
        return 0;
    }
    const unsigned int ribbon = pDescriptor->mFlags & cParticleDescriptor::eDO_RIBBON;
    if (ribbon != 0 && mBlocked)
    {
        return 0;
    }
    int index = 0;
    unsigned int bit = 1;
    while ((activeBits & bit) != 0 || (ribbon != 0 && (mActiveRibbonBits & bit) != 0))
    {
        ++index;
        bit <<= 1;
        if (index >= ePARTICLE_LIMIT)
        {
            if (pDescriptor->mFlags & cParticleDescriptor::eDO_RIBBON)
            {
                mBlocked = true;
            }
            return 0;
        }
    }

    cParticleBehaviour *pBehaviour = pEmitter->GetpDescriptor()->mpBehaviour;
    cParticleMaterial *pMaterial = pEmitter->GetpDescriptor()->mpMaterial;
    sParticleNucleus &nucleus = mpParticles[index];
    nucleus.Init();
    nucleus.mLife = aSeed.Build(pBehaviour->mLifeBase, pBehaviour->mLifeVariance);

    cVector pos = pBehaviour->mPosBase;
    if (pBehaviour->mFlags & kBehaviourSplineEmit)
    {
        pBehaviour->mpEmitCurve->mEmissionRate = pBehaviour->mEmissionRateBase;
        pos += pBehaviour->mpEmitCurve->Evaluate(aTime, aSeed);
    }
    aSeed.Build(nucleus.mPos, pos, pBehaviour->mPosVariance);
    nucleus.mTrajectoryOffset.Zero();
    aSeed.Build(nucleus.mVel, pBehaviour->mVelBase, pBehaviour->mVelVariance);
    aSeed.Build(nucleus.mAcc, pBehaviour->mAccBase, pBehaviour->mAccVariance);
    aSeed.Build(nucleus.mRot, pBehaviour->mRotXYZBase, pBehaviour->mRotXYZVariance);
    aSeed.Build(nucleus.mRotVel, pBehaviour->mRotXYZVelBase, pBehaviour->mRotXYZVelVariance);
    aSeed.Build(nucleus.mRotAcc, pBehaviour->mRotXYZAccBase, pBehaviour->mRotXYZAccVariance);
    aSeed.Build(nucleus.mOffsetRot, pBehaviour->mOffsetRotXYZBase, pBehaviour->mOffsetRotXYZVariance);
    aSeed.Build(nucleus.mOffsetRotVel, pBehaviour->mOffsetRotXYZVelBase, pBehaviour->mOffsetRotXYZVelVariance);
    aSeed.Build(nucleus.mOffsetRotAcc, pBehaviour->mOffsetRotXYZAccBase, pBehaviour->mOffsetRotXYZAccVariance);
    aSeed.Build(nucleus.mSize, pBehaviour->mSizeXYZBase, pBehaviour->mSizeXYZVariance);
    aSeed.Build(nucleus.mSizeVel, pBehaviour->mSizeXYZVelBase, pBehaviour->mSizeXYZVelVariance);
    aSeed.Build(nucleus.mSizeAcc, pBehaviour->mSizeXYZAccBase, pBehaviour->mSizeXYZAccVariance);
    aSeed.Build(nucleus.mWarpFactor, pMaterial->mWarpFactorBase, pMaterial->mWarpFactorVariance);
    nucleus.mBumpScale = aSeed.Build(pMaterial->mBumpScaleBase, pMaterial->mBumpScaleVariance);
    nucleus.mUVOptions |= aSeed.Build(0, 1) * kUVOptionFlipU;
    nucleus.mUVOptions |= aSeed.Build(0, 1) * kUVOptionFlipV;
    nucleus.SetTime(aTime);
    nucleus.mTimeAdder = 0.0f;
    nucleus.mFrameTime = 0.0f;
    nucleus.mEmissionNumber = aEmissionNumber;

    // A world-space acceleration is turned into the locator's frame.
    if (pDescriptor->mFlags & cParticleDescriptor::eDO_WORLD_ACC)
    {
        nucleus.mAcc = mpEmitter->GetpBindings()->GetpLocator()->GetMat().Transpose3x3().ApplyAxes(nucleus.mAcc);
    }

    if (pDescriptor->mpMaterial->mAnimTexOptions == kAnimTexRandomPlayback)
    {
        nucleus.mFrame = (float)(rand() % pDescriptor->mpMaterial->mFrameCount);
        nucleus.mFrameNext = (float)(rand() % pDescriptor->mpMaterial->mFrameCount);
    }
    else
    {
        nucleus.mFrame = 0.0f;
        nucleus.mFrameNext = 1.0f;
    }

    // The mesh is picked by a percentage roll over the material's mesh percentages.
    const unsigned int roll = aSeed.Build(1, 99);
    cParticleMaterial *pMeshMaterial = pDescriptor->mpMaterial;
    unsigned int percentage = 0;
    for (unsigned int mesh = 0; mesh < pMeshMaterial->mNumMeshes; ++mesh)
    {
        percentage += pMeshMaterial->mPercentages[mesh];
        if (roll <= percentage)
        {
            nucleus.mMeshHandle = pMeshMaterial->mMeshHandle[mesh];
            break;
        }
    }

    nucleus.mLocatorVel.Zero();
    if (mpMatrices != NULL)
    {
        if (pDescriptor->mFlags & cParticleDescriptor::eDO_IGNOREROT)
        {
            mpMatrices[index].BuildIdentity();
            mpMatrices[index].SetTrans(aMatrix->GetAxisW());
        }
        else
        {
            // Row by row: the binary has the copy inline, where cMatrix::operator= would stay a call.
            cMatrix &particleMatrix = mpMatrices[index];
            particleMatrix.xa = aMatrix->xa;
            particleMatrix.ya = aMatrix->ya;
            particleMatrix.za = aMatrix->za;
            particleMatrix.wa = aMatrix->wa;
        }
        nucleus.mLocatorVel = mpEmitter->GetpBindings()->GetpLocator()->GetVel() * pBehaviour->mEmitterVelWeight;
    }
    if (mpVectors != NULL)
    {
        mpVectors[index] = aMatrix->GetAxisW();
        nucleus.mLocatorVel = mpEmitter->GetpBindings()->GetpLocator()->GetVel() * pBehaviour->mEmitterVelWeight;
    }

    if (mpEmitter->GetpDescriptor()->mFlags & cParticleDescriptor::eDO_PHYSICS)
    {
        cParticlePhysics::GetMe()->Emit(aMatrix, &nucleus, mpEmitter);
    }

    mLatestBirthTime = aTime;
    mActiveBits |= bit;
    if (pDescriptor->mFlags & cParticleDescriptor::eDO_RIBBON)
    {
        mActiveRibbonBits |= bit;
    }
    return index + 1;
}

/**
  \brief Marks a ribbon particle as released and restarts its clock.
  \param aSlot  The particle's slot + 1, as ParticleInsert returned it.
  \param aTime  Release time.
*/
// 0x831EBDD8
void cParticleBucket::ReleaseParticle(const unsigned int aSlot, const cTime &aTime)
{
    mpParticles[aSlot - 1].mUVOptions |= kUVOptionReleased;
    mpParticles[aSlot - 1].SetTime(aTime);
}

/**
  \brief Allocates the scratch sets the renderer walks the buckets through: per world, the active
         particles' nuclei, seeds and slot indices, the batch and parent matrices and the matrix list.
  \param apAllocator  The allocator.
  \param aGroupCount  Render groups.
*/
#line 293
// 0x831ECAA8
void cParticleBucket::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, const unsigned int aGroupCount)
{
    // The sets start from these, which are never initialised (their contents are undefined).
    cParticleRandomSeed blankSeed;
    sParticleNucleus blankNucleus;
    cMatrix blankMatrix;

    mpAllocator = apAllocator;
    mGroupCount = aGroupCount * kSETS_PER_GROUP;
    masSeeds = static_cast<cParticleRandomSeed **>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(cParticleRandomSeed *)));
    masParticleSet = static_cast<sParticleNucleus **>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(sParticleNucleus *)));
    mpsSeedEnd = static_cast<cParticleRandomSeed **>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(cParticleRandomSeed *)));
    masIterators = static_cast<unsigned char **>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(unsigned char *)));
    mpsIteratorEnd = static_cast<unsigned char **>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(unsigned char *)));
    mpsMat = static_cast<cMatrix **>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(cMatrix *)));
    mParentMat = static_cast<cMatrix *>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(cMatrix)));
    mBatchMats = static_cast<cMatrix **>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(cMatrix *)));
    mpsCurrSeed = static_cast<cParticleRandomSeed **>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(cParticleRandomSeed *)));
    mpsCurrIterator = static_cast<unsigned char **>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(unsigned char *)));
    mapsMatrices = static_cast<cMatrix ***>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(cMatrix **)));
    mppsCurrMtx = static_cast<cMatrix ***>(PARTICLEBUCKET_ALLOC(mGroupCount * sizeof(cMatrix **)));

    for (unsigned int set = 0; set < mGroupCount; ++set)
    {
        // Seeds and nuclei of the particles GetFirst/GetAll collect; the end pointers are reset by
        // each walk.
        masSeeds[set] = static_cast<cParticleRandomSeed *>(PARTICLEBUCKET_ALLOC(kPARTICLE_SET_SIZE * sizeof(cParticleRandomSeed)));
        masParticleSet[set] = static_cast<sParticleNucleus *>(PARTICLEBUCKET_ALLOC(kPARTICLE_SET_SIZE * sizeof(sParticleNucleus)));
        for (unsigned int particle = 0; particle < kPARTICLE_SET_SIZE; ++particle)
        {
            masSeeds[set][particle] = blankSeed;
            masParticleSet[set][particle] = blankNucleus;
        }

        mpsSeedEnd[set] = NULL;

        // Slot indices of the active particles, and the matrices they are built with.
        masIterators[set] = static_cast<unsigned char *>(PARTICLEBUCKET_ALLOC(ePARTICLE_LIMIT * sizeof(unsigned char)));
        mpsIteratorEnd[set] = NULL;
        mpsMat[set] = NULL;
        mParentMat[set] = blankMatrix;
        mBatchMats[set] = static_cast<cMatrix *>(PARTICLEBUCKET_ALLOC(ePARTICLE_LIMIT * sizeof(cMatrix)));
        mpsCurrSeed[set] = NULL;
        mpsCurrIterator[set] = NULL;

        mapsMatrices[set] = static_cast<cMatrix **>(PARTICLEBUCKET_ALLOC(ePARTICLE_LIMIT * sizeof(cMatrix *)));
        mppsCurrMtx[set] = NULL;
        for (unsigned int particle = 0; particle < ePARTICLE_LIMIT; ++particle)
        {
            masIterators[set][particle] = 0;
            mBatchMats[set][particle] = blankMatrix;
            mapsMatrices[set][particle] = NULL;
        }
    }
}

// 0x831EC060
void cParticleBucket::AppDeInit()
{
    for (unsigned int set = 0; set < mGroupCount; ++set)
    {
        PARTICLEBUCKET_FREE(masIterators[set]);
        PARTICLEBUCKET_FREE(mBatchMats[set]);
        PARTICLEBUCKET_FREE(mapsMatrices[set]);
        PARTICLEBUCKET_FREE(masParticleSet[set]);
        PARTICLEBUCKET_FREE(masSeeds[set]);
        masIterators[set] = NULL;
        mBatchMats[set] = NULL;
        mapsMatrices[set] = NULL;
    }

    PARTICLEBUCKET_FREE(masSeeds);
    PARTICLEBUCKET_FREE(masParticleSet);
    PARTICLEBUCKET_FREE(mpsSeedEnd);
    PARTICLEBUCKET_FREE(masIterators);
    PARTICLEBUCKET_FREE(mpsIteratorEnd);
    PARTICLEBUCKET_FREE(mpsMat);
    PARTICLEBUCKET_FREE(mParentMat);
    PARTICLEBUCKET_FREE(mBatchMats);
    PARTICLEBUCKET_FREE(mpsCurrSeed);
    PARTICLEBUCKET_FREE(mpsCurrIterator);
    PARTICLEBUCKET_FREE(mapsMatrices);
    PARTICLEBUCKET_FREE(mppsCurrMtx);
}

/**
  \brief Builds every active particle of the bucket at once (cParticleEmitter::BuildParticles2) and
         fills the world's matrix list (GetRenderMatrices) with one matrix per surviving particle.
  \param apParticles  Receives the built particles.
  \param aTime        Time to build them for.
  \param aWorldIndex  Scratch set to use.
  \return             Number of particles collected (dead ones included; their bits are cleared).
*/
// 0x831ED268
unsigned int cParticleBucket::GetAll(sParticle *apParticles, const cTime &aTime, const unsigned int aWorldIndex)
{
    if (IsEmpty())
    {
        return 0;
    }

    // The matrix every particle shares, or NULL for per-particle matrices.
    const unsigned int descriptorFlags = mpEmitter->GetpDescriptor()->mFlags;
    if (descriptorFlags & cParticleDescriptor::eDO_DYNAMICPLACE)
    {
        mpsMat[aWorldIndex] = mBatchMats[aWorldIndex];
    }
    else if (mpEmitter->GetSubEmitterFlag())
    {
        mpEmitter->ParentMatrixCurrentBuild(mParentMat[aWorldIndex], aTime);
        mpsMat[aWorldIndex] = &mParentMat[aWorldIndex];
    }
    else if (descriptorFlags & cParticleDescriptor::eDO_IGNOREROT)
    {
        mpsMat[aWorldIndex] = mBatchMats[aWorldIndex];
        mpsMat[aWorldIndex]->BuildIdentity();
        mpsMat[aWorldIndex]->SetAxisW(mpEmitter->GetpBindings()->GetpLocator()->GetMat().GetAxisW());
    }
    else
    {
        mpsMat[aWorldIndex] = &mpEmitter->GetpBindings()->GetpLocator()->GetMat();
    }

    // Collect the active particles' nuclei, seeds and slots.
    mIteratorSeed = mRandomSeed;
    unsigned int slot = 0;
    mpsIteratorEnd[aWorldIndex] = masIterators[aWorldIndex];
    mpsSeedEnd[aWorldIndex] = masSeeds[aWorldIndex];
    unsigned int bits = mActiveBits;
    sParticleNucleus *pNucleus = mpParticles;
    sParticleNucleus *pSetNucleus = masParticleSet[aWorldIndex];
    for (; bits != 0; bits >>= 1, ++slot, ++pNucleus)
    {
        mIteratorSeed.Update();
        if (bits & 1)
        {
            *pSetNucleus++ = *pNucleus;
            *mpsSeedEnd[aWorldIndex] = pNucleus->BuildSeed(mIteratorSeed);
            ++mpsSeedEnd[aWorldIndex];
            *mpsIteratorEnd[aWorldIndex]++ = slot;
        }
    }

    unsigned int particleCount = mpsIteratorEnd[aWorldIndex] - masIterators[aWorldIndex];
    if (particleCount == 0)
    {
        return 0;
    }

    sBuildParticlesParameterBlock block;
    if (mpsMat[aWorldIndex] != NULL)
    {
        block.pMatrixBase = mpsMat[aWorldIndex];
        block.matrixMask = 0;
    }
    else
    {
        block.pMatrixBase = mpMatrices;
        block.matrixMask = 0xFFFFFFFF;
    }
    block.ppDestMatrices = mapsMatrices[aWorldIndex];
    block.pDestParticles = apParticles;
    block.pSeeds = masSeeds[aWorldIndex];
    block.pParticleNuclei = masParticleSet[aWorldIndex];
    block.pParticlesActive = masIterators[aWorldIndex];
    block.pParticleCount = &particleCount;
    block.apDes = mpEmitter->GetpDescriptor();
    block.timeNow = aTime;
    cParticleEmitter::SetTimeNow(aTime);
    unsigned int aliveBits = mpEmitter->BuildParticles2(&block);
    mActiveBits &= aliveBits;

    // One matrix per surviving particle: its own, one built from its position, or the shared one.
    mppsCurrMtx[aWorldIndex] = mapsMatrices[aWorldIndex];
    unsigned int index = 0;
    for (; aliveBits != 0; aliveBits >>= 1, ++index)
    {
        if (aliveBits & 1)
        {
            if (mpMatrices != NULL)
            {
                *mppsCurrMtx[aWorldIndex] = &mpMatrices[index];
            }
            else if (mpVectors != NULL)
            {
                cMatrix &batchMatrix = mBatchMats[aWorldIndex][index];
                batchMatrix.BuildIdentity();
                batchMatrix.SetTrans(mpVectors[index]);
                *mppsCurrMtx[aWorldIndex] = &batchMatrix;
            }
            else
            {
                *mppsCurrMtx[aWorldIndex] = mpsMat[aWorldIndex];
            }
            ++mppsCurrMtx[aWorldIndex];
        }
    }
    return particleCount;
}

/**
  \brief Starts a walk over the bucket's active particles and builds the first one (see GetNext).
  \param apParticle   Receives the particle.
  \param aTime        Time to build it for.
  \param aWorldIndex  Scratch set to use.
  \return             false when no particle is left.
*/
// 0x831ED6D8
bool cParticleBucket::GetFirst(sParticle *apParticle, const cTime &aTime, const unsigned int aWorldIndex)
{
    if (IsEmpty())
    {
        return false;
    }

    // The matrix every particle shares, or NULL for per-particle matrices.
    const unsigned int descriptorFlags = mpEmitter->GetpDescriptor()->mFlags;
    if (descriptorFlags & cParticleDescriptor::eDO_DYNAMICPLACE)
    {
        mpsMat[aWorldIndex] = mBatchMats[aWorldIndex];
    }
    else if (mpEmitter->GetSubEmitterFlag())
    {
        mpEmitter->ParentMatrixCurrentBuild(mParentMat[aWorldIndex], aTime);
        mpsMat[aWorldIndex] = &mParentMat[aWorldIndex];
    }
    else if (descriptorFlags & cParticleDescriptor::eDO_IGNOREROT)
    {
        mpsMat[aWorldIndex] = mBatchMats[aWorldIndex];
        mpsMat[aWorldIndex]->BuildIdentity();
        mpsMat[aWorldIndex]->SetAxisW(mpEmitter->GetpBindings()->GetpLocator()->GetMat().GetAxisW());
    }
    else
    {
        mpsMat[aWorldIndex] = &mpEmitter->GetpBindings()->GetpLocator()->GetMat();
    }

    // Collect the active slots and their seeds; GetNext adds each particle's birth time.
    unsigned int slot = 0;
    mIteratorSeed = mRandomSeed;
    mppsCurrMtx[aWorldIndex] = mapsMatrices[aWorldIndex];
    mpsIteratorEnd[aWorldIndex] = masIterators[aWorldIndex];
    mpsSeedEnd[aWorldIndex] = masSeeds[aWorldIndex];
    for (unsigned int bits = mActiveBits; bits != 0; bits >>= 1, ++slot)
    {
        mIteratorSeed.Update();
        if (bits & 1)
        {
            *mpsSeedEnd[aWorldIndex] = mIteratorSeed;
            ++mpsSeedEnd[aWorldIndex];
            *mpsIteratorEnd[aWorldIndex]++ = slot;
        }
    }

    cParticleEmitter::SetTimeNow(aTime);
    mpsCurrSeed[aWorldIndex] = masSeeds[aWorldIndex];
    mpsCurrIterator[aWorldIndex] = masIterators[aWorldIndex];
    return GetNext(apParticle, aWorldIndex);
}

/**
  \brief Builds the next particle of the walk GetFirst started and appends its matrix to the world's
         matrix list; particles that died meanwhile are dropped from the bucket.
  \param apParticle   Receives the particle.
  \param aWorldIndex  Scratch set of the walk.
  \return             false when no particle is left.
*/
// 0x831EC2E8
bool cParticleBucket::GetNext(sParticle *apParticle, const unsigned int aWorldIndex)
{
    unsigned int slot;
    for (;;)
    {
        if (mpsCurrIterator[aWorldIndex] >= mpsIteratorEnd[aWorldIndex])
        {
            return false;
        }
        slot = *mpsCurrIterator[aWorldIndex]++;
        cParticleRandomSeed *pSeed = mpsCurrSeed[aWorldIndex]++;
        sParticleNucleus &nucleus = mpParticles[slot];
        cParticleRandomSeed particleSeed = nucleus.BuildSeed(*pSeed);
        cParticleRandomSeedHW seed;
        seed.Init(particleSeed);
        cMatrix *pMatrix = mpsMat[aWorldIndex] != NULL ? mpsMat[aWorldIndex] : &mpMatrices[slot];
        if (mpEmitter->ParticleBuild(apParticle, pMatrix, seed, nucleus, mpEmitter->GetpDescriptor()))
        {
            break;
        }
        ++retiredCount;
        mActiveBits &= ~(1 << slot);
    }
    ++stillActiveCount;

    // With emitter weighting, a dynamically placed particle follows the locator's velocity at full
    // strength up to mEmitterStartWeight of its life, fading out to none at mEmitterEndWeight.
    if (mpMatrices != NULL)
    {
        cParticleDescriptor *pDescriptor = mpEmitter->GetpDescriptor();
        cParticleBehaviour *pBehaviour = pDescriptor->mpBehaviour;
        if ((pBehaviour->mFlags & kBehaviourEmitterWeighting) && (pDescriptor->mFlags & cParticleDescriptor::eDO_DYNAMICPLACE))
        {
            const float lifeScale = apParticle->mLifeScale;
            cMatrix &matrix = mpMatrices[slot];
            cVector trans = matrix.GetAxisW();
            if (lifeScale < pBehaviour->mEmitterStartWeight)
            {
                trans += apParticle->mLocatorVel * apParticle->mDeltaTime;
            }
            else if (lifeScale < pDescriptor->mpBehaviour->mEmitterEndWeight)
            {
                const float weight = 1.0f - (lifeScale - pBehaviour->mEmitterStartWeight) / (pBehaviour->mEmitterEndWeight - pBehaviour->mEmitterStartWeight);
                trans += apParticle->mLocatorVel * apParticle->mDeltaTime * weight;
            }
            matrix.SetAxisW(trans);
        }
        *mppsCurrMtx[aWorldIndex] = &mpMatrices[slot];
        ++mppsCurrMtx[aWorldIndex];
        return true;
    }

    if (mpVectors != NULL)
    {
        cParticleDescriptor *pDescriptor = mpEmitter->GetpDescriptor();
        cParticleBehaviour *pBehaviour = pDescriptor->mpBehaviour;
        if ((pBehaviour->mFlags & kBehaviourEmitterWeighting) && (pDescriptor->mFlags & cParticleDescriptor::eDO_DYNAMICPLACE))
        {
            const float lifeScale = apParticle->mLifeScale;
            if (lifeScale < pBehaviour->mEmitterStartWeight)
            {
                mpVectors[slot] += apParticle->mLocatorVel * apParticle->mDeltaTime;
            }
            else if (lifeScale < pBehaviour->mEmitterEndWeight)
            {
                const float weight = 1.0f - (apParticle->mLifeScale - pBehaviour->mEmitterStartWeight) / (pBehaviour->mEmitterEndWeight - pBehaviour->mEmitterStartWeight);
                mpVectors[slot] += apParticle->mLocatorVel * apParticle->mDeltaTime * weight;
            }
        }
        cMatrix &batchMatrix = mBatchMats[aWorldIndex][slot];
        batchMatrix.BuildIdentity();
        batchMatrix.SetTrans(mpVectors[slot]);
        *mppsCurrMtx[aWorldIndex]++ = &batchMatrix;
        return true;
    }

    *mppsCurrMtx[aWorldIndex] = mpsMat[aWorldIndex];
    ++mppsCurrMtx[aWorldIndex];
    return true;
}

/**
  \brief The random seed a particle was built with: the bucket's seed stepped once per slot up to
         and including aIndex, offset by the particle's birth time.
  \param aIndex  The particle's slot.
  \param aSeed   Receives the seed.
*/
// 0x831EC750
void cParticleBucket::GetRandomSeed(const unsigned int aIndex, cParticleRandomSeed &aSeed)
{
    aSeed = mRandomSeed;
    for (unsigned int slot = 0; slot <= aIndex; ++slot)
    {
        aSeed.Update();
    }
    aSeed = mpParticles[aIndex].BuildSeed(aSeed);
}

// 0x831EC798
sParticleNucleus *cParticleBucket::GetpNucleus(const unsigned int aIndex)
{
    return &mpParticles[aIndex];
}

/**
  \brief A particle's matrix: its own, one built from its position, or the locator's; emitters that
         ignore rotation keep only the translation.
  \param aIndex   The particle's slot.
  \param aMatrix  Receives the matrix.
*/
// 0x831EC7A8
void cParticleBucket::GetpMatrix(const unsigned int aIndex, cMatrix *aMatrix)
{
    if (mpMatrices != NULL)
    {
        *aMatrix = mpMatrices[aIndex];
    }
    else if (mpVectors != NULL)
    {
        aMatrix->BuildIdentity();
        aMatrix->SetTrans(mpVectors[aIndex]);
    }
    else
    {
        *aMatrix = mpEmitter->GetpBindings()->GetpLocator()->GetMat();
    }

    if (mpEmitter->GetpDescriptor()->mFlags & cParticleDescriptor::eDO_IGNOREROT)
    {
        const cVector trans = aMatrix->GetAxisW();
        aMatrix->BuildIdentity();
        aMatrix->SetTrans(trans);
    }
}

// 0x831EC9C0: the set bits of the low 16 bits of mActiveBits, a nibble at a time.
unsigned int cParticleBucket::GetParticleCount() const
{
    unsigned int bits = mActiveBits;
    unsigned int count = 0;
    for (int nibble = 0; nibble < 4; nibble++)
    {
        count += sNibbleBitCount[bits & 0xF];
        bits >>= 4;
    }
    return count;
}

/**
  \brief Clears the active bit of every particle that has outlived the behaviour's maximum life.
  \param aTime  Current time.
*/
// 0x831ECA18
void cParticleBucket::RemoveDead(const cTime &aTime)
{
    const cParticleBehaviour *pBehaviour = mpEmitter->GetpDescriptor()->mpBehaviour;
    const float maxLife = pBehaviour->mLifeVariance + pBehaviour->mLifeBase;
    unsigned int bit = 1;
    sParticleNucleus *pNucleus = mpParticles;
    for (unsigned int remaining = ePARTICLE_LIMIT; remaining != 0; --remaining, ++pNucleus, bit <<= 1)
    {
        if ((mActiveBits & bit) && aTime.GetTimeDiffSeconds(pNucleus->GetTime()) >= maxLife)
        {
            mActiveBits &= ~bit;
        }
    }
}
