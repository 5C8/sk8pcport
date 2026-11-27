// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionParticleEffectManager: the pool of Lion particle effects, and the link between effect definitions,
/// their descriptors and the emitter manager.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "lionparticleeffectmanager.h"
#include "lionbindings.h"
#include "lionblockalloc.h"
#include "lioneffect.h"
#include "lionparticleeffect.h"
#include "particledescriptor.h"
#include "particleemittermanager.h"
#include "ext-include/common/elfhash.h"

// The map puts the singleton in LionParticleEffectManager.obj.
cLionParticleEffectManager cLionParticleEffectManager::mSingleton;

/**
  \brief Allocates the effect pool and clears the effect list and the render groups.
  \param apAllocator   The allocator.
  \param aEffectCount  Effects the pool holds.
*/
// 0x831CFF00
void cLionParticleEffectManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, const unsigned int aEffectCount)
{
    mpAllocator = apAllocator;
    mAllocator.Init(apAllocator, sizeof(cLionParticleEffect), aEffectCount);
    mpEffects = NULL;

    for (unsigned int group = 0; group < eRENDERGROUP_LIMIT; ++group)
    {
        mpEffectGroups[group] = NULL;
    }
}

// 0x831CFF60
void cLionParticleEffectManager::AppDeInit()
{
    mAllocator.DeInit();
}

/**
  \brief Walks the descriptors of the render groups aFirstGroup..aLastGroup and the bindings of their
         definitions. Nothing is drawn: the shipped library's walk has an empty body (whatever it did was
         compiled out).
  \param aTime        Render time (unused).
  \param aFirstGroup  First render group.
  \param aLastGroup   Last render group (inclusive).
*/
// 0x831CFF68
void cLionParticleEffectManager::Render(const cTime &aTime, const unsigned int aFirstGroup, const unsigned int aLastGroup)
{
    for (unsigned int group = aFirstGroup; group <= aLastGroup; ++group)
    {
        for (cParticleDescriptor *pDescriptor = mpEffectGroups[group]; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            cLionEffectDefinition *pDefinition = pDescriptor->mpDef;

            if (pDefinition != NULL)
            {
                for (cLionBindings *pBindings = pDefinition->mpBindings; pBindings != NULL; pBindings = pBindings->GetpNext())
                {
                }
            }
        }
    }
}

/**
  \brief Takes an effect from the pool, initialises it and puts it at the head of the effect list.
  \param apName  The effect's name.
  \return        The effect, or NULL when the pool is exhausted.
*/
// 0x831CFFD8
cLionParticleEffect *cLionParticleEffectManager::EffectCreate(const char *apName)
{
    cLionParticleEffect *pEffect = static_cast<cLionParticleEffect *>(mAllocator.Alloc());

    if (pEffect != NULL)
    {
        pEffect->Init(apName);
        pEffect->mpNext = mpEffects;
        mpEffects = pEffect;
    }

    return pEffect;
}

/**
  \brief Unlinks an effect from the effect list, releases its descriptors and returns it to the pool.
  \param apEffect  The effect (NULL is ignored).
*/
// 0x831D0020
void cLionParticleEffectManager::EffectDestroy(cLionParticleEffect *apEffect)
{
    if (apEffect == NULL)
    {
        return;
    }

    cLionParticleEffect **ppLink = &mpEffects;
    cLionParticleEffect *pEffect = *ppLink;

    while (pEffect != NULL && pEffect != apEffect)
    {
        ppLink = &pEffect->mpNext;
        pEffect = *ppLink;
    }

    if (pEffect != NULL)
    {
        *ppLink = pEffect->mpNext;
    }

    apEffect->DeInit();
    mAllocator.DeAlloc(apEffect);
}

/**
  \brief Creates a copy of an effect with copies of all its descriptors.
  \param apSource  The effect to copy.
  \return          The copy (NULL when apSource is NULL or the pool is exhausted; the descriptors are cloned
                   onto the result either way).
*/
// 0x831D00B0
cLionParticleEffect *cLionParticleEffectManager::EffectClone(const cLionParticleEffect *apSource)
{
    cLionParticleEffect *pClone = NULL;

    if (apSource != NULL)
    {
        pClone = EffectCreate("clone");

        for (const cParticleDescriptor *pDescriptor = apSource->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            pClone->DescriptorClone(pDescriptor);
        }
    }

    return pClone;
}

/**
  \brief Points every descriptor of a definition's particle effect back at the definition.
  \param apDefinition  The definition (NULL, or one without particles, is ignored).
*/
// 0x831D0130
void cLionParticleEffectManager::DefinitionAttach(cLionEffectDefinition *apDefinition)
{
    if (apDefinition != NULL && apDefinition->mpParticles != NULL)
    {
        for (cParticleDescriptor *pDescriptor = apDefinition->mpParticles->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            pDescriptor->mpDef = apDefinition;
        }
    }
}

/**
  \brief Unregisters every descriptor of a definition's particle effect from the emitter manager.
  \param apDefinition  The definition (NULL, or one without particles, is ignored).
*/
// 0x831D0168
void cLionParticleEffectManager::DefinitionRemove(cLionEffectDefinition *apDefinition)
{
    if (apDefinition != NULL && apDefinition->mpParticles != NULL)
    {
        for (cParticleDescriptor *pDescriptor = apDefinition->mpParticles->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            cParticleEmitterManager::GetMe()->UnRegisterDescriptor(pDescriptor);
        }
    }
}

/**
  \brief Starts emitters for every enabled descriptor of an effect, bound to a set of bindings.
  \param apEffect    The effect (NULL is ignored).
  \param apBindings  What the emitters are bound to.
*/
// 0x831D01D8
void cLionParticleEffectManager::BindingsAttach(cLionParticleEffect *apEffect, cLionBindings *apBindings)
{
    if (apEffect != NULL)
    {
        for (cParticleDescriptor *pDescriptor = apEffect->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            if (!(pDescriptor->mFlags & cParticleDescriptor::eDO_DISABLED))
            {
                cParticleEmitterManager::GetMe()->Register(pDescriptor, apBindings);
            }
        }
    }
}

/**
  \brief Stops the emitters of every descriptor of an effect for a set of bindings.
  \param apEffect        The effect (NULL is ignored).
  \param apBindings      The bindings the emitters were started with.
  \param apBindingsNext  Passed through to cParticleEmitterManager::UnRegister.
*/
// 0x831D0238
void cLionParticleEffectManager::BindingsRemove(cLionParticleEffect *apEffect, cLionBindings *apBindings, cLionBindings *apBindingsNext)
{
    if (apEffect != NULL)
    {
        for (cParticleDescriptor *pDescriptor = apEffect->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            cParticleEmitterManager::GetMe()->UnRegister(pDescriptor, apBindings, apBindingsNext);
        }
    }
}

/**
  \brief Looks an effect up by name. In the shipped library only the name's hash is computed: the search
         itself is gone and the result is always NULL.
  \param apName  The effect's name.
  \return        NULL.
*/
// 0x831D0290
cLionParticleEffect *cLionParticleEffectManager::GetpEffect(const char *apName)
{
    if (apName != NULL)
    {
        ELFHASH::BuildHash(apName, 0);
    }

    return NULL;
}
