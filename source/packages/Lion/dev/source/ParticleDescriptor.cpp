// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleDescriptor: one emitter of a Lion particle effect: its timing, material, list of behaviours
/// (blended over the emitter's life) and child descriptors.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the definitions are in header order, the allocations on the
/// lines the binary passes).

#include "particledescriptor.h"
#include "particlebehaviour.h"
#include "particlematerial.h"
#include "lionparticleeffectmanager.h"
#include "lionsmallalloc.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>

/// cParticleDescriptor::mShape values of the ribbon shapes (eDO_RIBBON), as LionParticleParser.cpp's SHAPE
/// strings name them.
enum
{
    kDESCRIPTOR_SHAPE_RIBBON_QUAD = 5,
    kDESCRIPTOR_SHAPE_RIBBON_TILT = 6,
    kDESCRIPTOR_SHAPE_RIBBON_AXIS = 7
};

/// Duration GetDurationMax returns for an endless emitter.
#define PARTICLE_DURATION_INFINITE (-1.0f)

/// aFrom + (aTo - aFrom) * aWeight for floats (cParticleDescriptor::Lerp).
#define PARTICLE_DESCRIPTOR_LERP(aFrom, aTo, aWeight) (((aTo) - (aFrom)) * (aWeight) + (aFrom))

// Behaviours of all descriptors (the map puts it in ParticleDescriptor.obj; GetGlobalBehaviourCount).
int gParticleDescriptorBehCount = 0;

/**
  \brief Sets the defaults: an endless emitter living 1 second, repeating every second, no behaviours,
         material, name or links.
*/
// 0x831DDED0
void cParticleDescriptor::Init()
{
    mBlendLast = 0.0f;
    mBehaviourCount = 0;
    mEmitterLifeVariance = 0.0f;
    mEmitterLifeInfiniteFlag = 1;
    mPauseTime = 0.0f;
    mFlags = 0;
    mPauseTimeVariance = 0.0f;
    mLodGroup = 0;
    mRenderGroup = 0;
    mEmitterLifeBase = 1.0f;
    mShape = 0;
    mRepeatTime = 1.0f;
    mCollisionType = 0;
    mRepeatTimeVariance = 0.0f;
    mpBehaviour = NULL;
    mpBehaviours = NULL;
    mpBehaviourTemp = NULL;
    mpDef = NULL;
    mpMaterial = NULL;
    mpName = NULL;
    mpParent = NULL;
    mpChild = NULL;
    mpNext = NULL;
}

