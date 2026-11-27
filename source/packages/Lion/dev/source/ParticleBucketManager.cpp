// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleBucketManager: the per-group pools of particle buckets (static, and dynamic ones with
/// matrix or vector chunks), their free and used lists and the chunk bitmaps.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and constants are reconstructions; the allocations sit on the lines the binary
/// passes).

#include "particlebucketmanager.h"
#include "particlebucket.h"
#include "particleemitter.h"
#include "ext-include/coreallocator/itaggedallocator.h"

/// Allocations of the manager's arrays: the debug name is the file, the flags are the line.
#define BUCKETMANAGER_ALLOC(size) mpAllocator->Alloc((size), __FILE__, __LINE__)
#define BUCKETMANAGER_FREE(pointer) mpAllocator->Free((pointer), 0)

/// The dynamic chunks of a group share one block of mpDynMatrices: a matrix bucket is ePARTICLE_LIMIT
/// matrices (4 bitmap bits, allocated from the bottom), a vector bucket ePARTICLE_LIMIT vectors (1 bit,
/// allocated from the top), so a matrix bucket holds this many vector buckets.
enum { kVECTOR_BUCKETS_PER_MATRIX_BUCKET = sizeof(cMatrix) / sizeof(cVector) };

cParticleBucketManager cParticleBucketManager::Singleton;

