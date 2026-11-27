// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleEmitterManager: the pools of particle emitters, one per render group, and the emitters'
/// registration, activation, visibility and update.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "particleemittermanager.h"
#include "lionbindings.h"
#include "particlebehaviour.h"
#include "particledescriptor.h"
#include "particleemitter.h"
#include "particlelocator.h"
#include "particlephysics.h"
#include "particlerender/particlerender.h"
#include "xcore/impl/util.h"

// Each group's pool keeps two indices: mUsedCount is one past the highest slot in use (the loops below
// only visit slots under it), mFreeCount the lowest slot known to be free (or mUsedCount when none
// below it is).

/**
  \brief Allocates the emitter pools: one block holding, per render group, an sParticleEmitterList and
         its emitters.
  \param apAllocator    The allocator.
  \param aGroupCount    Render groups.
  \param aEmitterCount  Emitters per group.
*/
// 0x831D27A8
void cParticleEmitterManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, const unsigned int aGroupCount, const unsigned int *const aEmitterCount)
{
    mGroupCount = aGroupCount;
    mpAllocator = apAllocator;

    // sParticleEmitterList declares the first emitter itself.
    unsigned int size = aGroupCount * sizeof(sParticleEmitterList);
    for (unsigned int group = 0; group < aGroupCount; ++group)
    {
        size += (aEmitterCount[group] - 1) * sizeof(cParticleEmitter);
    }
    unsigned char *pData = static_cast<unsigned char *>(apAllocator->Alloc(size, "Lion::EmitterData", 0, 16, 0));
    mpData = pData;

    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        mpEmitterLists[group] = reinterpret_cast<sParticleEmitterList *>(pData);
        mpEmitterLists[group]->mEmitterCount = aEmitterCount[group];
        mpEmitterLists[group]->mUsedCount = 0;
        mpEmitterLists[group]->mFreeCount = 0;
        // The binary clears the word after mPadding (the first word of mEmitters[0]), not mPadding[0].
        // Addressed as that word: mPadding[1] is past the end of a one-element array (undefined).
        *reinterpret_cast<unsigned int *>(&mpEmitterLists[group]->mEmitters[0]) = 0;
        pData += aEmitterCount[group] * sizeof(cParticleEmitter) + 16;
        for (unsigned int emitter = 0; emitter < mpEmitterLists[group]->mEmitterCount; ++emitter)
        {
            mpEmitterLists[group]->mEmitters[emitter].Init();
        }
    }
}

// 0x831D28D8
void cParticleEmitterManager::AppDeInit()
{
    mpAllocator->Free(mpData, 0);
    mpData = NULL;
}

// 0x831D2928
void cParticleEmitterManager::GameInit()
{
}

// 0x831D2930
void cParticleEmitterManager::GameDeInit()
{
}

/**
  \brief Asks the renderer which active emitters of a group are visible. Cell-rendered emitters and
         clones always are; sub-emitters are tested at their parent's position, the others at their
         locator's.
  \param apRenderer  The renderer.
  \param aGroup      The render group.
*/
// 0x831D2938
void cParticleEmitterManager::UpdateVisibility(iParticleRender *apRenderer, const unsigned int aGroup)
{
    for (unsigned int index = 0; index < mpEmitterLists[aGroup]->mUsedCount; ++index)
    {
        if (mpEmitterLists[aGroup]->mEmitters[index].GetActiveFlag())
        {
            if ((mpEmitterLists[aGroup]->mEmitters[index].mpDescriptor->mFlags & cParticleDescriptor::eDO_CELLRENDER) ||
                (mpEmitterLists[aGroup]->mEmitters[index].mpDescriptor->mpBehaviour->mFlags & (1 << cParticleBehaviour::eDO_CLONE_SHIFT)))
            {
                mpEmitterLists[aGroup]->mEmitters[index].SetVisibleFlag(1);
            }
            else if (mpEmitterLists[aGroup]->mEmitters[index].GetSubEmitterFlag())
            {
                cParticleEmitter *pEmitter = &mpEmitterLists[aGroup]->mEmitters[index];
                pEmitter->SetVisibleFlag(apRenderer->IsVisible(pEmitter->GetpParentBaseMatrix()->wa, pEmitter, pEmitter->mpDescriptor->mLodGroup));
            }
            else
            {
                cParticleEmitter *pEmitter = &mpEmitterLists[aGroup]->mEmitters[index];
                mpEmitterLists[aGroup]->mEmitters[index].SetVisibleFlag(apRenderer->IsVisible(pEmitter->GetpBindings()->GetpLocator()->GetMat().wa,
                                                                                              &mpEmitterLists[aGroup]->mEmitters[index], pEmitter->mpDescriptor->mLodGroup));
            }
        }
    }
}

