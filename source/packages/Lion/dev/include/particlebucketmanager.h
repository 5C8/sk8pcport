// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleBucketManager: allocator of the Lion particle buckets.

#ifndef PARTICLEBUCKETMANAGER_H
#define PARTICLEBUCKETMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cMatrix;
class cParticleBucket;
class cTime;
class cVector;
struct sParticleNucleus;

/// Singleton that hands out the particle buckets of each render group: static buckets, dynamic
/// buckets with their matrix or vector chunks (eDYN_*), free and used lists and active bits.
class cParticleBucketManager
{
public:
    enum
    {
        eDYN_NONE = 0,
        eDYN_VECTOR = 1,
        eDYN_MATRIX = 2,
    };

private:
    static cParticleBucketManager Singleton;
    unsigned int mGroupCount;
    unsigned int *mStaticBucketCount;
    unsigned int *mDynBucketCount;
    unsigned int *mMatrixBucketCount;
    unsigned int *mVectorBucketCount;
    unsigned int *mVectorChunkCount;
    cParticleBucket **mpStaticBuckets;
    cParticleBucket **mpStaticFree;
    cParticleBucket **mpStaticUsed;
    sParticleNucleus **mpStaticParticles;
    cParticleBucket **mpDynBuckets;
    cParticleBucket **mpDynFree;
    cParticleBucket **mpDynUsed;
    sParticleNucleus **mpDynParticles;
    cMatrix **mpDynMatrices;
    unsigned int **mpDynBucketActiveBits;
    EA::Allocator::ITaggedAllocator *mpAllocator;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *, const unsigned int, const unsigned int *const, const unsigned int *const);

    void AppDeInit();

    void GameInit();

    void GameDeInit();

    void Update();

    void Flush();

    cParticleBucket *Alloc(const unsigned int, const unsigned int, const cTime &, const unsigned int);

    cMatrix *MatrixBucketAlloc(const unsigned int);

    void MatrixBucketFree(cMatrix *, const unsigned int);

    cVector *VectorBucketAlloc(const unsigned int);

    void VectorBucketFree(cVector *, const unsigned int);

    void Free(cParticleBucket *, const unsigned int);

    unsigned int GetStaticParticleCount(const unsigned int) const;

    unsigned int GetDynamicParticleCount(const unsigned int) const;

    unsigned int GetTotalStaticBucketCount(const unsigned int) const;

    unsigned int GetTotalDynamicBucketCount(const unsigned int) const;

    unsigned int GetStaticBucketCount(const unsigned int) const;

    unsigned int GetDynamicBucketCount(const unsigned int) const;

    unsigned int GetStaticUsedCount(const unsigned int) const;

    unsigned int GetDynamicUsedCount(const unsigned int) const;

    unsigned int GetVecBucketCount(const unsigned int) const;

    unsigned int GetTotalVecBucketCount(const unsigned int) const;

    unsigned int GetVecBucketUsedCount(const unsigned int);

    unsigned int GetVecBucketUsedBitCount(const unsigned int);

    unsigned int GetVecParticleCount(const unsigned int);

    unsigned int GetMatBucketCount(const unsigned int) const;

    unsigned int GetTotalMatBucketCount(const unsigned int) const;

    unsigned int GetMatBucketUsedCount(const unsigned int);

    unsigned int GetMatParticleCount(const unsigned int);

    unsigned int GetVectorBucketActiveBit(const unsigned int, const unsigned int);

    void SetVectorBucketActiveBit(const unsigned int, const unsigned int, const unsigned int);

    unsigned int GetMatrixBucketActiveBit(const unsigned int, const unsigned int);

    void SetMatrixBucketActiveBit(const unsigned int, const unsigned int, const unsigned int);

    // 0x82A3CA68
    static cParticleBucketManager *GetMe()
    {
        return &cParticleBucketManager::Singleton;
    }

private:
    cParticleBucket *StaticBucketAlloc(const unsigned int, const unsigned int, const cTime &);

    void StaticBucketFree(cParticleBucket *, const unsigned int);

    cParticleBucket *DynBucketAlloc(const unsigned int, const unsigned int, const cTime &, const unsigned int);

    void DynBucketFree(cParticleBucket *, const unsigned int);
};

// Inline members (map: inline; the Lion library shipped without debug information, so these were
// rebuilt from the copies the compiler emitted).

// 0x831D37E8: the static buckets AppInit gave render group aGroup.
inline unsigned int cParticleBucketManager::GetTotalStaticBucketCount(const unsigned int aGroup) const
{
    return mStaticBucketCount[aGroup];
}

// 0x831D37F8
inline unsigned int cParticleBucketManager::GetTotalDynamicBucketCount(const unsigned int aGroup) const
{
    return mDynBucketCount[aGroup];
}

// 0x831D3808
inline unsigned int cParticleBucketManager::GetTotalVecBucketCount(const unsigned int aGroup) const
{
    return mVectorBucketCount[aGroup];
}

// 0x831D3818
inline unsigned int cParticleBucketManager::GetTotalMatBucketCount(const unsigned int aGroup) const
{
    return mMatrixBucketCount[aGroup];
}

#endif // PARTICLEBUCKETMANAGER_H