/**
  \brief Releases the child descriptors, behaviours, material and name, and unlinks the descriptor from
         its parent.
*/
// 0x831DE768
void cParticleDescriptor::DeInit()
{
    cParticleDescriptor *pChild = mpChild;

    while (pChild != NULL)
    {
        cParticleDescriptor *pNextChild = pChild->mpNext;

        pChild->DeInit();
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(pChild, 0);
        pChild = pNextChild;
    }

    mpChild = NULL;

    cParticleBehaviour *pBehaviour = mpBehaviours;

    while (pBehaviour != NULL)
    {
        --gParticleDescriptorBehCount;

        cParticleBehaviour *pNextBehaviour = pBehaviour->mpNext;

        pBehaviour->DeInit();
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(pBehaviour, 0);
        pBehaviour = pNextBehaviour;
    }

    mpBehaviours = NULL;

    // The scratch behaviour owns no wave forms or curves: it is freed without DeInit.
    if (mpBehaviourTemp != NULL)
    {
        --gParticleDescriptorBehCount;
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(mpBehaviourTemp, 0);
        mpBehaviourTemp = NULL;
    }

    MaterialRemove();

    if (mpName != NULL)
    {
        LionSmallAlloc::DeAlloc(mpName);
        mpName = NULL;
    }

    if (mpParent != NULL)
    {
        // The same walk as DescriptorRemove: it also stops at a descriptor linked to itself.
        if (mpParent->mpChild != NULL)
        {
            cParticleDescriptor **ppLink = &mpParent->mpChild;
            cParticleDescriptor *pLinked;

            for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
            {
                if (pLinked == this || pLinked->mpNext == pLinked)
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

        mpParent = NULL;
    }
}

/**
  \brief Makes the descriptor a copy of another, with its own copies of the material, behaviours and
         first child; without a source, the defaults.

         As shipped, whether the scratch behaviour, material, behaviours and child are copied depends on
         this descriptor's own pointers (operator= copies only the material pointer of those), not the
         source's.

  \param apSource  Descriptor to copy, or NULL.
  \param apParent  Parent of the copy.
*/
// 0x831DE910
void cParticleDescriptor::CloneInit(const cParticleDescriptor *apSource, cParticleDescriptor *apParent)
{
    if (apSource != NULL)
    {
        *this = *apSource;

        if (mpBehaviourTemp != NULL)
        {
#line 140 // the binary's allocation line
            mpBehaviourTemp = static_cast<cParticleBehaviour *>(cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleBehaviour), __FILE__, __LINE__));

            if (mpBehaviourTemp != NULL)
            {
                mpBehaviourTemp->Init();
                mpBehaviourTemp->Build();
            }
        }

        if (mpMaterial != NULL)
        {
#line 149 // the binary's allocation line
            mpMaterial = static_cast<cParticleMaterial *>(cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleMaterial), __FILE__, __LINE__));

            if (mpMaterial != NULL)
            {
                mpMaterial->CloneInit(apSource->mpMaterial);
            }
        }

        if (mpBehaviours != NULL)
        {
            mpBehaviours = NULL;

            for (const cParticleBehaviour *pSourceBehaviour = apSource->mpBehaviours; pSourceBehaviour != NULL; pSourceBehaviour = pSourceBehaviour->mpNext)
            {
                ++gParticleDescriptorBehCount;

#line 162 // the binary's allocation line
                cParticleBehaviour *pBehaviour = static_cast<cParticleBehaviour *>(cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleBehaviour), __FILE__, __LINE__));

                if (pBehaviour != NULL)
                {
                    pBehaviour->CloneInit(pSourceBehaviour);
                }

                cParticleBehaviour **ppLink = &mpBehaviours;

                for (cParticleBehaviour *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
                {
                    ppLink = &pLinked->mpNext;
                }

                *ppLink = pBehaviour;
            }
        }

        mpParent = apParent;
        mpNext = NULL;
        mpBehaviour = mpBehaviours;

        if (mpChild != NULL)
        {
#line 178 // the binary's allocation line
            cParticleDescriptor *pChild = static_cast<cParticleDescriptor *>(cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleDescriptor), __FILE__, __LINE__));

            // As shipped, the copy is made before the allocation is checked.
            pChild->CloneInit(apSource->mpChild, this);

            if (pChild != NULL)
            {
                pChild->mpNext = mpChild;
                mpChild = pChild;
            }
        }
    }
    else
    {
        Init();
    }
}

/**
  \brief Sets eDO_RIBBON from the shape.
*/
// 0x831DDF48
void cParticleDescriptor::Build()
{
    if (mShape == kDESCRIPTOR_SHAPE_RIBBON_QUAD || mShape == kDESCRIPTOR_SHAPE_RIBBON_TILT || mShape == kDESCRIPTOR_SHAPE_RIBBON_AXIS)
    {
        mFlags |= eDO_RIBBON;
    }
    else
    {
        mFlags &= ~eDO_RIBBON;
    }
}

/**
  \brief Longest time the emitter and its particles live: pause and emitter life (base + variance) plus
         the longest behaviour duration, plus the first child's duration.
  \return The duration in seconds, PARTICLE_DURATION_INFINITE (-1) for an endless emitter or child.
*/
// 0x831DDF88
float cParticleDescriptor::GetDurationMax() const
{
    float behaviourDuration = 0.0f;

    for (const cParticleBehaviour *pBehaviour = mpBehaviours; pBehaviour != NULL; pBehaviour = pBehaviour->mpNext)
    {
        const float duration = pBehaviour->GetDurationMax();

        behaviourDuration = (behaviourDuration > duration) ? behaviourDuration : duration;
    }

    float duration = (((mPauseTime + behaviourDuration) + mPauseTimeVariance) + mEmitterLifeBase) + mEmitterLifeVariance;

    if (mpChild != NULL)
    {
        const float childDuration = mpChild->GetDurationMax();

        // An endless child makes the descriptor endless.
        if (childDuration < 0.0f)
        {
            duration = childDuration;
        }
        else
        {
            duration = childDuration + duration;
        }
    }

    return mEmitterLifeInfiniteFlag ? PARTICLE_DURATION_INFINITE : duration;
}

