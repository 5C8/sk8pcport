// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleStatsManager: the Lion particle system's profiling counters and their budgets, and
/// cParticleStatsAllocator, the allocator wrapper that counts the library's memory.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "particlestatsmanager.h"
#include "lioneffectmanager.h"
#include "lionparticleeffect.h"
#include "particlebucket.h"
#include "particlebucketmanager.h"
#include "particledescriptor.h"
#include "particleemittermanager.h"
#include "particlelocatormanager.h"
#include "particlescalermanager.h"
#include "particletriggermanager.h"

/// Budget of eSTAT_TOTAL_MEMORY_USE: the memory the game gives the library (1.5 MB).
#define LION_TOTAL_MEMORY_BUDGET 0x180000

/// Bytes cParticleStatsAllocator puts in front of every block: the requested size, kept for Free.
enum { kStatsBlockHeaderSize = 16 };

// 0x831D3898
void cParticleStatsManager::AppDeInit()
{
}

// 0x831D38A0
void cParticleStatsManager::GameDeInit()
{
}

// 0x831D38A8
void cParticleStatsManager::Enable()
{
    mEnabledFlag = 1;
}

// 0x831D38B8
void cParticleStatsManager::Disable()
{
    mEnabledFlag = 0;
}

/**
  \brief Clears every counter of every group.
*/
// 0x831D38C8
void cParticleStatsManager::Reset()
{
    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        for (unsigned int stat = 0; stat < eSTAT_LIMIT; ++stat)
        {
            mStats[group][stat].Init();
        }
    }
}

/**
  \brief Puts the counting allocator in front of an allocator.
  \param apAllocator  The allocator to count.
  \return             The counting allocator, to be used in its place.
*/
// 0x831D3920
EA::Allocator::ITaggedAllocator *cParticleStatsManager::WrapAllocator(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mStatsAllocator.Reset();
    mStatsAllocator.SetpAllocator(apAllocator);
    return &mStatsAllocator;
}

/**
  \brief Starts timing a stat (nothing when stats are off or the stat or group is out of range).
  \param aStat   The stat (eSTAT_*).
  \param aStamp  The time stamp now.
  \param aGroup  The render group.
*/
// 0x831D3940
void cParticleStatsManager::StatStart(const unsigned int aStat, const unsigned int aStamp, const unsigned int aGroup)
{
    if (aStat < eSTAT_LIMIT && mEnabledFlag && aGroup < mGroupCount)
    {
        mStats[aGroup][aStat].Start(aStamp);
    }
}

/**
  \brief Stops timing a stat (nothing when stats are off or the stat or group is out of range).
  \param aStat   The stat (eSTAT_*).
  \param aStamp  The time stamp now.
  \param aGroup  The render group.
*/
// 0x831D3990
void cParticleStatsManager::StatStop(const unsigned int aStat, const unsigned int aStamp, const unsigned int aGroup)
{
    if (aStat < eSTAT_LIMIT && mEnabledFlag && aGroup < mGroupCount)
    {
        mStats[aGroup][aStat].Stop(aStamp);
    }
}

/**
  \brief Gives a stat its current value (nothing when stats are off or the stat or group is out of range).
  \param aStat   The stat (eSTAT_*).
  \param aValue  The value.
  \param aGroup  The render group.
*/
// 0x831D39E0
void cParticleStatsManager::StatUpdate(const unsigned int aStat, const unsigned int aValue, const unsigned int aGroup)
{
    if (aStat < eSTAT_LIMIT && mEnabledFlag && aGroup < mGroupCount)
    {
        mStats[aGroup][aStat].Update(aValue);
    }
}

/**
  \brief Sets the budget of a stat (also while stats are off; the group is not range-checked).
  \param aStat    The stat (eSTAT_*).
  \param aBudget  The budget.
  \param aGroup   The render group.
*/
// 0x831D3A30
void cParticleStatsManager::StatSetBudget(const unsigned int aStat, const unsigned int aBudget, const unsigned int aGroup)
{
    if (aStat < eSTAT_LIMIT)
    {
        mStats[aGroup][aStat].mBudget = aBudget;
    }
}

