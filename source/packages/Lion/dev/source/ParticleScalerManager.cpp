// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleScalerManager: the pool the named Lion particle scalers are allocated from.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "particlescalermanager.h"
#include "lionblockalloc.h"

// The map puts the singleton in ParticleScalerManager.obj.
cParticleScalerManager cParticleScalerManager::mSingleton;

/**
  \brief Allocates the scaler pool.
  \param apAllocator   The allocator.
  \param aScalerCount  Scalers the pool holds.
*/
// 0x831D3700
void cParticleScalerManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, const unsigned int aScalerCount)
{
    mAllocator.Init(apAllocator, sizeof(cParticleScaler), aScalerCount);
}

// 0x831D3710
void cParticleScalerManager::AppDeInit()
{
    mAllocator.DeInit();
}

/**
  \brief Takes a scaler from the pool and resets its scale to 1.
  \param apName  The scaler's name (not kept).
  \return        The scaler, or NULL when the pool is exhausted.
*/
// 0x831D3718
cParticleScaler *cParticleScalerManager::RegisterScaler(const char *apName)
{
    cParticleScaler *pScaler = static_cast<cParticleScaler *>(mAllocator.Alloc());
    if (pScaler != NULL)
    {
        pScaler->Init();
    }
    return pScaler;
}

// 0x831D3750: unlike UnRegisterTrigger, no NULL check.
void cParticleScalerManager::UnRegisterScaler(cParticleScaler *apScaler)
{
    mAllocator.DeAlloc(apScaler);
}

// 0x831D3758
int cParticleScalerManager::GetScalerLimit() const
{
    return mAllocator.GetItemCount();
}

// 0x831D3760
int cParticleScalerManager::GetScalerCount() const
{
    return mAllocator.GetAllocCount();
}