/**
  \brief Gives a descriptor an emitter in a group. A clone descriptor shares the emitter already
         registered under its name.
  \param apDescriptor  The descriptor (needs behaviours, a behaviour and a material).
  \param aGroup        The render group.
  \return              The emitter, or NULL (no descriptor, or the pool is full).
*/
// 0x831D2A90
cParticleEmitter *cParticleEmitterManager::Register(cParticleDescriptor *apDescriptor, const unsigned int aGroup)
{
    if (apDescriptor == NULL || apDescriptor->mpBehaviours == NULL || apDescriptor->mpBehaviour == NULL || apDescriptor->mpMaterial == NULL)
    {
        return NULL;
    }

    if (apDescriptor->mpBehaviour->mFlags & (1 << cParticleBehaviour::eDO_CLONE_SHIFT))
    {
        sParticleEmitterList *pList = mpEmitterLists[aGroup];
        for (unsigned int index = 0; index < pList->mUsedCount; ++index)
        {
            if (pList->mEmitters[index].GetUsedFlag() && pList->mEmitters[index].mpDescriptor->mpName == apDescriptor->mpName)
            {
                return &pList->mEmitters[index];
            }
        }
    }

    const unsigned int index = mpEmitterLists[aGroup]->mFreeCount < mpEmitterLists[aGroup]->mEmitterCount ? mpEmitterLists[aGroup]->mFreeCount : mpEmitterLists[aGroup]->mEmitterCount;
    if (index >= mpEmitterLists[aGroup]->mEmitterCount)
    {
        return NULL;
    }

    mpEmitterLists[aGroup]->mEmitters[index].Init();
    mpEmitterLists[aGroup]->mEmitters[index].SetpDescriptor(apDescriptor);
    mpEmitterLists[aGroup]->mEmitters[index].SetActiveFlag(1);
    mpEmitterLists[aGroup]->mEmitters[index].SetUsedFlag(1);
    if (index == mpEmitterLists[aGroup]->mUsedCount)
    {
        ++mpEmitterLists[aGroup]->mUsedCount;
    }

    // The next free slot: the first unused one above this one, else the end of the used range.
    mpEmitterLists[aGroup]->mFreeCount = mpEmitterLists[aGroup]->mUsedCount;
    for (unsigned int next = index + 1; next < mpEmitterLists[aGroup]->mUsedCount; ++next)
    {
        if (!mpEmitterLists[aGroup]->mEmitters[next].GetUsedFlag())
        {
            mpEmitterLists[aGroup]->mFreeCount = next;
            break;
        }
    }
    return &mpEmitterLists[aGroup]->mEmitters[index];
}

/**
  \brief Gives a descriptor an emitter in its bindings' world, bound to them (and to the physics when
         the descriptor wants it).
  \param apDescriptor  The descriptor.
  \param apBindings    The effect instance's bindings.
*/
// 0x831D2C70
void cParticleEmitterManager::Register(cParticleDescriptor *apDescriptor, cLionBindings *apBindings)
{
    cParticleEmitter *pEmitter = Register(apDescriptor, apBindings->GetWorldIndex());
    if (pEmitter != NULL)
    {
        if (apDescriptor->mFlags & cParticleDescriptor::eDO_PHYSICS)
        {
            cParticlePhysics::GetMe()->CreateEffect(apDescriptor, pEmitter);
        }
        pEmitter->SetpBindings(apBindings);
    }
}