/**
  \brief Sets up cParticleBucket's scratch sets and allocates every group's buckets, particles and
         dynamic matrix chunks; all buckets start on the free lists.

         The arrays are allocated through the file/line allocator (their lines are the ones the binary
         passes), the per-group buckets, particles and matrices through named, 16-byte aligned
         allocations.
  \param apAllocator        The allocator.
  \param aGroupCount         Render groups.
  \param aStaticBucketCount  Static buckets per group.
  \param aDynBucketCount     Dynamic buckets per group.
*/
// 0x831D0EB8
void cParticleBucketManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, const unsigned int aGroupCount, const unsigned int *const aStaticBucketCount, const unsigned int *const aDynBucketCount)
{
    cParticleBucket::AppInit(apAllocator, aGroupCount);
    mGroupCount = aGroupCount;
    mpAllocator = apAllocator;
    mStaticBucketCount = static_cast<unsigned int *>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(unsigned int)));
    mDynBucketCount = static_cast<unsigned int *>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(unsigned int)));

    mMatrixBucketCount = static_cast<unsigned int *>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(unsigned int)));
    mVectorBucketCount = static_cast<unsigned int *>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(unsigned int)));
    mVectorChunkCount = static_cast<unsigned int *>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(unsigned int)));

    mpStaticBuckets = static_cast<cParticleBucket **>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(cParticleBucket *)));
    mpStaticParticles = static_cast<sParticleNucleus **>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(sParticleNucleus *)));
    mpStaticFree = static_cast<cParticleBucket **>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(cParticleBucket *)));
    mpStaticUsed = static_cast<cParticleBucket **>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(cParticleBucket *)));

    mpDynBuckets = static_cast<cParticleBucket **>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(cParticleBucket *)));
    mpDynParticles = static_cast<sParticleNucleus **>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(sParticleNucleus *)));
    mpDynMatrices = static_cast<cMatrix **>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(cMatrix *)));
    mpDynFree = static_cast<cParticleBucket **>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(cParticleBucket *)));
    mpDynUsed = static_cast<cParticleBucket **>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(cParticleBucket *)));
    mpDynBucketActiveBits = static_cast<unsigned int **>(BUCKETMANAGER_ALLOC(aGroupCount * sizeof(unsigned int *)));

    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        mStaticBucketCount[group] = aStaticBucketCount[group];
        mDynBucketCount[group] = aDynBucketCount[group];

        mpStaticBuckets[group] = static_cast<cParticleBucket *>(mpAllocator->Alloc(mStaticBucketCount[group] * sizeof(cParticleBucket), "Lion::Buckets::", 0, 16, 0));
        mpStaticParticles[group] = static_cast<sParticleNucleus *>(mpAllocator->Alloc(mStaticBucketCount[group] * cParticleBucket::ePARTICLE_LIMIT * sizeof(sParticleNucleus), "Lion::Particles::", 0, 16, 0));
        mpStaticFree[group] = mpStaticBuckets[group];
        mpStaticUsed[group] = NULL;

        mpDynBuckets[group] = static_cast<cParticleBucket *>(mpAllocator->Alloc(mDynBucketCount[group] * sizeof(cParticleBucket), "Lion::DynBuckets::", 0, 16, 0));
        mpDynParticles[group] = static_cast<sParticleNucleus *>(mpAllocator->Alloc(mDynBucketCount[group] * cParticleBucket::ePARTICLE_LIMIT * sizeof(sParticleNucleus), "Lion::DynParticles::", 0, 16, 0));
        mpDynMatrices[group] = static_cast<cMatrix *>(mpAllocator->Alloc(mDynBucketCount[group] * cParticleBucket::ePARTICLE_LIMIT * sizeof(cMatrix), "Lion::DynMatrices::", 0, 16, 0));
        mpDynFree[group] = mpDynBuckets[group];
        mpDynUsed[group] = NULL;

        // Every bucket owns ePARTICLE_LIMIT nuclei; the buckets start as one free list.
        for (unsigned int bucket = 0; bucket < mStaticBucketCount[group]; ++bucket)
        {
            mpStaticBuckets[group][bucket].Init();
            mpStaticBuckets[group][bucket].SetpParticles(&mpStaticParticles[group][bucket * cParticleBucket::ePARTICLE_LIMIT]);
            mpStaticBuckets[group][bucket].SetpMatrices(NULL);
        }
        for (unsigned int bucket = 0; bucket < mStaticBucketCount[group] - 1; ++bucket)
        {
            mpStaticBuckets[group][bucket].SetpManagerNext(&mpStaticBuckets[group][bucket + 1]);
        }

        for (unsigned int bucket = 0; bucket < mDynBucketCount[group]; ++bucket)
        {
            mpDynBuckets[group][bucket].Init();
            mpDynBuckets[group][bucket].SetpParticles(&mpDynParticles[group][bucket * cParticleBucket::ePARTICLE_LIMIT]);
            mpDynBuckets[group][bucket].SetpMatrices(NULL);
        }
        for (unsigned int bucket = 0; bucket < mDynBucketCount[group] - 1; ++bucket)
        {
            mpDynBuckets[group][bucket].SetpManagerNext(&mpDynBuckets[group][bucket + 1]);
        }

        // One matrix chunk per dynamic bucket, each of which can hold four vector chunks instead; a
        // bit per vector chunk says which are in use.
        mMatrixBucketCount[group] = mDynBucketCount[group];
        mVectorBucketCount[group] = mMatrixBucketCount[group] * kVECTOR_BUCKETS_PER_MATRIX_BUCKET;
        mVectorChunkCount[group] = (mVectorBucketCount[group] + 31) / 32;
        mpDynBucketActiveBits[group] = static_cast<unsigned int *>(BUCKETMANAGER_ALLOC(mVectorChunkCount[group] * sizeof(unsigned int)));
        for (unsigned int chunk = 0; chunk < mVectorChunkCount[group]; ++chunk)
        {
            mpDynBucketActiveBits[group][chunk] = 0;
        }
    }
}

