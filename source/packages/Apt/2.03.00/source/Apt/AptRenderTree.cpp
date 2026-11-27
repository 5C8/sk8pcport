// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptRenderTreeManager: creating and updating render item revisions for the simulation, and
/// walking the revisions valid at the render tick for the render thread.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (its asserts name
/// source\Apt\AptRenderTree.cpp and give the lines, set with #line), with the Apt 3.02.02
/// AptBCRenderTree.cpp as the model; names of locals are reconstructions. Update_ItemMoved,
/// Update_ItemSetMaskState, Update_ItemNextSiblingChanged and Update_ItemFirstChildChanged are
/// here (strip98: their only AptRenderItem.cpp asserts are the inlined Manager_SetNextSibling /
/// Manager_SetFirstChild's; Skate It 2.06.01 and Apt 3.02.02 define Update_ItemMoved in
/// AptBCRenderTree.cpp; the binary's emission runs fit both files, so UNPROVEN).

#include "_Apt.h"
#include "AptRenderTree.h"
#include "AptCharacterInst.h"
#include "AptValue/AptCIH.h"
#include "Display/AptDisplayListState.h"

/**
  \brief Creates the render item of a new character instance.
  \param pItemOwner          The instance's handle.
  \param pCharacter          Its character.
  \param nCurrentUpdateTick  The tick the item is created on.
  \return                    The new item.
*/
// 0x83A1CE50
AptRenderItem *AptRenderTreeManager::Update_CreateItem(AptCIH *pItemOwner, AptCharacter *pCharacter, int nCurrentUpdateTick)
{
    return AptRenderItem::Manager_CreateItem(pItemOwner, pCharacter, nCurrentUpdateTick);
}

/**
  \brief Notification that an instance moved in the display list: its item is linked after the
  previous item that is not a mask (or as its parent's first child, or as the root), and to the
  next item that is not a mask.
  \param pItemOwner          The instance's handle.
  \param nCurrentUpdateTick  The tick of the move.
*/
// 0x83A0F5E8
void AptRenderTreeManager::Update_ItemMoved(AptCIH *pItemOwner, int nCurrentUpdateTick)
{
    if (pItemOwner->GetCharacterInst() == NULL)
    {
        return;
    }

    AptRenderItem *pItem = pItemOwner->GetCharacterInst()->GetRenderItemWritable();

    // Masks are not linked as siblings: find the previous item that is not one
    AptCIH *pPrev = pItemOwner->GetDisplayListPrevious();
    if (pPrev != NULL)
    {
        while (pPrev != NULL && pPrev->IsMask())
        {
            pPrev = pPrev->GetDisplayListPrevious();
        }

        if (pPrev != NULL)
        {
            pPrev->GetCharacterInst()->GetRenderItemWritable()->Manager_SetNextSibling(pItem);
        }
        else
        {
            pItemOwner->GetDisplayListParent()->GetCharacterInst()->GetRenderItemWritable()->Manager_SetFirstChild(pItem);
        }
    }
    else if (pItemOwner->GetDisplayListParent() != NULL)
    {
        pItemOwner->GetDisplayListParent()->GetCharacterInst()->GetRenderItemWritable()->Manager_SetFirstChild(pItem);
    }
    else
    {
        Update_SetRootItem(pItemOwner, nCurrentUpdateTick);
    }

    // And the next item that is not a mask
    AptCIH *pNext = pItemOwner->GetDisplayListNext();
    while (pNext != NULL && pNext->IsMask())
    {
        pNext = pNext->GetDisplayListNext();
    }

    if (pNext != NULL)
    {
        pItem->Manager_SetNextSibling(pNext->GetCharacterInst()->GetRenderItem());
    }
    else
    {
        pItem->Manager_SetNextSibling(NULL);
    }
}

