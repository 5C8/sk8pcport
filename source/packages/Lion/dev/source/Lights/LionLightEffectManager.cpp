// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightEffectManager: creates the Lion light effects and keeps the lights of the playing ones
/// registered with the particle renderer.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the allocations sit on the lines the binary passes).
/// LionLightEffectManager.obj also emitted the inline cLionLightContainer and cLionLightEmitter members
/// (0x831D7108..0x831D7150) first.

#include "lionlighteffectmanager.h"
#include "lionlightbehaviour.h"
#include "lionlightdescriptor.h"
#include "lionlighteffect.h"
#include "lionbindings.h"
#include "particlelocator.h"
#include "particlerandomseed.h"
#include "particlerender/particlerender.h"
#include "ext-include/common/elfhash.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>

// The map puts the singleton in LionLightEffectManager.obj.
cLionLightEffectManager cLionLightEffectManager::mSingleton;

/**
  \brief Starts the manager with no effects (the emitter list is left as it is).
  \param apAllocator  Allocator of the effects and emitters.
*/
// 0x831D7168
void cLionLightEffectManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpEffects = NULL;
    mRandomSeed.Init();
}

// 0x831D7180
void cLionLightEffectManager::AppDeInit()
{
}

/**
  \brief Updates the lights of the emitters playing in a world: each light that becomes active is
         registered with the renderer (its intensity drawn from the behaviour's base and variance), each
         active one updated with its behaviour and the bindings' locator, and each one that goes off
         unregistered. The render groups are not used.
  \param aTime        Current time.
  \param aFirstGroup  First render group (unused).
  \param aLastGroup   Last render group (unused).
  \param aWorldIndex  Only the emitters whose bindings are of this world are updated.
*/
// 0x831D7188
void cLionLightEffectManager::Render(const cTime &aTime, unsigned int aFirstGroup, unsigned int aLastGroup, unsigned int aWorldIndex)
{
    cLionLightEmitter *pEmitter = mpEmitters;
    iParticleRender *pRenderer = cParticleRender::GetMe()->GetpRenderer();

    if (pRenderer == NULL || pEmitter == NULL)
    {
        return;
    }

    do
    {
        if (pEmitter->mpEffect != NULL && pEmitter->mpBindings != NULL && pEmitter->mpBindings->mWorldIndex == aWorldIndex)
        {
            unsigned int index = 0;

            for (cLionLightDescriptor *pDescriptor = pEmitter->mpEffect->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
            {
                if (pDescriptor->Update(aTime, pEmitter->mpBindings) != 0)
                {
                    if (!pEmitter->mpContainers[index].IsRegistered())
                    {
                        pEmitter->mpContainers[index].mHandle = pRenderer->LightRegister(pDescriptor->mType, mRandomSeed.Build(pDescriptor->mpBehaviour->mIntensityBase, pDescriptor->mpBehaviour->mIntensityVariance), pDescriptor->mpBehaviour, pEmitter->mpBindings->mpLocator->GetMat());
                        pEmitter->mpContainers[index].SetRegistered(1);
                    }

                    pRenderer->LightUpdate(pEmitter->mpContainers[index].mHandle, pDescriptor->mType, pDescriptor->mpBehaviour, pEmitter->mpBindings->mpLocator->GetMat());
                }
                else if (pEmitter->mpContainers[index].IsRegistered())
                {
                    pRenderer->LightUnRegister(pEmitter->mpContainers[index].mHandle, pDescriptor->mType);
                    pEmitter->mpContainers[index].SetRegistered(0);
                }

                ++index;
            }
        }

        pEmitter = pEmitter->mpNext;
    }
    while (pEmitter != NULL);
}

/**
  \brief Allocates an empty light effect of a definition and puts it at the head of the effect list.
  \param apName        The effect's name.
  \param apDefinition  The definition the effect belongs to.
  \return              The effect, or NULL when the allocation failed.
*/
// 0x831D7368
cLionLightEffect *cLionLightEffectManager::EffectCreate(const char *apName, cLionEffectDefinition *apDefinition)
{
#line 182 // the binary's allocation line
    cLionLightEffect *pEffect = static_cast<cLionLightEffect *>(mpAllocator->Alloc(sizeof(cLionLightEffect), __FILE__, __LINE__));

    if (pEffect != NULL)
    {
        pEffect->Init(apName);
        pEffect->mpDefinition = apDefinition;
        pEffect->mpNext = mpEffects;
        mpEffects = pEffect;
    }

    return pEffect;
}

/**
  \brief Unlinks an effect, releases its descriptors and frees it.
  \param apEffect  The effect (NULL is ignored); it is released even when it was not in the list.
*/
// 0x831D73D8
void cLionLightEffectManager::EffectDestroy(cLionLightEffect *apEffect)
{
    if (apEffect == NULL)
    {
        return;
    }

    // The walk also stops at an effect linked to itself, which is then the one unlinked.
    if (mpEffects != NULL)
    {
        cLionLightEffect **ppLink = &mpEffects;
        cLionLightEffect *pLinked;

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

    apEffect->DeInit();
    mpAllocator->Free(apEffect, 0);
}

/**
  \brief Creates an effect named "clone" of a definition, with copies of all the descriptors of another.
  \param apSource      The effect to copy.
  \param apDefinition  The definition the copy belongs to.
  \return              The copy, or NULL when apSource is NULL.
*/
// 0x831D7498
cLionLightEffect *cLionLightEffectManager::EffectClone(cLionLightEffect *apSource, cLionEffectDefinition *apDefinition)
{
    cLionLightEffect *pClone = NULL;

    if (apSource != NULL)
    {
        pClone = EffectCreate("clone", apDefinition);

        for (const cLionLightDescriptor *pDescriptor = apSource->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            pClone->DescriptorClone(pDescriptor);
        }
    }

    return pClone;
}

/**
  \brief Looks an effect up by name: not implemented in this build.
  \param apName  The effect's name (hashed, the hash is unused).
  \return        Always NULL.
*/
// 0x831D7518
cLionLightEffect *cLionLightEffectManager::GetpEffect(const char *apName)
{
    if (apName != NULL)
    {
        ELFHASH::BuildHash(apName, 0);
    }

    return NULL;
}

/**
  \brief Nothing to do: lights play through BindingsAttach.
*/
// 0x831D7550
void cLionLightEffectManager::DefinitionAttach(cLionEffectDefinition *apDefinition)
{
}

// 0x831D7558
void cLionLightEffectManager::DefinitionRemove(cLionEffectDefinition *apDefinition)
{
}

/**
  \brief Starts playing a light effect for a bindings: a new emitter, with an unregistered container
         per descriptor, at the head of the emitter list.
  \param apEffect    The effect (NULL, or one without descriptors, does nothing).
  \param apBindings  The bindings (NULL does nothing).
*/
// 0x831D7560
void cLionLightEffectManager::BindingsAttach(cLionLightEffect *apEffect, cLionBindings *apBindings)
{
    if (apEffect == NULL || apBindings == NULL || apEffect->mDescriptorCount == 0)
    {
        return;
    }

#line 302 // the binary's allocation line
    cLionLightEmitter *pEmitter = static_cast<cLionLightEmitter *>(mpAllocator->Alloc(sizeof(cLionLightEmitter), __FILE__, __LINE__));

    if (pEmitter != NULL)
    {
        pEmitter->Init();
#line 306 // the binary's allocation line
        pEmitter->mpContainers = static_cast<cLionLightContainer *>(mpAllocator->Alloc(apEffect->mDescriptorCount * sizeof(cLionLightContainer), __FILE__, __LINE__));

        if (pEmitter->mpContainers != NULL)
        {
            for (unsigned int index = 0; index < apEffect->mDescriptorCount; ++index)
            {
                pEmitter->mpContainers[index].Init();
            }
        }

        pEmitter->mpEffect = apEffect;
        pEmitter->mpBindings = apBindings;
        pEmitter->mpNext = mpEmitters;
        mpEmitters = pEmitter;
    }
}

/**
  \brief Stops playing a light effect for a bindings: its registered lights are unregistered (when there
         is a renderer) and its emitter freed.
  \param apEffect    The effect.
  \param apBindings  The bindings (NULL, or a NULL effect, does nothing).
*/
// 0x831D7660
void cLionLightEffectManager::BindingsRemove(cLionLightEffect *apEffect, cLionBindings *apBindings)
{
    iParticleRender *pRenderer = cParticleRender::GetMe()->GetpRenderer();

    if (apEffect == NULL || apBindings == NULL)
    {
        return;
    }

    cLionLightEmitter **ppLink = &mpEmitters;
    cLionLightEmitter *pEmitter = mpEmitters;

    while (pEmitter != NULL)
    {
        cLionLightEmitter *pNext = pEmitter->mpNext;

        if (pEmitter->mpEffect == apEffect && pEmitter->mpBindings == apBindings)
        {
            if (pRenderer != NULL)
            {
                cLionLightDescriptor *pDescriptor = pEmitter->mpEffect->mpDescriptors;

                for (unsigned int index = 0; index < apEffect->mDescriptorCount; ++index)
                {
                    if (pEmitter->mpContainers[index].IsRegistered())
                    {
                        pRenderer->LightUnRegister(pEmitter->mpContainers[index].mHandle, pDescriptor->mType);
                    }

                    pDescriptor = pDescriptor->mpNext;
                }
            }

            mpAllocator->Free(pEmitter->mpContainers, 0);
            mpAllocator->Free(pEmitter, 0);
            *ppLink = pNext;
        }
        else
        {
            ppLink = &pEmitter->mpNext;
        }

        pEmitter = pNext;
    }
}
