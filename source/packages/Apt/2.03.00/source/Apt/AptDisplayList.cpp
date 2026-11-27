// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptDisplayList: the display lists of sprites (AptDisplayListState: the child instances sorted by
/// depth), the pseudo display lists a gotoAndX builds and merges into them, placing and removing
/// instances, ticking and the generalised process over a list, and the clip stack helpers of the
/// render items.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions); Apt 3.02.02 AptDisplayList.cpp is the model and gives
/// the definition order (the binary's assert lines rise in that order). Asserts sit on the binary's
/// lines (#line). Version 2.03 differences from 3.02.02: one pseudo data type (no PlaceObject3,
/// blend modes or filters), no buttons, mouse or memory metrics, the render tree is told about
/// every display list change here, and the clip stack helpers are free functions.

#include "_Apt.h"
#include "_AptValue.h"
#include "AptTarget.h"
#include "AptAnimationTarget.h"
#include "AptRenderTree.h"
#include "AptRenderItem.h"
#include "AptCharacter/AptCharacter.h"
#include "AptCharacterInst.h"
#include "AptValue/AptCIH.h"
#include "AptValue/AptValueVector.h"
#include "Display/AptDisplayList.h"
#include "Display/AptDisplayListState.h"
#include "Display/AptRenderingContext.h"
#include "AptStd/AptMath.h"
#include "string/StringPool.h"

/**
  \brief Copies what a pseudo display list needs of a PlaceObject2 control.
  \param pControl       The PlaceObject2 control.
  \param nFrame         The frame it is placed on.
  \param pNewCharacter  The character it places (NULL for a move).
*/
// 0x839ED758
AptPseudoData_t::AptPseudoData_t(AptControl *pControl, int nFrame, AptCharacter *pNewCharacter)
{
    AptControlPlaceObject2 *pPlaceObject2 = &pControl->placeObject2;
    nFrameCreated = nFrame;
    eFlags = pPlaceObject2->eFlags;
    pCharacter = pNewCharacter;
    nClipDepth = pControl->placeObject2.nClipDepth;
    if (pPlaceObject2->eFlags & AptPlaceObjectFlag_Matrix)
    {
        matrix = &pPlaceObject2->matrix;
    }
    else
    {
        matrix = NULL;
    }
    ncxform = (pPlaceObject2->eFlags & AptPlaceObjectFlag_CXForm) ? &pPlaceObject2->ncxform : NULL;
    pActions = (pPlaceObject2->eFlags & AptPlaceObjectFlag_Actions) ? pPlaceObject2->pActions : NULL;
    fRatio = (pPlaceObject2->eFlags & AptPlaceObjectFlag_Ratio) ? pPlaceObject2->fRatio : 0.f;
}

/**
  \brief Makes a pseudo display list entry; a PlaceObject2 control gets pseudo data.
  \param pNewControl    The control (NULL for the list's sentinel).
  \param nFrame         The frame of the control.
  \param nDpth          The depth.
  \param pNewCharacter  The character placed.
*/
// 0x83A067D8
AptPseudoCIH_t::AptPseudoCIH_t(AptControl *pNewControl, int nFrame, int nDpth, AptCharacter *pNewCharacter)
{
    pControl = pNewControl;
    nDepth = nDpth;
    if (pNewControl && pNewControl->eType == AptControlType_PlaceObject2)
    {
        pControlInfo = new AptPseudoData_t(pNewControl, nFrame, pNewCharacter);
    }
    else
    {
        pControlInfo = NULL;
    }
    pNext = NULL;
    pPrev = NULL;
}

/**
  \brief Deletes every entry after the sentinel.
*/
// 0x83A0D250
void AptPseudoDisplayList::ClearList()
{
    AptPseudoCIHT *pTmpNext = pHead->GetDisplayListNext(), *pTmp = NULL;
    while (pTmpNext != NULL)
    {
        pTmp = pTmpNext->GetDisplayListNext();
        delete pTmpNext;
        pTmpNext = pTmp;
    }
}

/**
  \brief Finds the entry at a depth and the one before it (the sentinel at the start).
  \param nDepth  The depth.
  \param ppPrev  Gets the entry the depth comes after.
  \param ppItem  Gets the entry at the depth, or NULL.
*/
// 0x839ED7F8
void AptPseudoDisplayList::FindInst(int nDepth, AptPseudoCIHT **ppPrev, AptPseudoCIHT **ppItem)
{
#line 186
    APT_ASSERT(ppPrev);
#line 187
    APT_ASSERT(ppItem);
#line 188
    APT_ASSERT(nDepth >= 0);

    AptPseudoCIHT *pCur = pHead->GetDisplayListNext();
    AptPseudoCIHT *pLast = pHead;

    while (pCur && pCur->nDepth < nDepth)
    {
        pLast = pCur;
        pCur = pCur->GetDisplayListNext();
    }

    if (pCur && pCur->nDepth == nDepth)
    {
        *ppItem = pCur;
    }
    else
    {
        *ppItem = NULL;
    }
    *ppPrev = pLast;
}

/**
  \brief Inserts an entry at its depth, deleting the entry that was there.
  \param pItem  The entry.
*/
// 0x83A12D68
void AptPseudoDisplayList::Insert(AptPseudoCIHT *pItem)
{
    AptPseudoCIHT *pPrev, *pOldItem;
    FindInst(pItem->nDepth, &pPrev, &pOldItem);
    if (pOldItem != NULL)
    {
        Remove(pOldItem);
        FindInst(pItem->nDepth, &pPrev, &pOldItem);
        Insert(pPrev, pItem);
    }
    else
    {
        Insert(pPrev, pItem);
    }
}

/**
  \brief Inserts an entry after a known one, deleting the entry it replaces.
  \param pNewItem  The entry.
  \param pPrev     The entry it goes after.
  \param pOldItem  The entry at its depth, or NULL.
*/
// 0x83A12E00
void AptPseudoDisplayList::Insert(AptPseudoCIHT *pNewItem, AptPseudoCIHT *pPrev, AptPseudoCIHT *pOldItem)
{
    if (pOldItem != NULL)
    {
        Remove(pOldItem);
        Insert(pPrev, pNewItem);
    }
    else
    {
        Insert(pPrev, pNewItem);
    }
}

/**
  \brief Links an entry in after another.
  \param pPrev     The entry it goes after.
  \param pNewItem  The entry.
*/
// 0x839ED8E0
void AptPseudoDisplayList::Insert(AptPseudoCIHT *pPrev, AptPseudoCIHT *pNewItem)
{
    pNewItem->SetDisplayListNext(pPrev->GetDisplayListNext());
    pNewItem->SetDisplayListPrevious(pPrev);

    if (pNewItem->GetDisplayListNext())
    {
        pNewItem->GetDisplayListNext()->SetDisplayListPrevious(pNewItem);
    }
    pNewItem->GetDisplayListPrevious()->SetDisplayListNext(pNewItem);
}

/**
  \brief Deletes the entry at a depth.
  \param nDepth  The depth.
*/
// 0x83A12E68
void AptPseudoDisplayList::Remove(int nDepth)
{
    AptPseudoCIHT *pPrev, *pItem;
    FindInst(nDepth, &pPrev, &pItem);
    Remove(pItem);
}

/**
  \brief Unlinks and deletes an entry.
  \param pItem  The entry.
*/
// 0x83A0D340
void AptPseudoDisplayList::Remove(AptPseudoCIHT *pItem)
{
#line 372
    APT_ASSERT(pItem != NULL);

    if (pItem->GetDisplayListPrevious())
    {
#line 376
        APT_ASSERT(pItem->GetDisplayListPrevious()->GetDisplayListNext() == pItem);
        pItem->GetDisplayListPrevious()->SetDisplayListNext(pItem->GetDisplayListNext());
    }
    if (pItem->GetDisplayListNext())
    {
#line 381
        APT_ASSERT(pItem->GetDisplayListNext()->GetDisplayListPrevious() == pItem);
        pItem->GetDisplayListNext()->SetDisplayListPrevious(pItem->GetDisplayListPrevious());
    }
    delete pItem;
}

/**
  \brief Finds an instance: by name among the undefined (removed but kept) instances first, else
         by depth, with the instance before it.
  \param nDepth  The depth.
  \param pName   The name, or NULL.
  \param ppPrev  Gets the instance before the one found (or before the depth), or NULL.
  \param ppItem  Gets the instance found, or NULL.
*/
// 0x839F9C90
void AptDisplayListState::findInst(int nDepth, const EAStringC *pName, AptCIH **ppPrev, AptCIH **ppItem)
{
#line 391
    APT_ASSERT(ppPrev);
#line 392
    APT_ASSERT(ppItem);
#line 393
    APT_ASSERT(nDepth >= 0);

    AptCIH *pCur = GetFirstItem();
    AptCIH *pLast = NULL;

    if (pCur == NULL)
    {
        *ppItem = pCur;
        *ppPrev = pLast;
        return;
    }

    if (pName)
    {
        while (pCur)
        {
            if (pCur->isUndefined() && (*pName == pCur->GetInstanceName()))
            {
                *ppItem = pCur;
                *ppPrev = pLast;
                return;
            }

            pLast = pCur;
            pCur = pCur->GetDisplayListNext();
        }
    }

    pCur = GetFirstItem();
    pLast = NULL;

    while (pCur && pCur->GetDepth() < nDepth)
    {
        pLast = pCur;
        pCur = pCur->GetDisplayListNext();
    }

    if (pCur && pCur->GetDepth() == nDepth)
    {
        *ppItem = pCur;
    }
    else
    {
        *ppItem = NULL;
    }

    *ppPrev = pLast;
}