/**
  \brief Allocates through the wrapped allocator and counts the block.
  \param aSize   Bytes wanted.
  \param apName  Debug name.
  \param aFlags  Allocation flags.
  \return        The block (after a header that keeps aSize), or NULL.
*/
// 0x831D3A70
void *cParticleStatsAllocator::Alloc(unsigned int aSize, const char *apName, unsigned int aFlags)
{
    unsigned char *pBlock = static_cast<unsigned char *>(mpAllocator->Alloc(aSize + kStatsBlockHeaderSize, apName, aFlags));
    if (pBlock != NULL)
    {
        *reinterpret_cast<unsigned int *>(pBlock) = aSize;
        pBlock += kStatsBlockHeaderSize;
        ++mAllocCount;
        mAllocBytes += aSize;
    }
    return pBlock;
}

/**
  \brief Allocates an aligned block through the wrapped allocator and counts it.
  \param aSize            Bytes wanted.
  \param apName           Debug name.
  \param aFlags           Allocation flags.
  \param aAlignment       Alignment.
  \param aAlignmentOffset Alignment offset.
  \return                 The block (after a header that keeps aSize), or NULL.
*/
// 0x831D3AE8
void *cParticleStatsAllocator::Alloc(unsigned int aSize, const char *apName, unsigned int aFlags, unsigned int aAlignment, unsigned int aAlignmentOffset)
{
    unsigned char *pBlock = static_cast<unsigned char *>(mpAllocator->Alloc(aSize + kStatsBlockHeaderSize, apName, aFlags, aAlignment, aAlignmentOffset));
    if (pBlock != NULL)
    {
        *reinterpret_cast<unsigned int *>(pBlock) = aSize;
        pBlock += kStatsBlockHeaderSize;
        ++mAllocCount;
        mAllocBytes += aSize;
    }
    return pBlock;
}

/**
  \brief Allocates through the wrapped allocator with tag/value parameters and counts the block.
  \param aSize  Bytes wanted.
  \param aTags  The allocation parameters.
  \return       The block (after a header that keeps aSize), or NULL.
*/
// 0x831D3B60
void *cParticleStatsAllocator::Alloc(unsigned int aSize, const EA::TagValuePair &aTags)
{
    unsigned char *pBlock = static_cast<unsigned char *>(mpAllocator->Alloc(aSize + kStatsBlockHeaderSize, aTags));
    if (pBlock != NULL)
    {
        *reinterpret_cast<unsigned int *>(pBlock) = aSize;
        pBlock += kStatsBlockHeaderSize;
        ++mAllocCount;
        mAllocBytes += aSize;
    }
    return pBlock;
}

/**
  \brief Frees a block of the Alloc functions: takes its size off the byte count (the block count is
         left as it is) and frees it, header included, through the wrapped allocator.
  \param apBlock  The block, or NULL.
  \param aSize    Ignored (the header has the size).
*/
// 0x831D3BD8
void cParticleStatsAllocator::Free(void *apBlock, unsigned int aSize)
{
    if (apBlock != NULL)
    {
        unsigned char *pHeader = static_cast<unsigned char *>(apBlock) - kStatsBlockHeaderSize;
        mAllocBytes -= *reinterpret_cast<unsigned int *>(pHeader);
        mpAllocator->Free(pHeader, 0);
    }
}

/**
  \brief Sets the number of render groups and clears the counters; stats stay off until Enable.
  \param aGroupCount  Render groups.
*/
// 0x831D3C48
void cParticleStatsManager::AppInit(const unsigned int aGroupCount)
{
    mGroupCount = aGroupCount;
    Reset();
    mEnabledFlag = 0;
}

