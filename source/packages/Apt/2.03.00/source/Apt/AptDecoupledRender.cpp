// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptDecoupledRender: the render thread's walk of the render item tree (the decoupled render
/// tree of the current render tick), with masks, clippers, prerasterized instances and the
/// clean-up of hidden subtrees.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions). The binary's __FILE__ names AptDecoupledRender.cpp for
/// AptDecoupleTreeTraversal; Apt 3.02.02 has that function in AptBCRender.cpp and is the model for
/// it. The helpers before it are only called from it, so they were placed here (UNPROVEN).
/// Version 2.03 walks AptRenderItem revisions through the render target's AptRenderTreeManager,
/// can draw an instance from a prerasterized texture (AptUserFunctions::pfn*PrerasterizedTexture)
/// and has no UI effects. Asserts sit on the binary's lines (#line).

#include "_Apt.h"
#include "AptTarget.h"
#include "AptRenderTree.h"
#include "AptRenderItem.h"
#include "AptValue/AptCIH.h"
#include "Display/AptRenderingContext.h"
#include "AptStd/AptMath.h"


/**
  \brief Walks a hidden subtree's siblings and recurses into their children and masks that are
         pending hidden; the Render_Get*Invisible walk releases what the hidden items left.
  \param pItem            The first item.
  \param nCurrRenderTick  The render tick (passed down; the walk reads gnCurrRenderTick).
*/
// 0x839F96B8
void AptCleanupInvisibleMovieClipInternal(const AptRenderItem *pItem, int nCurrRenderTick)
{
    AptRenderTreeManager *pManager = gpCurrentTargetRender->GetRenderManager();

    for (const AptRenderItem *pSibling = pItem; pSibling != NULL;
         pSibling = pManager->Render_GetSiblingInvisible(pSibling, gnCurrRenderTick))
    {
        AptRenderItem *pChild = pManager->Render_GetChildInvisible(pSibling, gnCurrRenderTick);
        AptRenderItem *pMask = pManager->Render_GetMaskInvisible(pSibling, gnCurrRenderTick);

        if (pMask != NULL && pMask->GetIsPendingHiddenByTree())
        {
            AptCleanupInvisibleMovieClipInternal(pMask, nCurrRenderTick);
        }
        if (pChild != NULL && pChild->GetIsPendingHiddenByTree())
        {
            AptCleanupInvisibleMovieClipInternal(pChild, nCurrRenderTick);
        }
    }
}

/**
  \brief Cleans up below an invisible item: its child and mask subtrees that are pending hidden.
  \param pItem            The invisible item.
  \param nCurrRenderTick  The render tick.
*/
// 0x839F9770
void AptDecoupleTreeCleanUpInvisibleRI(const AptRenderItem *__restrict pItem, int nCurrRenderTick)
{
    AptRenderTreeManager *pManager = gpCurrentTargetRender->GetRenderManager();
    AptRenderItem *pChild = pManager->Render_GetChildInvisible(pItem, gnCurrRenderTick);
    AptRenderItem *pMask = pManager->Render_GetMaskInvisible(pItem, gnCurrRenderTick);

    if (pChild != NULL && pChild->GetIsPendingHiddenByTree())
    {
        AptCleanupInvisibleMovieClipInternal(pChild, nCurrRenderTick);
    }
    if (pMask != NULL && pMask->GetIsPendingHiddenByTree())
    {
        AptCleanupInvisibleMovieClipInternal(pMask, nCurrRenderTick);
    }
}

/**
  \brief Renders an item without walking its children (a leaf, or a custom control, which renders
         itself inside its own render data).
  \param pItem              The item.
  \param bPushRenderData    true to render inside the item's render data (custom controls).
  \param pRenderingContext  The rendering context.
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The mask depth.
*/
// 0x839ED6C0
void AptRenderLeaf(const AptRenderItem *pItem, bool bPushRenderData, AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth)
{
    if (bPushRenderData)
    {
        pItem->PushRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
    }
    pItem->Render(pRenderingContext, eMaskOperation, nMaskDepth);
    if (bPushRenderData)
    {
        pItem->PopRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
    }
}