/**
  \brief Finds an instance by name (undefined instances) or depth.
  \param nDepth  The depth.
  \param pName   The name, or NULL.
  \param ppItem  Gets the instance found, or NULL.
*/
// 0x839F9E90
void AptDisplayListState::findInst(int nDepth, const EAStringC *pName, AptCIH **ppItem)
{
    AptCIH *pPrevious = NULL;   // Not used.
    findInst(nDepth, pName, &pPrevious, ppItem);
}

/// \return  The number of instances in the list.
// 0x839ED908
int AptDisplayListState::getLength()
{
    int nLength = 0;
    AptCIH *pTemp = pHead;
    while (pTemp)
    {
        nLength++;
        pTemp = pTemp->GetDisplayListNext();
    }
    return nLength;
}

/**
  \brief The instance at a position of the list.
  \param nIndex  The position.
  \return        The instance, or NULL.
*/
// 0x839ED930
AptCIH *AptDisplayListState::getValue(int nIndex)
{
    AptCIH *pTemp = pHead;
    while (pTemp)
    {
        if (nIndex == 0)
        {
            return pTemp;
        }
        pTemp = pTemp->GetDisplayListNext();
        nIndex--;
    }
    return NULL;
}

/**
  \brief Reports the list's instances to the GC as references of a value.
  \param pFrom  The value holding the list.
*/
// 0x839ED960
void AptDisplayListState::RegisterReferences(const AptValue *pFrom)
{
    AptCIH *pTemp = pHead;
    while (pTemp)
    {
        AptCIH *pNextTmp = pTemp->GetDisplayListNext();
        AptValue::sReferenceRegistrationCb(pFrom, (AptValue *&)pTemp, "AptDisplayListState::DisplayListItem", APT_REFREG_IS_DISPLAYLIST);
        pTemp = pNextTmp;
    }
    return;
}

/**
  \brief Swaps the depths of two instances and their places in the list (they may have different
         parents: Flash cannot reparent a clip, Apt does it this way).
  \param p0  One instance.
  \param p1  The other.
*/
// 0x83A1BBE8
void AptDisplayListState::swapDepths(AptCIH *p0, AptCIH *p1)
{
    AptCIH *p0Next = p0->GetDisplayListNext();
    AptCIH *p0Prev = p0->GetDisplayListPrevious();
    AptCIH *p1Next = p1->GetDisplayListNext();
    AptCIH *p1Prev = p1->GetDisplayListPrevious();

    if (p0Next == p1)
    {
        // If p1 is next item to p0
        p0->SetDisplayListNext(p1Next);
        if (p1Next)
            p1Next->SetDisplayListPrevious(p0);

        p1->SetDisplayListNext(p0);
        p0->SetDisplayListPrevious(p1);

        p1->SetDisplayListPrevious(p0Prev);
        if (p0Prev)
            p0Prev->SetDisplayListNext(p1);
    }
    else if (p0Prev == p1)
    {
        // If p1 is previous item to p0
        p1->SetDisplayListNext(p0Next);
        if (p0Next)
            p0Next->SetDisplayListPrevious(p1);

        p0->SetDisplayListNext(p1);
        p1->SetDisplayListPrevious(p0);

        p0->SetDisplayListPrevious(p1Prev);
        if (p1Prev)
            p1Prev->SetDisplayListNext(p0);
    }
    else
    {
        // p0 and p1 are not next to each other
        p0->SetDisplayListNext(p1Next);
        if (p1Next)
            p1Next->SetDisplayListPrevious(p0);

        p0->SetDisplayListPrevious(p1Prev);
        if (p1Prev)
            p1Prev->SetDisplayListNext(p0);

        p1->SetDisplayListNext(p0Next);
        if (p0Next)
            p0Next->SetDisplayListPrevious(p1);

        p1->SetDisplayListPrevious(p0Prev);
        if (p0Prev)
            p0Prev->SetDisplayListNext(p1);
    }

    int nTemp = p0->GetDepth();
    p0->SetDepth(p1->GetDepth());
    p1->SetDepth(nTemp);

    if (p0->GetDisplayListPrevious())
    {
#line 572
        APT_ASSERT(p0->GetDisplayListPrevious()->GetDisplayListNext() == p0);
    }
    if (p0->GetDisplayListNext())
    {
#line 576
        APT_ASSERT(p0->GetDisplayListNext()->GetDisplayListPrevious() == p0);
    }
    if (p1->GetDisplayListPrevious())
    {
#line 581
        APT_ASSERT(p1->GetDisplayListPrevious()->GetDisplayListNext() == p1);
    }
    if (p1->GetDisplayListNext())
    {
#line 585
        APT_ASSERT(p1->GetDisplayListNext()->GetDisplayListPrevious() == p1);
    }

    if (pHead == p0 || pHead == p1)
    {
        // If either p0 or p1 was the head item, update the parent's first child
        if (pHead == p0)
            pHead = p1;
        else if (pHead == p1)
            pHead = p0;

        AptCharacterInst::ItemFirstChildChanged(p0->GetDisplayListParent());
    }

    p0->SetIsInserted();
    p1->SetIsInserted();
    return;
}

/**
  \brief Links an instance in after another (at the head when pPrev is NULL) and takes a
         reference to it.
  \param pPrev     The instance it goes after, or NULL.
  \param pNewItem  The instance.
  \return          pNewItem.
*/
// 0x83A1BED8
AptCIH *AptDisplayListState::insert(AptCIH *pPrev, AptCIH *pNewItem)
{
#line 628
    APT_ASSERT(pNewItem->isCIH() && (pPrev == NULL ||pPrev->isCIH()));
#line 629
    APT_ASSERT(pPrev == NULL || (pNewItem->GetDisplayListParent() == pPrev->GetDisplayListParent()));
#line 630
    APT_ASSERT(pNewItem->GetCharacterInst() != NULL);

    if (pPrev)
    {
        // Not the head item. Simple insertion path.
        AptCIH *pNext = pPrev->GetDisplayListNext();
        pNewItem->SetDisplayListNext(pNext);
        pNewItem->SetDisplayListPrevious(pPrev);
        pPrev->SetDisplayListNext(pNewItem);
        if (pNext)
        {
            pNext->SetDisplayListPrevious(pNewItem);
        }
    }
    else
    {
        // Is the new head.
        pNewItem->SetDisplayListPrevious(NULL);
        if (pHead)
        {
            // Is replacing another head.
            pNewItem->SetDisplayListNext(pHead);
            pHead->SetDisplayListPrevious(pNewItem);
        }
        else
        {
            pNewItem->SetDisplayListNext(NULL);
        }
        pHead = pNewItem;

        if (pNewItem->GetDisplayListParent() != NULL)
        {
            AptCharacterInst::ItemFirstChildChanged(pNewItem->GetDisplayListParent());
        }
    }

    _APT_INC(pNewItem);
    pNewItem->SetIsInserted();

    AptCIH *pTemp = pHead;
    bool bMyObjectFound = false;
    while (pTemp)
    {
        if (pTemp == pNewItem)
            bMyObjectFound = true;

        if (pTemp->GetDisplayListPrevious())
        {
#line 689
            APT_ASSERT(pTemp->GetDisplayListPrevious()->GetDisplayListNext() == pTemp);
        }
        if (pTemp->GetDisplayListNext())
        {
#line 694
            APT_ASSERT(pTemp->GetDisplayListNext()->GetDisplayListPrevious() == pTemp);
        }
        pTemp = pTemp->GetDisplayListNext();
    }
#line 698
    APT_ASSERT(bMyObjectFound);

    return pNewItem;
}

/**
  \brief Creates an instance of a character and links it in after a known instance.
  \param nDepth        The depth.
  \param pCharacter    The character.
  \param pParent       The parent.
  \param pPrev         The instance it goes after, or NULL.
  \param pItemAtDepth  The instance at the depth (must be undefined), or NULL.
  \return              The new instance.
*/
// 0x83A2FF68
AptCIH *AptDisplayListState::insert(int nDepth, AptCharacter *pCharacter, AptCIH *pParent, AptCIH *pPrev, AptCIH *pItemAtDepth)
{
    AptCIH *pNewItem = NULL;
    pNewItem = new AptCIH(pCharacter, pParent);
#line 710
    APT_ASSERT(pItemAtDepth == NULL || pItemAtDepth->isUndefined());
    pNewItem->SetDepth(nDepth);
    return insert(pPrev, pNewItem);
}

/**
  \brief Creates an instance of a character and inserts it at a depth.
  \param nDepth      The depth.
  \param pCharacter  The character.
  \param pParent     The parent.
  \return            The new instance.
*/
// 0x83A30020
AptCIH *AptDisplayListState::insert(int nDepth, AptCharacter *pCharacter, AptCIH *pParent)
{
    AptCIH *pPrev, *pItem;
    AptCIH *pNewItem = NULL;
    pNewItem = new AptCIH(pCharacter, pParent);
    findInst(nDepth, NULL, &pPrev, &pItem);
#line 725
    APT_ASSERT(pItem == NULL || pItem->isUndefined());
    pNewItem->SetDepth(nDepth);
    return insert(pPrev, pNewItem);
}

