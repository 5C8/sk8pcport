// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionForceEffect: setting up and releasing the force part of a Lion effect.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions). LionForce.obj also emitted the inline
/// cLionEffectManager::GetpAllocator (0x831EAF60, in lioneffectmanager.h) first, ahead of Init.

#include "lionforce.h"
#include "lioneffectmanager.h"
#include "ext-include/coreallocator/itaggedallocator.h"

/**
  \brief Clears the effect: no forces, not linked.
*/
// 0x831EAF68
void cLionForceEffect::Init()
{
    mUnused0 = 0;
    mForceCount = 0;
    mpForces = NULL;
    mUnused1 = 0;
    mpNext = NULL;
}

/**
  \brief Releases the force array to the effect manager's allocator and empties the effect.

         The effect itself is not freed (cLionForceManager::EffectDestroy does that) and stays linked
         where it is.
*/
// 0x831EAF88
void cLionForceEffect::DeInit()
{
    if (mpForces)
    {
        cLionEffectManager::GetMe()->GetpAllocator()->Free(mpForces, 0);
        mpForces = NULL;
    }
    mForceCount = 0;
}