// 0x831D1518
void cParticleBucketManager::AppDeInit()
{
    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        BUCKETMANAGER_FREE(mpStaticBuckets[group]);
        BUCKETMANAGER_FREE(mpStaticParticles[group]);
        BUCKETMANAGER_FREE(mpDynBuckets[group]);
        BUCKETMANAGER_FREE(mpDynParticles[group]);
        BUCKETMANAGER_FREE(mpDynMatrices[group]);
        BUCKETMANAGER_FREE(mpDynBucketActiveBits[group]);
    }

    BUCKETMANAGER_FREE(mStaticBucketCount);
    mStaticBucketCount = NULL;
    BUCKETMANAGER_FREE(mDynBucketCount);
    mDynBucketCount = NULL;
    BUCKETMANAGER_FREE(mpStaticBuckets);
    mpStaticBuckets = NULL;
    BUCKETMANAGER_FREE(mpStaticParticles);
    mpStaticParticles = NULL;
    BUCKETMANAGER_FREE(mpStaticFree);
    mpStaticFree = NULL;
    BUCKETMANAGER_FREE(mpStaticUsed);
    mpStaticUsed = NULL;
    BUCKETMANAGER_FREE(mpDynBuckets);
    mpDynBuckets = NULL;
    BUCKETMANAGER_FREE(mpDynParticles);
    mpDynParticles = NULL;
    BUCKETMANAGER_FREE(mpDynFree);
    mpDynFree = NULL;
    BUCKETMANAGER_FREE(mpDynUsed);
    mpDynUsed = NULL;
    BUCKETMANAGER_FREE(mpDynMatrices);
    mpDynMatrices = NULL;
    BUCKETMANAGER_FREE(mpDynBucketActiveBits);
    mpDynBucketActiveBits = NULL;
    BUCKETMANAGER_FREE(mMatrixBucketCount);
    mMatrixBucketCount = NULL;
    BUCKETMANAGER_FREE(mVectorBucketCount);
    mVectorBucketCount = NULL;
    BUCKETMANAGER_FREE(mVectorChunkCount);
    mVectorChunkCount = NULL;

    cParticleBucket::AppDeInit();
}

// 0x831D1800
void cParticleBucketManager::GameInit()
{
}

// 0x831D1808
void cParticleBucketManager::GameDeInit()
{
}

// 0x831D1810
void cParticleBucketManager::Update()
{
}

// The list walks of the alloc and free functions are inline in the binary (whether the original had a
// macro or an inline helper is UNPROVEN).

/// Unlinks apBucket from the singly linked bucket list at aHead, linked through the member aNext
/// (mpManagerNext for the free/used lists, mpEmitterNext for an emitter's buckets). The walk follows
/// the link that points at each bucket; a bucket linked to itself ends it and is the one unlinked.
#define BUCKET_LIST_UNLINK(aHead, apBucket, aNext)                                       \
    if ((aHead) != NULL)                                                                 \
    {                                                                                    \
        cParticleBucket **ppLink = &(aHead);                                             \
        cParticleBucket *pLinked;                                                        \
        for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)                      \
        {                                                                                \
            if (pLinked == (apBucket) || pLinked->aNext == pLinked)                      \
            {                                                                            \
                break;                                                                   \
            }                                                                            \
            ppLink = &pLinked->aNext;                                                    \
        }                                                                                \
        if (pLinked != NULL)                                                             \
        {                                                                                \
            *ppLink = pLinked->aNext;                                                    \
            pLinked->aNext = NULL;                                                       \
        }                                                                                \
    }

/**
  \brief Detaches a static bucket from its emitter and moves it from the used to the free list.
  \param apBucket  The bucket (NULL is ignored).
  \param aGroup    Its group.
*/
// 0x831D1818
void cParticleBucketManager::StaticBucketFree(cParticleBucket *apBucket, const unsigned int aGroup)
{
    if (apBucket != NULL)
    {
        cParticleEmitter *pEmitter = apBucket->GetpEmitter();
        if (pEmitter != NULL)
        {
            BUCKET_LIST_UNLINK(pEmitter->mpBucket, apBucket, mpEmitterNext)
            apBucket->mpEmitter = NULL;
        }
        BUCKET_LIST_UNLINK(mpStaticUsed[aGroup], apBucket, mpManagerNext)
        apBucket->SetpManagerNext(mpStaticFree[aGroup]);
        mpStaticFree[aGroup] = apBucket;
    }
}

// 0x831D1910: empties every bucket (they stay on their lists).
void cParticleBucketManager::Flush()
{
    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        for (unsigned int bucket = 0; bucket < mStaticBucketCount[group]; ++bucket)
        {
            mpStaticBuckets[group][bucket].SetActiveBits(0);
        }
        for (unsigned int bucket = 0; bucket < mDynBucketCount[group]; ++bucket)
        {
            mpDynBuckets[group][bucket].SetActiveBits(0);
        }
    }
}

// 0x831D19B8
unsigned int cParticleBucketManager::GetStaticParticleCount(const unsigned int aGroup) const
{
    unsigned int particleCount = 0;
    for (cParticleBucket *pBucket = mpStaticUsed[aGroup]; pBucket != NULL; pBucket = pBucket->GetpManagerNext())
    {
        particleCount += pBucket->GetParticleCount();
    }
    return particleCount;
}