/**
  \brief Sets each group's budgets from the managers' limits: object counts, and the static memory
         the managers' pools take.
*/
// 0x831D3C80
void cParticleStatsManager::GameInit()
{
    cParticleBucketManager *pBuckets = cParticleBucketManager::GetMe();
    cParticleEmitterManager *pEmitters = cParticleEmitterManager::GetMe();
    cLionEffectManager *pEffects = cLionEffectManager::GetMe();

    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        const unsigned int staticBuckets = pBuckets->GetTotalStaticBucketCount(group);
        const unsigned int dynamicBuckets = pBuckets->GetTotalDynamicBucketCount(group);
        const unsigned int emitters = pEmitters->GetTotalEmitterCount(group);

        // Every bucket carries ePARTICLE_LIMIT nuclei; dynamic buckets also a matrix per particle.
        const unsigned int staticParticles = staticBuckets * cParticleBucket::ePARTICLE_LIMIT;
        const unsigned int dynamicParticles = dynamicBuckets * cParticleBucket::ePARTICLE_LIMIT;
        unsigned int staticMemory = pEffects->GetEffectLimit() * sizeof(cLionEffectInstance);
        staticMemory += emitters * sizeof(cParticleEmitter);
        staticMemory += dynamicBuckets * sizeof(cParticleBucket);
        staticMemory += dynamicParticles * sizeof(cMatrix);
        staticMemory += dynamicParticles * sizeof(sParticleNucleus);
        staticMemory += staticBuckets * sizeof(cParticleBucket);
        staticMemory += staticParticles * sizeof(sParticleNucleus);
        staticMemory += cParticleLocatorManager::GetMe()->GetLocatorLimit() * sizeof(cParticleLocator);
        staticMemory += cParticleScalerManager::GetMe()->GetScalerLimit() * sizeof(cParticleScaler);
        staticMemory += cParticleTriggerManager::GetMe()->GetTriggerLimit() * sizeof(cParticleTrigger);

        StatSetBudget(eSTAT_BEHAVIOURS, emitters, group);
        StatSetBudget(eSTAT_DESCRIPTORS, emitters, group);
        StatSetBudget(eSTAT_EFFECTS, pEffects->GetEffectLimit(), group);
        StatSetBudget(eSTAT_DEFINITIONS, emitters, group);
        StatSetBudget(eSTAT_STATIC_BUCKETS, staticBuckets, group);
        StatSetBudget(eSTAT_DYNAMIC_BUCKETS, dynamicBuckets, group);
        StatSetBudget(eSTAT_EMITTERS, emitters, group);
        StatSetBudget(eSTAT_STATIC_PARTICLES, staticParticles, group);
        StatSetBudget(eSTAT_DYNAMIC_PARTICLES, dynamicParticles, group);
        StatSetBudget(eSTAT_STATIC_MEMORY_USE, staticMemory, group);
        StatSetBudget(eSTAT_TOTAL_MEMORY_USE, LION_TOTAL_MEMORY_BUDGET, group);
        StatSetBudget(eSTAT_VEC_BUCKETS, pBuckets->GetTotalVecBucketCount(group), group);
        StatSetBudget(eSTAT_VEC_PARTICLES, pBuckets->GetTotalVecBucketCount(group) * cParticleBucket::ePARTICLE_LIMIT, group);
        StatSetBudget(eSTAT_MAT_BUCKETS, pBuckets->GetTotalMatBucketCount(group), group);
        StatSetBudget(eSTAT_MAT_PARTICLES, pBuckets->GetTotalMatBucketCount(group) * cParticleBucket::ePARTICLE_LIMIT, group);
    }
}

