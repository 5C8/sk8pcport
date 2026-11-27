// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProDescriptor: one post-processing part of a Lion effect: timing, plugin, and the behaviours
/// (key frames) it blends into the settings it renders.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions). LionPostProDescriptor.obj also emitted the inline
/// cLionPostProBehaviour::GetpNext/SetpNext and cLionPostProParser::GetpAllocator first.

#include "lionpostprodescriptor.h"
#include "lionpostprobehaviour.h"
#include "lionpostproparser.h"
#include "lionpostproplugin.h"
#include "lionbindings.h"
#include "particletriggermanager.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <stddef.h>
#include <string.h>

/**
  \brief Sets the defaults: no timing, flags or behaviours; with a plugin, its default settings (a new
         behaviour, initialised) and its descriptor data.
  \param apPlugin  The descriptor's plugin, or NULL.
*/
// 0x831EA8D8
void cLionPostProDescriptor::Init(cLionPostProPlugin *apPlugin)
{
    mDuration = 0.0f;
    mUnused0 = 0.0f;
    mFadeInTime = 0.0f;
    mFadeOutTime = 0.0f;
    mFlags = 0;
    mLoopTime = 0.0f;
    mPauseTime = 0.0f;
    mPriority = 0;
    mRenderGroup = 0;
    mpBehaviour = NULL;
    mpBehaviours = NULL;
    mUnused1 = 0;
    mpDefinition = NULL;
    mpNext = NULL;
    mpLayerGroupName = NULL;
    mpRenderNext = NULL;
    mpBehaviourDefault = NULL;

    if (apPlugin != NULL)
    {
        mpPlugin = apPlugin;
        mpBehaviourDefault = apPlugin->BehaviourCreate();
        mpBehaviourDefault->Init();
        apPlugin->CustomDataInit(this);
    }
    else
    {
        mpPlugin = NULL;
        mpBehaviourDefault = NULL;
    }
}

/**
  \brief Releases the plugin's descriptor data, the default behaviour, the key frames and the layer
         group name.
*/
// 0x831EA9B8
void cLionPostProDescriptor::DeInit()
{
    if (mpPlugin != NULL)
    {
        mpPlugin->CustomDataDeInit(this);
    }

    if (mpBehaviourDefault != NULL)
    {
        if (mpPlugin != NULL)
        {
            mpPlugin->BehaviourDestroy(mpBehaviourDefault);
        }

        mpBehaviourDefault = NULL;
    }

    if (mpPlugin != NULL)
    {
        cLionPostProBehaviour *pBehaviour = mpBehaviours;

        while (pBehaviour != NULL)
        {
            cLionPostProBehaviour *pNext = pBehaviour->mpNext;

            mpPlugin->BehaviourDestroy(pBehaviour);
            pBehaviour = pNext;
        }
    }

    mpBehaviours = NULL;

    if (mpLayerGroupName != NULL)
    {
        cLionPostProParser::GetMe()->GetpAllocator()->Free(mpLayerGroupName, 0);
    }
}