/**
  \brief Notification that an instance became a mask or stopped being one: a mask is taken out of
  the sibling chain (its neighbours are linked to each other), a former mask is linked back in.
  \param pItemOwner          The instance's handle.
  \param nCurrentUpdateTick  The tick of the change.
  \param bIsMask             True if the instance is now a mask.
*/
// 0x839FAC58
void AptRenderTreeManager::Update_ItemSetMaskState(AptCIH *pItemOwner, int nCurrentUpdateTick, bool bIsMask)
{
    if (pItemOwner->GetCharacterInst() == NULL)
    {
        return;
    }

    AptRenderItem *pItem = pItemOwner->GetCharacterInst()->GetRenderItemWritable();
    AptRenderItem *pNextItem = NULL;
    AptRenderItem *pPrevItem = NULL;

    if (bIsMask)
    {
        // The neighbours that are not masks
        AptCIH *pNext = pItemOwner->GetDisplayListNext();
        while (pNext != NULL && pNext->IsMask())
        {
            pNext = pNext->GetDisplayListNext();
        }
        if (pNext != NULL)
        {
            pNextItem = pNext->GetCharacterInst()->GetRenderItemWritable();
        }

        AptCIH *pPrev = pItemOwner->GetDisplayListPrevious();
        while (pPrev != NULL && pPrev->IsMask())
        {
            pPrev = pPrev->GetDisplayListPrevious();
        }
        if (pPrev != NULL)
        {
            pPrevItem = pPrev->GetCharacterInst()->GetRenderItemWritable();
        }

        // Take the item out of the chain
        if (pNextItem != NULL)
        {
            if (pPrevItem == NULL)
            {
                pItemOwner->GetDisplayListParent()->GetCharacterInst()->GetRenderItemWritable()->Manager_SetFirstChild(pNextItem);
            }
            pItem->Manager_SetNextSibling(NULL);
        }

        if (pPrevItem != NULL)
        {
            pPrevItem->Manager_SetNextSibling(pNextItem);
        }

        if (pNextItem == NULL && pPrevItem == NULL)
        {
            pItemOwner->GetDisplayListParent()->GetCharacterInst()->GetRenderItemWritable()->Manager_SetFirstChild(NULL);
        }
    }
    else
    {
        AptCIH *pNext = pItemOwner->GetDisplayListNext();
        while (pNext != NULL && pNext->IsMask())
        {
            pNext = pNext->GetDisplayListNext();
        }
        if (pNext != NULL)
        {
            pNextItem = pNext->GetCharacterInst()->GetRenderItemWritable();
        }

        // Link the item in after the previous item that is not a mask, or as the first child
        AptCIH *pPrev = pItemOwner->GetDisplayListPrevious();
        while (pPrev != NULL && pPrev->IsMask())
        {
            pPrev = pPrev->GetDisplayListPrevious();
        }

        AptRenderItem *pPrevSibling = NULL;
        if (pPrev != NULL)
        {
            pPrevSibling = pPrev->GetCharacterInst()->GetRenderItemWritable();
        }

        if (pPrevSibling != NULL)
        {
            pPrevSibling->Manager_SetNextSibling(pItem);
        }
        else
        {
            AptCIH *pParent = pItemOwner->GetDisplayListParent();
            if (pParent != NULL && pParent->GetCharacterInst() != NULL)
            {
                pParent->GetCharacterInst()->GetRenderItemWritable()->Manager_SetFirstChild(pItem);
            }
        }

        if (pNextItem != NULL)
        {
            pItem->Manager_SetNextSibling(pNextItem);
        }
    }
}

/**
  \brief Notification that an instance's next sibling changed: its item is linked to the
  sibling's (masks included).
  \param pItemOwner          The instance's handle.
  \param nCurrentUpdateTick  The tick of the change.
*/
// 0x839FAF38
void AptRenderTreeManager::Update_ItemNextSiblingChanged(AptCIH *pItemOwner, int nCurrentUpdateTick)
{
    if (pItemOwner->GetCharacterInst() == NULL)
    {
        return;
    }

    AptRenderItem *pItem = pItemOwner->GetCharacterInst()->GetRenderItemWritable();
    if (pItemOwner->GetDisplayListNext() != NULL)
    {
        pItem->Manager_SetNextSibling(pItemOwner->GetDisplayListNext()->GetCharacterInst()->GetRenderItem());
    }
    else
    {
        pItem->Manager_SetNextSibling(NULL);
    }
}

