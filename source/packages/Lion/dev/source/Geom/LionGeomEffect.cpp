// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomEffect: the list of geometry descriptors of a Lion effect definition.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the allocations sit on the lines the binary passes).
/// LionGeomEffect.obj also emitted the inline cLionGeomEffectManager::GetpAllocator (0x831E4190) first.

#include "liongeomeffect.h"
#include "liongeomdescriptor.h"
#include "liongeomeffectmanager.h"
#include "liongeompluginmanager.h"
#include "ext-include/common/elfhash.h"
#include "ext-include/coreallocator/itaggedallocator.h"

/**
  \brief Starts an empty effect.
  \param apName  The effect's name (only its hash is kept).
*/
// 0x831E4198
void cLionGeomEffect::Init(const char *apName)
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
// 0x831E41E8
void cLionGeomEffect::DeInit()
{
    cLionGeomDescriptor *pDescriptor = mpDescriptors;

    while (pDescriptor != NULL)
    {
        cLionGeomDescriptor *pNext = pDescriptor->mpNext;

        pDescriptor->DeInit();
        cLionGeomEffectManager::GetMe()->GetpAllocator()->Free(pDescriptor, 0);
        pDescriptor = pNext;
    }

    mpDescriptors = NULL;
}

/**
  \brief Appends a new descriptor of the named shape.
  \param apPluginName  Name of the geometry plugin (shape) the descriptor uses; an unknown name gives a
                       descriptor without a plugin.
  \return              The descriptor, or NULL when the allocation failed.
*/
// 0x831E4250
cLionGeomDescriptor *cLionGeomEffect::DescriptorAdd(const char *apPluginName)
{
#line 69 // the binary's allocation line (70)
    cLionGeomDescriptor *pDescriptor = static_cast<cLionGeomDescriptor *>(
        cLionGeomEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cLionGeomDescriptor), __FILE__, __LINE__));

    if (pDescriptor != NULL)
    {
        pDescriptor->Init(cLionGeomPluginManager::GetMe()->GetpPlugin(apPluginName));

        cLionGeomDescriptor **ppLink = &mpDescriptors;

        for (cLionGeomDescriptor *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            ppLink = &pLinked->mpNext;
        }

        *ppLink = pDescriptor;
        ++mDescriptorCount;
    }

    return pDescriptor;
}

/**
  \brief Appends a copy of a descriptor (cLionGeomDescriptor::CloneInit).
  \param apSource  Descriptor to copy.
  \return          The copy, or NULL when the allocation failed.
*/
// 0x831E42F0
cLionGeomDescriptor *cLionGeomEffect::DescriptorClone(const cLionGeomDescriptor *apSource)
{
#line 91 // the binary's allocation line (92)
    cLionGeomDescriptor *pDescriptor = static_cast<cLionGeomDescriptor *>(
        cLionGeomEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cLionGeomDescriptor), __FILE__, __LINE__));

    if (pDescriptor != NULL)
    {
        pDescriptor->CloneInit(apSource);

        cLionGeomDescriptor **ppLink = &mpDescriptors;

        for (cLionGeomDescriptor *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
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
// 0x831E4380
void cLionGeomEffect::DescriptorRemove(cLionGeomDescriptor *apDescriptor)
{
    if (apDescriptor == NULL)
    {
        return;
    }

    // The walk also stops at a descriptor linked to itself, which is then the one unlinked
    // (the same walk as cLionForceManager::DefinitionRemove).
    if (mpDescriptors != NULL)
    {
        cLionGeomDescriptor **ppLink = &mpDescriptors;
        cLionGeomDescriptor *pLinked;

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
    cLionGeomEffectManager::GetMe()->GetpAllocator()->Free(apDescriptor, 0);
    --mDescriptorCount;
}

/**
  \brief Longest duration of the effect's descriptors: not implemented for geometry.
  \return  Always 0.
*/
// 0x831E4450
float cLionGeomEffect::GetDurationMax() const
{
    return 0.0f;
}
