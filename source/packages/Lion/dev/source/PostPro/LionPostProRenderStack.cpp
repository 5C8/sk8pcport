// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProRenderStack: collects the active post-processing descriptors of a render group, mixes
/// those of each plugin by priority and distance, and renders the result.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "lionpostprorenderstack.h"
#include "lionpostprobehaviour.h"
#include "lionpostprodescriptor.h"
#include "lionpostproplugin.h"
#include "liontokeniser.h"

#include <stddef.h>

/**
  \brief Empties the stack.
*/
// 0x831F4AB8
void cLionPostProRenderStack::Init()
{
    mEntryCount = 0;

    for (unsigned int plugin = 0; plugin < kMAX_PLUGINS; ++plugin)
    {
        mpPluginEntries[plugin] = NULL;
    }
}

/**
  \brief Adds an active descriptor (ignored when the stack is full) to the list of its plugin.
  \param apDescriptor  The descriptor.
  \param apBindings    The effect instance it belongs to.
  \param aBlend        Key frame position (cLionPostProDescriptor::Update).
  \param aDistance     Distance from the camera to the instance.
  \param aFade         Fade in/out weight (cLionPostProDescriptor::Update).
  \param aScale        The instance's scale.
*/
// 0x831F4AE0
void cLionPostProRenderStack::Add(cLionPostProDescriptor *apDescriptor, cLionBindings *apBindings, float aBlend, float aDistance, float aFade, float aScale)
{
    if (mEntryCount >= kMAX_ENTRIES)
    {
        return;
    }

    sLionPostProRenderStackEntry *pEntry = &mEntries[mEntryCount];

    pEntry->mpDescriptor = apDescriptor;
    pEntry->mpBindings = apBindings;
    pEntry->mScale = aScale;
    pEntry->mFade = aFade;
    pEntry->mBlend = aBlend;
    pEntry->mDistance = aDistance;
    pEntry->mpNext = NULL;
    ++mEntryCount;

    if (apDescriptor->mpPlugin->mID < kMAX_PLUGINS && pEntry != NULL)
    {
        pEntry->mpNext = mpPluginEntries[apDescriptor->mpPlugin->mID];
        mpPluginEntries[apDescriptor->mpPlugin->mID] = pEntry;
    }
}

/**
  \brief Turns the distances of a plugin's entries of one priority into mixing weights that sum to 1:
         the nearer an entry (by squared distance), the larger its weight; equal weights when all are as
         far. Also finds the next priority to mix.
  \param apEntries  The plugin's entry list (NULL: nothing to do).
  \param aPriority  The descriptor priority whose entries are weighted.
  \return           The lowest priority above aPriority among the entries, or 0 when there is none.
*/
// 0x831F4B70
int cLionPostProRenderStack::WeightingsAssign(sLionPostProRenderStackEntry *apEntries, int aPriority)
{
    int nextPriority = 0;

    if (apEntries != NULL)
    {
        // The range starts from the first entry's distance, before squaring (whatever its priority).
        float distanceMin = apEntries->mDistance;
        float distanceMax = distanceMin;
        int count = 0;
        sLionPostProRenderStackEntry *pEntry;

        for (pEntry = apEntries; pEntry != NULL; pEntry = pEntry->mpNext)
        {
            const int priority = pEntry->mpDescriptor->mPriority;

            if (priority == aPriority)
            {
                ++count;

                const float squared = pEntry->mDistance * pEntry->mDistance;

                pEntry->mDistance = squared;

                if (distanceMin >= squared)
                {
                    distanceMin = squared;
                }

                if (distanceMax <= squared)
                {
                    distanceMax = squared;
                }
            }
            else if (priority > aPriority && (nextPriority == 0 || priority < nextPriority))
            {
                nextPriority = priority;
            }
        }

        // Mirror the distances in the range, so the nearest gets the largest share.
        const float range = distanceMin + distanceMax;
        float total = 0.0f;

        for (pEntry = apEntries; pEntry != NULL; pEntry = pEntry->mpNext)
        {
            if (pEntry->mpDescriptor->mPriority == aPriority)
            {
                pEntry->mDistance = range - pEntry->mDistance;
                total += pEntry->mDistance;
            }
        }

        if (total != 0.0f)
        {
            const float recipTotal = 1.0f / total;

            for (pEntry = apEntries; pEntry != NULL; pEntry = pEntry->mpNext)
            {
                if (pEntry->mpDescriptor->mPriority == aPriority)
                {
                    pEntry->mDistance *= recipTotal;
                }
            }
        }
        else
        {
            // All as far: equal shares.
            const float share = 1.0f / (float)count;

            for (pEntry = apEntries; pEntry != NULL; pEntry = pEntry->mpNext)
            {
                if (pEntry->mpDescriptor->mPriority == aPriority)
                {
                    pEntry->mDistance = share;
                }
            }
        }
    }

    return nextPriority;
}