/**
  \brief Largest radius of the behaviours.
  \return The radius, 0 without behaviours.
*/
// 0x831DE6F0
float cParticleDescriptor::GetRadius() const
{
    float radius = 0.0f;

    for (const cParticleBehaviour *pBehaviour = mpBehaviours; pBehaviour != NULL; pBehaviour = pBehaviour->mpNext)
    {
        radius = (radius > pBehaviour->mRadius) ? radius : pBehaviour->mRadius;
    }

    return radius;
}

/**
  \brief Blends the timing of two descriptors; flags, LOD group, shape, behaviour and material come from
         the first.
  \param apFrom   Descriptor at weight 0.
  \param apTo     Descriptor at weight 1.
  \param aWeight  Blend weight 0..1.
*/
// 0x831DE0C0
void cParticleDescriptor::Lerp(const cParticleDescriptor *apFrom, const cParticleDescriptor *apTo, const float aWeight)
{
    mPauseTime = PARTICLE_DESCRIPTOR_LERP(apFrom->mPauseTime, apTo->mPauseTime, aWeight);
    mPauseTimeVariance = PARTICLE_DESCRIPTOR_LERP(apFrom->mPauseTimeVariance, apTo->mPauseTimeVariance, aWeight);
    mRepeatTime = PARTICLE_DESCRIPTOR_LERP(apFrom->mRepeatTime, apTo->mRepeatTime, aWeight);
    mRepeatTimeVariance = PARTICLE_DESCRIPTOR_LERP(apFrom->mRepeatTimeVariance, apTo->mRepeatTimeVariance, aWeight);
    mEmitterLifeBase = PARTICLE_DESCRIPTOR_LERP(apFrom->mEmitterLifeBase, apTo->mEmitterLifeBase, aWeight);
    mEmitterLifeVariance = PARTICLE_DESCRIPTOR_LERP(apFrom->mEmitterLifeVariance, apTo->mEmitterLifeVariance, aWeight);
    mEmitterLifeInfiniteFlag = apFrom->mEmitterLifeInfiniteFlag;
    mFlags = apFrom->mFlags;
    mLodGroup = apFrom->mLodGroup;
    mShape = apFrom->mShape;
    mpBehaviour = apFrom->mpBehaviour;
    mpMaterial = apFrom->mpMaterial;
}

/**
  \brief Copies the timing, flags, LOD group, current behaviour and material pointer (not the lists,
         links or name).
  \param aSource  Descriptor to copy.
  \return         This descriptor.
*/
// 0x831DE060
cParticleDescriptor &cParticleDescriptor::operator=(const cParticleDescriptor &aSource)
{
    mEmitterLifeInfiniteFlag = aSource.mEmitterLifeInfiniteFlag;
    mEmitterLifeBase = aSource.mEmitterLifeBase;
    mEmitterLifeVariance = aSource.mEmitterLifeVariance;
    mFlags = aSource.mFlags;
    mPauseTime = aSource.mPauseTime;
    mPauseTimeVariance = aSource.mPauseTimeVariance;
    mRepeatTime = aSource.mRepeatTime;
    mRepeatTimeVariance = aSource.mRepeatTimeVariance;
    mLodGroup = aSource.mLodGroup;
    mpBehaviour = aSource.mpBehaviour;
    mpMaterial = aSource.mpMaterial;
    return *this;
}

/**
  \brief Appends a new behaviour; adding the second one also creates the scratch behaviour
         (mpBehaviourTemp) the emitter blends neighbouring behaviours into.

         As shipped, a failed allocation is still appended (as NULL) and counted.

  \return The behaviour, initialised, or NULL.
*/
// 0x831DE170
cParticleBehaviour *cParticleDescriptor::BehaviourAdd()
{
    if (mpBehaviours != NULL && mpBehaviourTemp == NULL)
    {
        ++gParticleDescriptorBehCount;

#line 340 // the binary's allocation line
        mpBehaviourTemp = static_cast<cParticleBehaviour *>(cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleBehaviour), __FILE__, __LINE__));

        if (mpBehaviourTemp != NULL)
        {
            mpBehaviourTemp->Init();
            mpBehaviourTemp->Build();
        }
    }

    ++gParticleDescriptorBehCount;

