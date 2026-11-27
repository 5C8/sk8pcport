// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleEmitter: a live Lion particle emitter.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "ext-include/maths/c/matrix_c.inl"  // cMatrix
#include "ext-include/maths/vector.h"  // cVector
#include "lionbindings.h"  // cLionBindings
#include "lionfx.h"  // iLionPosEvaluator
#include "particlebucket.h"  // cParticleBucket, sParticleNucleus
#include "particlerandomseed.h"  // cParticleRandomSeed
class cParticleDescriptor;
class cParticleRandomSeedHW;
struct sParticle;

#ifndef PARTICLEEMITTER_H
#define PARTICLEEMITTER_H

#if defined _MSC_VER
    #pragma once
#endif

/// Lion particle system types.
struct sParticleBuildTemp
{
    int lAlpha;
    unsigned int dummy[1];
    float lLife;
    float lLifeScale;
    float lDragT;
    float lDragT2;
    float lTimeScale;
    float lTimeScale2;
};

/// What cParticleBucket hands cParticleEmitter::BuildParticles(2): where to write the built particles and
/// matrices, the emitter's nuclei, descriptor, random seeds and the build time. Its home header is
/// UNPROVEN (Lion has no PDB file info; the type left the former global PDB type header for the header that takes it).
struct sBuildParticlesParameterBlock
{
    sParticle *pDestParticles;
    cMatrix **ppDestMatrices;
    sParticleNucleus *pParticleNuclei;
    cMatrix *pMatrixBase;
    unsigned int matrixMask;
    unsigned char *pParticlesActive;
    unsigned int *pParticleCount;
    cParticleDescriptor *apDes;
    sParticleBuildTemp *aParticleData;
    cTime timeNow;
    float **ppRandNos;
    void *pTempArray;
    cParticleRandomSeed *pSeeds;

    // 0x831EB5F0 (emitted in ParticleBucket.obj)
    sBuildParticlesParameterBlock()
    {
    }

    // 0x831EC2E0 (emitted in ParticleBucket.obj)
    ~sBuildParticlesParameterBlock()
    {
    }
};

/// A live emitter: parent matrix and velocity, its buckets of particles; built and rendered each frame.
class cParticleEmitter
{
public:
    enum
    {
        eFLAG_ACTIVE_SHIFT = 0,
        eFLAG_CLONE_SHIFT = 1,
        eFLAG_GENERATING_SHIFT = 2,
        eFLAG_SUBEMITTER_SHIFT = 3,
        eFLAG_VISIBLE_SHIFT = 4,
        eFLAG_USED_SHIFT = 5,
    };

    cMatrix mParentBaseMatrix;
    cVector mParentVel;
    cVector mForce;
    sParticleNucleus mParentEmitterNucleus;
    cParticleRandomSeed mParentRandomSeed;
    unsigned int mParentIndex;
    cParticleEmitter *mpParentEmitter;
    cTime mParentTime;
    cTime mLastTime;
    cTime mUpdateLastTime;
    int mNextEmissionTime;
    cParticleRandomSeed mEmitterSeed;
    unsigned int mFlags;
    unsigned int mEmissionCount;
    cParticleDescriptor *mpDescriptor;
    cLionBindings *mpBindings;
    cParticleBucket *mpBucket;
    static cTime msNow;
    unsigned int mPhysicsHandle;
    unsigned int mPad[3];

    void Init();

    void DeInit();

    void Flush();

    void Blend();

    unsigned int Update(const cTime &);

    void SubEmitterInit(cParticleBucket *, const unsigned int);

    // 0x831F3B78 (map: inline, emitted in ParticleRender.obj)
    cParticleBucket *GetpBucket()
    {
        return mpBucket;
    }

    void SetpBucket(cParticleBucket *);

    void ParentMatrixCurrentBuild(cMatrix &, const cTime &);

    void GetMatrix(cMatrix *);

    cMatrix *GetpParentBaseMatrix();

    unsigned int GetParticleCount() const;

    unsigned int GetActiveFlag() const;

    void SetActiveFlag(const unsigned int);

    // 0x831D2750
    unsigned int GetUsedFlag() const
    {
        return (mFlags & (1 << eFLAG_USED_SHIFT)) != 0;
    }

    void SetUsedFlag(const unsigned int);

    // 0x831EE138 (emitted in ParticleEmitter.obj)
    unsigned int GetCloneFlag() const
    {
        return (mFlags & (1 << eFLAG_CLONE_SHIFT)) != 0;
    }

    void SetCloneFlag(const unsigned int);

    // 0x831EE148 (emitted in ParticleEmitter.obj)
    unsigned int GetGeneratingFlag() const
    {
        return (mFlags & (1 << eFLAG_GENERATING_SHIFT)) != 0;
    }