/**
  \brief Updates a group's counters from the managers (when stats are on): objects in use, and the
         memory of the pools in use and the memory allocated so far.
  \param aGroup  The render group.
*/
// 0x831D3DF8
void cParticleStatsManager::Update(const unsigned int aGroup)
{
    if (!mEnabledFlag)
    {
        return;
    }

    cParticleBucketManager *pBuckets = cParticleBucketManager::GetMe();
    cLionEffectManager *pEffects = cLionEffectManager::GetMe();

    const unsigned int staticBuckets = pBuckets->GetStaticUsedCount(aGroup);
    const unsigned int dynamicBuckets = pBuckets->GetDynamicUsedCount(aGroup);
    const unsigned int emitters = cParticleEmitterManager::GetMe()->GetUsedCount(aGroup);
    const unsigned int staticParticles = pBuckets->GetStaticParticleCount(aGroup);
    const unsigned int dynamicParticles = pBuckets->GetDynamicParticleCount(aGroup);
    const unsigned int totalMemory = mStatsAllocator.GetAllocBytes();
    // The pools in use: buckets with their nuclei, emitters, the matrix and vector buckets, effect
    // instances, locators, scalers and triggers.
    unsigned int staticMemory = pBuckets->GetMatBucketUsedCount(aGroup) * cParticleBucket::ePARTICLE_LIMIT * sizeof(cMatrix);
    staticMemory += (dynamicBuckets + staticBuckets) * (sizeof(cParticleBucket) + cParticleBucket::ePARTICLE_LIMIT * sizeof(sParticleNucleus));
    staticMemory += emitters * sizeof(cParticleEmitter);
    staticMemory += pBuckets->GetVecBucketUsedCount(aGroup) * cParticleBucket::ePARTICLE_LIMIT * sizeof(cVector);
    staticMemory += pEffects->GetEffectCount() * sizeof(cLionEffectInstance);
    staticMemory += cParticleLocatorManager::GetMe()->GetLocatorCount() * sizeof(cParticleLocator);
    staticMemory += cParticleScalerManager::GetMe()->GetScalerCount() * sizeof(cParticleScaler);
    staticMemory += cParticleTriggerManager::GetMe()->GetTriggerCount() * sizeof(cParticleTrigger);

    StatUpdate(eSTAT_BEHAVIOURS, cParticleDescriptor::GetGlobalBehaviourCount(), aGroup);
    StatUpdate(eSTAT_DESCRIPTORS, cLionParticleEffect::GetGlobalDescriptorsCount(), aGroup);
    StatUpdate(eSTAT_EFFECTS, pEffects->GetEffectCount(), aGroup);
    StatUpdate(eSTAT_DEFINITIONS, pEffects->GetEffectDefCount(), aGroup);
    StatUpdate(eSTAT_STATIC_BUCKETS, staticBuckets, aGroup);
    StatUpdate(eSTAT_DYNAMIC_BUCKETS, dynamicBuckets, aGroup);
    StatUpdate(eSTAT_EMITTERS, emitters, aGroup);
    StatUpdate(eSTAT_STATIC_PARTICLES, staticParticles, aGroup);
    StatUpdate(eSTAT_DYNAMIC_PARTICLES, dynamicParticles, aGroup);
    StatUpdate(eSTAT_STATIC_MEMORY_USE, staticMemory, aGroup);
    StatUpdate(eSTAT_TOTAL_MEMORY_USE, totalMemory, aGroup);
    StatUpdate(eSTAT_VEC_BUCKETS, pBuckets->GetVecBucketUsedCount(aGroup), aGroup);
    StatUpdate(eSTAT_VEC_PARTICLES, pBuckets->GetVecParticleCount(aGroup), aGroup);
    StatUpdate(eSTAT_MAT_BUCKETS, pBuckets->GetMatBucketUsedCount(aGroup), aGroup);
    StatUpdate(eSTAT_MAT_PARTICLES, pBuckets->GetMatParticleCount(aGroup), aGroup);
}

// The singleton (the map puts it in this obj). Its constructor folds into static data (mStatsAllocator's
// vtable pointers); only its destructor is registered, to run at exit (0x841F79B8).
cParticleStatsManager cParticleStatsManager::mSingleton;

// 0x831D42B0: mpAllocator is set by WrapAllocator.
cParticleStatsAllocator::cParticleStatsAllocator()
{
    Reset();
}
