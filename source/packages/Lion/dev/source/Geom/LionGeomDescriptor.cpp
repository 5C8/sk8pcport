// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomDescriptor: setting up, copying, timing and updating one geometry part of a Lion effect.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the allocations sit on the lines the binary passes, which
/// put CloneInit before and MaterialAdd after the functions emitted between them). LionGeomDescriptor.obj
/// also emitted the inlines it used first: cVector::operator*= and Mul, cParticleRandomSeed::Build
/// (vectors), cLionTrajectory::Init and Update, cLionBindings::GetpTrigger, cLionGeomBehaviour::GetpNext
/// and SetpNext, cParticleTrigger::GetStatus.

#include "liongeomdescriptor.h"
#include "liongeombehaviour.h"
#include "liongeomplugin.h"
#include "liongeomeffectmanager.h"
#include "lionbindings.h"
#include "particlematerial.h"
#include "particletriggermanager.h"
#include "ext-include/coreallocator/itaggedallocator.h"

/**
  \brief Sets the defaults: no timing, flags, material or behaviours; unit scale; and, with a plugin,
         a scratch behaviour of its shape.
  \param apPlugin  Shape plugin of the descriptor, or NULL.
*/
// 0x831E9860
void cLionGeomDescriptor::Init(cLionGeomPlugin *apPlugin)
{
    mUnused0 = 0;
    mDotProdBase = 0.0f;
    mDotProdMul = 1.0f;
    mDotProdMin = 1.0f;
    mDotProdMax = 1.0f;
    mDuration = 0.0f;
    mUnused1 = 0.0f;
    mFadeInTime = 0.0f;
    mFadeOutTime = 0.0f;
    mFrameLerpMode = 0;
    mFlags = 0;
    mLoopTime = 0.0f;
    mPauseTime = 0.0f;
    mPriority = 0;
    mRenderGroup = 0;
    mpMaterial = NULL;
    mpNext = NULL;

    mPosition.Init();
    mScale.Init();
    mRotation.Init();

    mAxis.Zero();
    mScale.mBase.Set(1.0f, 1.0f, 1.0f, 0.0f);
    mPivot.Set(0.5f, 0.5f, 0.5f, 0.0f);

    mpBehaviour = NULL;
    mpBehaviours = NULL;

    if (apPlugin != NULL)
    {
        mpPlugin = apPlugin;
        mpBehaviourTemp = apPlugin->BehaviourCreate();
        mpBehaviourTemp->Init();
    }
    else
    {
        mpPlugin = NULL;
        mpBehaviourTemp = NULL;
    }
}

/**
  \brief Makes the descriptor a copy of another: its settings, and its own scratch behaviour, material
         and behaviours (each copied through Lerp with weight 0). The copy is not linked.
  \param apSource  Descriptor to copy; NULL sets the defaults without a plugin (Init).
*/
// 0x831EA0E8
void cLionGeomDescriptor::CloneInit(const cLionGeomDescriptor *apSource)
{
    if (apSource != NULL)
    {
        *this = *apSource;

        if (mpBehaviourTemp != NULL)
        {
            mpBehaviourTemp = mpPlugin->BehaviourCreate();
            mpBehaviourTemp->Init();
        }

        if (mpMaterial != NULL)
        {
#line 108 // the binary's allocation line (109)
            mpMaterial = static_cast<cParticleMaterial *>(
                cLionGeomEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleMaterial), __FILE__, __LINE__));

            if (mpMaterial != NULL)
            {
                mpMaterial->CloneInit(apSource->mpMaterial);
            }
        }

        if (mpBehaviours != NULL)
        {
            mpBehaviours = NULL;

            for (const cLionGeomBehaviour *pSource = apSource->mpBehaviours; pSource != NULL; pSource = pSource->mpNext)
            {
                cLionGeomBehaviour *pBehaviour = mpPlugin->BehaviourCreate();
                pBehaviour->Lerp(*pSource, *pSource, 0.0f);
                pBehaviour->SetpNext(NULL);

                cLionGeomBehaviour **ppLink = &mpBehaviours;

                for (cLionGeomBehaviour *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
                {
                    ppLink = &pLinked->mpNext;
                }

                *ppLink = pBehaviour;
            }
        }

        mpNext = NULL;
    }
    else
    {
        Init(NULL);
    }
}

/**
  \brief Releases the scratch behaviour and the behaviours (through the plugin) and the material.
*/
// 0x831EA038
void cLionGeomDescriptor::DeInit()
{
    if (mpPlugin != NULL)
    {
        if (mpBehaviourTemp != NULL)
        {
            mpPlugin->BehaviourDestroy(mpBehaviourTemp);
            mpBehaviourTemp = NULL;
        }

        cLionGeomBehaviour *pBehaviour = mpBehaviours;

        while (pBehaviour != NULL)
        {
            cLionGeomBehaviour *pNext = pBehaviour->GetpNext();
            mpPlugin->BehaviourDestroy(pBehaviour);
            pBehaviour = pNext;
        }
    }

    mpBehaviours = NULL;
    MaterialRemove();
}

/**
  \brief Whether the descriptor shows for the given bindings at time aTime (cParticleTrigger::GetStatus
         of the bindings' trigger with the descriptor's timing).
  \param aTime        Current time.
  \param apBindings   Bindings of the effect instance.
  \param aWeight      Receives the fade weight (0 when inactive).
  \param aLocalTime   Receives the descriptor's local time (0 when there is no status).
  \return             cParticleTrigger::eSTATUS_*; eSTATUS_OFF when disabled or without a trigger.
*/
// 0x831E9AB0
unsigned int cLionGeomDescriptor::IsActive(const cTime &aTime, cLionBindings *apBindings, float &aWeight,
                                           float &aLocalTime)
{
    unsigned int status = cParticleTrigger::eSTATUS_OFF;

    aWeight = 0.0f;
    aLocalTime = 0.0f;

    if ((mFlags & eFLAG_DISABLED) == 0 && apBindings->mpTrigger != NULL)
    {
        status = apBindings->GetpTrigger()->GetStatus(aTime, mFadeInTime, mDuration, mFadeOutTime, mPauseTime,
                                                      mLoopTime, mFlags & eFLAG_INFINITE, aWeight, aLocalTime);
    }

    return status;
}

