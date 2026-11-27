// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionEffectManager: creates the Lion effect definitions and their running instances, and renders the
/// post-processing and geometry parts.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the allocation sits on the line the binary passes).

#include "lioneffectmanager.h"
#include "lionbindings.h"
#include "lioneffect.h"
#include "lionforcemanager.h"
#include "liongeomeffectmanager.h"
#include "lionlighteffectmanager.h"
#include "lionparticleeffectmanager.h"
#include "lionpostproeffectmanager.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>

// The map puts the singleton in LionEffectManager.obj.
cLionEffectManager cLionEffectManager::mSingleton;

/**
  \brief Starts the manager with no definitions or instances, and a pool of instances.
  \param apAllocator  Allocator of the definitions and of the instance pool.
  \param aEffectLimit Number of instances the pool holds.
*/
// 0x831D4E00
void cLionEffectManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, unsigned int aEffectLimit)
{
    mEffectAlloc.Init(apAllocator, sizeof(cLionEffectInstance), aEffectLimit);
    mpAllocator = apAllocator;
    mEffectCount = 0;
    mEffectDefCount = 0;
    mpReserved = NULL;
    mpEffects = NULL;
}

// 0x831D4E60
void cLionEffectManager::AppDeInit()
{
    mEffectAlloc.DeInit();
}

/**
  \brief Allocates an empty definition (counted even when the allocation fails).
  \param apName  The effect's name.
  \return        The definition, or NULL when the allocation failed.
*/
// 0x831D4E68
cLionEffectDefinition *cLionEffectManager::EffectDefinitionCreate(const char *apName)
{
    ++mEffectDefCount;

#line 74 // the binary's allocation line
    cLionEffectDefinition *pDefinition = static_cast<cLionEffectDefinition *>(mpAllocator->Alloc(sizeof(cLionEffectDefinition), __FILE__, __LINE__));

    if (pDefinition != NULL)
    {
        pDefinition->Init(apName);
    }

    return pDefinition;
}

/**
  \brief Releases a definition's parts and frees it.
  \param apDefinition  The definition (NULL is ignored).
*/
// 0x831D4EE8
void cLionEffectManager::EffectDefinitionDestroy(cLionEffectDefinition *apDefinition)
{
    if (apDefinition != NULL)
    {
        apDefinition->DeInit();
        mpAllocator->Free(apDefinition, 0);
        --mEffectDefCount;
    }
}

/**
  \brief Stops the particles and lights of every instance of a definition.
  \param apDefinition  The definition (NULL is ignored).
*/
// 0x831D4F58
void cLionEffectManager::EffectDefinitionStop(cLionEffectDefinition *apDefinition)
{
    if (apDefinition == NULL)
    {
        return;
    }

    for (cLionEffectInstance *pEffect = mpEffects; pEffect != NULL; pEffect = pEffect->mpNext)
    {
        if (apDefinition == pEffect->mpDefinition)
        {
            cLionParticleEffectManager::GetMe()->BindingsRemove(pEffect->mpDefinition->mpParticles, &pEffect->mBindings, apDefinition->mpBindings);
            cLionLightEffectManager::GetMe()->BindingsRemove(pEffect->mpDefinition->mpLights, &pEffect->mBindings);
        }
    }
}

/**
  \brief Starts the particles and lights of every instance of a definition again.
  \param apDefinition  The definition (NULL is ignored).
*/
// 0x831D4FD8
void cLionEffectManager::EffectDefinitionStart(cLionEffectDefinition *apDefinition)
{
    if (apDefinition == NULL)
    {
        return;
    }

    for (cLionEffectInstance *pEffect = mpEffects; pEffect != NULL; pEffect = pEffect->mpNext)
    {
        if (apDefinition == pEffect->mpDefinition)
        {
            cLionParticleEffectManager::GetMe()->BindingsAttach(pEffect->mpDefinition->mpParticles, &pEffect->mBindings);
            cLionLightEffectManager::GetMe()->BindingsAttach(pEffect->mpDefinition->mpLights, &pEffect->mBindings);
        }
    }
}

/**
  \brief Starts an instance of a definition: an instance from the pool bound to the given locator,
         scaler, trigger and world, attached to the particle and light managers, at the head of the
         definition's bindings and of the instance list.
  \param apDefinition  The definition (NULL gives no instance).
  \param apLocator     Where the instance plays.
  \param apScaler      Its scale.
  \param apTrigger     What switches it on and off.
  \param aWorldIndex   Its world.
  \return              The instance, or NULL (the instance count is raised even when the pool is full).
*/
// 0x831D5050
cLionEffectInstance *cLionEffectManager::EffectCreate(cLionEffectDefinition *apDefinition, cParticleLocator *apLocator, cParticleScaler *apScaler, cParticleTrigger *apTrigger, unsigned int aWorldIndex)
{
    cLionEffectInstance *pEffect = NULL;

    if (apDefinition != NULL)
    {
        ++mEffectCount;
        pEffect = static_cast<cLionEffectInstance *>(mEffectAlloc.Alloc());

        if (pEffect != NULL)
        {
            pEffect->mBindings.Init();
            pEffect->mBindings.mpLocator = apLocator;
            pEffect->mBindings.mpScaler = apScaler;
            pEffect->mBindings.mpTrigger = apTrigger;
            pEffect->mBindings.mWorldIndex = aWorldIndex;
            pEffect->mpDefinition = apDefinition;
            cLionParticleEffectManager::GetMe()->BindingsAttach(apDefinition->mpParticles, &pEffect->mBindings);
            cLionLightEffectManager::GetMe()->BindingsAttach(apDefinition->mpLights, &pEffect->mBindings);
            pEffect->mBindings.mpNext = apDefinition->mpBindings;
            apDefinition->mpBindings = &pEffect->mBindings;
            pEffect->mpNext = mpEffects;
            mpEffects = pEffect;
        }
    }

    return pEffect;
}