/**
  \brief Makes this descriptor a copy of another: its members, a new default behaviour and copies of
         its key frames (the layer group name is shared). Without a source, Init(NULL).
  \param apSource  The descriptor to copy, or NULL.
*/
// 0x831EAA88
void cLionPostProDescriptor::CloneInit(const cLionPostProDescriptor *apSource)
{
    if (apSource != NULL)
    {
        memcpy(this, apSource, sizeof(cLionPostProDescriptor));

        if (mpBehaviourDefault != NULL)
        {
            mpBehaviourDefault = mpPlugin->BehaviourCreate();
            mpBehaviourDefault->Init();
            mpPlugin->CustomDataInit(this);
        }

        if (mpBehaviours != NULL)
        {
            mpBehaviours = NULL;

            for (const cLionPostProBehaviour *pSource = apSource->mpBehaviours; pSource != NULL; pSource = pSource->mpNext)
            {
                cLionPostProBehaviour *pBehaviour = mpPlugin->BehaviourCreate();

                // A blend of the source with itself copies its settings.
                pBehaviour->Lerp(*pSource, *pSource, 0.0f);

                cLionPostProBehaviour **ppLink = &mpBehaviours;

                pBehaviour->mpNext = NULL;

                for (cLionPostProBehaviour *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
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
  \brief Whether the descriptor shows for the given bindings at time aTime (cParticleTrigger::GetStatus
         of the bindings' trigger with the descriptor's timing).
  \param aTime       Current time.
  \param apBindings  Bindings of the effect instance.
  \param aWeight     Receives the fade weight (0 when inactive).
  \param aLocalTime  Receives the descriptor's local time (0 when there is no status).
  \return            cParticleTrigger::eSTATUS_*; eSTATUS_OFF when disabled or without a trigger.
*/
// 0x831EABB8
unsigned int cLionPostProDescriptor::IsActive(const cTime &aTime, cLionBindings *apBindings, float &aWeight, float &aLocalTime)
{
    unsigned int status = cParticleTrigger::eSTATUS_OFF;

    aWeight = 0.0f;
    aLocalTime = 0.0f;

    if ((mFlags & eFLAG_DISABLED) == 0 && apBindings->mpTrigger != NULL)
    {
        status = apBindings->GetpTrigger()->GetStatus(aTime, mFadeInTime, mDuration, mFadeOutTime, mPauseTime, mLoopTime, mFlags & eFLAG_INFINITE, aWeight, aLocalTime);
    }

    return status;
}

/**
  \brief Evaluates the descriptor for the given bindings at time aTime: the fade weight (clamped to 0..1
         while fading) and the behaviour to render: the key frames while fully on, else the default.
  \param aTime       Current time.
  \param apBindings  Bindings of the effect instance.
  \param aFade       Receives the fade weight.
  \param aBlend      Receives the local time (the key frame position).
  \return            cParticleTrigger::eSTATUS_*; eSTATUS_OFF: nothing to render.
*/
// 0x831EAC30
unsigned int cLionPostProDescriptor::Update(const cTime &aTime, cLionBindings *apBindings, float &aFade, float &aBlend)
{
    unsigned int status = cParticleTrigger::eSTATUS_OFF;

    aFade = 0.0f;
    aBlend = 0.0f;

    if ((mFlags & eFLAG_DISABLED) == 0 && apBindings->mpTrigger != NULL)
    {
        status = apBindings->GetpTrigger()->GetStatus(aTime, mFadeInTime, mDuration, mFadeOutTime, mPauseTime, mLoopTime, mFlags & eFLAG_INFINITE, aFade, aBlend);
    }

    mpBehaviour = mpBehaviourDefault;

    switch (status)
    {
    case cParticleTrigger::eSTATUS_FADE_IN:
    case cParticleTrigger::eSTATUS_FADE_OUT:
    {
        float fade = aFade;

        if (fade <= 0.0f)
        {
            fade = 0.0f;
        }

        aFade = fade;

        if (fade >= 1.0f)
        {
            fade = 1.0f;
        }

        aFade = fade;
        mpBehaviour = mpBehaviourDefault;
        break;
    }

    case cParticleTrigger::eSTATUS_ON:
        aFade = 1.0f;
        mpBehaviour = mpBehaviours;
        break;
    }

    return status;
}

/**
  \brief Appends a new behaviour (key frame) made by the plugin.
  \return  The behaviour, or NULL without a plugin.
*/
// 0x831EAD30
cLionPostProBehaviour *cLionPostProDescriptor::BehaviourAdd()
{
    cLionPostProBehaviour *pBehaviour = NULL;

    if (mpPlugin != NULL)
    {
        pBehaviour = mpPlugin->BehaviourCreate();

        cLionPostProBehaviour **ppLink = &mpBehaviours;

        pBehaviour->mpNext = NULL;

        for (cLionPostProBehaviour *pLinked = *ppLink; pLinked != NULL; pLinked = *ppLink)
        {
            ppLink = &pLinked->mpNext;
        }

        *ppLink = pBehaviour;
    }

    return pBehaviour;
}

/**
  \brief Unlinks a behaviour and releases it through the plugin.
  \param apBehaviour  The behaviour; released (with a plugin) even when it was not in the list.
*/
// 0x831EADA8
void cLionPostProDescriptor::BehaviourRemove(cLionPostProBehaviour *apBehaviour)
{
    if (mpPlugin == NULL)
    {
        return;
    }

    // The walk also stops at a behaviour linked to itself, which is then the one unlinked.
    if (mpBehaviours != NULL && apBehaviour != NULL)
    {
        cLionPostProBehaviour **ppLink = &mpBehaviours;
        cLionPostProBehaviour *pLinked;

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
  \brief Builds the settings at a key frame position, faded in from the plugin's defaults.
         The integer part of aPosition picks the key frame, the fraction blends it towards the next
         one; past the last key frame (or without any), the output gets its plugin defaults (Init).
  \param apOut      Receives the settings.
  \param aPosition  Key frame position.
  \param aFade      Weight of the key frames against the default behaviour.
*/
// 0x831EAE38
void cLionPostProDescriptor::BlendFadeBuild(cLionPostProBehaviour *apOut, float aPosition, float aFade)
{
    int index = (int)aPosition;
    const float fraction = aPosition - (float)index;
    cLionPostProBehaviour *pKey = mpBehaviours;

    while (pKey != NULL && index != 0)
    {
        pKey = pKey->mpNext;
        --index;
    }

    if (pKey != NULL)
    {
        if (fraction == 0.0f || pKey->mpNext == NULL)
        {
            apOut->Lerp(*mpPlugin->mpBehaviourDefault, *pKey, aFade);
        }
        else
        {
            apOut->Lerp(*pKey, *pKey->mpNext, fraction);
            apOut->Lerp(*mpPlugin->mpBehaviourDefault, *apOut, aFade);
        }
    }
    else
    {
        apOut->Init();
    }
}