/**
  \brief Evaluates the descriptor for the given bindings at time aTime: the trajectories enabled by
         mFlags (drawn from a copy of the bindings' seed) at the local time; makes the behaviour list
         the one to render.
  \param aTime        Current time.
  \param aBindings    Bindings of the effect instance.
  \param apTransform  Receives the position, rotation, scale and local time (untouched when inactive).
  \return             cParticleTrigger::eSTATUS_*; eSTATUS_OFF: nothing to render.
*/
// 0x831E9B28
unsigned int cLionGeomDescriptor::Update(const cTime &aTime, cLionBindings &aBindings,
                                         sLionGeomDesTransform *apTransform)
{
    unsigned int status = cParticleTrigger::eSTATUS_OFF;
    float weight = 0.0f;
    float localTime = 0.0f;

    if ((mFlags & eFLAG_DISABLED) == 0 && aBindings.mpTrigger != NULL)
    {
        status = aBindings.GetpTrigger()->GetStatus(aTime, mFadeInTime, mDuration, mFadeOutTime, mPauseTime,
                                                    mLoopTime, mFlags & eFLAG_INFINITE, weight, localTime);

        if (status != cParticleTrigger::eSTATUS_OFF)
        {
            // Every trajectory steps the same copy of the seed, so an instance always gets the same values.
            cParticleRandomSeed seed = aBindings.mSeed;

            if (mFlags & eFLAG_TRAJ_POS)
            {
                mPosition.Update(seed, localTime, apTransform->mPosition);
            }
            else
            {
                apTransform->mPosition.Zero();
            }

            if (mFlags & eFLAG_TRAJ_ROT)
            {
                mRotation.Update(seed, localTime, apTransform->mRotation);
            }
            else
            {
                apTransform->mRotation.Zero();
            }

            if (mFlags & eFLAG_TRAJ_SCALE)
            {
                mScale.Update(seed, localTime, apTransform->mScale);
            }
            else
            {
                apTransform->mScale.Set(1.0f, 1.0f, 1.0f, 0.0f);
            }

            apTransform->mTime = localTime;
            mpBehaviour = mpBehaviours;
        }
    }

    return status;
}

/**
  \brief Appends a new behaviour of the descriptor's shape.
  \return  The behaviour, or NULL without a plugin.
*/
// 0x831E9C90
cLionGeomBehaviour *cLionGeomDescriptor::BehaviourAdd()
{
    cLionGeomBehaviour *pBehaviour = NULL;

    if (mpPlugin != NULL)
    {
        pBehaviour = mpPlugin->BehaviourCreate();
        pBehaviour->SetpNext(NULL);

        cLionGeomBehaviour **ppLink = &mpBehaviours;

        for (cLionGeomBehaviour *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            ppLink = &pLinked->mpNext;
        }

        *ppLink = pBehaviour;
    }

    return pBehaviour;
}

/**
  \brief Unlinks a behaviour and destroys it through the plugin (even when it was not in the list).
  \param apBehaviour  The behaviour.
*/
// 0x831E9D08
void cLionGeomDescriptor::BehaviourRemove(cLionGeomBehaviour *apBehaviour)
{
    if (mpPlugin == NULL)
    {
        return;
    }

    // The walk also stops at a behaviour linked to itself, which is then the one unlinked
    // (the same walk as cLionForceManager::DefinitionRemove).
    if (mpBehaviours != NULL && apBehaviour != NULL)
    {
        cLionGeomBehaviour **ppLink = &mpBehaviours;
        cLionGeomBehaviour *pLinked;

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

    mpPlugin->BehaviourDestroy(apBehaviour);
}

/**
  \brief Gives the descriptor a new material (a material it had is not released).
  \return  The material, or NULL when the allocation failed.
*/
// 0x831E9D98
cParticleMaterial *cLionGeomDescriptor::MaterialAdd()
{
#line 330 // the binary's allocation line (331)
    cParticleMaterial *pMaterial = static_cast<cParticleMaterial *>(
        cLionGeomEffectManager::GetMe()->GetpAllocator()->Alloc(sizeof(cParticleMaterial), __FILE__, __LINE__));

    if (pMaterial != NULL)
    {
        pMaterial->Init();
    }

    mpMaterial = pMaterial;
    return pMaterial;
}

/**
  \brief Releases the descriptor's material, if any.
*/
// 0x831E9E08
void cLionGeomDescriptor::MaterialRemove()
{
    if (mpMaterial != NULL)
    {
        mpMaterial->DeInit();
        cLionGeomEffectManager::GetMe()->GetpAllocator()->Free(mpMaterial, 0);
        mpMaterial = NULL;
    }
}

/**
  \brief Releases a material: the descriptor's own (then cleared) or another one.
  \param apMaterial  The material.
*/
// 0x831E9E68
void cLionGeomDescriptor::MaterialRemove(cParticleMaterial *apMaterial)
{
    if (mpMaterial == apMaterial)
    {
        MaterialRemove();
    }
    else
    {
        apMaterial->DeInit();
        cLionGeomEffectManager::GetMe()->GetpAllocator()->Free(apMaterial, 0);
    }
}