/**
  \brief Stops an instance: detaches it from the light and particle managers, unlinks it from its
         definition's bindings and from the instance list, and returns it to the pool.
  \param apEffect  The instance (NULL is ignored).
*/
// 0x831D5108
void cLionEffectManager::EffectDestroy(cLionEffectInstance *apEffect)
{
    if (apEffect == NULL)
    {
        return;
    }

    cLionLightEffectManager::GetMe()->BindingsRemove(apEffect->mpDefinition->mpLights, &apEffect->mBindings);
    apEffect->mBindings.DeInit();

    cLionEffectDefinition *pDefinition = apEffect->mpDefinition;

    // The walks also stop at a node linked to itself, which is then the one unlinked.
    if (pDefinition != NULL && pDefinition->mpBindings != NULL)
    {
        cLionBindings **ppLink = &pDefinition->mpBindings;
        cLionBindings *pLinked;

        for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            if (pLinked == &apEffect->mBindings || pLinked->mpNext == pLinked)
            {
                break;
            }

            ppLink = &pLinked->mpNext;
        }

        if (pLinked != NULL)
        {
            *ppLink = pLinked->mpNext;
            pLinked->mpNext = NULL;
        }
    }

    cLionParticleEffectManager::GetMe()->BindingsRemove(apEffect->mpDefinition->mpParticles, &apEffect->mBindings, pDefinition->mpBindings);

    if (mpEffects != NULL)
    {
        cLionEffectInstance **ppLink = &mpEffects;
        cLionEffectInstance *pLinked;

        for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            if (pLinked == apEffect || pLinked->mpNext == pLinked)
            {
                break;
            }

            ppLink = &pLinked->mpNext;
        }

        if (pLinked != NULL)
        {
            *ppLink = pLinked->mpNext;
            pLinked->mpNext = NULL;
        }
    }

    mEffectAlloc.DeAlloc(apEffect);
    --mEffectCount;
}

/**
  \brief Creates a definition named "clone" with copies of every part of another.
  \param apSource  The definition to copy.
  \return          The copy, or NULL when apSource is NULL or the allocation failed.
*/
// 0x831D5250
cLionEffectDefinition *cLionEffectManager::EffectDefinitionClone(cLionEffectDefinition *apSource)
{
    cLionEffectDefinition *pClone = NULL;

    if (apSource != NULL)
    {
        pClone = EffectDefinitionCreate("clone");

        if (pClone != NULL)
        {
            pClone->mpForces = cLionForceManager::GetMe()->EffectClone(apSource->mpForces);
            pClone->mpGeom = cLionGeomEffectManager::GetMe()->EffectClone(apSource->mpGeom);
            pClone->mpLights = cLionLightEffectManager::GetMe()->EffectClone(apSource->mpLights, pClone);
            pClone->mpParticles = cLionParticleEffectManager::GetMe()->EffectClone(apSource->mpParticles);
            pClone->mpPostPro = cLionPostProEffectManager::GetMe()->EffectClone(apSource->mpPostPro);
        }
    }

    return pClone;
}

/**
  \brief Per-frame update: nothing to do.
*/
// 0x831D5338
void cLionEffectManager::Update(const cTime &aTime)
{
}

/**
  \brief Renders the post-processing and geometry parts of a range of render groups.
         Binary behaviour, kept: the whole range is rendered once per group of the range.
  \param aTime        Current time.
  \param aFirstGroup  First render group.
  \param aLastGroup   Last render group (nothing is rendered when below aFirstGroup).
  \param aWorldIndex  The world (or view) rendered.
*/
// 0x831D5340
void cLionEffectManager::Render(const cTime &aTime, unsigned int aFirstGroup, unsigned int aLastGroup, unsigned int aWorldIndex)
{
    for (unsigned int group = aFirstGroup; group <= aLastGroup; ++group)
    {
        cLionPostProEffectManager::GetMe()->Render(aTime, aFirstGroup, aLastGroup, aWorldIndex);
        cLionGeomEffectManager::GetMe()->Render(aTime, aFirstGroup, aLastGroup, aWorldIndex);
    }
}

// 0x831D53C0
unsigned int cLionEffectManager::GetEffectLimit()
{
    return mEffectAlloc.GetItemCount();
}
