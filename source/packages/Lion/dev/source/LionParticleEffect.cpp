// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionParticleEffect: the list of particle descriptors (emitters) of a Lion effect definition.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "lionparticleeffect.h"
#include "lionparticleeffectmanager.h"
#include "particledescriptor.h"
#include "ext-include/common/elfhash.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>

// Descriptors of all particle effects (the map puts it in LionParticleEffect.obj).
int gLionParticleEffectDesCount = 0;

/**
  \brief Starts an empty effect.
  \param apName  The effect's name (only its hash is kept).
*/
// 0x831DEC50
void cLionParticleEffect::Init(const char *apName)
{
    mHash = ELFHASH::BuildHash(apName, 0);
    mFlags = 0;
    mRenderGroup = 0;
    mpDescriptors = NULL;
    mpNext = NULL;
}

/**
  \brief Releases every descriptor.

         The global descriptor count is left as it was.
*/
// 0x831DECA0
void cLionParticleEffect::DeInit()
{
    cParticleDescriptor *pDescriptor = mpDescriptors;

    while (pDescriptor != NULL)
    {
        cParticleDescriptor *pNext = pDescriptor->mpNext;

        pDescriptor->DeInit();
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(pDescriptor, 0);
        pDescriptor = pNext;
    }

    mpDescriptors = NULL;
}

/**
  \brief Appends a new descriptor.

         The global descriptor count goes up even when the allocation fails.

  \return  The descriptor, or NULL when the allocation failed.
*/
// 0x831DED08
cParticleDescriptor *cLionParticleEffect::DescriptorAdd()
{
    ++gLionParticleEffectDesCount;

    cParticleDescriptor *pDescriptor = static_cast<cParticleDescriptor *>(
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleDescriptor), "Lion::ParticleEffect::Descriptor::", 0, 16, 0));

    if (pDescriptor != NULL)
    {
        pDescriptor->Init();

        cParticleDescriptor **ppLink = &mpDescriptors;

        for (cParticleDescriptor *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            ppLink = &pLinked->mpNext;
        }

        *ppLink = pDescriptor;
    }

    return pDescriptor;
}

/**
  \brief Appends a copy of a descriptor (cParticleDescriptor::CloneInit).

         The global descriptor count goes up even when the allocation fails.

  \param apSource  Descriptor to copy.
  \return          The copy, or NULL when the allocation failed.
*/
// 0x831DEDB0
cParticleDescriptor *cLionParticleEffect::DescriptorClone(const cParticleDescriptor *apSource)
{
    ++gLionParticleEffectDesCount;

    cParticleDescriptor *pDescriptor = static_cast<cParticleDescriptor *>(
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleDescriptor), "Lion::ParticleEffect::Descriptor::", 0, 16, 0));

    if (pDescriptor != NULL)
    {
        pDescriptor->CloneInit(apSource, NULL);

        cParticleDescriptor **ppLink = &mpDescriptors;

        for (cParticleDescriptor *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            ppLink = &pLinked->mpNext;
        }

        *ppLink = pDescriptor;
    }

    return pDescriptor;
}

/**
  \brief Unlinks a descriptor and releases it.

         The descriptor is released and counted off even when it was not in the list.

  \param apDescriptor  The descriptor (NULL is ignored).
*/
// 0x831DEE50
void cLionParticleEffect::DescriptorRemove(cParticleDescriptor *apDescriptor)
{
    if (apDescriptor == NULL)
    {
        return;
    }

    --gLionParticleEffectDesCount;

    // The walk also stops at a descriptor linked to itself, which is then the one unlinked
    // (the same walk as cLionGeomEffect::DescriptorRemove).
    if (mpDescriptors != NULL)
    {
        cParticleDescriptor **ppLink = &mpDescriptors;
        cParticleDescriptor *pLinked;

        for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            if (pLinked == apDescriptor || pLinked->mpNext == pLinked)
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

    apDescriptor->DeInit();
    cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(apDescriptor, 0);
}

/**
  \brief Swaps a descriptor with the one before it (the first one stays).
  \param apDescriptor  The descriptor (NULL is ignored).
*/
// 0x831DEF20
void cLionParticleEffect::DescriptorMoveUp(cParticleDescriptor *apDescriptor)
{
    if (apDescriptor == NULL)
    {
        return;
    }

    cParticleDescriptor **ppLink = &mpDescriptors;

    for (cParticleDescriptor *pPrevious = *ppLink; pPrevious != NULL; pPrevious = *ppLink)
    {
        if (pPrevious->mpNext == apDescriptor)
        {
            *ppLink = apDescriptor;
            pPrevious->mpNext = apDescriptor->mpNext;
            apDescriptor->mpNext = pPrevious;
            return;
        }

        ppLink = &pPrevious->mpNext;
    }
}

/**
  \brief Swaps a descriptor with the one after it (the last one stays).
  \param apDescriptor  The descriptor (NULL is ignored).
*/
// 0x831DEF70
void cLionParticleEffect::DescriptorMoveDown(cParticleDescriptor *apDescriptor)
{
    if (apDescriptor == NULL)
    {
        return;
    }

    cParticleDescriptor *pNext = apDescriptor->mpNext;

    if (pNext == NULL)
    {
        return;
    }

    cParticleDescriptor **ppLink = &mpDescriptors;
    cParticleDescriptor *pLinked;

    for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
    {
        if (pLinked == apDescriptor)
        {
            break;
        }

        ppLink = &pLinked->mpNext;
    }

    if (pLinked != NULL)
    {
        *ppLink = pNext;
        apDescriptor->mpNext = pNext->mpNext;
        pNext->mpNext = apDescriptor;
    }
}

/**
  \brief Longest duration of the effect's descriptors.

         A negative (endless) duration wins: it is returned at once.

  \return  The longest duration, 0 without descriptors.
*/
// 0x831DEFD0
float cLionParticleEffect::GetDurationMax() const
{
    float durationMax = 0.0f;

    for (cParticleDescriptor *pDescriptor = mpDescriptors; pDescriptor != NULL && durationMax >= 0.0f;
         pDescriptor = pDescriptor->mpNext)
    {
        const float duration = pDescriptor->GetDurationMax();

        if (duration < 0.0f || durationMax <= duration)
        {
            durationMax = duration;
        }
    }

    return durationMax;
}

/**
  \brief Largest radius of the effect's descriptors.
  \return  The largest radius, 0 without descriptors.
*/
// 0x831DF050
float cLionParticleEffect::GetRadius() const
{
    float radiusMax = 0.0f;

    for (cParticleDescriptor *pDescriptor = mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
    {
        const float radius = pDescriptor->GetRadius();

        if (radiusMax <= radius)
        {
            radiusMax = radius;
        }
    }

    return radiusMax;
}

// 0x831DF0B8
int cLionParticleEffect::GetGlobalDescriptorsCount()
{
    return gLionParticleEffectDesCount;
}
