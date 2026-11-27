// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionForceManager: creates, clones and destroys the Lion force effects and sums the forces of the
/// attached effects.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the allocations sit on the lines the binary passes). The
/// definition order is the header's: the compiler-generated cParticleForce::operator= (0x831CFAA8),
/// first needed by EffectClone, is emitted between EffectDestroy and DefinitionAttach, and EffectClone
/// itself last, after EffectCreate, which it calls.

#include "lionforcemanager.h"
#include "lionforce.h"
#include "lioneffect.h"
#include "ext-include/coreallocator/itaggedallocator.h"

// The map puts the singleton in LionForceManager.obj.
//
// Ownership: the effects belong to their effect definitions (cLionEffectDefinition::mpForces, built by
// cLionForceParser::TextLoad through EffectCreate). DefinitionAttach links a definition's effect into
// the manager's active list through cLionForceEffect::mpNext and DefinitionRemove unlinks it again;
// CollectForces only walks that list. mForceCount counts the effects allocated and not yet destroyed
// (EffectCreate, EffectClone and EffectDestroy keep it).
cLionForceManager cLionForceManager::mSingleton;

/**
  \brief Starts with no effects.

         Only the allocator and the count are set: the head of the active list (mpForces) keeps the
         value it has, zero for the static singleton. Definitions still attached from an earlier session
         would therefore stay linked: AppDeInit leaves the list alone as well, and only DefinitionRemove
         takes an effect off it.

  \param apAllocator  Allocator of the effects and their force arrays.
*/
// 0x831CF9B0
void cLionForceManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mForceCount = 0;
}

/**
  \brief Nothing to release: the effects are destroyed with their definitions.
*/
// 0x831CF9C0
void cLionForceManager::AppDeInit()
{
}

/**
  \brief Allocates a force effect and its array of forces.

         Both blocks come from the file/line allocation; neither result is checked for NULL. The forces
         are left as allocated: cLionForceParser::TextLoad fills them from the text, EffectClone copies
         them from the source effect.

  \param apName       The effect's name (not kept; the allocations are tagged with the file and line).
  \param aForceCount  Forces in the effect.
  \return             The new effect.
*/
// 0x831CF9C8
cLionForceEffect *cLionForceManager::EffectCreate(const char *apName, const unsigned int aForceCount)
{
    cLionForceEffect *pEffect = static_cast<cLionForceEffect *>(mpAllocator->Alloc(sizeof(cLionForceEffect), __FILE__, __LINE__));
    pEffect->Init();
    pEffect->mpForces = static_cast<cParticleForce *>(mpAllocator->Alloc(aForceCount * sizeof(cParticleForce), __FILE__, __LINE__));
    pEffect->mForceCount = aForceCount;
    ++mForceCount;
    return pEffect;
}

/**
  \brief Frees a force effect (its force array is released by cLionForceEffect::DeInit).
  \param apEffect  The effect (NULL is ignored).
*/
// 0x831CFA50
void cLionForceManager::EffectDestroy(cLionForceEffect *apEffect)
{
    if (apEffect != NULL)
    {
        mpAllocator->Free(apEffect, 0);
        --mForceCount;
    }
}

/**
  \brief Creates a copy of a force effect.
  \param apSource  The effect to copy.
  \return          The copy, or NULL when apSource is NULL.
*/
// 0x831CFC40
cLionForceEffect *cLionForceManager::EffectClone(cLionForceEffect *apSource)
{
    cLionForceEffect *pClone = NULL;

    if (apSource != NULL)
    {
        pClone = EffectCreate("clone", apSource->mForceCount);

        if (pClone != NULL && pClone->mpForces != NULL)
        {
            for (unsigned int forceIndex = 0; forceIndex < apSource->mForceCount; ++forceIndex)
            {
                pClone->mpForces[forceIndex] = apSource->mpForces[forceIndex];
            }
        }
    }

    return pClone;
}

/**
  \brief Puts an effect definition's forces at the head of the active list.
  \param apDefinition  The definition (NULL, or one without forces, is ignored).
*/
// 0x831CFAE8
void cLionForceManager::DefinitionAttach(cLionEffectDefinition *apDefinition)
{
    if (apDefinition != NULL && apDefinition->mpForces != NULL)
    {
        apDefinition->mpForces->mpNext = mpForces;
        mpForces = apDefinition->mpForces;
    }
}

/**
  \brief Unlinks an effect definition's forces from the active list.
  \param apDefinition  The definition (NULL, or one without forces, is ignored).
*/
// 0x831CFB18
void cLionForceManager::DefinitionRemove(cLionEffectDefinition *apDefinition)
{
    if (apDefinition == NULL)
    {
        return;
    }

    cLionForceEffect *pRemove = apDefinition->mpForces;

    if (pRemove == NULL)
    {
        return;
    }

    // The walk also stops at an effect linked to itself, which is then the one unlinked.
    // (Same walk as ParticleBucketManager.cpp's BUCKET_LIST_UNLINK.)
    if (mpForces != NULL)
    {
        cLionForceEffect **ppLink = &mpForces;
        cLionForceEffect *pEffect;

        for (pEffect = *ppLink; pEffect != NULL; pEffect = *ppLink)
        {
            if (pEffect == pRemove || pEffect->mpNext == pEffect)
            {
                break;
            }

            ppLink = &pEffect->mpNext;
        }

        if (pEffect != NULL)
        {
            *ppLink = pEffect->mpNext;
            pEffect->mpNext = NULL;
        }
    }
}

/**
  \brief Sums the forces of every active effect, scaled.
  \param aPosition  Where the forces act (unused: the forces are constant).
  \param aScale     Scale of every force; 0 gives a zero result without walking the list.
  \param aResult    Receives the sum (w 0).
  \return           Always 0.
*/
// 0x831CFB90
unsigned int cLionForceManager::CollectForces(const cVector &aPosition, const float aScale, cVector &aResult)
{
    aResult.Zero();

    if (aScale != 0.0f)
    {
        for (cLionForceEffect *pEffect = mpForces; pEffect != NULL; pEffect = pEffect->mpNext)
        {
            for (unsigned int forceIndex = 0; forceIndex < pEffect->mForceCount; ++forceIndex)
            {
                aResult += pEffect->mpForces[forceIndex].mForce * aScale;
            }
        }
    }

    return 0;
}