/**
  \brief Inserts an instance at a depth.
  \param nDepth  The depth.
  \param pItem   The instance.
  \return        pItem.
*/
// 0x83A1C148
AptCIH *AptDisplayListState::insert(int nDepth, AptCIH *pItem)
{
    AptCIH *pPrev, *pOldItem;
    findInst(nDepth, NULL, &pPrev, &pOldItem);
#line 737
    APT_ASSERT(pOldItem == NULL || pOldItem->isUndefined());
    AptCIH *pNewItem = insert(pPrev, pItem);
    pNewItem->SetDepth(nDepth);
    return pNewItem;
}

/**
  \brief Moves an instance to another depth of the list.
  \param nDepth  The new depth.
  \param pItem   The instance.
  \return        pItem.
*/
// 0x83A1C1D8
AptCIH *AptDisplayListState::ChangeDepth(int nDepth, AptCIH *pItem)
{
    AptCIH *pPrev, *pOldItem;
#line 764
    APT_ASSERT(pItem != NULL);

    AptCIH *pParent = pItem->GetDisplayListParent();
    AptCIH *pNext = pItem->GetDisplayListNext();
    AptCIH *pPrev1 = pItem->GetDisplayListPrevious();

    // It removes the lotion from the basket
    if (pPrev1)
    {
#line 773
        APT_ASSERT(pPrev1->GetDisplayListNext() == pItem);
        pPrev1->SetDisplayListNext(pNext);
    }
    if (pItem->GetDisplayListNext())
    {
#line 778
        APT_ASSERT(pNext->GetDisplayListPrevious() == pItem);
        pNext->SetDisplayListPrevious(pPrev1);
    }

    // If we remove the first item, be sure to update the head.
    if (pHead == pItem)
    {
        pHead = pNext;
    }

    pItem->SetDisplayListPrevious(NULL);
    pItem->SetDisplayListNext(NULL);

    // It places the lotion in the basket
    findInst(nDepth, NULL, &pPrev, &pOldItem);
#line 793
    APT_ASSERT(pOldItem == NULL || pOldItem->isUndefined());

    if (pPrev)
    {
        // Not the head item. Simple insertion path.
        AptCIH *pNext = pPrev->GetDisplayListNext();
        pItem->SetDisplayListNext(pNext);
        pItem->SetDisplayListPrevious(pPrev);
        pPrev->SetDisplayListNext(pItem);
        if (pNext)
        {
            pNext->SetDisplayListPrevious(pItem);
        }
    }
    else
    {
        // Is the new head.
        pItem->SetDisplayListPrevious(NULL);
        if (pHead)
        {
            // Is replacing another head.
            pItem->SetDisplayListNext(pHead);
            pHead->SetDisplayListPrevious(pItem);
        }
        else
        {
            pItem->SetDisplayListNext(NULL);
        }
        pHead = pItem;

        if (pItem->GetDisplayListParent() != NULL)
        {
            AptCharacterInst::ItemFirstChildChanged(pItem->GetDisplayListParent());
        }
    }

    // Update the render tree where the item was taken out
    if (pPrev1)
    {
        AptCharacterInst::ItemNextSiblingChanged(pPrev1);
    }
    else if (pParent)
    {
        AptCharacterInst::ItemFirstChildChanged(pParent);
    }
    else
    {
        AptCharacterInst::SetRootItem(pNext);
    }

    pItem->SetDepth(nDepth);
    pItem->SetIsInserted();
    return pItem;
}

/**
  \brief Links an instance in after a known instance and sets its depth.
  \param nDepth        The depth.
  \param pParent       The parent (not used).
  \param pItem         The instance.
  \param pPrev         The instance it goes after, or NULL.
  \param pItemAtDepth  The instance at the depth (must be undefined), or NULL.
  \return              pItem.
*/
// 0x83A1C490
AptCIH *AptDisplayListState::insert(int nDepth, AptCIH *pParent, AptCIH *pItem, AptCIH *pPrev, AptCIH *pItemAtDepth)
{
#line 853
    APT_ASSERT(pItemAtDepth == NULL || pItemAtDepth->isUndefined());
    AptCIH *pNewItem = insert(pPrev, pItem);
    pNewItem->SetDepth(nDepth);
    return pNewItem;
}

/**
  \brief Unlinks the instance at a depth from its parent's list.
  \param nDepth  The depth.
  \return        The instance.
*/
// 0x83A12EA8
AptCIH *AptDisplayListState::remove(int nDepth)
{
    AptCIH *pPrev, *pItem;
    findInst(nDepth, NULL, &pPrev, &pItem);
    return remove(pItem);
}

/**
  \brief Unlinks an instance from the list (keeping its reference) and tells the render tree.
  \param pItem  The instance.
  \return       pItem.
*/
// 0x83A0D440
AptCIH *AptDisplayListState::removeItem(AptCIH *pItem)
{
#line 869
    APT_ASSERT(pItem != NULL);

    AptCIH *pParent = pItem->GetDisplayListParent();
    AptCIH *pNext = pItem->GetDisplayListNext();
    AptCIH *pPrev = pItem->GetDisplayListPrevious();

    if (pPrev)
    {
#line 876
        APT_ASSERT(pPrev->GetDisplayListNext() == pItem);
        pPrev->SetDisplayListNext(pNext);
    }
    if (pItem->GetDisplayListNext())
    {
#line 881
        APT_ASSERT(pNext->GetDisplayListPrevious() == pItem);
        pNext->SetDisplayListPrevious(pPrev);
    }

    // If we remove the first item, be sure to update the head.
    if (pHead == pItem)
    {
        pHead = pNext;
    }

    if (pPrev)
    {
        AptCharacterInst::ItemNextSiblingChanged(pPrev);
    }
    else if (pParent)
    {
        AptCharacterInst::ItemFirstChildChanged(pParent);
    }
    else
    {
        AptCharacterInst::SetRootItem(pNext);
    }

    pItem->SetDisplayListPrevious(NULL);
    pItem->SetDisplayListNext(NULL);
    AptCharacterInst::ItemNextSiblingChanged(pItem);
    return pItem;
}

/**
  \brief Unlinks an instance from its parent's list (the root movie's for an instance without one).
  \param pItem  The instance.
  \return       pItem.
*/
// 0x83A0D5F0
AptCIH *AptDisplayListState::remove(AptCIH *pItem)
{
    AptCIH *pParent = pItem->GetDisplayListParent();
    AptDisplayListState *pState = pParent ? pParent->GetDisplayListState() : GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState;
    return pState->removeItem(pItem);
}

/**
  \brief Removes an instance from the list and cleans it; an instance still referenced elsewhere
         goes on the animation target's remove list, to be released at the end of the update.
  \param pItem       The instance.
  \param bDestroyGC  Passed to AptCIH::Remove.
*/
// 0x83A2D600
void AptDisplayListState::AddToDelayReleaseList(AptCIH *pItem, const bool bDestroyGC)
{
    _APT_INC(pItem);
    removeItem(pItem);
    pItem->Remove(bDestroyGC);
    if (pItem->getRefCount() > 1)
    {
        GetTargetSim()->GetAnimationTarget()->AddToRemList(pItem);
    }
    _APT_DEC(pItem);
}

