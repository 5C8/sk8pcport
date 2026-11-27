// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProEffect: the list of post-processing descriptors of a Lion effect definition.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the allocations sit on the lines the binary passes).
/// LionPostProEffect.obj also emitted the inline cLionPostProEffectManager::GetpAllocator (0x831E4460) first.

#include "lionpostproeffect.h"
#include "lionpostprodescriptor.h"
#include "lionpostproeffectmanager.h"
#include "lionpostpropluginmanager.h"
#include "ext-include/common/elfhash.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>

/**
  \brief Starts an empty effect.
  \param apName  The effect's name (only its hash is kept).
*/
// 0x831E4468
void cLionPostProEffect::Init(const char *apName)
{
    mHash = ELFHASH::BuildHash(apName, 0);
    mFlags = 0;
    mDescriptorCount = 0;
    mRenderGroup = 0;
    mpDescriptors = NULL;
    mpNext = NULL;
}

/**
  \brief Releases every descriptor.
         The descriptor count is left as it was.
*/
// 0x831E44B8
void cLionPostProEffect::DeInit()
{
    cLionPostProDescriptor *pDescriptor = mpDescriptors;

    while (pDescriptor != NULL)
    {
        cLionPostProDescriptor *pNext = pDescriptor->mpNext;

        pDescriptor->DeInit();
        cLionPostProEffectManager::GetMe()->GetpAllocator()->Free(pDescriptor, 0);
        pDescriptor = pNext;
    }

    mpDescriptors = NULL;
}

/**
  \brief Appends a new descriptor using the named plugin.
  \param apPluginName  Name of the post-processing plugin; an unknown name gives a descriptor without one.
  \return              The descriptor, or NULL when the allocation failed.
*/
// 0x831E4520
cLionPostProDescriptor *cLionPostProEffect::DescriptorAdd(const char *apPluginName)
{
#line 75 // the binary's allocation line
    cLionPostProDescriptor *pDescriptor = static_cast<cLionPostProDescriptor *>(cLionPostProEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cLionPostProDescriptor), __FILE__, __LINE__));

    if (pDescriptor != NULL)
    {
        pDescriptor->Init(cLionPostProPluginManager::GetMe()->GetpPlugin(apPluginName));

        cLionPostProDescriptor **ppLink = &mpDescriptors;

        for (cLionPostProDescriptor *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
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
// 0x831E45C0
void cLionPostProEffect::DescriptorRemove(cLionPostProDescriptor *apDescriptor)
{
    if (apDescriptor == NULL)
    {
        return;
    }

    // The walk also stops at a descriptor linked to itself, which is then the one unlinked.
    if (mpDescriptors != NULL)
    {
        cLionPostProDescriptor **ppLink = &mpDescriptors;
        cLionPostProDescriptor *pLinked;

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
    cLionPostProEffectManager::GetMe()->GetpAllocator()->Free(apDescriptor, 0);
    --mDescriptorCount;
}

/**
  \brief Appends a copy of a descriptor (cLionPostProDescriptor::CloneInit).
  \param apSource  Descriptor to copy.
  \return          The copy, or NULL when the allocation failed.
*/
// 0x831E4690
cLionPostProDescriptor *cLionPostProEffect::DescriptorClone(const cLionPostProDescriptor *apSource)
{
#line 115 // the binary's allocation line
    cLionPostProDescriptor *pDescriptor = static_cast<cLionPostProDescriptor *>(cLionPostProEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cLionPostProDescriptor), __FILE__, __LINE__));

    if (pDescriptor != NULL)
    {
        pDescriptor->CloneInit(apSource);

        cLionPostProDescriptor **ppLink = &mpDescriptors;

        for (cLionPostProDescriptor *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            ppLink = &pLinked->mpNext;
        }

        *ppLink = pDescriptor;
        ++mDescriptorCount;
    }

    return pDescriptor;
}

/**
  \brief Longest duration of the effect's descriptors: not implemented for post-processing.
  \return  Always 0.
*/
// 0x831E4720
float cLionPostProEffect::GetDurationMax() const
{
    return 0.0f;
}