/**
  \brief Draws an instance from its prerasterized texture at the item's matrices.
  \param pCIH               The instance (holds the texture and where to draw it).
  \param pItem              Its render item.
  \param pRenderingContext  The rendering context.
*/
// 0x83A127E0
void AptDrawPrerasterizedTexture(AptCIH *pCIH, AptRenderItem *pItem, AptRenderingContext *pRenderingContext)
{
    PushMatrices(pRenderingContext, pItem);
    gAptFuncs.pfnDrawPrerasterizedTexture(pCIH->GetRaster(), pCIH->GetRasterX(), pCIH->GetRasterY(), pCIH->GetRasterZ(),
                                          pCIH->GetRasterWidth(), pCIH->GetRasterHeight());
    if (AptOptIsEnabled(APT_OPT_SPRTREE))
    {
        AptMath::ClipStackPop();
    }
    else
    {
        pRenderingContext->popColourTransform();
        pRenderingContext->popVertexMatrix();
    }
}

/**
  \brief Renders a render item and its siblings with their subtrees: masked items between their
         mask's add and subtract passes, clipped runs through the clipper traversals, invisible
         items cleaned up, and prerasterized instances drawn from their texture (finishing the
         texture once the instance has rendered into it for its threshold of ticks).
  \param pCur               The first item.
  \param nCurrRenderTick    The render tick.
  \param pRenderingContext  The rendering context.
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The mask depth.
  \param eAnimLevels        The levels to render.
  \param bUseDepthCompare   true at the root: only items whose depth (level) is in eAnimLevels.
*/
// 0x83A12878
void AptDecoupleTreeTraversal(AptRenderItem *pCur, int nCurrRenderTick, AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth, AptAnimLevelE eAnimLevels, bool bUseDepthCompare)
{
    const AptRenderItem *pMaskRenderItemBegin = NULL;   // the clipper of the clipped run being drawn
    AptRenderItem *pMaskRenderItemEnd = NULL;           // the last item it clips
    AptRenderItem *pSibling = pCur;

    // Nothing is drawn below an instance that skips evaluation, unless an instance on the removed
    // list is met first walking up.
    for (AptCIH *pCIH = pCur->GetCIH(); pCIH != NULL; pCIH = pCIH->GetDisplayListParent())
    {
        if (pCIH->GetInRemList())
        {
            break;
        }
        if (pCIH->IsSkipEval())
        {
            return;
        }
    }

    while (true)
    {
        if (!bUseDepthCompare || ((1 << pSibling->GetDepth()) & eAnimLevels))
        {
#line 584
            APT_ASSERT(pSibling != NULL);
            const AptRenderItem *pMask = NULL;

            // If we are clipping and this object is not clipped, push out the clipped stuff and
            // continue to render as normal.
            if (pMaskRenderItemBegin != NULL && pMaskRenderItemBegin->GetClipDepth() < pSibling->GetDepth())
            {
                nMaskDepth--;
                AptDecoupleTreeTraversalClipper(pMaskRenderItemBegin, nCurrRenderTick, pRenderingContext, AptMaskRenderOperation_Subtract, nMaskDepth, eAnimLevels, bUseDepthCompare, pMaskRenderItemEnd);
                pMaskRenderItemBegin = NULL;
                pMaskRenderItemEnd = NULL;
            }

            // A prerasterized instance: drawn from its texture while the texture is valid; while
            // it is invalid the instance renders normally (into the texture) and the texture is
            // finished once the raster ticks pass the threshold.
            AptCIH *pCIH = pSibling->GetCIH();
            bool bFinishRaster = false;
            bool bDrawRaster = false;
            if (pCIH != NULL && !pCIH->GetInRemList() && pSibling->IsRasterized() &&
                pCIH->GetRasterWidth() != 0 && pCIH->GetRasterHeight() != 0)
            {
                if (pCIH->IsRasterInvalid())
                {
                    bFinishRaster = pCIH->IncrementRasterTicks() > pCIH->GetRasterThreshold();
                }
                else
                {
                    bDrawRaster = true;
                }
            }

            if (bDrawRaster)
            {
                AptDrawPrerasterizedTexture(pSibling->GetCIH(), pSibling, pRenderingContext);
            }
            else
            {
                if (pMaskRenderItemBegin == NULL && pSibling->GetClipDepth() >= 0)
                {
                    // This item is a clipper: draw the run it clips.
                    pMaskRenderItemEnd = AptDecoupleClippedTreeTraversal(pSibling, nCurrRenderTick, pRenderingContext, AptMaskRenderOperation_Add, nMaskDepth, eAnimLevels, bUseDepthCompare);
                    pMaskRenderItemBegin = pSibling;
#line 644
                    APT_ASSERT(pMaskRenderItemEnd != NULL);
                    pSibling = pMaskRenderItemEnd;
                    nMaskDepth++;
                }
                else if (!pSibling->GetIsVisible())
                {
                    AptDecoupleTreeCleanUpInvisibleRI(pSibling, nCurrRenderTick);
                }
                else
                {
                    if (pSibling->GetHasMask())
                    {
                        pMask = gpCurrentTargetRender->GetRenderManager()->Render_GetMask(pSibling, nCurrRenderTick);
#line 653
                        APT_ASSERT(pMask->GetIsMask() == true);
                        pMask->PushRenderDataAbsolute(pRenderingContext);
                        AptDecoupleMaskedTreeTraversal(pMask, nCurrRenderTick, pRenderingContext, AptMaskRenderOperation_Add, nMaskDepth, eAnimLevels, bUseDepthCompare);
                        pMask->PopRenderData(pRenderingContext, AptMaskRenderOperation_Add, nMaskDepth);
                        nMaskDepth++;
                    }

                    if (!pSibling->GetIsMask())
                    {
                        AptRenderItem *pChild = gpCurrentTargetRender->GetRenderManager()->Render_GetChild(pSibling, gnCurrRenderTick);
                        bool bCustomControl = (pChild != NULL && pSibling->GetCharacterType() == AptCharacterType_CustomControl);

                        if (pChild == NULL || bCustomControl)
                        {
                            AptRenderLeaf(pSibling, bCustomControl, pRenderingContext, eMaskOperation, nMaskDepth);
                        }
                        else
                        {
                            pSibling->PushRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
                            AptDecoupleTreeTraversal(pChild, nCurrRenderTick, pRenderingContext, eMaskOperation, nMaskDepth, eAnimLevels, false);
                            pSibling->PopRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
                        }
                    }

                    if (pMask != NULL)
                    {
                        nMaskDepth--;
                        pMask->PushRenderDataAbsolute(pRenderingContext);
                        AptDecoupleMaskedTreeTraversal(pMask, nCurrRenderTick, pRenderingContext, AptMaskRenderOperation_Subtract, nMaskDepth, eAnimLevels, bUseDepthCompare);
                        pMask->PopRenderData(pRenderingContext, AptMaskRenderOperation_Subtract, nMaskDepth);
                    }
                }

                if (bFinishRaster && gAptFuncs.pfnEndPrerasterizedTexture(pCIH->GetRaster()))
                {
                    pCIH->SetRasterInvalid(false);
                    AptDrawPrerasterizedTexture(pCIH, pSibling, pRenderingContext);
                }
#line 707
                APT_ASSERT(pSibling != NULL);
            }
        }

        pSibling = gpCurrentTargetRender->GetRenderManager()->Render_GetSibling(pSibling, gnCurrRenderTick);
        if (pSibling == NULL)
        {
            break;
        }
    }

    // If we are still clipping, push out the clipped stuff.
    if (pMaskRenderItemBegin != NULL)
    {
        nMaskDepth--;
        AptDecoupleTreeTraversalClipper(pMaskRenderItemBegin, nCurrRenderTick, pRenderingContext, AptMaskRenderOperation_Subtract, nMaskDepth, eAnimLevels, bUseDepthCompare, pMaskRenderItemEnd);
    }
}