/**
  \brief Finds or creates the instance a place control needs at a depth: an existing instance is
         reused (an undefined one with the same name is revived), otherwise a new one is made and
         set up (frame created, name in the parent's hash, new instance list, text field values).
         This is the only place an instance is added to a display list.
  \param nTargetDepth       The depth.
  \param pCharacter         The character.
  \param pName              The instance name, or NULL.
  \param pParent            The parent.
  \param bForceNewInstance  Nonzero to remove what is at the depth.
  \param nClipDepth         The clip depth (-1: not a mask).
  \param ppCIH              Gets the instance.
  \param pbNeedNewInst      Gets whether it was made (or revived).
*/
// 0x83A377E0
void AptDisplayList::instantiateCharacter(int nTargetDepth, AptCharacter *pCharacter, const EAStringC *pName, AptCIH *pParent,
                                          int bForceNewInstance, int nClipDepth, AptCIH **ppCIH, int *pbNeedNewInst)
{
#line 995
    APT_ASSERT(pParent);
#line 996
    APT_ASSERT(pState);

    bool bNeedNewInst = false;
    AptCIH *pItemAtDepth, *pCurCIH = 0;

    pState->findInst(nTargetDepth, pName, &pItemAtDepth);

    if (pItemAtDepth)
    {
        if (bForceNewInstance)
        {
            if (pItemAtDepth)
            {
                removeObject(pItemAtDepth);
                pItemAtDepth = NULL;
            }
            bNeedNewInst = true;
        }
        else if (pItemAtDepth->isUndefined())
        {
            if (pName && (*pName == pItemAtDepth->GetInstanceName()))
            {
                pItemAtDepth->setIsDefined(1);
                pCurCIH = pItemAtDepth;
            }
            bNeedNewInst = true;
        }
        else
        {
            pCurCIH = pItemAtDepth;
            bNeedNewInst = false;
        }
    }
    else
    {
        bNeedNewInst = true;
    }

    if (bNeedNewInst)
    {
        // Now we just insert it.
        if (pCurCIH == NULL)
        {
            pCurCIH = pState->insert(nTargetDepth, pCharacter, pParent);
        }
        else
        {
            // reinsert into correct display list depth
            if (nTargetDepth != pCurCIH->GetDepth())
            {
                AptDisplayListState::remove(pCurCIH);
                pState->insert(nTargetDepth, pCurCIH);
                // insert takes a reference the remove did not drop
                _APT_DEC(pCurCIH);
            }
            AptCharacterInst *pNewInst = AptCharacterInst::CreateCharacterInst(pCurCIH, pCharacter);
            pCurCIH->SetCharacterInst(pNewInst, true);
        }

        if (pParent->IsSpriteInstBase())
        {
            pCurCIH->SetCreatedOnFrame(pParent->GetSpriteInstBase()->mnFrame);
        }
        else
        {
            pCurCIH->SetCreatedOnFrame(-1);
        }

        if (pName != NULL)  // if there's a name, add it to the parent's hash, pointing to the new child
        {
            pCurCIH->SetInstanceName(*pName);

            if (pName->IsEmpty() == false)
            {
                AptValue *pTmper = pParent->GetCharacterInst()->GetNativeHash()->Lookup(pName);
                if (pTmper == NULL || !pTmper->isCIH(true))
                {
                    pParent->GetCharacterInst()->GetNativeHash()->Set(pName, pCurCIH);
                }
            }
        }

        if (pCurCIH->IsSpriteInstBase() || pCurCIH->IsButtonInst())
        {
#line 1095
            APT_ASSERT(GetTargetSim()->GetAnimationTarget()->GetNewInstSize() < GetTargetSim()->GetAnimationTarget()->GetMaxNewMovieClips());
            GetTargetSim()->GetAnimationTarget()->GetNewInsts()[GetTargetSim()->GetAnimationTarget()->IncNewInstSize()] = pCurCIH;
            _APT_INC(pCurCIH);
        }
        else if (pCurCIH->IsDynamicTextInst())
        {
            AptCharacterTextInst *pTextInst = pCurCIH->GetDynamicTextInst();

            if (pTextInst->GetCharacterConst()->text.szInitialText)
                pTextInst->SetTextValue(pTextInst->GetCharacterConst()->text.szInitialText);
            else
                pTextInst->SetTextValue("");

            if (pTextInst->GetCharacterConst()->text.szVariable)
                pTextInst->SetVarValue(pTextInst->GetCharacterConst()->text.szVariable);
            else
                pTextInst->SetVarValue("");

            pTextInst->SetAlignment(pTextInst->GetCharacterConst()->text.eAlignment);
            pTextInst->SetBoxAlignment(AptStringAlignment_None);
            pTextInst->SetMultiline(pTextInst->GetCharacterConst()->text.bMultiLine > 0);
            pTextInst->SetWordWrap(pTextInst->GetCharacterConst()->text.bWordWrap > 0);
            pTextInst->SetText(pParent);
            pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
            pTextInst->SetStateFlags(APT_TEXTFIELD_FUPDATE | APT_TEXTFIELD_DIRTY);
        }
    }

#line 1127
    APT_ASSERT(pCurCIH);

    if (bNeedNewInst == false)
    {
        // A reused item: make sure the parent and the character are up to date.
        if (pParent != pCurCIH->GetDisplayListParent())
        {
            _APT_INC(pParent);
            if (pCurCIH->GetDisplayListParent())
            {
                _APT_DEC(pCurCIH->GetDisplayListParent());
            }
            pCurCIH->SetDisplayListParent(pParent);
        }
        if (pCurCIH->GetCharacterInst()->GetCharacterConst() != pCharacter)
        {
            AptCharacterInst *pNewInst = AptCharacterInst::CreateCharacterInst(pCurCIH, pCharacter);
            pCurCIH->SetCharacterInst(pNewInst, true);
        }
    }
    else
    {
        if (pCurCIH->GetCharacterInst()->GetCharacterConst() != pCharacter)
            pCurCIH->GetCharacterInst()->SetCharacter(pCharacter);
    }

    pCurCIH->GetCharacterInst()->SetClipDepth(nClipDepth);

    *ppCIH = pCurCIH;
    *pbNeedNewInst = bNeedNewInst;
}

/**
  \brief placeObject with a PlaceObject2 colour transform (converted to an AptCXForm).
*/
// 0x83A3D5D0
AptCIH *AptDisplayList::placeObjectNCXForm(AptCIH *pItem,
                                           int nTargetDepth,
                                           AptCharacter *pCharacter,
                                           const EAStringC *pName,
                                           AptCIH *pParent,
                                           int bForceNewInstance,
                                           int nClipDepth,
                                           AptUint32CXForm *pnCXForm,
                                           AptMatrix *pMatrix,
                                           AptEventActionSet *pActions,
                                           float fRatio)
{
    AptCXForm cxform;
    AptCXForm *pCXForm = NULL;
    if (pnCXForm)
    {
        cxform.AptUint32CXFormCopy(pnCXForm);
        pCXForm = &cxform;
    }

    return placeObject(pItem, nTargetDepth, pCharacter, pName, pParent, bForceNewInstance, nClipDepth, pCXForm, pMatrix,
                       pActions, fRatio, NULL);
}

/**
  \brief Registers a new sprite's clip events: its clip action flags, the input set when it
         handles key events, and (if asked) its initialize and construct events, queued now.
  \param pItem             The instance.
  \param bQueueClipEvents  Nonzero to queue the initialize and construct events.
*/
// 0x83A2C298
void AptDisplayList::_addToSetCaches(AptCIH *pItem, int bQueueClipEvents)
{
    const AptCharacter *pCharacter = pItem->GetCharacterInst()->GetCharacterConst();

    if (pCharacter->eType == AptCharacterType_Button)
    {
        // no buttons in this version
    }
    else if (pCharacter->eType == AptCharacterType_Sprite)
    {
        AptCharacterSpriteInstBase *pSprInst = pItem->GetSpriteInstBase();
        AptEventActionSet *pClipActions = pSprInst->mpClipActions;
        if (pClipActions != NULL)
        {
            bool bInputEventFound = false;
            for (int i = 0; i < pClipActions->nEventActions; i++)
            {
                if (pClipActions->aEventActions[i].nTriggers & AptEventActionFlag_AllEvents)
                {
                    pSprInst->SetClipAction(pClipActions->aEventActions[i].nTriggers);
                    if (pClipActions->aEventActions[i].nTriggers & (AptEventActionFlag_KeyEvents))
                    {
                        bInputEventFound = true;
                    }
                }
            }

            if (bInputEventFound && !GetTargetSim()->GetAnimationTarget()->GetInputSet()->has(pItem))
            {
                GetTargetSim()->GetAnimationTarget()->GetInputSet()->add(pItem);
            }

            if (bQueueClipEvents)
            {
                pSprInst->SetClipAction(AptEventActionFlag_Initialize | AptEventActionFlag_Construct);
                pItem->queueClipEvents(AptEventActionFlag_Initialize);
                pItem->queueClipEvents(AptEventActionFlag_Construct);
                pSprInst->RemoveClipAction(AptEventActionFlag_Initialize | AptEventActionFlag_Construct);
            }
        }
    }
}

/**
  \brief Places an instance: finds or creates it (when pItem is NULL), applies the colour
         transform, matrix, clip actions and morph ratio, and sets a new movie clip up (clip
         events, the init object's members, its class).
  \param pItem              The instance to update, or NULL to find or create one.
  \param nTargetDepth       The depth.
  \param pCharacter         The character.
  \param pName              The instance name, or NULL.
  \param pParent            The parent.
  \param bForceNewInstance  Nonzero to replace what is at the depth.
  \param nClipDepth         The clip depth (-1: not a mask).
  \param pCXForm            The colour transform, or NULL.
  \param pMatrix            The matrix, or NULL.
  \param pActions           The clip actions, or NULL.
  \param fRatio             The morph ratio.
  \param pInitObject        The object whose members a new movie clip gets (attachMovie), or NULL.
  \return                   The instance.
*/
// 0x83A3B338
AptCIH *AptDisplayList::placeObject(AptCIH *pItem, int nTargetDepth, AptCharacter *pCharacter,
                                    const EAStringC *pName, AptCIH *pParent, int bForceNewInstance,
                                    int nClipDepth, AptCXForm *pCXForm, AptMatrix *pMatrix,
                                    AptEventActionSet *pActions, float fRatio, AptValue *pInitObject)
{
    int bNeedNewInst = 0;
#line 1274
    APT_ASSERT(pCharacter || pItem);

    if (!pItem)
    {
        instantiateCharacter(nTargetDepth, pCharacter, pName, pParent, bForceNewInstance, nClipDepth, &pItem, &bNeedNewInst);
    }

    pParent->SetGeneralizedProcessDirtyState(true);

    if (pItem)
    {
        // Always update cxform and matrix.
        if (pCXForm)
        {
            pItem->GetColorMatrixWritable()->AptCXFormCopy(pCXForm);
        }
        if (pMatrix)
        {
            pItem->GetPositionMatrixWritable()->AptMatrixCopy(pMatrix);
        }
        if (pActions)
        {
#line 1304
            APT_ASSERT(pItem->IsSpriteInstBase());
            pItem->GetSpriteInstBase()->mpClipActions = pActions;
        }
        if (pItem->IsMorphInst())
        {
            pItem->GetMorphInst()->mfRatio = fRatio;
        }

        if (bNeedNewInst)
        {
            _addToSetCaches(pItem);

            if (pItem->IsSpriteInstBase())      // to check if it has valid Hash init or not
            {
                if ((pInitObject) && pInitObject->getIsDefined())
                {
                    // add properties to newly created pItem.
                    AptNativeHash *pObjHash = pInitObject->GetNativeHashVirtual();
                    for (AptHashItem *pInitItem = pObjHash->GetFirstItem(); pInitItem; pInitItem = pObjHash->GetNextItem(pInitItem))
                    {
                        // hardcoded dontenum's
                        if ((pInitItem->Key == *StringPool::GetString(SC___proto__)) ||
                            (pInitItem->Key == *StringPool::GetString(SC_prototype)))
                        {
                            continue;
                        }
                        gAptActionInterpreter.setVariable(pItem, NULL, &pInitItem->Key, pInitItem->mValue, true);
                    }
                }
                // this is required to setup relationship between the newly created character
                pItem->AssociateInstToClass();
            }
        }
    }
    return pItem;
}