/**
  \brief Gives a child descriptor an emitter in a group, when an emitter of its parent is registered.
  \param apDescriptor  The child descriptor.
  \param aGroup        The render group.
  \return              The emitter, or NULL (no parent emitter, or the pool is full).
*/
// 0x831D2CC8
cParticleEmitter *cParticleEmitterManager::RegisterSubEmitter(cParticleDescriptor *apDescriptor, const unsigned int aGroup)
{
    unsigned int index = 0;
    unsigned int parent;
    for (parent = 0; parent < mpEmitterLists[aGroup]->mUsedCount; ++parent)
    {
        if (mpEmitterLists[aGroup]->mEmitters[parent].GetUsedFlag() && apDescriptor->IsChildOf(mpEmitterLists[aGroup]->mEmitters[parent].mpDescriptor))
        {
            index = mpEmitterLists[aGroup]->mFreeCount < mpEmitterLists[aGroup]->mEmitterCount ? mpEmitterLists[aGroup]->mFreeCount : mpEmitterLists[aGroup]->mEmitterCount;
            if (index < mpEmitterLists[aGroup]->mEmitterCount)
            {
                break;
            }
        }
    }
    if (parent >= mpEmitterLists[aGroup]->mUsedCount)
    {
        return NULL;
    }

    mpEmitterLists[aGroup]->mEmitters[index].Init();
    mpEmitterLists[aGroup]->mEmitters[index].SetpDescriptor(apDescriptor);
    mpEmitterLists[aGroup]->mEmitters[index].SetActiveFlag(1);
    mpEmitterLists[aGroup]->mEmitters[index].SetUsedFlag(1);
    if (index == mpEmitterLists[aGroup]->mUsedCount)
    {
        ++mpEmitterLists[aGroup]->mUsedCount;
    }

    mpEmitterLists[aGroup]->mFreeCount = mpEmitterLists[aGroup]->mUsedCount;
    for (unsigned int next = index + 1; next < mpEmitterLists[aGroup]->mUsedCount; ++next)
    {
        if (!mpEmitterLists[aGroup]->mEmitters[next].GetUsedFlag())
        {
            mpEmitterLists[aGroup]->mFreeCount = next;
            break;
        }
    }
    return &mpEmitterLists[aGroup]->mEmitters[index];
}

/**
  \brief Returns an emitter to its group's pool.
  \param apEmitter  The emitter, or NULL.
  \param aGroup     Its render group.
*/
// 0x831D2E60
void cParticleEmitterManager::UnRegister(cParticleEmitter *apEmitter, const unsigned int aGroup)
{
    if (apEmitter == NULL)
    {
        return;
    }

    apEmitter->DeInit();
    if (apEmitter == &mpEmitterLists[aGroup]->mEmitters[mpEmitterLists[aGroup]->mUsedCount - 1])
    {
        --mpEmitterLists[aGroup]->mUsedCount;
    }

    // The next free slot: the first unused one, else the end of the used range.
    mpEmitterLists[aGroup]->mFreeCount = mpEmitterLists[aGroup]->mUsedCount;
    sParticleEmitterList *pList = mpEmitterLists[aGroup];
    for (unsigned int index = 0; index < pList->mUsedCount; ++index)
    {
        if (!pList->mEmitters[index].GetUsedFlag())
        {
            pList->mFreeCount = index;
            break;
        }
    }
}