// 0x831D1A18
unsigned int cParticleBucketManager::GetDynamicParticleCount(const unsigned int aGroup) const
{
    unsigned int particleCount = 0;
    for (cParticleBucket *pBucket = mpDynUsed[aGroup]; pBucket != NULL; pBucket = pBucket->GetpManagerNext())
    {
        particleCount += pBucket->GetParticleCount();
    }
    return particleCount;
}

// 0x831D1A78: used static buckets that hold particles.
unsigned int cParticleBucketManager::GetStaticUsedCount(const unsigned int aGroup) const
{
    unsigned int bucketCount = 0;
    for (cParticleBucket *pBucket = mpStaticUsed[aGroup]; pBucket != NULL; pBucket = pBucket->GetpManagerNext())
    {
        if (pBucket->GetParticleCount() != 0)
        {
            ++bucketCount;
        }
    }
    return bucketCount;
}

// 0x831D1AE0: used dynamic buckets that hold particles.
unsigned int cParticleBucketManager::GetDynamicUsedCount(const unsigned int aGroup) const
{
    unsigned int bucketCount = 0;
    for (cParticleBucket *pBucket = mpDynUsed[aGroup]; pBucket != NULL; pBucket = pBucket->GetpManagerNext())
    {
        if (pBucket->GetParticleCount() != 0)
        {
            ++bucketCount;
        }
    }
    return bucketCount;
}

// 0x831D1B48: used dynamic buckets with a vector chunk.
unsigned int cParticleBucketManager::GetVecBucketUsedCount(const unsigned int aGroup)
{
    unsigned int bucketCount = 0;
    for (cParticleBucket *pBucket = mpDynUsed[aGroup]; pBucket != NULL; pBucket = pBucket->GetpManagerNext())
    {
        if (pBucket->mpVectors != NULL)
        {
            ++bucketCount;
        }
    }
    return bucketCount;
}

// 0x831D1B80: particles of the used dynamic buckets with a vector chunk and a described emitter.
unsigned int cParticleBucketManager::GetVecParticleCount(const unsigned int aGroup)
{
    unsigned int particleCount = 0;
    for (cParticleBucket *pBucket = mpDynUsed[aGroup]; pBucket != NULL; pBucket = pBucket->GetpManagerNext())
    {
        if (pBucket->GetParticleCount() != 0)
        {
            cParticleEmitter *pEmitter = pBucket->GetpEmitter();
            if (pEmitter != NULL && pEmitter->GetpDescriptor() != NULL && pBucket->mpVectors != NULL)
            {
                particleCount += pBucket->GetParticleCount();
            }
        }
    }
    return particleCount;
}

// 0x831D1C18: used dynamic buckets with particles, a matrix chunk and a described emitter.
unsigned int cParticleBucketManager::GetMatBucketUsedCount(const unsigned int aGroup)
{
    unsigned int bucketCount = 0;
    for (cParticleBucket *pBucket = mpDynUsed[aGroup]; pBucket != NULL; pBucket = pBucket->GetpManagerNext())
    {
        if (pBucket->GetParticleCount() != 0)
        {
            cParticleEmitter *pEmitter = pBucket->GetpEmitter();
            if (pEmitter != NULL && pEmitter->GetpDescriptor() != NULL && pBucket->mpMatrices != NULL)
            {
                ++bucketCount;
            }
        }
    }
    return bucketCount;
}

// 0x831D1CA8: particles of the used dynamic buckets with a matrix chunk and a described emitter.
unsigned int cParticleBucketManager::GetMatParticleCount(const unsigned int aGroup)
{
    unsigned int particleCount = 0;
    for (cParticleBucket *pBucket = mpDynUsed[aGroup]; pBucket != NULL; pBucket = pBucket->GetpManagerNext())
    {
        if (pBucket->GetParticleCount() != 0)
        {
            cParticleEmitter *pEmitter = pBucket->GetpEmitter();
            if (pEmitter != NULL && pEmitter->GetpDescriptor() != NULL && pBucket->mpMatrices != NULL)
            {
                particleCount += pBucket->GetParticleCount();
            }
        }
    }
    return particleCount;
}