/**
  \brief Notification that an instance's first child changed: its item is linked to the child's.
  \param pItemOwner          The instance's handle.
  \param nCurrentUpdateTick  The tick of the change.
*/
// 0x839FB010
void AptRenderTreeManager::Update_ItemFirstChildChanged(AptCIH *pItemOwner, int nCurrentUpdateTick)
{
    if (pItemOwner->GetCharacterInst() == NULL)
    {
        return;
    }

    AptRenderItem *pItem = pItemOwner->GetCharacterInst()->GetRenderItemWritable();
    if (pItemOwner->GetFirstChild() != NULL)
    {
        pItem->Manager_SetFirstChild(pItemOwner->GetFirstChild()->GetCharacterInst()->GetRenderItem());
    }
    else
    {
        pItem->Manager_SetFirstChild(NULL);
    }
}

/**
  \brief Marks a removed instance's item deleted.
  \param pItem               The item.
  \param nCurrentUpdateTick  The tick of the removal.
*/
// 0x839F00C0
void AptRenderTreeManager::Update_ItemRemoved(AptRenderItem *pItem, int nCurrentUpdateTick)
{
    pItem->Manager_SetDeletionMark(true);
}

/**
  \brief Notification that an instance was inserted (called after the insert, so its place in the
  display list is known): its item is no longer deleted, and it is linked where it now is.
  \param pItemOwner          The instance's handle.
  \param nCurrentUpdateTick  The tick of the insert.
*/
// 0x83A0F780
void AptRenderTreeManager::Update_ItemInserted(AptCIH *pItemOwner, int nCurrentUpdateTick)
{
    AptRenderItem *pItem = pItemOwner->GetCharacterInst()->GetRenderItemWritable();
    pItem->Manager_SetDeletionMark(false);
    Update_ItemMoved(pItemOwner, nCurrentUpdateTick);
}

/**
  \brief Gives \a pNeedsCIHRenderState a clone of \a pCIH's render item, linked into the tree
  where \a pNeedsCIHRenderState is (its first child, its previous sibling's next and its next).
  \param pCIH                  The instance whose render state is copied.
  \param pNeedsCIHRenderState  The instance that gets the copy.
  \param nCurrentUpdateTick    The tick the clone is created on.
*/
// 0x839FB0F0
void AptRenderTreeManager::Update_CloneItem(const AptCIH *pCIH, AptCIH *pNeedsCIHRenderState, int nCurrentUpdateTick)
{
    // Not modified here; the const is cast away as in later versions.
    AptRenderItem *pItem = (AptRenderItem *)pCIH->GetCharacterInst()->GetRenderItem();
    AptRenderItem *pNewItem = pItem->Manager_CloneNewItem(nCurrentUpdateTick);

#line 455
    APT_ASSERT(pItem->IsWritableForThisTick(nCurrentUpdateTick));

    if (pNeedsCIHRenderState->IsSpriteInstBase())
    {
        AptDisplayListState *pState = pNeedsCIHRenderState->GetSpriteInstBase()->mDisplayList.getState();
        if (pState != NULL)
        {
            const AptCIH *pFirstChild = pState->GetFirstItem();
            if (pFirstChild != NULL)
            {
                pNewItem->Manager_SetFirstChild(pFirstChild->GetCharacterInst()->mpRenderItem);
            }
        }
    }

    AptCIH *pPrevious = pNeedsCIHRenderState->GetDisplayListPrevious();
    if (pPrevious != NULL)
    {
        pPrevious->GetCharacterInst()->GetRenderItemWritable()->Manager_SetNextSibling(pNewItem);
    }

    AptCIH *pNext = pNeedsCIHRenderState->GetDisplayListNext();
    if (pNext != NULL)
    {
        pNewItem->Manager_SetNextSibling(pNext->GetCharacterInst()->mpRenderItem);
    }

    pNeedsCIHRenderState->GetCharacterInst()->mpRenderItem = pNewItem;
}

