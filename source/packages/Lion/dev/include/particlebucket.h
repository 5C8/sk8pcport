// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleBucket and sParticleNucleus: an emitter's particles in groups of eight.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include <xtl.h>  // NULL
#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "ext-include/maths/c/matrix_c.inl"  // cMatrix
#include "ext-include/maths/vector.h"  // cVector
#include "particlerandomseed.h"  // cParticleRandomSeed
class cMatrix;
class cParticleEmitter;
struct sParticle;
struct sParticleNucleus;  // defined below cParticleBucket
#ifndef PARTICLEBUCKET_H
#define PARTICLEBUCKET_H

#if defined _MSC_VER
    #pragma once
#endif

/// Up to ePARTICLE_LIMIT (8) particles of an emitter: nuclei, matrices and a bit per active particle.
class cParticleBucket
{
public:
    enum
    {
        ePARTICLE_LIMIT = 8,
        ePARTICLE_FULL = 255,
    };

    unsigned int mActiveBits;
    unsigned int mActiveRibbonBits;
    cTime mLatestBirthTime;
    cParticleRandomSeed mIteratorSeed;
    cParticleRandomSeed mRandomSeed;
    cParticleEmitter *mpEmitter;
    sParticleNucleus *mpParticles;
    cMatrix *mpMatrices;
    cVector *mpVectors;
    cParticleBucket *mpManagerNext;
    cParticleBucket *mpEmitterNext;
    bool mBlocked : 1;
    static sParticleNucleus **masParticleSet;
    static cParticleRandomSeed **masSeeds;
    static cParticleRandomSeed **mpsSeedEnd;
    static cMatrix **mBatchMats;
    static unsigned char **masIterators;
    static unsigned char **mpsIteratorEnd;
    static cMatrix **mpsMat;
    static cMatrix ***mapsMatrices;
    static cMatrix ***mppsCurrMtx;
    static cParticleRandomSeed **mpsCurrSeed;
    static unsigned char **mpsCurrIterator;
    static cMatrix *mParentMat;
    static unsigned int mGroupCount;
    static EA::Allocator::ITaggedAllocator *mpAllocator;

    void Init();

    void DeInit();

    // 0x831EE190 (emitted in ParticleEmitter.obj)
    void SetpEmitter(cParticleEmitter *apEmitter)
    {
        mpEmitter = apEmitter;
    }

    cParticleEmitter *GetpEmitter() const;

    void SetpParticles(sParticleNucleus *);

    sParticleNucleus *GetpParticles();

    void SetpMatrices(cMatrix *);

    cMatrix *GetpMatrices();

    // 0x831EE198 (emitted in ParticleEmitter.obj)
    cParticleBucket *GetpEmitterNext()
    {
        return mpEmitterNext;
    }

    cParticleBucket *GetpManagerNext();

    // Inline as its getter: no out-of-line copy in the final map; ParticleEmitter.cpp's one call
    // has it inlined.
    void SetpEmitterNext(cParticleBucket *apNext)
    {
        mpEmitterNext = apNext;
    }

    void SetpManagerNext(cParticleBucket *);

    bool IsEmpty() const;

    bool IsFull() const;

    bool IsRibbonEmpty() const;

    bool IsRibbonFull() const;

    void RemoveDead(const cTime &);

    unsigned int ParticleInsert(cMatrix *, const cTime &, cParticleRandomSeed &, const unsigned int &);

    void ReleaseParticle(const unsigned int, const cTime &);

    void GetRandomSeed(const unsigned int, cParticleRandomSeed &);

    sParticleNucleus *GetpNucleus(const unsigned int);

    void GetpMatrix(const unsigned int, cMatrix *);

    bool GetFirst(sParticle *, const cTime &, const unsigned int);

    bool GetNext(sParticle *, const unsigned int);

    unsigned int GetAll(sParticle *, const cTime &, const unsigned int);

    unsigned int GetActiveBits() const;

    void SetActiveBits(const unsigned int);

    unsigned int GetActiveRibbonBits() const;

    // 0x831EE1A0 (emitted in ParticleEmitter.obj)
    void SetActiveRibbonBits(const unsigned int aBits)
    {
        mActiveRibbonBits = aBits;
    }

    cTime &GetLatestBirthTime();