/**
  \brief A vector chunk's bit in the group's bitmap (most significant bit first).
  \param aBucket  Vector chunk.
  \param aGroup   Group.
  \return         Non-zero when the chunk is in use.
*/
// 0x831D1D40
unsigned int cParticleBucketManager::GetVectorBucketActiveBit(const unsigned int aBucket, const unsigned int aGroup)
{
    return mpDynBucketActiveBits[aGroup][aBucket / 32] & (1 << (31 - aBucket % 32));
}

// 0x831D1D70
void cParticleBucketManager::SetVectorBucketActiveBit(const unsigned int aBucket, const unsigned int aActive, const unsigned int aGroup)
{
    const unsigned int mask = 1 << (31 - aBucket % 32);
    if (aActive)
    {
        mpDynBucketActiveBits[aGroup][aBucket / 32] |= mask;
    }
    else
    {
        mpDynBucketActiveBits[aGroup][aBucket / 32] &= ~mask;
    }
}

/**
  \brief A matrix chunk's four bits (those of the vector chunks it covers) in the group's bitmap.
  \param aBucket  Matrix chunk.
  \param aGroup   Group.
  \return         Non-zero when any of them is in use.
*/
// 0x831D1DB8
unsigned int cParticleBucketManager::GetMatrixBucketActiveBit(const unsigned int aBucket, const unsigned int aGroup)
{
    return mpDynBucketActiveBits[aGroup][aBucket / 8] & (0xF0000000 >> (aBucket % 8 * 4));
}

// 0x831D1DE0
void cParticleBucketManager::SetMatrixBucketActiveBit(const unsigned int aBucket, const unsigned int aActive, const unsigned int aGroup)
{
    const unsigned int mask = 0xF0000000 >> (aBucket % 8 * 4);
    if (aActive)
    {
        mpDynBucketActiveBits[aGroup][aBucket / 8] |= mask;
    }
    else
    {
        mpDynBucketActiveBits[aGroup][aBucket / 8] &= ~mask;
    }
}

/**
  \brief Takes a static bucket: the first free one, else the first used one that is empty, else the
         used one whose latest particle is the oldest (its particles are dropped).
  \param aGroup   Group.
  \param aUnused  Not read.
  \param aTime    Current time.
  \return         The bucket, at the head of the used list; NULL when the group has none in use to take.
*/
// 0x831D1E20
cParticleBucket *cParticleBucketManager::StaticBucketAlloc(const unsigned int aGroup, const unsigned int aUnused, const cTime &aTime)
{
    cParticleBucket *pBucket = mpStaticFree[aGroup];
    if (pBucket != NULL)
    {
        BUCKET_LIST_UNLINK(mpStaticFree[aGroup], pBucket, mpManagerNext)
        pBucket->SetpManagerNext(mpStaticUsed[aGroup]);
        mpStaticUsed[aGroup] = pBucket;
        return pBucket;
    }

    cParticleBucket *pOldest = NULL;
    int oldestAge = 0;
    for (pBucket = mpStaticUsed[aGroup]; pBucket != NULL; pBucket = pBucket->GetpManagerNext())
    {
        if (pBucket->GetActiveBits() == 0)
        {
            StaticBucketFree(pBucket, aGroup);
            BUCKET_LIST_UNLINK(mpStaticFree[aGroup], pBucket, mpManagerNext)
            pBucket->SetpManagerNext(mpStaticUsed[aGroup]);
            mpStaticUsed[aGroup] = pBucket;
            return pBucket;
        }
        int age = aTime.GetTimeDiffMilliSeconds(pBucket->GetLatestBirthTime());
        if (age < 0)
        {
            age = -age;
        }
        if (age > oldestAge)
        {
            pOldest = pBucket;
            oldestAge = age;
        }
    }

    if (pOldest != NULL)
    {
        StaticBucketFree(pOldest, aGroup);
        BUCKET_LIST_UNLINK(mpStaticFree[aGroup], pOldest, mpManagerNext)
        pOldest->SetpManagerNext(mpStaticUsed[aGroup]);
        mpStaticUsed[aGroup] = pOldest;
    }
    return pOldest;
}