/**
  \brief Unregisters every emitter of a descriptor, in every group.
  \param apDescriptor  The descriptor.
*/
// 0x831D2F18
void cParticleEmitterManager::UnRegisterDescriptor(cParticleDescriptor *apDescriptor)
{
    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        for (unsigned int index = 0; index < mpEmitterLists[group]->mUsedCount; ++index)
        {
            if (mpEmitterLists[group]->mEmitters[index].GetUsedFlag() && mpEmitterLists[group]->mEmitters[index].mpDescriptor == apDescriptor)
            {
                UnRegister(&mpEmitterLists[group]->mEmitters[index], group);
            }
        }
    }
}

/**
  \brief Empties every pool and re-initialises all its emitters.
*/
// 0x831D2FC0
void cParticleEmitterManager::Reset()
{
    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        mpEmitterLists[group]->mUsedCount = 0;
        mpEmitterLists[group]->mFreeCount = 0;
        for (unsigned int index = 0; index < mpEmitterLists[group]->mEmitterCount; ++index)
        {
            mpEmitterLists[group]->mEmitters[index].Init();
        }
    }
}

/**
  \brief Flushes every emitter's particles; sub-emitters are unregistered.
*/
// 0x831D3050
void cParticleEmitterManager::Flush()
{
    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        for (unsigned int index = 0; index < mpEmitterLists[group]->mEmitterCount; ++index)
        {
            mpEmitterLists[group]->mEmitters[index].Flush();
            if (mpEmitterLists[group]->mEmitters[index].GetSubEmitterFlag())
            {
                UnRegister(&mpEmitterLists[group]->mEmitters[index], group);
            }
        }
    }
}

/**
  \brief Starts a sub-emitter for a particle of a parent's bucket.
  \param apDescriptor  The child descriptor.
  \param apBucket      The bucket of the parent particle.
  \param aParticle     The particle's index in the bucket.
  \param apBindings    The effect instance's bindings.
*/
// 0x831D30F8
void cParticleEmitterManager::SubEmitterCreate(cParticleDescriptor *apDescriptor, cParticleBucket *apBucket, const unsigned int aParticle, cLionBindings *apBindings)
{
    if (apBucket != NULL && apDescriptor != NULL)
    {
        cParticleEmitter *pEmitter = RegisterSubEmitter(apDescriptor, apBindings->GetWorldIndex());
        if (pEmitter != NULL)
        {
            pEmitter->SubEmitterInit(apBucket, aParticle);
            pEmitter->SetpBindings(apBindings);
        }
    }
}

// 0x831D3150
void cParticleEmitterManager::ActivateAll()
{
    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        for (unsigned int index = 0; index < mpEmitterLists[group]->mUsedCount; ++index)
        {
            if (mpEmitterLists[group]->mEmitters[index].GetUsedFlag())
            {
                mpEmitterLists[group]->mEmitters[index].SetActiveFlag(1);
            }
        }
    }
}

// 0x831D31D8
void cParticleEmitterManager::DeActivateAll()
{
    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        for (unsigned int index = 0; index < mpEmitterLists[group]->mUsedCount; ++index)
        {
            if (mpEmitterLists[group]->mEmitters[index].GetUsedFlag())
            {
                mpEmitterLists[group]->mEmitters[index].SetActiveFlag(0);
            }
        }
    }
}

/**
  \brief Activates the emitters of the descriptors with a name (case-insensitive).
  \param apName  The descriptor name.
*/
// 0x831D3260
void cParticleEmitterManager::Activate(const char *apName)
{
    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        for (unsigned int index = 0; index < mpEmitterLists[group]->mUsedCount; ++index)
        {
            if (mpEmitterLists[group]->mEmitters[index].GetUsedFlag() && xcore::stricmp(mpEmitterLists[group]->mEmitters[index].mpDescriptor->mpName, apName) == 0)
            {
                mpEmitterLists[group]->mEmitters[index].SetActiveFlag(1);
            }
        }
    }
}