    // 0x831EE158 (emitted in ParticleEmitter.obj)
    void SetGeneratingFlag(const unsigned int aFlag)
    {
        mFlags = (mFlags & ~(1 << eFLAG_GENERATING_SHIFT)) | ((aFlag << eFLAG_GENERATING_SHIFT) & (1 << eFLAG_GENERATING_SHIFT));
    }

    unsigned int GetSubEmitterFlag() const;

    // 0x831EE168 (emitted in ParticleEmitter.obj)
    void SetSubEmitterFlag(const unsigned int aFlag)
    {
        mFlags = (mFlags & ~(1 << eFLAG_SUBEMITTER_SHIFT)) | ((aFlag << eFLAG_SUBEMITTER_SHIFT) & (1 << eFLAG_SUBEMITTER_SHIFT));
    }

    // 0x831EE178
    unsigned int GetVisibleFlag() const
    {
        return (mFlags & (1 << eFLAG_VISIBLE_SHIFT)) != 0;
    }

    void SetVisibleFlag(const unsigned int);

    void SetpDescriptor(cParticleDescriptor *);

    // 0x831EE188 (emitted in ParticleEmitter.obj)
    void SetInitialEmissionTime(unsigned int aTime)
    {
        mNextEmissionTime = aTime;
    }

    void SpawnSubEmitter(cParticleBucket *, const unsigned int, cParticleRandomSeed &, cMatrix &);

    cLionBindings *GetpBindings();

    void SetpBindings(cLionBindings *);

    cParticleDescriptor *GetpDescriptor();

    unsigned int ParticleBuild(sParticle *, cMatrix *, cParticleRandomSeedHW &, sParticleNucleus &, const cParticleDescriptor *);

    unsigned int BuildParticles(sBuildParticlesParameterBlock *);

    unsigned int BuildParticles2(sBuildParticlesParameterBlock *);

    static void SetTimeNow(const cTime &);

    bool IsGenerating(cParticleRandomSeed &, const cTime &, const cTime &);

    void Generate(const cTime &);

    void Emit(cParticleRandomSeed &, const cTime &);

    void SplineEval(const cMatrix &, cVector &, const float);

    cParticleEmitter();

    ~cParticleEmitter();
};

// Inline members (map: inline; rebuilt from the copies the compiler emitted).

// 0x831D2728: the parent's matrix is the emitter's first member.
inline cMatrix *cParticleEmitter::GetpParentBaseMatrix()
{
    return &mParentBaseMatrix;
}

// 0x831D2730
inline unsigned int cParticleEmitter::GetActiveFlag() const
{
    return (mFlags >> eFLAG_ACTIVE_SHIFT) & 1;
}

// 0x831D2740
inline void cParticleEmitter::SetActiveFlag(const unsigned int aFlag)
{
    mFlags = (mFlags & ~(1 << eFLAG_ACTIVE_SHIFT)) | ((aFlag & 1) << eFLAG_ACTIVE_SHIFT);
}

// 0x831D2760
inline void cParticleEmitter::SetUsedFlag(const unsigned int aFlag)
{
    mFlags = (mFlags & ~(1 << eFLAG_USED_SHIFT)) | ((aFlag & 1) << eFLAG_USED_SHIFT);
}

// 0x831D2770
inline unsigned int cParticleEmitter::GetSubEmitterFlag() const
{
    return (mFlags & (1 << eFLAG_SUBEMITTER_SHIFT)) != 0;
}

// 0x831D2780
inline void cParticleEmitter::SetVisibleFlag(const unsigned int aFlag)
{
    mFlags = (mFlags & ~(1 << eFLAG_VISIBLE_SHIFT)) | ((aFlag & 1) << eFLAG_VISIBLE_SHIFT);
}

// 0x831D2790
inline void cParticleEmitter::SetpDescriptor(cParticleDescriptor *apDescriptor)
{
    mpDescriptor = apDescriptor;
}

// 0x831D2798
inline cLionBindings *cParticleEmitter::GetpBindings()
{
    return mpBindings;
}

// 0x831D27A0
inline void cParticleEmitter::SetpBindings(cLionBindings *apBindings)
{
    mpBindings = apBindings;
}

// 0x831D0EB0
inline cParticleDescriptor *cParticleEmitter::GetpDescriptor()
{
    return mpDescriptor;
}

// 0x831EB5F8: the time the particles of the next BuildParticles/ParticleBuild calls are built for.
inline void cParticleEmitter::SetTimeNow(const cTime &aTime)
{
    msNow = aTime;
}

#endif // PARTICLEEMITTER_H