// 0x831D2060: vector chunks in use.
unsigned int cParticleBucketManager::GetVecBucketUsedBitCount(const unsigned int aGroup)
{
    unsigned int usedCount = 0;
    for (unsigned int bucket = 0; bucket < mVectorBucketCount[aGroup]; ++bucket)
    {
        if (GetVectorBucketActiveBit(bucket, aGroup))
        {
            ++usedCount;
        }
    }
    return usedCount;
}

/**
  \brief Takes the lowest matrix chunk whose four vector bits are all clear.
  \param aGroup  Group.
  \return        Its ePARTICLE_LIMIT matrices, or NULL when none is free.
*/
// 0x831D20C0
cMatrix *cParticleBucketManager::MatrixBucketAlloc(const unsigned int aGroup)
{
    cMatrix *pMatrices = NULL;
    for (unsigned int bucket = 0; bucket < mMatrixBucketCount[aGroup]; ++bucket)
    {
        if (pMatrices != NULL)
        {
            break;
        }
        if (!GetMatrixBucketActiveBit(bucket, aGroup))
        {
            pMatrices = &mpDynMatrices[aGroup][bucket * cParticleBucket::ePARTICLE_LIMIT];
            SetMatrixBucketActiveBit(bucket, 1, aGroup);
        }
    }
    return pMatrices;
}

// 0x831D2158
void cParticleBucketManager::MatrixBucketFree(cMatrix *apMatrices, const unsigned int aGroup)
{
    if (apMatrices != NULL)
    {
        const unsigned int bucket = (reinterpret_cast<unsigned int>(apMatrices) - reinterpret_cast<unsigned int>(mpDynMatrices[aGroup])) / (cParticleBucket::ePARTICLE_LIMIT * sizeof(cMatrix));
        SetMatrixBucketActiveBit(bucket, 0, aGroup);
    }
}

/**
  \brief Takes the highest free vector chunk.
  \param aGroup  Group.
  \return        Its ePARTICLE_LIMIT vectors, or NULL when none is free.
*/
// 0x831D21A0
cVector *cParticleBucketManager::VectorBucketAlloc(const unsigned int aGroup)
{
    cVector *pVectors = NULL;
    unsigned int bucket = mVectorBucketCount[aGroup];
    while (bucket != 0)
    {
        if (pVectors != NULL)
        {
            break;
        }
        --bucket;
        if (!GetVectorBucketActiveBit(bucket, aGroup))
        {
            pVectors = reinterpret_cast<cVector *>(mpDynMatrices[aGroup]) + bucket * cParticleBucket::ePARTICLE_LIMIT;
            SetVectorBucketActiveBit(bucket, 1, aGroup);
        }
    }
    return pVectors;
}

// 0x831D2230
void cParticleBucketManager::VectorBucketFree(cVector *apVectors, const unsigned int aGroup)
{
    if (apVectors != NULL)
    {
        const unsigned int bucket = (reinterpret_cast<unsigned int>(apVectors) - reinterpret_cast<unsigned int>(mpDynMatrices[aGroup])) / (cParticleBucket::ePARTICLE_LIMIT * sizeof(cVector));
        SetVectorBucketActiveBit(bucket, 0, aGroup);
    }
}

/**
  \brief Releases a dynamic bucket's chunk, detaches it from its emitter and moves it from the used to
         the free list.
  \param apBucket  The bucket (NULL is ignored).
  \param aGroup    Its group.
*/
// 0x831D2278
void cParticleBucketManager::DynBucketFree(cParticleBucket *apBucket, const unsigned int aGroup)
{
    if (apBucket != NULL)
    {
        MatrixBucketFree(apBucket->mpMatrices, aGroup);
        apBucket->SetpMatrices(NULL);
        VectorBucketFree(apBucket->mpVectors, aGroup);
        apBucket->mpVectors = NULL;

        cParticleEmitter *pEmitter = apBucket->GetpEmitter();
        if (pEmitter != NULL)
        {
            BUCKET_LIST_UNLINK(pEmitter->mpBucket, apBucket, mpEmitterNext)
            apBucket->mpEmitter = NULL;
        }
        BUCKET_LIST_UNLINK(mpDynUsed[aGroup], apBucket, mpManagerNext)
        apBucket->SetpManagerNext(mpDynFree[aGroup]);
        mpDynFree[aGroup] = apBucket;
    }
}