/**
  \brief Makes \a pRoot's item the root of the tree from this tick on (a new entry of the root
  list when the root changes).
  \param pRoot               The root instance (nothing happens for NULL).
  \param nCurrentUpdateTick  The tick of the change.
*/
// 0x83A07238
void AptRenderTreeManager::Update_SetRootItem(AptCIH *pRoot, int nCurrentUpdateTick)
{
    if (pRoot == NULL)
    {
        return;
    }

    AptRenderItem *pItem = pRoot->GetCharacterInst()->GetRenderItemWritable();

    if (mpRootListHead == NULL)
    {
        mpRootListHead = AptRenderItemRootList::StartTree(pItem);
    }
    else if (mpRootListHead->mpRoot != pItem)
    {
        // New root.
        mpRootListHead->InsertNewRoot(pItem);
    }
}

/**
  \brief The revision of \a pItem the simulation may write at \a nCurrentUpdateTick: the item
  itself if it is writable, else a new revision. Marks the raster CIH's raster invalid.
  \param pItem               The newest revision of an item.
  \param nCurrentUpdateTick  The tick being updated.
  \return                    The writable revision.
*/
// 0x839F00D0
AptRenderItem *AptRenderTreeManager::Update_GetTickItemWritable(const AptRenderItem *pItem, int nCurrentUpdateTick)
{
    AptRenderItem *pRetValue = (AptRenderItem *)pItem;

#line 539
    APT_ASSERT(pItem->IsHighestRevisionItem());

    if (!pRetValue->IsWritableForThisTick(nCurrentUpdateTick))
    {
        pRetValue = pRetValue->Manager_CreateNewRevision(nCurrentUpdateTick);
    }

#line 547
    APT_ASSERT(pRetValue->IsHighestRevisionItem());
    APT_ASSERT(pRetValue->IsWritableForThisTick(nCurrentUpdateTick));

    // Any change to the tree invalidates the rasterized image.
    if (mpRasterCIH != NULL)
    {
        mpRasterCIH->SetRasterInvalid(true);
    }
    return pRetValue;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Render traversal. Each Render_Get* also moves the item's link to the revision valid at the tick.
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief The root valid at \a nCurrentRenderTick: drops the root list entries before it and moves
  the entry to the root's current revision.
  \param nCurrentRenderTick  The tick being rendered.
  \return                    The root, or NULL when nothing is renderable yet.
*/
// 0x83A072B0
AptRenderItem *AptRenderTreeManager::Render_GetRoot(int nCurrentRenderTick) const
{
    if (mpRootListHead == NULL)
    {
        return NULL;
    }

    mpRootListHead = mpRootListHead->GetRootForTick(nCurrentRenderTick);
    if (mpRootListHead == NULL || !mpRootListHead->mpRoot->IsRenderableForThisTick(nCurrentRenderTick))
    {
        return NULL;
    }

    AptRenderItem *pRoot = AptRenderItem::Manager_GetRenderRevision(mpRootListHead->mpRoot, nCurrentRenderTick);
    if (pRoot != mpRootListHead->mpRoot)
    {
        APT_RI_INC(pRoot, mpRootListHead, "RootItem");
        APT_RI_DEC(mpRootListHead->mpRoot, mpRootListHead, "RootItem");
        mpRootListHead->mpRoot = pRoot;
    }

#line 611
    APT_ASSERT(mpRootListHead->mpRoot->IsRenderableForThisTick(nCurrentRenderTick) && "ERROR: Trying to render a frame that does not exist anymore!");
    APT_ASSERT(!mpRootListHead->mpRoot->Manager_IsDeletionMark() && "ERROR: Trying to render a Deleted object!");
    return mpRootListHead->mpRoot;
}

/**
  \brief The first child of \a pCurrent valid at \a nCurrentRenderTick.
  \param pCurrent            The item.
  \param nCurrentRenderTick  The tick being rendered.
  \return                    The child, or NULL.
*/
// 0x839F0210
AptRenderItem *AptRenderTreeManager::Render_GetChild(const AptRenderItem *pCurrent, int nCurrentRenderTick) const
{
    AptRenderItem *pCurrentWritable = (AptRenderItem *)pCurrent;
    pCurrentWritable->Manager_UpdateFirstChild(AptRenderItem::Manager_GetRenderRevision(pCurrentWritable->Manager_GetFirstChild(), nCurrentRenderTick));
    AptRenderItem *pChild = pCurrentWritable->Manager_GetFirstChild();

#line 683
    APT_ASSERT((pChild == NULL || pChild->IsRenderableForThisTick(nCurrentRenderTick)) && "ERROR: Trying to render a frame that does not exist anymore!");
    APT_ASSERT((pChild == NULL || !pChild->Manager_IsDeletionMark()) && "ERROR: Trying to render a Deleted object!");
    APT_ASSERT(pChild == NULL || pChild->IsWritableForThisTick(gnCurrUpdateTick) == false);
    return pChild;
}

/**
  \brief Like Render_GetChild, for the traversal of invisible items: NULL when the child is not
  renderable at the tick (the link is then left as it is).
*/
// 0x839F02F0
AptRenderItem *AptRenderTreeManager::Render_GetChildInvisible(const AptRenderItem *pCurrent, int nCurrentRenderTick) const
{
    AptRenderItem *pCurrentWritable = (AptRenderItem *)pCurrent;
    AptRenderItem *pChild = pCurrentWritable->Manager_GetFirstChild();
    if (pChild != NULL && !pChild->IsRenderableForThisTick(nCurrentRenderTick))
    {
        return NULL;
    }

    pCurrentWritable->Manager_UpdateFirstChild(AptRenderItem::Manager_GetRenderRevision(pCurrentWritable->Manager_GetFirstChild(), nCurrentRenderTick));
    pChild = pCurrentWritable->Manager_GetFirstChild();

#line 724
    APT_ASSERT((pChild == NULL || pChild->IsRenderableForThisTick(nCurrentRenderTick)) && "ERROR: Trying to render a frame that does not exist anymore!");
    APT_ASSERT((pChild == NULL || !pChild->Manager_IsDeletionMark()) && "ERROR: Trying to render a Deleted object!");
    return pChild;
}

/**
  \brief The next sibling of \a pCurrent valid at \a nCurrentRenderTick.
  \param pCurrent            The item.
  \param nCurrentRenderTick  The tick being rendered.
  \return                    The sibling, or NULL.
*/
// 0x839F03C8
AptRenderItem *AptRenderTreeManager::Render_GetSibling(const AptRenderItem *pCurrent, int nCurrentRenderTick) const
{
    AptRenderItem *pCurrentWritable = (AptRenderItem *)pCurrent;
    pCurrentWritable->Manager_UpdateNextSibling(AptRenderItem::Manager_GetRenderRevision(pCurrentWritable->Manager_GetNextSibling(), nCurrentRenderTick));
    AptRenderItem *pSibling = pCurrentWritable->Manager_GetNextSibling();

#line 762
    APT_ASSERT((pSibling == NULL || pSibling->IsRenderableForThisTick(nCurrentRenderTick)) && "ERROR: Trying to render a frame that does not exist anymore!");
    APT_ASSERT((pSibling == NULL || !pSibling->Manager_IsDeletionMark()) && "ERROR: Trying to render a Deleted object!");
    APT_ASSERT(pSibling == NULL || pSibling->IsWritableForThisTick(gnCurrUpdateTick) == false);
    return pSibling;
}

/**
  \brief Like Render_GetSibling, for the traversal of invisible items: NULL when the sibling is
  not renderable at the tick.
*/
// 0x839F04A8
AptRenderItem *AptRenderTreeManager::Render_GetSiblingInvisible(const AptRenderItem *pCurrent, int nCurrentRenderTick) const
{
    AptRenderItem *pCurrentWritable = (AptRenderItem *)pCurrent;
    AptRenderItem *pSibling = pCurrentWritable->Manager_GetNextSibling();
    if (pSibling != NULL && !pSibling->IsRenderableForThisTick(nCurrentRenderTick))
    {
        return NULL;
    }

    pCurrentWritable->Manager_UpdateNextSibling(AptRenderItem::Manager_GetRenderRevision(pCurrentWritable->Manager_GetNextSibling(), nCurrentRenderTick));
    pSibling = pCurrentWritable->Manager_GetNextSibling();

#line 803
    APT_ASSERT((pSibling == NULL || pSibling->IsRenderableForThisTick(nCurrentRenderTick)) && "ERROR: Trying to render a frame that does not exist anymore!");
    APT_ASSERT((pSibling == NULL || !pSibling->Manager_IsDeletionMark()) && "ERROR: Trying to render a Deleted object!");
    return pSibling;
}

/**
  \brief The mask of \a pCurrent valid at \a nCurrentRenderTick.
  \param pCurrent            The item.
  \param nCurrentRenderTick  The tick being rendered.
  \return                    The mask, or NULL.
*/
// 0x839F0580
AptRenderItem *AptRenderTreeManager::Render_GetMask(const AptRenderItem *pCurrent, int nCurrentRenderTick) const
{
    AptRenderItem *pCurrentWritable = (AptRenderItem *)pCurrent;
    pCurrentWritable->Manager_UpdateMask(AptRenderItem::Manager_GetRenderRevision(pCurrentWritable->Manager_GetMask(), nCurrentRenderTick));
    AptRenderItem *pMask = pCurrentWritable->Manager_GetMask();

#line 842
    APT_ASSERT((pMask == NULL || pMask->IsRenderableForThisTick(nCurrentRenderTick)) && "ERROR: Trying to render a frame that does not exist anymore!");
    APT_ASSERT((pMask == NULL || !pMask->Manager_IsDeletionMark()) && "ERROR: Trying to render a Deleted object!");
    APT_ASSERT(pMask == NULL || pMask->IsWritableForThisTick(gnCurrUpdateTick) == false);
    return pMask;
}

/**
  \brief Like Render_GetMask, for the traversal of invisible items: NULL when the mask is not
  renderable at the tick.
*/
// 0x839F0660
AptRenderItem *AptRenderTreeManager::Render_GetMaskInvisible(const AptRenderItem *pCurrent, int nCurrentRenderTick) const
{
    AptRenderItem *pCurrentWritable = (AptRenderItem *)pCurrent;
    AptRenderItem *pMask = pCurrentWritable->Manager_GetMask();
    if (pMask != NULL && !pMask->IsRenderableForThisTick(nCurrentRenderTick))
    {
        return NULL;
    }

    pCurrentWritable->Manager_UpdateMask(AptRenderItem::Manager_GetRenderRevision(pCurrentWritable->Manager_GetMask(), nCurrentRenderTick));
    pMask = pCurrentWritable->Manager_GetMask();

#line 883
    APT_ASSERT((pMask == NULL || pMask->IsRenderableForThisTick(nCurrentRenderTick)) && "ERROR: Trying to render a frame that does not exist anymore!");
    APT_ASSERT((pMask == NULL || !pMask->Manager_IsDeletionMark()) && "ERROR: Trying to render a Deleted object!");
    return pMask;
}

/// Releases the whole root list (render thread, or shutdown).
// 0x83A073D0
void AptRenderTreeManager::Render_Shutdown()
{
    if (mpRootListHead != NULL)
    {
        mpRootListHead->Shutdown();
        mpRootListHead = NULL;
    }
}
