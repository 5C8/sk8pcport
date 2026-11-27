// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProEffectManager: creates the Lion post-processing effects and renders the attached
/// descriptors through one render stack per view.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the allocations sit on the lines the binary passes).
/// LionPostProEffectManager.obj also emitted, first, the inlines Render uses: cVector::Dot, Sub and
/// Length, cMatrix's constructor and assignment, cLionBindings::GetpScaler, cParticleScaler::GetScale,
/// cParticleRender::GetpRenderer and GetMe (0x831D6248..0x831D6370).

#include "lionpostproeffectmanager.h"
#include "lionpostprodescriptor.h"
#include "lionpostproeffect.h"
#include "lionpostprorenderstack.h"
#include "lionbindings.h"
#include "lioneffect.h"
#include "particlelocator.h"
#include "particlescalermanager.h"
#include "particlerender/particlerender.h"
#include "ext-include/common/elfhash.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>

// The map puts the singleton in LionPostProEffectManager.obj.
cLionPostProEffectManager cLionPostProEffectManager::mSingleton;

/**
  \brief Starts the manager with no effects and empty render groups, and allocates the render stacks.
  \param apAllocator  Allocator of the effects and render stacks.
  \param aViewCount   Number of views (one render stack each).
*/
// 0x831D6380
void cLionPostProEffectManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, unsigned int aViewCount)
{
    mpAllocator = apAllocator;
    mpEffects = NULL;

    for (unsigned int group = 0; group < kRENDER_GROUP_COUNT; ++group)
    {
        mpRenderGroups[group] = NULL;
    }

#line 48 // the binary's allocation line
    mpRenderStacks = static_cast<cLionPostProRenderStack *>(mpAllocator->Alloc(aViewCount * sizeof(cLionPostProRenderStack), __FILE__, __LINE__));
}

// 0x831D63F8
void cLionPostProEffectManager::AppDeInit()
{
    mpAllocator->Free(mpRenderStacks, 0);
}

/**
  \brief Renders a range of render groups for one view: per group, the active descriptors of every
         attached definition instance of the view go into the view's render stack, which then mixes
         and renders them.
  \param aTime        Current time.
  \param aFirstGroup  First render group drawn.
  \param aLastGroup   Last render group drawn (inclusive; nothing is drawn when below aFirstGroup).
  \param aViewIndex   The view: its render stack, and the world index of the bindings drawn.
*/
// 0x831D6418
void cLionPostProEffectManager::Render(const cTime &aTime, unsigned int aFirstGroup, unsigned int aLastGroup, unsigned int aViewIndex)
{
    cMatrix camera;

    camera = cParticleRender::GetMe()->GetpRenderer()->GetCameraMatrix();

    for (unsigned int group = aFirstGroup; group <= aLastGroup; ++group)
    {
        mpRenderStacks[aViewIndex].Init();

        for (cLionPostProDescriptor *pDescriptor = mpRenderGroups[group]; pDescriptor != NULL; pDescriptor = pDescriptor->mpRenderNext)
        {
            if (pDescriptor->mpDefinition == NULL)
            {
                continue;
            }

            for (cLionBindings *pBindings = pDescriptor->mpDefinition->mpBindings; pBindings != NULL; pBindings = pBindings->mpNext)
            {
                float fade;
                float blend;

                if (pBindings->mWorldIndex == aViewIndex && pDescriptor->Update(aTime, pBindings, fade, blend) != 0)
                {
                    // Distance from the camera to the instance's locator.
                    cVector offset;

                    offset.Sub(pBindings->mpLocator->GetMat().wa, camera.wa);
                    mpRenderStacks[aViewIndex].Add(pDescriptor, pBindings, blend, offset.Length(), fade, pBindings->GetpScaler()->GetScale());
                }
            }
        }

        mpRenderStacks[aViewIndex].Render();
    }
}

/**
  \brief Allocates an empty effect and puts it at the head of the effect list.
  \param apName  The effect's name.
  \return        The effect, or NULL when the allocation failed.
*/
// 0x831D6590
cLionPostProEffect *cLionPostProEffectManager::EffectCreate(const char *apName)
{
#line 129 // the binary's allocation line
    cLionPostProEffect *pEffect = static_cast<cLionPostProEffect *>(mpAllocator->Alloc(sizeof(cLionPostProEffect), __FILE__, __LINE__));

    if (pEffect != NULL)
    {
        pEffect->Init(apName);
        pEffect->mpNext = mpEffects;
        mpEffects = pEffect;
    }

    return pEffect;
}

