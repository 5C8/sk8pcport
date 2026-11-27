// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightDescriptor: one light of a Lion effect: its timing against the bindings' trigger, its key
/// frames, and the faded, colour-cycled behaviour it renders.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions; the allocations sit on the lines the binary passes).
/// LionLightDescriptor.obj also emitted the inline cLionLightParser::GetpAllocator and
/// cTime::GetTimeMilliSeconds first, and the compiler-generated operator= (0x831EA5C8).

#include "lionlightdescriptor.h"
#include "lionlightbehaviour.h"
#include "lionlightparser.h"
#include "lionbindings.h"
#include "particletriggermanager.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>

/**
  \brief Sets the defaults: no timing, flags, type or key frames; the blend behaviour is the one rendered.
*/
// 0x831EA280
void cLionLightDescriptor::Init()
{
    mDuration = 0.0f;
    mFadeInTime = 0.0f;
    mFadeOutTime = 0.0f;
    mFlags = 0;
    mPriority = 0;
    mType = eTYPE_NONE;
    mpBehaviour = &mBlend;
    mpBehaviours = NULL;
    mUnused = 0;
    mpNext = NULL;
}

/**
  \brief Releases the key frames.
*/
// 0x831EA2C0
void cLionLightDescriptor::DeInit()
{
    cLionLightBehaviour *pBehaviour = mpBehaviours;

    while (pBehaviour != NULL)
    {
        cLionLightBehaviour *pNext = pBehaviour->mpNext;

        pBehaviour->DeInit();
        cLionLightParser::GetMe()->GetpAllocator()->Free(pBehaviour, 0);
        pBehaviour = pNext;
    }

    mpBehaviours = NULL;
}