#line 350 // the binary's allocation line
    cParticleBehaviour *pBehaviour = static_cast<cParticleBehaviour *>(cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleBehaviour), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        pBehaviour->Init();
    }

    cParticleBehaviour **ppLink = &mpBehaviours;

    for (cParticleBehaviour *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
    {
        ppLink = &pLinked->mpNext;
    }

    *ppLink = pBehaviour;

    if (mpBehaviour == NULL)
    {
        mpBehaviour = pBehaviour;
    }

    ++mBehaviourCount;
    return pBehaviour;
}

/**
  \brief Unlinks a behaviour and releases it; the current behaviour falls back to the first.

         The behaviour is released even when it was not in the list; the global behaviour count is left
         as it was.

  \param apBehaviour  The behaviour (NULL is ignored).
*/
// 0x831DE278
void cParticleDescriptor::BehaviourRemove(cParticleBehaviour *apBehaviour)
{
    if (apBehaviour == NULL)
    {
        return;
    }

    // The walk also stops at a behaviour linked to itself, which is then the one unlinked.
    if (mpBehaviours != NULL)
    {
        cParticleBehaviour **ppLink = &mpBehaviours;
        cParticleBehaviour *pLinked;

        for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            if (pLinked == apBehaviour || pLinked->mpNext == pLinked)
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

    apBehaviour->DeInit();
    cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(apBehaviour, 0);

    if (mpBehaviour == apBehaviour)
    {
        mpBehaviour = mpBehaviours;
    }

    --mBehaviourCount;
}

/**
  \brief Swaps a behaviour with the one after it (the last one stays).
  \param apBehaviour  The behaviour (NULL is ignored).
*/
// 0x831DE348
void cParticleDescriptor::BehaviourMoveDown(cParticleBehaviour *apBehaviour)
{
    if (apBehaviour == NULL)
    {
        return;
    }

    cParticleBehaviour *pNext = apBehaviour->mpNext;

    if (pNext == NULL)
    {
        return;
    }

    cParticleBehaviour **ppLink = &mpBehaviours;
    cParticleBehaviour *pLinked;

    for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
    {
        if (pLinked == apBehaviour)
        {
            break;
        }

        ppLink = &pLinked->mpNext;
    }

    if (pLinked != NULL)
    {
        *ppLink = pNext;
        apBehaviour->mpNext = pNext->mpNext;
        pNext->mpNext = apBehaviour;
    }
}

/**
  \brief Swaps a behaviour with the one before it (the first one stays).
  \param apBehaviour  The behaviour (NULL is ignored).
*/
// 0x831DE3A8
void cParticleDescriptor::BehaviourMoveUp(cParticleBehaviour *apBehaviour)
{
    if (apBehaviour == NULL)
    {
        return;
    }

    cParticleBehaviour **ppLink = &mpBehaviours;

    for (cParticleBehaviour *pPrevious = *ppLink; pPrevious != NULL; pPrevious = *ppLink)
    {
        if (pPrevious->mpNext == apBehaviour)
        {
            *ppLink = apBehaviour;
            pPrevious->mpNext = apBehaviour->mpNext;
            apBehaviour->mpNext = pPrevious;
            return;
        }

        ppLink = &pPrevious->mpNext;
    }
}

/**
  \brief One of the behaviours.
  \param aIndex  Which one.
  \return        The behaviour, or NULL past the end.
*/
// 0x831DE6C0
cParticleBehaviour *cParticleDescriptor::GetpBehaviour(const unsigned int aIndex)
{
    cParticleBehaviour *pBehaviour = mpBehaviours;

    for (unsigned int index = 0; pBehaviour != NULL && index < aIndex; ++index)
    {
        pBehaviour = pBehaviour->mpNext;
    }

    return pBehaviour;
}

/**
  \brief Adds a new child descriptor in front of the children.
  \return The child, initialised (no check of the allocation).
*/
// 0x831DE3F8
cParticleDescriptor *cParticleDescriptor::DescriptorAdd()
{
#line 426 // the binary's allocation line
    cParticleDescriptor *pChild = static_cast<cParticleDescriptor *>(cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleDescriptor), __FILE__, __LINE__));

    pChild->Init();
    pChild->mpParent = this;
    pChild->mpNext = mpChild;
    mpChild = pChild;
    return pChild;
}

