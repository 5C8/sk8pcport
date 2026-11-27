// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionBindings: what an effect instance is bound to (locators, scaler, trigger, world, random seed).
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters are reconstructions; the allocation sits on the line the binary passes).

#include "lionbindings.h"
#include "lioneffectmanager.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>

/**
  \brief Clears the bindings: no locators, scaler or trigger, world 0, a new random seed.
*/
// 0x831F3750
void cLionBindings::Init()
{
    mpLocator = NULL;
    mpScaler = NULL;
    mpTrigger = NULL;
    mppLocators = NULL;
    mLocatorCount = 0;
    mSeed.Init();
    mWorldIndex = 0;
    mpNext = NULL;
}

/**
  \brief Frees the locator array.
*/
// 0x831F37A8
void cLionBindings::DeInit()
{
    if (mppLocators != NULL)
    {
        cLionEffectManager::GetMe()->GetpAllocator()->Free(mppLocators, 0);
        mppLocators = NULL;
        mLocatorCount = 0;
    }
}

/**
  \brief Replaces the locator array with an uninitialised one of aCount entries (none for 0).
  \param aCount  Number of locators.
*/
// 0x831F3808
void cLionBindings::SetLocatorCount(const unsigned int aCount)
{
    if (mppLocators != NULL)
    {
        cLionEffectManager::GetMe()->GetpAllocator()->Free(mppLocators, 0);
        mppLocators = NULL;
    }

    if (aCount != 0)
    {
#line 67 // the binary's allocation line
        mppLocators = static_cast<cParticleLocator **>(cLionEffectManager::GetMe()->GetpAllocator()->Alloc(aCount * sizeof(cParticleLocator *), __FILE__, __LINE__));
    }

    mLocatorCount = aCount;
}