/**
  \brief Renders each plugin's entries. A mixable plugin's entries are mixed priority by priority,
         lowest first, into its blend behaviours (the entries of one priority weighted by
         WeightingsAssign, each priority's mix blended over the previous one by its largest fade) and
         rendered once; the entries of other plugins render one by one.
*/
// 0x831F4CB8
void cLionPostProRenderStack::Mix()
{
    for (unsigned int pluginIndex = 0; pluginIndex < kMAX_PLUGINS; ++pluginIndex)
    {
        if (mpPluginEntries[pluginIndex] == NULL)
        {
            continue;
        }

        cLionPostProPlugin *pPlugin = mpPluginEntries[pluginIndex]->mpDescriptor->mpPlugin;

        if (pPlugin->IsMixable())
        {
            // mpBehaviourBlend[0] and [2] take turns holding the mix and the previous priority's mix;
            // [1] is the scratch behaviour of each further entry.
            cLionPostProBehaviour *pMix = pPlugin->mpBehaviourBlend[0];
            cLionPostProBehaviour *pOther = pPlugin->mpBehaviourBlend[2];
            int nextPriority = 0;
            int built = false;
            unsigned int firstCount = 0;
            sLionPostProRenderStackEntry *pEntry;

            do
            {
                cLionPostProBehaviour *pPrevious = pMix;

                pMix = pOther;
                pOther = pPrevious;

                const int priority = nextPriority;
                unsigned int count = 0;
                float fadeMax = 0.0f;

                nextPriority = WeightingsAssign(mpPluginEntries[pluginIndex], priority);

                for (pEntry = mpPluginEntries[pluginIndex]; pEntry != NULL; pEntry = pEntry->mpNext)
                {
                    if (pEntry->mpDescriptor->mPriority == priority)
                    {
                        // The first entry starts the mix; after the first priority mixed it starts unfaded.
                        if (count == 0)
                        {
                            float fade = 1.0f;

                            if (!built)
                            {
                                fade = pEntry->mFade;
                            }

                            pEntry->mpDescriptor->BlendFadeBuild(pMix, pEntry->mScale, fade);
                        }

                        if (fadeMax <= pEntry->mFade)
                        {
                            fadeMax = pEntry->mFade;
                        }

                        ++count;
                    }
                }

                if (count != 0)
                {
                    pEntry = mpPluginEntries[pluginIndex];

                    if (count > 1)
                    {
                        // The mix is scaled by the list head's weight (whatever its priority), then the
                        // other entries of the priority are added in by theirs.
                        pPlugin->GetpTokenTable()->Mul(pMix, pMix, pEntry->mDistance);

                        while (pEntry->mpNext != NULL)
                        {
                            pEntry = pEntry->mpNext;

                            if (pEntry->mpDescriptor->mPriority == priority)
                            {
                                pEntry->mpDescriptor->BlendFadeBuild(pPlugin->mpBehaviourBlend[1], pEntry->mScale, pEntry->mFade);
                                pPlugin->GetpTokenTable()->Mul(pPlugin->mpBehaviourBlend[1], pPlugin->mpBehaviourBlend[1], pEntry->mDistance);
                                pPlugin->GetpTokenTable()->Add(pMix, pPlugin->mpBehaviourBlend[1], pMix);
                            }
                        }
                    }

                    built = true;
                }

                if (firstCount != 0)
                {
                    pMix->Lerp(*pPrevious, *pMix, fadeMax);
                }
                else
                {
                    firstCount = count;
                }
            }
            while (nextPriority != 0);

            // Rendered with the last entry walked (NULL when the last priority had no entry: binary
            // behaviour, kept).
            pMix->Render(pEntry->mpDescriptor, pEntry->mpBindings, pEntry->mBlend);
        }
        else
        {
            for (sLionPostProRenderStackEntry *pEntry = mpPluginEntries[pluginIndex]; pEntry != NULL; pEntry = pEntry->mpNext)
            {
                cLionPostProPlugin *pEntryPlugin = pEntry->mpDescriptor->mpPlugin;

                pEntry->mpDescriptor->BlendFadeBuild(pEntryPlugin->mpBehaviourBlend[0], pEntry->mScale, pEntry->mFade);
                pEntryPlugin->mpBehaviourBlend[0]->Render(pEntry->mpDescriptor, pEntry->mpBindings, pEntry->mBlend);
            }
        }
    }
}

// 0x831F4F60
void cLionPostProRenderStack::Render()
{
    Mix();
}