/**
  \brief Runs a PlaceObject2 control: places a new character, or moves the instance at the depth
         (placing the character when nothing is there; an instance whose properties script changed
         is left alone).
  \param pPlaceObject2  The control.
  \param pParent        The sprite.
  \return               The instance placed or moved, or NULL.
*/
// 0x83A3D668
AptCIH *AptDisplayList::placeObject(AptControlPlaceObject2 *pPlaceObject2, AptCIH *pParent)
{
    if (pPlaceObject2->eFlags & AptPlaceObjectFlag_Character)
    {
#line 1355
        APT_ASSERT(pPlaceObject2->nCharacterID >= 0 && pPlaceObject2->nCharacterID < pParent->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation.nCharacters);
        AptCharacter *pCharacter = pParent->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation.apCharacters[pPlaceObject2->nCharacterID];
#line 1357
        APT_ASSERT(pCharacter);

        EAStringC strName;
        EAStringC *pName = NULL;
        if (pPlaceObject2->eFlags & AptPlaceObjectFlag_Name)
        {
            strName = pPlaceObject2->szName;
            pName = &strName;
        }

        return placeObjectNCXForm(
            NULL,
            pPlaceObject2->nDepth,
            pCharacter,
            pName,
            pParent,
            0,
            pPlaceObject2->nClipDepth,
            pPlaceObject2->eFlags & AptPlaceObjectFlag_CXForm ? &pPlaceObject2->ncxform : NULL,
            pPlaceObject2->eFlags & AptPlaceObjectFlag_Matrix ? &pPlaceObject2->matrix : NULL,
            pPlaceObject2->eFlags & AptPlaceObjectFlag_Actions ? pPlaceObject2->pActions : NULL,
            pPlaceObject2->fRatio);
    }
    else if (pPlaceObject2->eFlags & AptPlaceObjectFlag_Move)
    {
        AptCIH *pCur;
        pState->findInst(pPlaceObject2->nDepth, NULL, &pCur);

        if (pCur == NULL)
        {
            // A place that a later move replaced in the pseudo display list: create it.
#line 1389
            APT_ASSERT(pPlaceObject2->nCharacterID >= 0 && pPlaceObject2->nCharacterID < pParent->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation.nCharacters);
            AptCharacter *pCharacter = pParent->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation.apCharacters[pPlaceObject2->nCharacterID];
#line 1391
            APT_ASSERT(pCharacter);

            EAStringC strName;
            EAStringC *pName = NULL;
            if (pPlaceObject2->eFlags & AptPlaceObjectFlag_Name)
            {
                strName = pPlaceObject2->szName;
                pName = &strName;
            }

            return placeObjectNCXForm(
                NULL,
                pPlaceObject2->nDepth,
                pCharacter,
                pName,
                pParent,
                0,
                pPlaceObject2->nClipDepth,
                pPlaceObject2->eFlags & AptPlaceObjectFlag_CXForm ? &pPlaceObject2->ncxform : NULL,
                pPlaceObject2->eFlags & AptPlaceObjectFlag_Matrix ? &pPlaceObject2->matrix : NULL,
                pPlaceObject2->eFlags & AptPlaceObjectFlag_Actions ? pPlaceObject2->pActions : NULL,
                pPlaceObject2->fRatio);
        }
        else if (!pCur->GetASChanged())    // a property script changed is not updated
        {
            return placeObjectNCXForm(
                pCur,
                0,
                NULL,
                NULL,
                pParent,
                0,
                -1,
                pPlaceObject2->eFlags & AptPlaceObjectFlag_CXForm ? &pPlaceObject2->ncxform : NULL,
                pPlaceObject2->eFlags & AptPlaceObjectFlag_Matrix ? &pPlaceObject2->matrix : NULL,
                pPlaceObject2->eFlags & AptPlaceObjectFlag_Actions ? pPlaceObject2->pActions : NULL,
                pPlaceObject2->fRatio);
        }
    }
    return NULL;
}

/**
  \brief Places the instance of a pseudo display list entry (always a new instance) and gives it
         the entry's frame created.
  \param pNewItem       The entry (a PlaceObject2).
  \param pParentSprite  The sprite.
  \return               The instance.
*/
// 0x83A3DA28
AptCIH *AptDisplayList::placeObject(AptPseudoCIHT *pNewItem, AptCIH *pParentSprite)
{
    EAStringC strName;
    EAStringC *pName = NULL;
    AptCIH *pCIH = NULL;

    if (pNewItem->pControl->placeObject2.eFlags & AptPlaceObjectFlag_Name)
    {
        strName = pNewItem->pControl->placeObject2.szName;
        pName = &strName;
    }

    pCIH = placeObjectNCXForm(
        NULL,
        pNewItem->nDepth,
        pNewItem->pControlInfo->pCharacter,
        pName,
        pParentSprite,
        1,
        pNewItem->pControlInfo->nClipDepth,
        pNewItem->pControlInfo->ncxform,
        pNewItem->pControlInfo->matrix,
        pNewItem->pControlInfo->pActions,
        pNewItem->pControlInfo->fRatio);
    pCIH->SetCreatedOnFrame(pNewItem->pControlInfo->nFrameCreated);

    return pCIH;
}

/**
  \brief Removes an instance from the list (and its name from the parent's hash); the instance is
         cleaned and released at the end of the update. The only place instances leave a list.
  \param pItem  The instance (undefined or NULL: nothing to do).
*/
// 0x83A2D688
void AptDisplayList::removeObject(AptCIH *pItem)
{
    if (pItem && !pItem->isUndefined())    // sometimes flash removes things that were never placed
    {
        AptValue *pParent = pItem->GetDisplayListParent();
        if (pParent)
        {
            AptNativeHash *pHash = pParent->GetNativeHashVirtual();
            if (pItem->GetInstanceName().IsEmpty() == false)
            {
                if (pHash && pHash->Lookup(&pItem->GetInstanceName()) == pItem)
                {
                    pHash->Unset(&pItem->GetInstanceName());
                }
            }
        }

        pState->AddToDelayReleaseList(pItem, true);
    }
}

/**
  \brief Removes the instance at a depth.
  \param nRemovalDepth  The depth.
*/
// 0x83A2D730
void AptDisplayList::removeObject(int nRemovalDepth)
{
    AptCIH *pCur;
    pState->findInst(nRemovalDepth, NULL, &pCur);
    removeObject(pCur);
}

/**
  \brief Runs a RemoveObject2 control.
  \param pRemoveObject2  The control.
*/
// 0x83A2D778
void AptDisplayList::removeObject(AptControlRemoveObject2 *pRemoveObject2)
{
    removeObject(pRemoveObject2->nDepth);
}

/**
  \brief Removes the instance at an instance's depth (removeMovieClip; the instance may have become
         an animation).
  \param pObject  The instance.
*/
// 0x83A2D7C8
void AptDisplayList::removeClonedObject(AptCIH *pObject)
{
    AptCIH *pCur = NULL;
    pState->findInst(pObject->GetDepth(), NULL, &pCur);
    removeObject(pCur);
}

// 0x83A068A0
AptDisplayList::AptDisplayList()
{
    pState = new AptDisplayListState();
}

// 0x83A2E500
AptDisplayList::~AptDisplayList()
{
    clear();
    if (pState != NULL)
    {
        delete pState;
    }
}