/**
  \brief Unlinks an effect, releases its descriptors and frees it.
  \param apEffect  The effect (NULL is ignored); it is released even when it was not in the list.
*/
// 0x831D65F8
void cLionPostProEffectManager::EffectDestroy(cLionPostProEffect *apEffect)
{
    if (apEffect == NULL)
    {
        return;
    }

    // The walk also stops at an effect linked to itself, which is then the one unlinked.
    if (mpEffects != NULL)
    {
        cLionPostProEffect **ppLink = &mpEffects;
        cLionPostProEffect *pLinked;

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
  \brief Creates an effect named "clone" with copies of all the descriptors of another.
  \param apSource  The effect to copy.
  \return          The copy, or NULL when apSource is NULL.
*/
// 0x831D66B8
cLionPostProEffect *cLionPostProEffectManager::EffectClone(const cLionPostProEffect *apSource)
{
    cLionPostProEffect *pClone = NULL;

    if (apSource != NULL)
    {
        pClone = EffectCreate("clone");

        for (const cLionPostProDescriptor *pDescriptor = apSource->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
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
// 0x831D6738
cLionPostProEffect *cLionPostProEffectManager::GetpEffect(const char *apName)
{
    if (apName != NULL)
    {
        ELFHASH::BuildHash(apName, 0);
    }

    return NULL;
}

/**
  \brief Adds the post-processing descriptors of a definition to the render group lists.
         A descriptor's group is clamped to the last one.
  \param apDefinition  The definition (NULL, or one without post-processing, does nothing).
*/
// 0x831D6770
void cLionPostProEffectManager::DefinitionAttach(cLionEffectDefinition *apDefinition)
{
    if (apDefinition == NULL)
    {
        return;
    }

    cLionPostProEffect *pEffect = apDefinition->mpPostPro;

    if (pEffect == NULL)
    {
        return;
    }

    cLionPostProDescriptor *pDescriptor = pEffect->mpDescriptors;

    while (pDescriptor != NULL)
    {
        cLionPostProDescriptor *pNext = pDescriptor->mpNext;

        if (pDescriptor->mRenderGroup >= kRENDER_GROUP_COUNT)
        {
            pDescriptor->mRenderGroup = kRENDER_GROUP_COUNT - 1;
        }

        pDescriptor->mpDefinition = apDefinition;
        pDescriptor->mpRenderNext = mpRenderGroups[pDescriptor->mRenderGroup];
        mpRenderGroups[pDescriptor->mRenderGroup] = pDescriptor;
        pDescriptor = pNext;
    }
}

/**
  \brief Removes the post-processing descriptors of a definition from the render group lists.
  \param apDefinition  The definition (NULL, or one without post-processing, does nothing).
*/
// 0x831D67D8
void cLionPostProEffectManager::DefinitionRemove(cLionEffectDefinition *apDefinition)
{
    if (apDefinition == NULL)
    {
        return;
    }

    cLionPostProEffect *pEffect = apDefinition->mpPostPro;

    if (pEffect == NULL)
    {
        return;
    }

    cLionPostProDescriptor *pDescriptor = pEffect->mpDescriptors;

    while (pDescriptor != NULL)
    {
        cLionPostProDescriptor *pNext = pDescriptor->mpNext;

        // The walk also stops at a descriptor linked to itself, which is then the one unlinked.
        if (mpRenderGroups[pDescriptor->mRenderGroup] != NULL)
        {
            cLionPostProDescriptor **ppLink = &mpRenderGroups[pDescriptor->mRenderGroup];
            cLionPostProDescriptor *pLinked;

            for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
            {
                if (pLinked == pDescriptor || pLinked->mpRenderNext == pLinked)
                {
                    break;
                }

                ppLink = &pLinked->mpRenderNext;
            }

            if (pLinked != NULL)
            {
                *ppLink = pLinked->mpRenderNext;
                pLinked->mpRenderNext = NULL;
            }
        }

        pDescriptor = pNext;
    }
}