// 0x831D2410: buckets with a matrix or vector chunk are dynamic.
void cParticleBucketManager::Free(cParticleBucket *apBucket, const unsigned int aGroup)
{
    if (apBucket != NULL)
    {
        if (apBucket->mpMatrices != NULL || apBucket->mpVectors != NULL)
        {
            DynBucketFree(apBucket, aGroup);
        }
        else
        {
            StaticBucketFree(apBucket, aGroup);
        }
    }
}

/**
  \brief Takes a dynamic bucket (as StaticBucketAlloc) and gives it a chunk of the requested type.
  \param aGroup    Group.
  \param aUnused   Not read.
  \param aTime     Current time.
  \param aDynType  eDYN_VECTOR or eDYN_MATRIX.
  \return          The bucket, or NULL when no bucket or no chunk was free (a chunk taken for a request
                   that finds no bucket stays taken).
*/
// 0x831D2440
cParticleBucket *cParticleBucketManager::DynBucketAlloc(const unsigned int aGroup, const unsigned int aUnused, const cTime &aTime, const unsigned int aDynType)
{
    cMatrix *pMatrices = NULL;
    cVector *pVectors = NULL;
    switch (aDynType)
    {
    case eDYN_VECTOR:
        pVectors = VectorBucketAlloc(aGroup);
        break;
    case eDYN_MATRIX:
        pMatrices = MatrixBucketAlloc(aGroup);
        break;
    }

    cParticleBucket *pBucket = mpDynFree[aGroup];
    if (pBucket != NULL)
    {
        BUCKET_LIST_UNLINK(mpDynFree[aGroup], pBucket, mpManagerNext)
        pBucket->SetpManagerNext(mpDynUsed[aGroup]);
        mpDynUsed[aGroup] = pBucket;
    }
    else
    {
        cParticleBucket *pOldest = NULL;
        int oldestAge = 0;
        for (pBucket = mpDynUsed[aGroup]; pBucket != NULL; pBucket = pBucket->GetpManagerNext())
        {
            if (pBucket->GetActiveBits() == 0)
            {
                DynBucketFree(pBucket, aGroup);
                BUCKET_LIST_UNLINK(mpDynFree[aGroup], pBucket, mpManagerNext)
                pBucket->SetpManagerNext(mpDynUsed[aGroup]);
                mpDynUsed[aGroup] = pBucket;
                break;
            }
            int age = aTime.GetTimeDiffMilliSeconds(pBucket->GetLatestBirthTime());
            if (age < 0)
            {
                age = -age;
            }
            if (age > oldestAge)
            {
                pOldest = pBucket;
                oldestAge = age;
            }
        }
        if (pBucket == NULL)
        {
            if (pOldest == NULL)
            {
                return NULL;
            }
            DynBucketFree(pOldest, aGroup);
            BUCKET_LIST_UNLINK(mpDynFree[aGroup], pOldest, mpManagerNext)
            pOldest->SetpManagerNext(mpDynUsed[aGroup]);
            mpDynUsed[aGroup] = pOldest;
            pBucket = pOldest;
        }
    }

    if (pBucket == NULL)
    {
        return NULL;
    }
    if (pMatrices == NULL && pVectors == NULL)
    {
        DynBucketFree(pBucket, aGroup);
        return NULL;
    }
    pBucket->SetpMatrices(pMatrices);
    pBucket->mpVectors = pVectors;
    return pBucket;
}

/**
  \brief Takes a bucket for an emitter.
  \param aGroup    Group.
  \param aUnused   Passed on, not read.
  \param aTime     Current time.
  \param aDynType  eDYN_NONE for a static bucket, else the dynamic chunk type.
  \return          The bucket, or NULL.
*/
// 0x831D26F0
cParticleBucket *cParticleBucketManager::Alloc(const unsigned int aGroup, const unsigned int aUnused, const cTime &aTime, const unsigned int aDynType)
{
    if (aDynType != eDYN_NONE)
    {
        return DynBucketAlloc(aGroup, aUnused, aTime, aDynType);
    }
    return StaticBucketAlloc(aGroup, aUnused, aTime);
}
