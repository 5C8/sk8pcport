// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptBCRender: render tree traversals for masked and clipped items (non-decoupled mode rendering
/// helpers called from AptDecoupleTreeTraversal).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions); Apt 3.02.02 AptBCRender.cpp is the model. Version 2.03
/// walks AptRenderItem revisions through the render target's AptRenderTreeManager at the global
/// render tick (not AptCIH display lists), has no UI effects, and AptDecoupleTreeTraversal itself
/// is in AptDecoupledRender.cpp.

#include "_Apt.h"
#include "AptTarget.h"
#include "AptRenderTree.h"
#include "AptRenderItem.h"
#include "AptCharacter/AptCharacter.h"

/**
  \brief Renders a mask item and its siblings (with their subtrees) for a mask operation.
  \param pCur               The first item to render.
  \param nCurrRenderTick    The render tick (passed down; the tree walk reads gnCurrRenderTick).
  \param pRenderingContext  The rendering context.
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The mask depth.
  \param eAnimLevels        The levels to render.
  \param bUseDepthCompare   Unused here (setmask is still honoured).
*/
// 0x839F9810
void AptDecoupleMaskedTreeTraversal(const AptRenderItem *pCur, int nCurrRenderTick, AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth, AptAnimLevelE eAnimLevels, bool bUseDepthCompare)
{
    for (const AptRenderItem *pNext = pCur; pNext != NULL;
         pNext = gpCurrentTargetRender->GetRenderManager()->Render_GetSibling(pNext, gnCurrRenderTick))
    {
        const AptRenderItem *pChild = gpCurrentTargetRender->GetRenderManager()->Render_GetChild(pNext, gnCurrRenderTick);

        // The binary tests the character type of the first item (pCur), not of pNext, for every
        // sibling (kept as it is).
        bool bCustomControl = (pChild != NULL && pCur->GetCharacterType() == AptCharacterType_CustomControl);

        if (pChild != NULL && !bCustomControl)
        {
            pNext->PushRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
            AptDecoupleMaskedTreeTraversal(pChild, nCurrRenderTick, pRenderingContext, eMaskOperation, nMaskDepth, eAnimLevels, false);
            pNext->PopRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
        }
        else
        {
            // a custom control renders itself inside its own render data, without its children
            if (bCustomControl)
            {
                pNext->PushRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
            }
            pNext->Render(pRenderingContext, eMaskOperation, nMaskDepth);
            if (bCustomControl)
            {
                pNext->PopRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
            }
        }
    }
}

/**
  \brief Renders the items a clipper clips, from pRenderItemBegin up to and including pRenderItemEnd.
  \param pRenderItemBegin   The first item.
  \param nCurrRenderTick    The render tick (passed down; the tree walk reads gnCurrRenderTick).
  \param pRenderingContext  The rendering context.
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The mask depth.
  \param eAnimLevels        The levels to render.
  \param bUseDepthCompare   Unused here.
  \param pRenderItemEnd     The last item, or NULL to render all siblings.
*/
// 0x839F9980
void AptDecoupleTreeTraversalClipper(const AptRenderItem *pRenderItemBegin, int nCurrRenderTick, AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth, AptAnimLevelE eAnimLevels, bool bUseDepthCompare, const AptRenderItem *pRenderItemEnd)
{
    const AptRenderItem *pNext = pRenderItemBegin;

    while (pNext != NULL)
    {
        const AptRenderItem *pChild = gpCurrentTargetRender->GetRenderManager()->Render_GetChild(pNext, gnCurrRenderTick);
        bool bCustomControl = (pChild != NULL && pNext->GetCharacterType() == AptCharacterType_CustomControl);

        if (pChild != NULL && !bCustomControl)
        {
            pNext->PushRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
            AptDecoupleTreeTraversalClipper(pChild, nCurrRenderTick, pRenderingContext, eMaskOperation, nMaskDepth, eAnimLevels, false, pRenderItemEnd);
            pNext->PopRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
        }
        else
        {
            if (bCustomControl)
            {
                pNext->PushRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
            }
            pNext->Render(pRenderingContext, eMaskOperation, nMaskDepth);
            if (bCustomControl)
            {
                pNext->PopRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
            }
        }

        if (pNext == pRenderItemEnd)
        {
            break;
        }
        pNext = gpCurrentTargetRender->GetRenderManager()->Render_GetSibling(pNext, gnCurrRenderTick);
    }
}

/**
  \brief Renders a clipper and the siblings it clips (those deeper than its clip depth).
  \param pCur               The clipper.
  \param nCurrRenderTick    The render tick (passed down; the tree walk reads gnCurrRenderTick).
  \param pRenderingContext  The rendering context.
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The mask depth.
  \param eAnimLevels        The levels to render.
  \param bUseDepthCompare   Unused here.
  \return                   The last item rendered.
*/
// 0x839F9AF8
AptRenderItem *AptDecoupleClippedTreeTraversal(AptRenderItem *pCur, int nCurrRenderTick, AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth, AptAnimLevelE eAnimLevels, bool bUseDepthCompare)
{
    AptRenderItem *pNext = pCur;
    AptRenderItem *pTmpSibling;

    do
    {
        pTmpSibling = pNext;

        const AptRenderItem *pChild = gpCurrentTargetRender->GetRenderManager()->Render_GetChild(pNext, gnCurrRenderTick);
        bool bCustomControl = (pChild != NULL && pNext->GetCharacterType() == AptCharacterType_CustomControl);

        if (pChild != NULL && !bCustomControl)
        {
            pNext->PushRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
            AptDecoupleTreeTraversalClipper(pChild, nCurrRenderTick, pRenderingContext, eMaskOperation, nMaskDepth, eAnimLevels, false, NULL);
            pNext->PopRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
        }
        else
        {
            if (bCustomControl)
            {
                pNext->PushRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
            }
            pNext->Render(pRenderingContext, eMaskOperation, nMaskDepth);
            if (bCustomControl)
            {
                pNext->PopRenderData(pRenderingContext, eMaskOperation, nMaskDepth);
            }
        }

        pNext = gpCurrentTargetRender->GetRenderManager()->Render_GetSibling(pNext, gnCurrRenderTick);
    }
    // The binary continues only while the next sibling has a clip depth of its own (>= 0), as well
    // as lying within this clipper's clip depth (kept as it is).
    while (pNext != NULL && pCur->GetClipDepth() < pNext->GetDepth() && pNext->GetClipDepth() >= 0);

    return pTmpSibling;
}