/**
  \brief Pushes a render item's clip transform: its matrix times the top one, and its colour
         transform combined with the top one's (the top one's for the identity transform).
  \param pRI  The render item.
*/
// 0x839FF568
void _drawCharacterInstOpti(const AptRenderItem *pRI)
{
    AptMath::ClipTransformT *pOutTransform;
    AptMath::ClipTransformT *pCurTransform;
    AptMath::Mat44T *pMatrix;

    pCurTransform = AptMath::ClipStackGetTop();
    pOutTransform = AptMath::ClipStackPush();

    // swizzle Apt matrix to MatT
    pMatrix = &pOutTransform->Pos44;
    AptMath::MatConvert(pMatrix, (AptMatrix *)pRI->GetPositionMatrixConst());
    AptMath::MatMul2d(pMatrix, &pCurTransform->Pos44, &pOutTransform->Pos44);

    // extract the color transform data
    if (pRI->GetColorMatrixConst() == &gIdentityCXForm)    // Do not do this if pCXForm is the identity CXForm
    {
        pOutTransform->vColorMul4.Copy(&pCurTransform->vColorMul4);
        pOutTransform->vColorAdd4.Copy(&pCurTransform->vColorAdd4);
    }
    else
    {
        pOutTransform->vColorMul4.Copy(&pRI->GetColorMatrixConst()->scale);
        pOutTransform->vColorAdd4.Copy(&pRI->GetColorMatrixConst()->translate);

        pOutTransform->vColorMul4.SetValuef(AptColorHelper::Alpha, (pOutTransform->vColorMul4.GetValuef(AptColorHelper::Alpha) * pCurTransform->vColorMul4.GetValuef(AptColorHelper::Alpha)) / AptColorHelperScale::SCALE_FACTOR);
        pOutTransform->vColorMul4.SetValuef(AptColorHelper::Red,   (pOutTransform->vColorMul4.GetValuef(AptColorHelper::Red) * pCurTransform->vColorMul4.GetValuef(AptColorHelper::Red)) / AptColorHelperScale::SCALE_FACTOR);
        pOutTransform->vColorMul4.SetValuef(AptColorHelper::Green, (pOutTransform->vColorMul4.GetValuef(AptColorHelper::Green) * pCurTransform->vColorMul4.GetValuef(AptColorHelper::Green)) / AptColorHelperScale::SCALE_FACTOR);
        pOutTransform->vColorMul4.SetValuef(AptColorHelper::Blue,  (pOutTransform->vColorMul4.GetValuef(AptColorHelper::Blue) * pCurTransform->vColorMul4.GetValuef(AptColorHelper::Blue)) / AptColorHelperScale::SCALE_FACTOR);

        pOutTransform->vColorAdd4.SetValuef(AptColorHelper::Alpha, (pOutTransform->vColorAdd4.GetValuef(AptColorHelper::Alpha) + pCurTransform->vColorAdd4.GetValuef(AptColorHelper::Alpha)));
        pOutTransform->vColorAdd4.SetValuef(AptColorHelper::Red,   (pOutTransform->vColorAdd4.GetValuef(AptColorHelper::Red) + pCurTransform->vColorAdd4.GetValuef(AptColorHelper::Red)));
        pOutTransform->vColorAdd4.SetValuef(AptColorHelper::Green, (pOutTransform->vColorAdd4.GetValuef(AptColorHelper::Green) + pCurTransform->vColorAdd4.GetValuef(AptColorHelper::Green)));
        pOutTransform->vColorAdd4.SetValuef(AptColorHelper::Blue,  (pOutTransform->vColorAdd4.GetValuef(AptColorHelper::Blue) + pCurTransform->vColorAdd4.GetValuef(AptColorHelper::Blue)));
    }
}

/**
  \brief Pushes the clip transform of a matrix and colour transform, combined with the top one
         (static text records).
  \param pCurrMatrix  The matrix.
  \param pCurrCXForm  The colour transform.
*/
// 0x839FF9F8
void _drawCharacterInstOpti(const AptMatrix *pCurrMatrix, const AptCXForm *pCurrCXForm)
{
    AptMath::ClipTransformT *pOutTransform;
    AptMath::ClipTransformT *pCurTransform;
    AptMath::Mat44T *pMatrix;

    pCurTransform = AptMath::ClipStackGetTop();
    pOutTransform = AptMath::ClipStackPush();

    // swizzle Apt matrix to MatT
    pMatrix = &pOutTransform->Pos44;
    AptMath::MatConvert(pMatrix, pCurrMatrix);
    AptMath::MatMul2d(&pOutTransform->Pos44, &pCurTransform->Pos44, &pOutTransform->Pos44);

    // extract the color transform data
    if (pCurrCXForm == &gIdentityCXForm)    // Do not do this if pCXForm is the identity CXForm
    {
        pOutTransform->vColorMul4.Copy(&pCurTransform->vColorMul4);
        pOutTransform->vColorAdd4.Copy(&pCurTransform->vColorAdd4);
    }
    else
    {
        pOutTransform->vColorMul4.Copy(&pCurrCXForm->scale);
        pOutTransform->vColorAdd4.Copy(&pCurrCXForm->translate);

        pOutTransform->vColorMul4.SetValuef(AptColorHelper::Alpha, (pOutTransform->vColorMul4.GetValuef(AptColorHelper::Alpha) * pCurTransform->vColorMul4.GetValuef(AptColorHelper::Alpha)) / AptColorHelperScale::SCALE_FACTOR);
        pOutTransform->vColorMul4.SetValuef(AptColorHelper::Red,   (pOutTransform->vColorMul4.GetValuef(AptColorHelper::Red) * pCurTransform->vColorMul4.GetValuef(AptColorHelper::Red)) / AptColorHelperScale::SCALE_FACTOR);
        pOutTransform->vColorMul4.SetValuef(AptColorHelper::Green, (pOutTransform->vColorMul4.GetValuef(AptColorHelper::Green) * pCurTransform->vColorMul4.GetValuef(AptColorHelper::Green)) / AptColorHelperScale::SCALE_FACTOR);
        pOutTransform->vColorMul4.SetValuef(AptColorHelper::Blue,  (pOutTransform->vColorMul4.GetValuef(AptColorHelper::Blue) * pCurTransform->vColorMul4.GetValuef(AptColorHelper::Blue)) / AptColorHelperScale::SCALE_FACTOR);

        pOutTransform->vColorAdd4.SetValuef(AptColorHelper::Alpha, (pOutTransform->vColorAdd4.GetValuef(AptColorHelper::Alpha) + pCurTransform->vColorAdd4.GetValuef(AptColorHelper::Alpha)));
        pOutTransform->vColorAdd4.SetValuef(AptColorHelper::Red,   (pOutTransform->vColorAdd4.GetValuef(AptColorHelper::Red) + pCurTransform->vColorAdd4.GetValuef(AptColorHelper::Red)));
        pOutTransform->vColorAdd4.SetValuef(AptColorHelper::Green, (pOutTransform->vColorAdd4.GetValuef(AptColorHelper::Green) + pCurTransform->vColorAdd4.GetValuef(AptColorHelper::Green)));
        pOutTransform->vColorAdd4.SetValuef(AptColorHelper::Blue,  (pOutTransform->vColorAdd4.GetValuef(AptColorHelper::Blue) + pCurTransform->vColorAdd4.GetValuef(AptColorHelper::Blue)));
    }
}

/**
  \brief Pushes a mask's clip transform: its own matrix to the stage and colour transform.
  \param pRI  The mask's render item.
*/
// 0x839F9EB8
void _drawCharacterInstAbsoluteOpti(const AptRenderItem *pRI)
{
    AptMath::ClipTransformT *pOutTransform = AptMath::ClipStackPush();

    // swizzle Apt matrix to MatT
    AptMath::MatConvert(&pOutTransform->Pos44, pRI->GetMaskPositionMatrixConst());

    // extract the color transform data
    pOutTransform->vColorMul4.Copy(&(pRI->GetColorMatrixConst()->scale));
    pOutTransform->vColorAdd4.Copy(&(pRI->GetColorMatrixConst()->translate));
}

/**
  \brief Frees the asset strings of the instances, recursively.
*/
// 0x83A06988
void AptDisplayList::DeallocAssetStringRecursive()
{
    AptCIH *pCur = pState->GetFirstItem();
    while (pCur)
    {
        pCur->DeallocAssetStringRecursive();
        pCur = pCur->GetDisplayListNext();
    }
}

/**
  \brief Empty: the render thread draws the render item tree (AptDecoupleTreeTraversal).
*/
// 0x839ED9C8
void AptDisplayList::render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth, AptAnimLevelE eAnimLevels, bool bUseDepthCompare)
{
}

/**
  \brief Adds the bounds of the drawn instances (not undefined, levels or masks) to a rectangle.
  \param pRenderingContext  The rendering context.
  \param pCurrentTransform  The transform to the target space.
  \param pRect              The rectangle.
*/
// 0x839ED9D0
void AptDisplayList::GetBoundingRect(AptRenderingContext *pRenderingContext, const AptMatrix *pCurrentTransform, AptRect *pRect) const
{
    AptCIH *pCur = pState->GetFirstItem();
    while (pCur)
    {
        if (!pCur->isUndefined() && !pCur->IsLevelInst() && pCur->GetCharacterInst()->GetClipDepth() < 0)
        {
            pCur->GetBoundingRect(pRenderingContext, pCurrentTransform, pRect);
        }
        pCur = pCur->GetDisplayListNext();
    }
}

/**
  \brief Ticks the sprites of the list (with bUseDepthCompare only the levels in eAnimLevels,
         otherwise all but unloaded ones).
  \param eAnimLevels       The levels to tick.
  \param bUseDepthCompare  true to filter by eAnimLevels.
  \return                  Nonzero when one still needs ticking.
*/
// 0x839F9F90
unsigned int AptDisplayList::tick(AptAnimLevelE eAnimLevels, bool bUseDepthCompare)
{
    AptCIH *pCur = pState->GetFirstItem();
    unsigned int bState = 0;
    while (pCur)
    {
        if (bUseDepthCompare)
        {
            if (!(((int)(1 << pCur->GetDepth())) & eAnimLevels))
            {
                pCur = pCur->GetDisplayListNext();
                continue;
            }
        }
        else if (pCur->GetCIHState() == AptCIH::AptCIHState_Unloaded)
        {
            pCur = pCur->GetDisplayListNext();
            continue;
        }

        if (pCur->IsSpriteInstBase() || pCur->IsButtonInst())
        {
            bState |= pCur->tick();
        }
        pCur = pCur->GetDisplayListNext();
    }
    return bState;
}