    unsigned int GetParticleCount() const;

    static void AppInit(EA::Allocator::ITaggedAllocator *, const unsigned int);

    static void AppDeInit();

    // 0x831F3910
    static cMatrix **GetRenderMatrices(const unsigned int aIndex)
    {
        return mapsMatrices[aIndex];
    }

    cParticleBucket();

    ~cParticleBucket();
};

/// Simulation state of one particle: position, rotation, size, with their velocities and accelerations.
struct sParticleNucleus
{
    cVector mPos;
    cVector mVel;
    cVector mAcc;
    cVector mRot;
    cVector mRotVel;
    cVector mRotAcc;
    cVector mOffsetRot;
    cVector mOffsetRotVel;
    cVector mOffsetRotAcc;
    cVector mSize;
    cVector mSizeVel;
    cVector mSizeAcc;
    cVector mWarpFactor;
    cVector mLocatorVel;
    cVector mTrajectoryOffset;
    cTime mTime;
    cTime mLastSimTime;
    float mTimeAdder;
    float mFrame;
    float mFrameNext;
    float mFrameTime;
    float mLife;
    float mBumpScale;
    unsigned int mMeshHandle;
    unsigned int mEmissionNumber;
    unsigned char mUVOptions;

    void Init();

    cParticleRandomSeed BuildSeed(const cParticleRandomSeed &) const;

    cTime &GetTime();

    void SetTime(const cTime &);

    sParticleNucleus();

    ~sParticleNucleus();
};

// Inline members (map: inline; rebuilt from the copies the compiler emitted).

// 0x831D0E70
inline cParticleEmitter *cParticleBucket::GetpEmitter() const
{
    return mpEmitter;
}

// 0x831D0E78
inline void cParticleBucket::SetpParticles(sParticleNucleus *apParticles)
{
    mpParticles = apParticles;
}

// 0x831D0E80
inline void cParticleBucket::SetpMatrices(cMatrix *apMatrices)
{
    mpMatrices = apMatrices;
}

// 0x831D0E88
inline cParticleBucket *cParticleBucket::GetpManagerNext()
{
    return mpManagerNext;
}

// 0x831D0E90
inline void cParticleBucket::SetpManagerNext(cParticleBucket *apNext)
{
    mpManagerNext = apNext;
}

// 0x831EB558
inline bool cParticleBucket::IsEmpty() const
{
    return 0 == mActiveBits;
}

// 0x831EB570
inline bool cParticleBucket::IsFull() const
{
    return mActiveBits == ePARTICLE_FULL;
}

// 0x831EB588
inline bool cParticleBucket::IsRibbonFull() const
{
    return mActiveRibbonBits == ePARTICLE_FULL;
}

// 0x831D0E98
inline unsigned int cParticleBucket::GetActiveBits() const
{
    return mActiveBits;
}

// 0x831D0EA0
inline void cParticleBucket::SetActiveBits(const unsigned int aBits)
{
    mActiveBits = aBits;
}

// 0x831D0EA8
inline cTime &cParticleBucket::GetLatestBirthTime()
{
    return mLatestBirthTime;
}

// 0x831EB5A0
inline void sParticleNucleus::Init()
{
    mTime.BuildZero();
    mMeshHandle = 0;
    mUVOptions = 0;
}

// 0x831EB5B8: the particle's own seed, aSeed offset by its birth time.
inline cParticleRandomSeed sParticleNucleus::BuildSeed(const cParticleRandomSeed &aSeed) const
{
    // cTime keeps its ticks private; its operator void * hands them out.
    cParticleRandomSeed seed;
    seed.Set(reinterpret_cast<unsigned int>(static_cast<void *>(mTime)) + aSeed.Get());
    return seed;
}

// 0x831EB5D0
inline cTime &sParticleNucleus::GetTime()
{
    return mTime;
}

// 0x831EB5D8: the birth time, which is also the time of the last simulation step.
inline void sParticleNucleus::SetTime(const cTime &aTime)
{
    mTime = aTime;
    mLastSimTime = aTime;
}

// 0x831EBE10
inline sParticleNucleus::sParticleNucleus()
{
}

// 0x831EBE18
inline sParticleNucleus::~sParticleNucleus()
{
}

#endif // PARTICLEBUCKET_H
