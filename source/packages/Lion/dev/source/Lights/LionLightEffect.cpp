// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightEffect: the list of light descriptors of a Lion effect definition.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the allocations sit on the lines the binary passes).
/// LionLightEffect.obj also emitted the inline cLionLightEffectManager::GetpAllocator (0x831E3EC0) first.

#include "lionlighteffect.h"
#include "lionlightdescriptor.h"
#include "lionlighteffectmanager.h"
#include "ext-include/common/elfhash.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>

/**
  \brief Starts an empty effect.
  \param apName  The effect's name (only its hash is kept).
*/
// 0x831E3EC8
void cLionLightEffect::Init(const char *apName)
{
    mHash = ELFHASH::BuildHash(apName, 0);
    mFlags = 0;
    mDescriptorCount = 0;
    mpDescriptors = NULL;
    mpDefinition = NULL;
    mpNext = NULL;
}

/**
  \brief Releases every descriptor.
         The descriptor count is left as it was.
*/
// 0x831E3F18
void cLionLightEffect::DeInit()
{
    cLionLightDescriptor *pDescriptor = mpDescriptors;

    while (pDescriptor != NULL)
    {
        cLionLightDescriptor *pNext = pDescriptor->mpNext;

        pDescriptor->DeInit();
        cLionLightEffectManager::GetMe()->GetpAllocator()->Free(pDescriptor, 0);
        pDescriptor = pNext;
    }

    mpDescriptors = NULL;
}

/**
  \brief Appends a new descriptor (cLionLightDescriptor::Init).
  \return  The descriptor, or NULL when the allocation failed.
*/
// 0x831E3F80
cLionLightDescriptor *cLionLightEffect::DescriptorAdd()
{
#line 74 // the binary's allocation line
    cLionLightDescriptor *pDescriptor = static_cast<cLionLightDescriptor *>(cLionLightEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cLionLightDescriptor), __FILE__, __LINE__));

    if (pDescriptor != NULL)
    {
        pDescriptor->Init();

        cLionLightDescriptor **ppLink = &mpDescriptors;

        for (cLionLightDescriptor *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            ppLink = &pLinked->mpNext;
        }

        *ppLink = pDescriptor;
        ++mDescriptorCount;
    }

    return pDescriptor;
}

/**
  \brief Appends a copy of a descriptor (cLionLightDescriptor::CloneInit).
  \param apSource  Descriptor to copy.
  \return          The copy, or NULL when the allocation failed.
*/
// 0x831E4020
cLionLightDescriptor *cLionLightEffect::DescriptorClone(const cLionLightDescriptor *apSource)
{
#line 96 // the binary's allocation line
    cLionLightDescriptor *pDescriptor = static_cast<cLionLightDescriptor *>(cLionLightEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cLionLightDescriptor), __FILE__, __LINE__));

    if (pDescriptor != NULL)
    {
        pDescriptor->CloneInit(apSource);

        cLionLightDescriptor **ppLink = &mpDescriptors;

        for (cLionLightDescriptor *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            ppLink = &pLinked->mpNext;
        }

        *ppLink = pDescriptor;
        ++mDescriptorCount;
    }

    return pDescriptor;
}

/**
  \brief Unlinks a descriptor and releases it.
         The descriptor is released and counted off even when it was not in the list.
  \param apDescriptor  The descriptor (NULL is ignored).
*/
// 0x831E40B0
void cLionLightEffect::DescriptorRemove(cLionLightDescriptor *apDescriptor)
{
    if (apDescriptor == NULL)
    {
        return;
    }

    // The walk also stops at a descriptor linked to itself, which is then the one unlinked.
    if (mpDescriptors != NULL)
    {
        cLionLightDescriptor **ppLink = &mpDescriptors;
        cLionLightDescriptor *pLinked;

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
    cLionLightEffectManager::GetMe()->GetpAllocator()->Free(apDescriptor, 0);
    --mDescriptorCount;
}

/**
  \brief Longest duration of the effect's descriptors: not implemented for lights.
  \return  Always 0.
*/
// 0x831E4180
float cLionLightEffect::GetDurationMax() const
{
    return 0.0f;
}
