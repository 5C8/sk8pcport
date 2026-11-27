// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomEffectManager: creates the Lion geometry effects and renders the attached descriptors.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the allocation sits on the line the binary passes).
/// LionGeomEffectManager.obj also emitted the inline cVector constructor (0x831D59C0) and the
/// compiler-generated sLionGeomDesTransform constructor (0x831D59F8, for Render's local).

#include "liongeomeffectmanager.h"
#include "liongeombehaviour.h"
#include "liongeomdescriptor.h"
#include "liongeomeffect.h"
#include "lioneffect.h"
#include "ext-include/common/elfhash.h"
#include "ext-include/coreallocator/itaggedallocator.h"

// The map puts the singleton in LionGeomEffectManager.obj.
cLionGeomEffectManager cLionGeomEffectManager::mSingleton;

/**
  \brief Starts the manager with no effects and empty render groups.
  \param apAllocator  Allocator of the effects.
*/
// 0x831D59C8
void cLionGeomEffectManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpEffects = NULL;

    for (unsigned int group = 0; group < eRENDER_GROUP_COUNT; ++group)
    {
        mpDescriptors[group] = NULL;
    }
}

// 0x831D59F0
void cLionGeomEffectManager::AppDeInit()
{
}

/**
  \brief Allocates an empty effect and puts it at the head of the effect list.
  \param apName  The effect's name.
  \return        The effect, or NULL when the allocation failed.
*/
// 0x831D5A00
cLionGeomEffect *cLionGeomEffectManager::EffectCreate(const char *apName)
{
#line 112 // the binary's allocation line
    cLionGeomEffect *pEffect = static_cast<cLionGeomEffect *>(mpAllocator->Alloc(sizeof(cLionGeomEffect), __FILE__, __LINE__));

    if (pEffect != NULL)
    {
        pEffect->Init(apName);
        pEffect->mpNext = mpEffects;
        mpEffects = pEffect;
    }

    return pEffect;
}

/**
  \brief Unlinks an effect and frees it.

         Only the first descriptor's memory is freed, and without cLionGeomEffect::DeInit: the
         descriptors' own allocations (behaviours, material) are not released here.

  \param apEffect  The effect (must not be NULL).
*/
// 0x831D5A68
void cLionGeomEffectManager::EffectDestroy(cLionGeomEffect *apEffect)
{
    cLionGeomEffect **ppLink = &mpEffects;
    cLionGeomEffect *pEffect = *ppLink;

    while (pEffect != NULL && pEffect != apEffect)
    {
        ppLink = &pEffect->mpNext;
        pEffect = *ppLink;
    }

    if (pEffect != NULL)
    {
        *ppLink = pEffect->mpNext;
    }

    mpAllocator->Free(apEffect->mpDescriptors, 0);
    mpAllocator->Free(apEffect, 0);
}

/**
  \brief Creates an effect named "clone" with copies of all the descriptors of another.
  \param apSource  The effect to copy.
  \return          The copy, or NULL when apSource is NULL.
*/
// 0x831D5B10
cLionGeomEffect *cLionGeomEffectManager::EffectClone(cLionGeomEffect *apSource)
{
    cLionGeomEffect *pClone = NULL;

    if (apSource != NULL)
    {
        pClone = EffectCreate("clone");

        for (const cLionGeomDescriptor *pDescriptor = apSource->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            pClone->DescriptorClone(pDescriptor);
        }
    }

    return pClone;
}

/**
  \brief Adds the geometry descriptors of a definition to the render group lists.

         The descriptors are walked as an array of mDescriptorCount entries from mpDescriptors (not
         through mpNext, which this overwrites with the render group link). A descriptor's group is
         clamped to the last one.

  \param apDefinition  The definition (NULL, or one without geometry, does nothing).
*/
// 0x831D5B90
void cLionGeomEffectManager::DefinitionAttach(cLionEffectDefinition *apDefinition)
{
    if (apDefinition == NULL)
    {
        return;
    }

    cLionGeomEffect *pEffect = apDefinition->mpGeom;

    if (pEffect == NULL)
    {
        return;
    }

    for (unsigned int index = 0; index < pEffect->mDescriptorCount; ++index)
    {
        cLionGeomDescriptor *pDescriptor = &pEffect->mpDescriptors[index];

        if (pDescriptor->mRenderGroup >= eRENDER_GROUP_COUNT)
        {
            pDescriptor->mRenderGroup = eRENDER_GROUP_COUNT - 1;
        }

        pDescriptor->mpDef = apDefinition;
        pDescriptor->mpNext = mpDescriptors[pDescriptor->mRenderGroup];
        mpDescriptors[pDescriptor->mRenderGroup] = pDescriptor;
    }
}

/**
  \brief Removes the geometry descriptors of a definition from the render group lists.
  \param apDefinition  The definition (NULL, or one without geometry, does nothing); its descriptors
                       are walked as an array, as in DefinitionAttach.
*/
// 0x831D5C08
void cLionGeomEffectManager::DefinitionRemove(cLionEffectDefinition *apDefinition)
{
    if (apDefinition == NULL)
    {
        return;
    }

    cLionGeomEffect *pEffect = apDefinition->mpGeom;

    if (pEffect == NULL)
    {
        return;
    }

    for (unsigned int index = 0; index < pEffect->mDescriptorCount; ++index)
    {
        cLionGeomDescriptor *pDescriptor = &pEffect->mpDescriptors[index];
        cLionGeomDescriptor **ppLink = &mpDescriptors[pDescriptor->mRenderGroup];
        cLionGeomDescriptor *pLinked = *ppLink;

        while (pLinked != NULL && pLinked != pDescriptor)
        {
            ppLink = &pLinked->mpNext;
            pLinked = *ppLink;
        }

        if (pLinked != NULL)
        {
            *ppLink = pLinked->mpNext;
        }
    }
}

/**
  \brief Looks an effect up by name: not implemented in this build.
  \param apName  The effect's name (hashed, the hash is unused).
  \return        Always NULL.
*/
// 0x831D5C98
cLionGeomEffect *cLionGeomEffectManager::GetpEffect(const char *apName)
{
    if (apName != NULL)
    {
        ELFHASH::BuildHash(apName, 0);
    }

    return NULL;
}

/**
  \brief Updates and draws the attached descriptors of a range of render groups.
  \param aTime        Current time.
  \param aFirstGroup  First render group drawn.
  \param aLastGroup   Last render group drawn (inclusive; nothing is drawn when below aFirstGroup).
  \param aWorldIndex  Only the definitions' bindings of this world are drawn.
*/
// 0x831D5CD0
void cLionGeomEffectManager::Render(const cTime &aTime, unsigned int aFirstGroup, unsigned int aLastGroup, unsigned int aWorldIndex)
{
    sLionGeomDesTransform transform;

    for (unsigned int group = aFirstGroup; group <= aLastGroup; ++group)
    {
        for (cLionGeomDescriptor *pDescriptor = mpDescriptors[group]; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            if (pDescriptor->mpDef == NULL)
            {
                continue;
            }

            // One draw per instance (bindings) of the definition in this world.
            for (cLionBindings *pBindings = pDescriptor->mpDef->mpBindings; pBindings != NULL; pBindings = pBindings->mpNext)
            {
                if (pBindings->mWorldIndex == aWorldIndex && pDescriptor->Update(aTime, *pBindings, &transform))
                {
                    pDescriptor->mpBehaviour->Render(pDescriptor, &transform, pBindings);
                }
            }
        }
    }
}