/**
  \brief Runs AptCIH::GeneralisedProcess on the instances of a list (with bUseDepthCompare only
         the levels in eAnimLevels). While a rasterized instance is processed the render tree
         knows it as the raster instance.
  \param pDL               The list.
  \param pVoid             Passed to the callbacks.
  \param eAnimLevels       The levels to process.
  \param bUseDepthCompare  true to filter by eAnimLevels.
  \return                  Nonzero when an instance still needs the process.
*/
// 0x839FA0B8
unsigned int AptDisplayList::GeneralisedProcess(AptDisplayList *pDL, void *pVoid, AptAnimLevelE eAnimLevels, bool bUseDepthCompare)
{
    AptCIH *pCur = pDL->getState()->GetFirstItem();
    unsigned int bState = 0;
    while (pCur)
    {
        if (bUseDepthCompare)
        {
            if (!(((int)(1 << pCur->GetDepth())) & eAnimLevels))
            {
                pCur = pCur->GetDisplayListNext();
                continue;
            }
        }

        if (pCur->IsRasterized())
        {
            gpCurrentTargetSim->GetRenderManager()->SetRasterCIH(pCur);
        }
        bState |= AptCIH::GeneralisedProcess(pCur, pVoid);
        if (pCur->IsRasterized())
        {
            gpCurrentTargetSim->GetRenderManager()->SetRasterCIH(NULL);
        }
        pCur = pCur->GetDisplayListNext();
    }
    return bState;
}

/**
  \brief Removes every instance of the list.
  \param bClean  true to clear the instances too (no longer GC roots).
*/
// 0x83A2D828
void AptDisplayList::clear(bool bClean)
{
    if (!pState)
    {
        return;
    }

    AptCIH *pCur = pState->GetFirstItem();
    AptCIH *pNext;
    while (pCur)
    {
        pNext = pCur->GetDisplayListNext();
        _APT_INC(pCur);     // Keep pCur alive until we are done cleaning it up!
        removeObject(pCur);
        if (bClean)
        {
            pCur->setGCRoot(0);
            pCur->ClearCIH(true);
        }

        if ((gpValuesToRelease->GetNumValues() != 0) && (gAptActionInterpreter.stack.GetSize() == 0))
        {
            gpValuesToRelease->ReleaseValues();
        }

        _APT_DEC(pCur);
        pCur = pNext;
    }
}

/**
  \brief Removes every instance and deletes the state.
*/
// 0x83A2D928
void AptDisplayList::PreDestroy()
{
    if (pState != NULL)
    {
        clear();
        delete pState;
        pState = NULL;
    }
}

/// \return  The list's state.
// 0x839EDAE8
AptDisplayListState *AptDisplayList::getState() const
{
    return pState;
}

/**
  \brief Sets the list's state.
  \param pNewState  The state.
*/
// 0x839EDAF0
void AptDisplayList::useState(AptDisplayListState *pNewState)
{
    pState = pNewState;
}

/**
  \brief Removes an instance from the list (mergeState).
  \param pHash  The parent's hash (not used).
  \param pTmp   The instance.
*/
// 0x83A2D9C0
void AptDisplayList::RemoveFromDisplayList(AptNativeHash *pHash, AptCIH *pTmp)
{
    removeObject(pTmp);
}

/**
  \brief Adds the instance of a pseudo display list entry (mergeState): runs the character's init
         actions, gives an imported or local character its file, places it, names it in the
         parent's hash and puts it on the new instance list.
  \param pHash        The parent's hash.
  \param pNewControl  The entry (a PlaceObject2).
  \param pParentCIH   The sprite.
  \return             The instance.
*/
// 0x83A3DDC0
AptCIH *AptDisplayList::AddToDisplayList(AptNativeHash *pHash, AptPseudoCIHT *pNewControl, AptCIH *pParentCIH)
{
    AptCharacterAnimation *pTmpAnim = &pParentCIH->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation;
    pTmpAnim->ExecuteInitActions(pParentCIH, pNewControl->pControl->placeObject2.nCharacterID);

    if (pNewControl->pControl->placeObject2.nCharacterID != -1)
    {
        AptCIH *pSprInst = pParentCIH;
        AptCharacterAnimation *pTmpAnim = &pSprInst->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation;
        if (pNewControl->pControlInfo->pCharacter->eType != AptCharacterType_Animation && pNewControl->pControlInfo->pCharacter->m_pAnimFile.pData == NULL)
        {
            int nImpID = pTmpAnim->IsImport(pNewControl->pControl->placeObject2.nCharacterID);
            if (nImpID != -1)
            {
#line 2299
                APT_ASSERT(pTmpAnim->aImports[nImpID].nID == pNewControl->pControl->placeObject2.nCharacterID);
                pNewControl->pControlInfo->pCharacter->m_pAnimFile = pTmpAnim->aImports[nImpID].file;
            }
            else
            {
#line 2304
                APT_ASSERT(pNewControl->pControlInfo->pCharacter->pParentAnim == pSprInst->GetCharacterInst()->GetCharacterConst()->pParentAnim);
                pNewControl->pControlInfo->pCharacter->m_pAnimFile = pSprInst->GetCharacterInst()->GetCharacterConst()->m_pAnimFile;
            }
        }
    }

    AptCIH *pTmp = placeObject(pNewControl, pParentCIH);
    if (pTmp->GetInstanceName().IsEmpty() == false)
    {
        pHash->Set(&pTmp->GetInstanceName(), pTmp);
    }

    GetTargetSim()->GetAnimationTarget()->GetNewInsts()[GetTargetSim()->GetAnimationTarget()->GetNewInstSize()] = pTmp;
    _APT_INC(GetTargetSim()->GetAnimationTarget()->GetNewInsts()[GetTargetSim()->GetAnimationTarget()->GetNewInstSize()]);
    GetTargetSim()->GetAnimationTarget()->IncNewInstSize();
    return pTmp;
}

/**
  \brief Replaces an instance with a pseudo display list entry at its depth (mergeState): an
         entry with a character replaces it, a move only updates its colour transform and matrix
         (unless script changed its properties).
  \param pHash          The parent's hash.
  \param pOriginalItem  The instance.
  \param pNewItem       The entry (a PlaceObject2).
  \param pParent        The sprite.
*/
// 0x83A3DFD8
void AptDisplayList::ReplaceDisplyListItem(AptNativeHash *pHash, AptCIH *pOriginalItem, AptPseudoCIHT *pNewItem, AptCIH *pParent)
{
#line 2358
    APT_ASSERT(pNewItem->nDepth == pOriginalItem->GetDepth());

    if (pNewItem->pControlInfo->pCharacter != NULL)
    {
        RemoveFromDisplayList(pHash, pOriginalItem);

        if (pNewItem->pControl->placeObject2.nCharacterID != -1)
        {
            AptCIH *pSprInst = pParent;
            AptCharacterAnimation *pTmpAnim = &pSprInst->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation;
            if (pNewItem->pControlInfo->pCharacter->eType != AptCharacterType_Animation && pNewItem->pControlInfo->pCharacter->m_pAnimFile.pData == NULL)
            {
                int nImpID = pTmpAnim->IsImport(pNewItem->pControl->placeObject2.nCharacterID);
                if (nImpID != -1)
                {
#line 2375
                    APT_ASSERT(pTmpAnim->aImports[nImpID].nID == pNewItem->pControl->placeObject2.nCharacterID);
                    pNewItem->pControlInfo->pCharacter->m_pAnimFile = pTmpAnim->aImports[nImpID].file;
                }
                else
                {
#line 2380
                    APT_ASSERT(pNewItem->pControlInfo->pCharacter->pParentAnim == pSprInst->GetCharacterInst()->GetCharacterConst()->pParentAnim);
                    pNewItem->pControlInfo->pCharacter->m_pAnimFile = pSprInst->GetCharacterInst()->GetCharacterConst()->m_pAnimFile;
                }
            }
        }
        AddToDisplayList(pHash, pNewItem, pParent);
    }
    else    // a move: only update the original instance
    {
        if (!pOriginalItem->GetASChanged())
        {
            if ((pNewItem->pControlInfo->eFlags) & AptPlaceObjectFlag_CXForm)
            {
                pOriginalItem->GetColorMatrixWritable()->AptUint32CXFormCopy(pNewItem->pControlInfo->ncxform);
            }
            if ((pNewItem->pControlInfo->eFlags) & AptPlaceObjectFlag_Matrix)
            {
                pOriginalItem->GetPositionMatrixWritable()->AptMatrixCopy(pNewItem->pControlInfo->matrix);
            }
        }
    }
}

