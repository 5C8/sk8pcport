// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleLocatorManager: the pool the Lion particle locators are allocated from.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "particlelocatormanager.h"
#include "lionblockalloc.h"
#include "particlelocator.h"

// The map puts the singleton in ParticleLocatorManager.obj; its compiler-generated constructor and
// destructor (0x831D3660, 0x831D3668; the destructor registered by the dynamic initializer 0x841F79A8)
// are emitted ahead of AppInit.
cParticleLocatorManager cParticleLocatorManager::mSingleton;

/**
  \brief Allocates the locator pool.
  \param apAllocator    The allocator.
  \param aLocatorCount  Locators the pool holds.
*/
// 0x831D3670
void cParticleLocatorManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, const unsigned int aLocatorCount)
{
    mAllocator.Init(apAllocator, sizeof(cParticleLocator), aLocatorCount);
}

// 0x831D3680
void cParticleLocatorManager::AppDeInit()
{
    mAllocator.DeInit();
}

// 0x831D3688
void cParticleLocatorManager::GameInit()
{
}

// 0x831D3690
void cParticleLocatorManager::GameDeInit()
{
}

/**
  \brief Takes a locator from the pool and initialises it.
  \param apName  The locator's name (not kept).
  \return        The locator, or NULL when the pool is exhausted.
*/
// 0x831D3698
cParticleLocator *cParticleLocatorManager::RegisterLocator(const char *apName)
{
    cParticleLocator *pLocator = static_cast<cParticleLocator *>(mAllocator.Alloc());
    if (pLocator != NULL)
    {
        pLocator->Init();
    }
    return pLocator;
}

// 0x831D36D8
void cParticleLocatorManager::UnRegisterLocator(cParticleLocator *apLocator)
{
    mAllocator.DeAlloc(apLocator);
}

// 0x831D36E0
int cParticleLocatorManager::GetLocatorCount() const
{
    return mAllocator.GetAllocCount();
}

// 0x831D36E8
int cParticleLocatorManager::GetLocatorLimit() const
{
    return mAllocator.GetItemCount();
}