/**
  \brief Deactivates the emitters of the descriptors with a name (case-insensitive).
  \param apName  The descriptor name.
*/
// 0x831D3320
void cParticleEmitterManager::DeActivate(const char *apName)
{
    for (unsigned int group = 0; group < mGroupCount; ++group)
    {
        for (unsigned int index = 0; index < mpEmitterLists[group]->mUsedCount; ++index)
        {
            if (mpEmitterLists[group]->mEmitters[index].GetUsedFlag() && xcore::stricmp(mpEmitterLists[group]->mEmitters[index].mpDescriptor->mpName, apName) == 0)
            {
                mpEmitterLists[group]->mEmitters[index].SetActiveFlag(0);
            }
        }
    }
}

/**
  \brief Updates a group's emitters; an emitter whose Update returns 0 (finished) is unregistered.
  \param aTime   The time now.
  \param aGroup  The render group.
*/
// 0x831D33E0
void cParticleEmitterManager::Update(const cTime &aTime, const unsigned int aGroup)
{
    for (unsigned int index = 0; index < mpEmitterLists[aGroup]->mUsedCount; ++index)
    {
        if (mpEmitterLists[aGroup]->mEmitters[index].GetUsedFlag() && !mpEmitterLists[aGroup]->mEmitters[index].Update(aTime))
        {
            UnRegister(&mpEmitterLists[aGroup]->mEmitters[index], aGroup);
        }
    }
}

/**
  \brief Unregisters the emitters of a descriptor (and its children) in an effect instance's world.
         Clone emitters are shared: one bound elsewhere is rebound to apNewBindings (or unregistered
         when the descriptor is disabled); one bound to apNewBindings, or any when there is none, is
         unregistered. Other emitters go when bound to apBindings (their physics effect with them).
  \param apDescriptor   The descriptor.
  \param apBindings     The bindings whose emitters go.
  \param apNewBindings  The bindings clone emitters move to, or NULL.
*/
// 0x831D3478
void cParticleEmitterManager::UnRegister(cParticleDescriptor *apDescriptor, cLionBindings *apBindings, cLionBindings *apNewBindings)
{
    const unsigned int group = apBindings->GetWorldIndex();
    if (apDescriptor->mpBehaviour != NULL && (apDescriptor->mpBehaviour->mFlags & (1 << cParticleBehaviour::eDO_CLONE_SHIFT)))
    {
        for (unsigned int index = 0; index < mpEmitterLists[group]->mUsedCount; ++index)
        {
            cParticleEmitter *pEmitter = &mpEmitterLists[group]->mEmitters[index];
            if (pEmitter->GetUsedFlag() && (pEmitter->mpDescriptor == apDescriptor || pEmitter->mpDescriptor->IsChildOf(apDescriptor)))
            {
                if (apNewBindings == NULL || mpEmitterLists[group]->mEmitters[index].GetpBindings() == apNewBindings ||
                    (apDescriptor->mFlags & cParticleDescriptor::eDO_DISABLED))
                {
                    UnRegister(&mpEmitterLists[group]->mEmitters[index], group);
                }
                else
                {
                    mpEmitterLists[group]->mEmitters[index].SetpBindings(apNewBindings);
                }
            }
        }
    }
    else
    {
        for (unsigned int index = 0; index < mpEmitterLists[group]->mUsedCount; ++index)
        {
            cParticleEmitter *pEmitter = &mpEmitterLists[group]->mEmitters[index];
            if (pEmitter->GetUsedFlag() && pEmitter->GetpBindings() == apBindings &&
                (pEmitter->mpDescriptor == apDescriptor || pEmitter->mpDescriptor->IsChildOf(apDescriptor)))
            {
                if (apDescriptor->mFlags & cParticleDescriptor::eDO_PHYSICS)
                {
                    cParticlePhysics::GetMe()->DestroyEffect(&mpEmitterLists[group]->mEmitters[index]);
                }
                UnRegister(&mpEmitterLists[group]->mEmitters[index], group);
            }
        }
    }
}

// The singleton (the map puts it in this obj).
cParticleEmitterManager cParticleEmitterManager::mSingleton;