/**
  \brief Merges the pseudo display list a gotoAndX built into the real one: instances at the
         entries' depths are kept (updated) or replaced, missing ones placed, others removed
         (unless jumping ahead); script-placed instances (BASE_MOVIE_DEPTH and up) and dynamically
         created sprites are kept.
  \param pNewState    The pseudo display list.
  \param pOrigObject  The sprite's hash.
  \param bJumpAhead   true when the pseudo list starts from the current frame (instances without
                      an entry stay), false when it starts from frame 0.
*/
// 0x83A3E230
void AptDisplayList::mergeState(AptPseudoDisplayList *pNewState, AptNativeHash *pOrigObject, bool bJumpAhead)
{
    AptPseudoCIHT *pNewControl = pNewState->GetFirstItem();
    AptCIH *pCurrentCIH = pState->GetFirstItem();

    while (pCurrentCIH != NULL)
    {
        if (pCurrentCIH->GetDepth() >= AptDisplayList::BASE_MOVIE_DEPTH)
        {
            // Items placed by ActionScript stay in the display list.
            while (pNewControl && pNewControl->nDepth < pCurrentCIH->GetDepth())
            {
                if (pNewControl->pControl->eType == AptControlType_PlaceObject2)    // only the place controls are added
                {
                    AddToDisplayList(pOrigObject, pNewControl, pNewState->GetParentSprite());
                }
                pNewControl = pNewControl->GetDisplayListNext();
            }
#line 2460
            APT_ASSERT(pNewControl == NULL);    // there should never be any dupes in the target
            break;
        }

        if (pNewControl && (pNewControl->nDepth == pCurrentCIH->GetDepth()))
        {
            // Two items at the same depth: keep the old or take the new one
            if (pCurrentCIH->IsSpriteInstBase() && pCurrentCIH->GetSpriteInstBase()->GetCreatedDynamic())
            {
                pCurrentCIH = pCurrentCIH->GetDisplayListNext();
                pNewControl = pNewControl->GetDisplayListNext();
                continue;
            }

            AptCIH *pTmpNext = pCurrentCIH->GetDisplayListNext();
            if (pNewControl->pControl->eType == AptControlType_PlaceObject2)
            {
                if (pNewControl->pControlInfo != NULL &&
                    ((pNewControl->pControlInfo->nFrameCreated == pCurrentCIH->GetCreatedOnFrame()) || pCurrentCIH->IsAnimationInst()))
                {
                    if (pNewControl->pControlInfo->pCharacter == NULL)
                    {
                        // a move: forcibly update the parameters
                        if (!pCurrentCIH->GetASChanged())
                        {
                            if (pNewControl->pControlInfo->eFlags & AptPlaceObjectFlag_CXForm)
                            {
                                pCurrentCIH->GetColorMatrixWritable()->AptUint32CXFormCopy(pNewControl->pControlInfo->ncxform);
                            }
                            if (pNewControl->pControlInfo->eFlags & AptPlaceObjectFlag_Matrix)
                            {
                                pCurrentCIH->GetPositionMatrixWritable()->AptMatrixCopy(pNewControl->pControlInfo->matrix);
                            }
                        }
                    }
                    else
                    {
                        if ((pCurrentCIH->GetCharacterInst()->GetCharacterType() == pNewControl->pControlInfo->pCharacter->eType
                             && pNewControl->pControlInfo->pCharacter == pCurrentCIH->GetCharacterInst()->GetCharacterConst()
                             && pNewControl->pControlInfo->nFrameCreated == pCurrentCIH->GetCreatedOnFrame())
                            || pCurrentCIH->IsAnimationInst())
                        {
                            // keep the original item and copy over the place object information
                            if (!pCurrentCIH->GetASChanged())
                            {
                                if (pNewControl->pControlInfo->eFlags & AptPlaceObjectFlag_CXForm)
                                {
                                    pCurrentCIH->GetColorMatrixWritable()->AptUint32CXFormCopy(pNewControl->pControlInfo->ncxform);
                                }
                                else
                                {
                                    // set the cxform back to the original
                                    AptColorHelperScale &vColorMul4 = pCurrentCIH->GetColorMatrixWritable()->scale;
                                    AptColorHelperTranslate &vColorAdd4 = pCurrentCIH->GetColorMatrixWritable()->translate;
                                    vColorMul4.SetValuef(AptColorHelper::Red, 255.f);
                                    vColorMul4.SetValuef(AptColorHelper::Green, 255.f);
                                    vColorMul4.SetValuef(AptColorHelper::Blue, 255.f);
                                    vColorMul4.SetValuef(AptColorHelper::Alpha, 255.f);
                                    vColorAdd4.SetValuef(AptColorHelper::Red, 0.f);
                                    vColorAdd4.SetValuef(AptColorHelper::Green, 0.f);
                                    vColorAdd4.SetValuef(AptColorHelper::Blue, 0.f);
                                    vColorAdd4.SetValuef(AptColorHelper::Alpha, 0.f);
                                }

                                // Only move the matrix if the flag is set.
                                if (pNewControl->pControlInfo->eFlags & AptPlaceObjectFlag_Matrix)
                                {
                                    pCurrentCIH->GetPositionMatrixWritable()->AptMatrixCopy(pNewControl->pControlInfo->matrix);
                                }
                            }
                        }
                        else    // Replace the original item with the new one
                        {
                            ReplaceDisplyListItem(pOrigObject, pCurrentCIH, pNewControl, pNewState->GetParentSprite());
                        }
                    }
                }
                else    // Replace the original item with the new one
                {
                    ReplaceDisplyListItem(pOrigObject, pCurrentCIH, pNewControl, pNewState->GetParentSprite());
                }
            }
            else
            {
                // A RemoveObject2: remove the item from the original display list
                RemoveFromDisplayList(pOrigObject, pCurrentCIH);
            }
            pNewControl = pNewControl->GetDisplayListNext();
            pCurrentCIH = pTmpNext;
        }
        else if (pNewControl == NULL || (pNewControl->nDepth > pCurrentCIH->GetDepth()))
        {
            // An item the new frame does not have at its depth
            AptCIH *pCurrentCIHNext = pCurrentCIH->GetDisplayListNext();
            if (bJumpAhead)
            {
                // Starting from the original display list: keep it
            }
            else
            {
                // Starting from frame 0: it does not belong to the frame jumped to
                RemoveFromDisplayList(pOrigObject, pCurrentCIH);
            }
            pCurrentCIH = pCurrentCIHNext;
        }
        else    // pNewControl->nDepth < pCurrentCIH->GetDepth()
        {
            // items simply added to the main display list
            while (pNewControl)
            {
                if (pNewControl->nDepth >= pCurrentCIH->GetDepth())
                {
                    break;
                }
                if (pNewControl->pControl->eType == AptControlType_PlaceObject2)
                {
                    AddToDisplayList(pOrigObject, pNewControl, pNewState->GetParentSprite());
                }
                pNewControl = pNewControl->GetDisplayListNext();
            }
        }
    }

    if (pNewControl)
    {
        // Now add all extra items to the main display list
        while (pNewControl)
        {
            if (pNewControl->pControl->eType == AptControlType_PlaceObject2)
            {
                AddToDisplayList(pOrigObject, pNewControl, pNewState->GetParentSprite());
            }
            pNewControl = pNewControl->GetDisplayListNext();
        }
    }
}

/**
  \brief Debug check of the list (recursively): every instance has this parent, and a named one
         has an entry in the parent's hash (the loop's result is not used).
  \param pParent  The sprite owning the list.
*/
// 0x839FA170
void AptDisplayList::validate(AptCIH *pParent)
{
    AptCIH *pSourceCur = pState->GetFirstItem();
    while (pSourceCur)
    {
        if (pSourceCur->GetDisplayListParent() != pParent)
        {
#line 2634
            APT_ASSERT(0);
        }

        if (pParent && (pSourceCur->GetInstanceName().IsEmpty() == false) && !pSourceCur->isUndefined())
        {
            AptCIH *pParentInst = pSourceCur->GetDisplayListParent();
#line 2640
            APT_ASSERT(pParentInst->IsSpriteInstBase());
            AptHashItem *pItem = NULL;
            for (pItem = pParentInst->GetCharacterInst()->GetNativeHash()->GetFirstItem(); pItem != NULL; pItem = pParentInst->GetCharacterInst()->GetNativeHash()->GetNextItem(pItem))
            {
                AptValue *pValue = pItem->mValue;
                if (!pValue->isCIH())
                    continue;

                if (pValue == pSourceCur || (pItem->Key == pSourceCur->GetInstanceName()))
                {
                    break;
                }
            }
        }

        if (pSourceCur->IsSpriteInstBase())
        {
            pSourceCur->GetSpriteInstBase()->mDisplayList.validate(pSourceCur);
        }

        pSourceCur = pSourceCur->GetDisplayListNext();
    }
}

/// \return  true when an instance of the list displays anything.
// 0x839FA388
bool AptDisplayListState::HasRenderData() const
{
    const AptCIH *pTemp = pHead;
    while (pTemp)
    {
        if (pTemp->HasRenderData())
        {
            return (true);
        }
        pTemp = pTemp->GetDisplayListNext();
    }
    return (false);
}

/**
  \brief Counts the instances of the list (recursively) in movie clip metrics.
  \param pMCInfo  The counts to add to.
*/
// 0x839FA3F8
void AptDisplayListState::GetMovieclipInfo(AptMovieclipInformation *pMCInfo) const
{
    const AptCIH *pTemp = pHead;
    while (pTemp)
    {
        pTemp->GetMovieclipInfo(pMCInfo, true);
        pTemp = pTemp->GetDisplayListNext();
    }
    return;
}

// 0x839EDAF8
AptDisplayListState::AptDisplayListState() :
    pHead(NULL)
{
}

// 0x839EDB08
AptDisplayListState::~AptDisplayListState()
{
#line 2957
    APT_ASSERT(pHead == NULL);
}