/**
  \brief Appends a new key frame with the default settings.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x831EA328
cLionLightBehaviour *cLionLightDescriptor::BehaviourAdd()
{
#line 118 // the binary's allocation line
    cLionLightBehaviour *pBehaviour = static_cast<cLionLightBehaviour *>(cLionLightParser::GetMe()->GetpAllocator()->Alloc(sizeof(cLionLightBehaviour), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        pBehaviour->Init();

        cLionLightBehaviour **ppLink = &mpBehaviours;

        for (cLionLightBehaviour *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            ppLink = &pLinked->mpNext;
        }

        *ppLink = pBehaviour;
    }

    return pBehaviour;
}

/**
  \brief Unlinks a key frame and releases it.
  \param apBehaviour  The behaviour (NULL is ignored); released even when it was not in the list.
*/
// 0x831EA3B8
void cLionLightDescriptor::BehaviourRemove(cLionLightBehaviour *apBehaviour)
{
    if (apBehaviour == NULL)
    {
        return;
    }

    // The walk also stops at a behaviour linked to itself, which is then the one unlinked.
    if (mpBehaviours != NULL)
    {
        cLionLightBehaviour **ppLink = &mpBehaviours;
        cLionLightBehaviour *pLinked;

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
    cLionLightParser::GetMe()->GetpAllocator()->Free(apBehaviour, 0);
}

/**
  \brief Where the light stands at time aTime against the bindings' trigger. While the trigger is on:
         fading in, then on (for good when eFLAG_INFINITE), then fading out after the duration. Once it
         is off (and was updated): fading out from the stop, unless the light had already run out.
  \param aTime       Current time.
  \param apBindings  Bindings of the effect instance.
  \param aLocalTime  Receives the time into the current phase (since the start, or into the fade out).
  \return            cParticleTrigger::eSTATUS_*; eSTATUS_OFF without a trigger.
*/
// 0x831EA470
unsigned int cLionLightDescriptor::IsActive(const cTime &aTime, cLionBindings *apBindings, float &aLocalTime)
{
    cParticleTrigger *pTrigger = apBindings->mpTrigger;
    unsigned int status = cParticleTrigger::eSTATUS_OFF;

    aLocalTime = 0.0f;

    if (pTrigger == NULL)
    {
        return status;
    }

    if (pTrigger->mValue != 0)
    {
        status = cParticleTrigger::eSTATUS_ON;
        aLocalTime = aTime.GetTimeDiffSeconds(pTrigger->mStartTime);

        if (aLocalTime < mFadeInTime)
        {
            return cParticleTrigger::eSTATUS_FADE_IN;
        }

        if ((mFlags & eFLAG_INFINITE) == 0 && aLocalTime > mFadeInTime + mDuration)
        {
            aLocalTime -= mFadeInTime + mDuration;
            status = cParticleTrigger::eSTATUS_FADE_OUT;

            if (aLocalTime >= mFadeOutTime)
            {
                status = cParticleTrigger::eSTATUS_OFF;
            }
        }
    }
    else if (pTrigger->mUpdateTime.GetTimeMilliSeconds() != 0)
    {
        // Switched off: an infinite light always fades out from the stop.
        aLocalTime = ((mFlags & eFLAG_INFINITE) == 0) ? aTime.GetTimeDiffSeconds(pTrigger->mStartTime) : 0.0f;

        if (aLocalTime <= mFadeInTime + mDuration + mFadeOutTime)
        {
            aLocalTime = aTime.GetTimeDiffSeconds(pTrigger->mStopTime);
            status = cParticleTrigger::eSTATUS_FADE_OUT;

            if (aLocalTime >= mFadeOutTime)
            {
                status = cParticleTrigger::eSTATUS_OFF;
            }
        }
    }

    return status;
}

/**
  \brief Evaluates the light at time aTime: while fading, the blend behaviour is the defaults faded
         towards the first key frame; while on, the first key frame itself. The rendered behaviour's
         colour then cycles from mRGBA0 to mRGBA1 by its waveform (time since the trigger's start).
  \param aTime       Current time.
  \param apBindings  Bindings of the effect instance.
  \return            cParticleTrigger::eSTATUS_* (IsActive); nothing is evaluated when off or without
                     key frames.
*/
// 0x831EA660
unsigned int cLionLightDescriptor::Update(const cTime &aTime, cLionBindings *apBindings)
{
    float localTime;
    const unsigned int status = IsActive(aTime, apBindings, localTime);

    mpBehaviour = &mBlend;

    if (mpBehaviours == NULL || status == cParticleTrigger::eSTATUS_OFF)
    {
        return status;
    }

    float weight;

    switch (status)
    {
    case cParticleTrigger::eSTATUS_FADE_IN:
        weight = localTime / mFadeInTime;

        if (weight > 0.0f)
        {
            if (weight >= 1.0f)
            {
                weight = 1.0f;
            }
        }
        else
        {
            weight = 0.0f;
        }

        mBlend.Init();
        mBlend.Lerp(mBlend, *mpBehaviours, weight);
        mpBehaviour = &mBlend;
        break;

    case cParticleTrigger::eSTATUS_ON:
        mpBehaviour = mpBehaviours;
        break;

    case cParticleTrigger::eSTATUS_FADE_OUT:
        weight = 1.0f - localTime / mFadeOutTime;

        if (weight <= 0.0f)
        {
            weight = 0.0f;
        }
        else if (weight >= 1.0f)
        {
            weight = 1.0f;
        }

        mBlend.Init();
        mBlend.Lerp(mBlend, *mpBehaviours, weight);
        mpBehaviour = &mBlend;
        break;
    }

    const float wave = mpBehaviour->mWave.Evaluate(aTime.GetTimeDiffSeconds(apBindings->mpTrigger->mStartTime), apBindings->mSeed);

    mpBehaviour->mRGBA.Lerp(mpBehaviour->mRGBA0, mpBehaviour->mRGBA1, wave);

    return status;
}

/**
  \brief Makes this descriptor a copy of another, with copies of its key frames; without a source, the
         defaults (Init).
  \param apSource  The descriptor to copy, or NULL.
*/
// 0x831EA7B8
void cLionLightDescriptor::CloneInit(const cLionLightDescriptor *apSource)
{
    if (apSource != NULL)
    {
        *this = *apSource;
        mpBehaviour = &mBlend;

        if (mpBehaviours != NULL)
        {
            mpBehaviours = NULL;

            for (const cLionLightBehaviour *pSource = apSource->mpBehaviours; pSource != NULL; pSource = pSource->mpNext)
            {
    #line 89 // the binary's allocation line
                cLionLightBehaviour *pBehaviour = static_cast<cLionLightBehaviour *>(cLionLightParser::GetMe()->GetpAllocator()->Alloc(sizeof(cLionLightBehaviour), __FILE__, __LINE__));

                if (pBehaviour != NULL)
                {
                    pBehaviour->CloneInit(pSource);

                    cLionLightBehaviour **ppLink = &mpBehaviours;

                    for (cLionLightBehaviour *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
                    {
                        ppLink = &pLinked->mpNext;
                    }

                    *ppLink = pBehaviour;
                }
            }
        }

        mpNext = NULL;
    }
    else
    {
        Init();
    }
}