/**
  \brief Unlinks a child descriptor and releases it.

         The child is released even when it was not in the list.

  \param apChild  The child (NULL is ignored).
*/
// 0x831DEB98
void cParticleDescriptor::DescriptorRemove(cParticleDescriptor *apChild)
{
    if (apChild == NULL)
    {
        return;
    }

    // The walk also stops at a child linked to itself, which is then the one unlinked.
    if (mpChild != NULL)
    {
        cParticleDescriptor **ppLink = &mpChild;
        cParticleDescriptor *pLinked;

        for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            if (pLinked == apChild || pLinked->mpNext == pLinked)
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

    apChild->DeInit();
    cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(apChild, 0);
}

/**
  \brief Swaps a child descriptor with the one after it (the last one stays).
  \param apChild  The child (NULL is ignored).
*/
// 0x831DE4C8
void cParticleDescriptor::DescriptorMoveDown(cParticleDescriptor *apChild)
{
    if (apChild == NULL)
    {
        return;
    }

    cParticleDescriptor *pNext = apChild->mpNext;

    if (pNext == NULL)
    {
        return;
    }

    cParticleDescriptor **ppLink = &mpChild;
    cParticleDescriptor *pLinked;

    for (pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
    {
        if (pLinked == apChild)
        {
            break;
        }

        ppLink = &pLinked->mpNext;
    }

    if (pLinked != NULL)
    {
        *ppLink = pNext;
        apChild->mpNext = pNext->mpNext;
        pNext->mpNext = apChild;
    }
}

/**
  \brief Swaps a child descriptor with the one before it (the first one stays).
  \param apChild  The child (NULL is ignored).
*/
// 0x831DE528
void cParticleDescriptor::DescriptorMoveUp(cParticleDescriptor *apChild)
{
    if (apChild == NULL)
    {
        return;
    }

    cParticleDescriptor **ppLink = &mpChild;

    for (cParticleDescriptor *pPrevious = *ppLink; pPrevious != NULL; pPrevious = *ppLink)
    {
        if (pPrevious->mpNext == apChild)
        {
            *ppLink = apChild;
            pPrevious->mpNext = apChild->mpNext;
            apChild->mpNext = pPrevious;
            return;
        }

        ppLink = &pPrevious->mpNext;
    }
}

/**
  \brief Gives the descriptor a new material (the old one is not released).
  \return The material, initialised, or NULL.
*/
// 0x831DE578
cParticleMaterial *cParticleDescriptor::MaterialAdd()
{
#line 487 // the binary's allocation line
    cParticleMaterial *pMaterial = static_cast<cParticleMaterial *>(cLionParticleEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleMaterial), __FILE__, __LINE__));

    if (pMaterial != NULL)
    {
        pMaterial->Init();
    }

    mpMaterial = pMaterial;
    return pMaterial;
}

/**
  \brief Releases a material: the descriptor's own (then cleared) or another one.
  \param apMaterial  The material.
*/
// 0x831DE648
void cParticleDescriptor::MaterialRemove(cParticleMaterial *apMaterial)
{
    if (mpMaterial == apMaterial)
    {
        MaterialRemove();
    }
    else
    {
        apMaterial->DeInit();
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(apMaterial, 0);
    }
}

/**
  \brief Releases the descriptor's material.
*/
// 0x831DE5E8
void cParticleDescriptor::MaterialRemove()
{
    if (mpMaterial != NULL)
    {
        mpMaterial->DeInit();
        cLionParticleEffectManager::GetMe()->GetpAllocator()->Free(mpMaterial, 0);
        mpMaterial = NULL;
    }
}

/**
  \brief Whether a descriptor is one of this descriptor's ancestors.
  \param apAncestor  The descriptor (NULL gives 0).
  \return            1 when it is, else 0.
*/
// 0x831DE728
unsigned int cParticleDescriptor::IsChildOf(cParticleDescriptor *apAncestor)
{
    if (mpParent == NULL || apAncestor == NULL)
    {
        return 0;
    }

    if (mpParent == apAncestor)
    {
        return 1;
    }

    return mpParent->IsChildOf(apAncestor);
}

/**
  \brief Number of behaviours of all descriptors (scratch behaviours included).
  \return The count.
*/
// 0x831DE758
int cParticleDescriptor::GetGlobalBehaviourCount()
{
    return gParticleDescriptorBehCount;
}
