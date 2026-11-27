// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptRenderItem: the render items (the render thread's copy of a character instance's render
/// state): construction of each kind, revisions and their reference counts, the links the render
/// tree is made of (next sibling, first child, mask), tree visibility, and rendering.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 AptRenderItem.cpp is the model and gives the definition order
/// (the binary's assert lines agree). The binary's asserts name this file "AptRenderItem.cpp" (a
/// relative path); the #line directives give that name and the binary's lines. Version 2.03
/// differences from 3.02.02: the items link their revisions, siblings and first children
/// themselves (Manager_* functions), the reference counts are interlocked, items remember their
/// CIH and whether it is rasterized, PushMatrices / PushMatricesAbsolute / PopMatrices are global
/// functions, there is no 3D, blend mode, render list or loaded texture item, and text and custom
/// controls render through the gAptFuncs callbacks.

#include "_Apt.h"
#include "_AptValue.h"
#include "AptRenderItem.h"
#include "AptRenderTree.h"
#include "AptTarget.h"
#include "AptCharacterInst.h"
#include "TextFormat.h"
#include "AptValue/AptCIH.h"
#include "Display/AptRenderingContext.h"
#include "AptStd/AptMath.h"

/// Whether text fields take mouse wheel input when they are created (Apt.cpp).
extern bool bDefaultMouseWheel;

unsigned int AptRenderItem::sItemsAllocated = 0;

/// Set while CleanUp runs: destroyed items then leave their links alone.
static bool gbRenderItemShuttingDown = false;

/**
  \brief Pushes an item's colour transform and vertex matrix onto the rendering context (or its
         clip transform onto the AptMath clip stack, with APT_OPT_SPRTREE).
  \param pRenderingContext  The rendering context.
  \param pItem              The item.
*/
// 0x83A0E460
void PushMatrices(AptRenderingContext *pRenderingContext, const AptRenderItem *pItem)
{
    if (AptOptIsEnabled(APT_OPT_SPRTREE))
    {
        _drawCharacterInstOpti(pItem);
    }
    else
    {
        pRenderingContext->pushColourTransform();
        pRenderingContext->appendColourTransform(pItem->GetColorMatrixConst());
        pRenderingContext->pushVertexMatrix();
        pRenderingContext->appendVertexMatrix(pItem->GetPositionMatrixConst());
    }
}

/**
  \brief Pushes an item's colour transform and its mask matrix as an absolute vertex matrix (from
         the identity, for masks), or its absolute clip transform with APT_OPT_SPRTREE.
  \param pRenderingContext  The rendering context.
  \param pItem              The item.
*/
// 0x83A0E500
void PushMatricesAbsolute(AptRenderingContext *pRenderingContext, const AptRenderItem *pItem)
{
    if (AptOptIsEnabled(APT_OPT_SPRTREE))
    {
        _drawCharacterInstAbsoluteOpti(pItem);
    }
    else
    {
        pRenderingContext->pushColourTransform();
        pRenderingContext->appendColourTransform(pItem->GetColorMatrixConst());
        pRenderingContext->pushVertexMatrix();
        pRenderingContext->setVertexMatrix(&gIdentityMatrix);
        pRenderingContext->appendVertexMatrix(pItem->GetMaskPositionMatrixConst());
    }
}

/**
  \brief Pops what PushMatrices or PushMatricesAbsolute pushed.
  \param pRenderingContext  The rendering context.
  \param pItem              The item (not used).
*/
// 0x83A06C70
void PopMatrices(AptRenderingContext *pRenderingContext, const AptRenderItem *pItem)
{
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
  \brief Makes the first revision of an item: visible, no matrices (identity), no links.
  \param pCharacter    The character (referenced), or NULL for a level.
  \param nCurrentTick  The tick the item is created on.
*/
// 0x839EEF98
AptRenderItem::AptRenderItem(AptCharacter *pCharacter, int nCurrentTick)
    : mpCharacter(pCharacter),
      mpCIH(NULL),
      mpMaskPositionMatrix(NULL),
      mnDepth(-1),
      mnClipDepth(-1),
      mbIsVisible(true),
      mbIsMask(false),
      mbHasMask(false),
      mbIsDeletionMark(false),
      mbCreatedDynamic(false), // set later if true
      mbPendingHiddenByTree(0),
      mbIsHiddenByTree(0),
      mbIsRasterized(0),
      mbRootNonVisibleItem(0),
      meCharacterType(0),
      mpMask(NULL),
      mnCreatedOnTick(nCurrentTick),
      mnReferenceCount(0),
      mpNextRevision(NULL),
      mpNextSibling(NULL),
      mpFirstChild(NULL)
{
    mpPositionMatrix = NULL;
    mpColorMatrix = NULL;

    if (pCharacter)
    {
        pCharacter->AddCharacterReference();
    }

    sItemsAllocated++;
}

/**
  \brief Copies an item: as a new revision of it (everything, with the links moved to the newest
         revisions of the linked items) or as a new item (matrices only).
  \param pObj                       The item copied.
  \param nCurrentTick               The tick the copy is created on.
  \param bCreateAsNewRevisionOfObj  True for a new revision of \a pObj.
*/
// 0x83A0E5A0
AptRenderItem::AptRenderItem(AptRenderItem *pObj, int nCurrentTick, bool bCreateAsNewRevisionOfObj)
    : mpCharacter(pObj->mpCharacter),
      mpCIH(pObj->mpCIH),
      mpMaskPositionMatrix(NULL),
      mnDepth(-1),
      mnClipDepth(-1),
      mbIsVisible(true),
      mbIsMask(false),
      mbHasMask(false),
      mbIsDeletionMark(false),
      mbCreatedDynamic(pObj->mbCreatedDynamic),
      mbPendingHiddenByTree(0),
      mbIsHiddenByTree(0),
      mbIsRasterized(pObj->mbIsRasterized),
      mbRootNonVisibleItem(0),
      meCharacterType(0),
      mpMask(NULL),
      mnCreatedOnTick(nCurrentTick),
      mnReferenceCount(0),
      mpNextRevision(NULL),
      mpNextSibling(NULL),
      mpFirstChild(NULL)
{
    mpPositionMatrix = NULL;
    mpColorMatrix = NULL;

    if (pObj->mpPositionMatrix != NULL)
    {
        if (mpPositionMatrix == NULL)
        {
            mpPositionMatrix = new AptMatrix();
        }
        mpPositionMatrix->AptMatrixCopy(pObj->mpPositionMatrix);
    }
    else
    {
        if (mpPositionMatrix != NULL)
        {
            mpPositionMatrix->AptMatrixCopy(&gIdentityMatrix);
        }
    }

    if (pObj->mpColorMatrix != NULL)
    {
        if (mpColorMatrix == NULL)
        {
            mpColorMatrix = new AptCXForm(pObj->mpColorMatrix);
        }
    }
    else
    {
        if (mpColorMatrix != NULL)
        {
            mpColorMatrix->AptCXFormCopy(&gIdentityCXForm);
        }
    }

    if (bCreateAsNewRevisionOfObj)
    {
        // Copy over the rest of the state
        mnDepth = pObj->mnDepth;
        mnClipDepth = pObj->mnClipDepth;
        mbIsVisible = pObj->mbIsVisible;
        mbIsMask = pObj->mbIsMask;
        mbHasMask = pObj->mbHasMask;
        SetMaskMatrix(pObj->mpMaskPositionMatrix);
        mbIsDeletionMark = pObj->mbIsDeletionMark;

        // The links point at the newest revisions of the linked items
        AptRenderItem *pMask = pObj->mpMask;
        if (pMask != NULL)
        {
            while (pMask->mpNextRevision != NULL)
            {
                pMask = pMask->mpNextRevision;
            }
        }
        mpMask = pMask;
        mpNextRevision = NULL;

        AptRenderItem *pNextSibling = pObj->mpNextSibling;
        if (pNextSibling != NULL)
        {
            while (pNextSibling->mpNextRevision != NULL)
            {
                pNextSibling = pNextSibling->mpNextRevision;
            }
        }
        mpNextSibling = pNextSibling;

        AptRenderItem *pFirstChild = pObj->mpFirstChild;
        if (pFirstChild != NULL)
        {
            while (pFirstChild->mpNextRevision != NULL)
            {
                pFirstChild = pFirstChild->mpNextRevision;
            }
        }
        mpFirstChild = pFirstChild;

#line 473 "AptRenderItem.cpp"
        APT_ASSERT((mbHasMask == 0 || (mbHasMask == 1 && mpMask != NULL)) && "How can I say I have a mask, but not really have one?");

        // Each item holds its own references
        APT_RI_INCSAFE(mpNextSibling, this, "mpNextSibling");
        APT_RI_INCSAFE(mpFirstChild, this, "mpFirstChild");
        APT_RI_INCSAFE(mpMask, this, "mpMask");

        // A revision of an item pending hidden by the tree is hidden
        if (pObj->mbPendingHiddenByTree)
        {
            mbIsHiddenByTree = 1;
        }

        mbRootNonVisibleItem = pObj->mbRootNonVisibleItem;
#line 499 "AptRenderItem.cpp"
        APT_ASSERT(pObj->mbIsHiddenByTree == 0);
    }

    if (mpCharacter != NULL)
    {
        mpCharacter->AddCharacterReference();
    }

    sItemsAllocated++;
}

/**
  \brief Destroys the item: the revisions, siblings and children only it references are
         destroyed with it (not during CleanUp), the others released; then the character, mask and
         matrices.
*/
// 0x83A0E940
AptRenderItem::~AptRenderItem()
{
    if (!gbRenderItemShuttingDown)
    {
        if (mpNextRevision != NULL)
        {
            // Delete the chain of revisions only this item references
            AptRenderItem *pAfter;
            do
            {
                AptRenderItem *pLinked = mpNextRevision;
                if (pLinked->mnReferenceCount > 1)
                {
                    break;
                }
                pAfter = pLinked->mpNextRevision;
                pLinked->mpNextRevision = NULL;
                delete mpNextRevision;
                mpNextRevision = pAfter;
            } while (pAfter != NULL);

            if (mpNextRevision != NULL)
            {
#line 562 "AptRenderItem.cpp"
                APT_ASSERT(mpNextRevision->mnReferenceCount > 1);
                APT_RI_DEC(mpNextRevision, this, "mpNextRevision");
            }
        }

        if (mpNextSibling != NULL)
        {
            AptRenderItem *pAfter;
            do
            {
                AptRenderItem *pLinked = mpNextSibling;
                if (pLinked->mnReferenceCount > 1)
                {
                    break;
                }
                pAfter = pLinked->mpNextSibling;
                pLinked->mpNextSibling = NULL;
                delete mpNextSibling;
                mpNextSibling = pAfter;
            } while (pAfter != NULL);

            if (mpNextSibling != NULL)
            {
#line 580 "AptRenderItem.cpp"
                APT_ASSERT(mpNextSibling->mnReferenceCount > 1);
                APT_RI_DEC(mpNextSibling, this, "mpNextSibling");
            }
        }

        if (mpFirstChild != NULL)
        {
            AptRenderItem *pAfter;
            do
            {
                AptRenderItem *pLinked = mpFirstChild;
                if (pLinked->mnReferenceCount > 1)
                {
                    break;
                }
                pAfter = pLinked->mpFirstChild;
                pLinked->mpFirstChild = NULL;
                delete mpFirstChild;
                mpFirstChild = pAfter;
            } while (pAfter != NULL);

            if (mpFirstChild != NULL)
            {
#line 598 "AptRenderItem.cpp"
                APT_ASSERT(mpFirstChild->mnReferenceCount > 1);
                APT_RI_DEC(mpFirstChild, this, "mpFirstChild");
            }
        }
    }

    if (mpCharacter != NULL)
    {
        mpCharacter->ReleaseCharacterReference();
    }
    mpCharacter = NULL;

    if (mpMask != NULL)
    {
        APT_RI_DEC(mpMask, this, "mpMask");
    }

    if (mpMaskPositionMatrix != NULL)
    {
        delete mpMaskPositionMatrix;
        mpMaskPositionMatrix = NULL;
    }

    if (mpPositionMatrix != NULL)
    {
        delete mpPositionMatrix;
        mpPositionMatrix = NULL;
    }

    if (mpColorMatrix != NULL)
    {
        delete mpColorMatrix;
        mpColorMatrix = NULL;
    }

    sItemsAllocated--;
}

/// \return  The position matrix (the identity if the item has none).
// 0x839EF040
const AptMatrix *AptRenderItem::GetPositionMatrixConst() const
{
    if (mpPositionMatrix == NULL)
    {
        return &gIdentityMatrix;
    }
    return mpPositionMatrix;
}

/// \return  The colour transform (the identity if the item has none).
// 0x839EF058
const AptCXForm *AptRenderItem::GetColorMatrixConst() const
{
    if (mpColorMatrix == NULL)
    {
        return &gIdentityCXForm;
    }
    return mpColorMatrix;
}

/// \return  The position matrix for writing (created as the identity on first use).
// 0x83A06D28
AptMatrix *AptRenderItem::GetPositionMatrixWritable()
{
#line 712 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
    if (mpPositionMatrix == NULL)
    {
        mpPositionMatrix = new AptMatrix();
        mpPositionMatrix->AptMatrixCopy(&gIdentityMatrix);
        return mpPositionMatrix;
    }
    return mpPositionMatrix;
}

/// \return  The colour transform for writing (created as the identity on first use).
// 0x83A06E18
AptCXForm *AptRenderItem::GetColorMatrixWritable()
{
#line 724 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
    if (mpColorMatrix == NULL)
    {
        mpColorMatrix = new AptCXForm(&gIdentityCXForm);
    }
    return mpColorMatrix;
}

/**
  \brief Shows or hides the item. Hiding a visible item makes it the root of a hidden branch;
         its children (not those of a mask) learn it through PropagateTreeIsVisible.
  \param newState  True to show the item.
*/
// 0x839FAAB0
void AptRenderItem::SetIsVisible(bool newState)
{
#line 755 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));

    if (newState == (mbIsVisible ? 1 : 0))
    {
        return;
    }

    if (newState)
    {
        // Becoming visible: if this was the root of a hidden branch, its children show again
        if (mbRootNonVisibleItem)
        {
            mbRootNonVisibleItem = 0;
            if (!GetIsMask())
            {
                PropagateTreeIsVisible(true);
            }
        }
    }
    else
    {
        // Becoming invisible: nothing to do if a parent already hides this item
        if (GetIsHiddenByTree() == false)
        {
            mbRootNonVisibleItem = 1;
            SetIsHiddenByTree(false);
            if (!GetIsMask())
            {
                PropagateTreeIsVisible(false);
            }
        }
    }

    mbIsVisible = newState ? 1 : 0;
}

/**
  \brief Passes a change of the branch's visibility down to the newest revisions of the mask and
         the children (and their masks); invisible children become (or stop being) roots of
         hidden branches. Masks below are not descended.
  \param bNewState  True if the branch is now visible.
*/
// 0x839EF070
void AptRenderItem::PropagateTreeIsVisible(bool bNewState) const
{
    AptRenderItem *pMask = mpMask;
    AptRenderItem *pChild = mpFirstChild;

    if (pMask != NULL)
    {
        while (pMask->mpNextRevision != NULL)
        {
            pMask = pMask->mpNextRevision;
        }
        pMask->SetIsHiddenByTree(!bNewState);
        pMask->PropagateTreeIsVisible(bNewState);
    }

    while (pChild != NULL)
    {
        while (pChild->mpNextRevision != NULL)
        {
            pChild = pChild->mpNextRevision;
        }

        if (!pChild->GetIsMask())
        {
            if (bNewState == true)
            {
                if (pChild->GetIsVisible() == true)
                {
                    if (pChild->GetIsHiddenByTree() == true)
                    {
                        pChild->SetIsHiddenByTree(false);
                        pChild->PropagateTreeIsVisible(true);
                    }
                }
                else
                {
                    // An invisible child is now the root of its hidden branch
                    pChild->mbRootNonVisibleItem = 1;
                    pChild->SetIsHiddenByTree(false);
                }
            }
            else
            {
                if (pChild->GetIsVisible() == true)
                {
                    if (pChild->GetIsHiddenByTree() == false)
                    {
                        pChild->SetIsHiddenByTree(true);
                        pChild->PropagateTreeIsVisible(false);
                    }
                }
                else
                {
                    // An invisible child is now hidden by this branch
                    pChild->mbRootNonVisibleItem = 0;
                    pChild->SetIsHiddenByTree(true);
                }
            }

            // The child's mask follows the branch too
            if (pChild->GetHasMask())
            {
                AptRenderItem *pChildMask = pChild->mpMask;
                while (pChildMask->mpNextRevision != NULL)
                {
                    pChildMask = pChildMask->mpNextRevision;
                }
                pChildMask->SetIsHiddenByTree(!bNewState);
                pChildMask->PropagateTreeIsVisible(bNewState);
            }
        }

        pChild = pChild->mpNextSibling;
    }
}

/**
  \brief Creates the first revision of the item of a character instance, of the kind its
         character asks for (a level item for no character).
  \param pCIH                The instance's handle (the item remembers it and its rasterization).
  \param pCharacter          The character, or NULL for a level.
  \param nCurrentUpdateTick  The tick the item is created on.
  \return                    The new item.
*/
// 0x83A1CA60
AptRenderItem *AptRenderItem::Manager_CreateItem(AptCIH *pCIH, AptCharacter *pCharacter, int nCurrentUpdateTick)
{
    AptRenderItem *pInst = NULL;

    if (pCharacter == NULL)
    {
        pInst = new AptRenderItemLevel(NULL, nCurrentUpdateTick);
    }
    else
    {
        // Compared in this order in the binary (no jump table)
        AptCharacterType eType = pCharacter->eType;
        if (eType == AptCharacterType_Sprite)
        {
            pInst = new AptRenderItemSprite(pCharacter, nCurrentUpdateTick);
        }
        else if (eType == AptCharacterType_Text)
        {
            pInst = new AptRenderItemDynamicText(pCharacter, nCurrentUpdateTick);
        }
        else if (eType == AptCharacterType_StaticText)
        {
            pInst = new AptRenderItemStaticText(pCharacter, nCurrentUpdateTick);
        }
        else if (eType == AptCharacterType_Shape)
        {
            pInst = new AptRenderItemShape(pCharacter, nCurrentUpdateTick);
        }
        else if (eType == AptCharacterType_Morph)
        {
            pInst = new AptRenderItemMorph(pCharacter, nCurrentUpdateTick);
        }
        else if (eType == AptCharacterType_Animation)
        {
            pInst = new AptRenderItemAnimation(pCharacter, nCurrentUpdateTick);
        }
        else
        {
#line 1098 "AptRenderItem.cpp"
            APT_ASSERT(NOT_REACHED);
        }
    }

    pInst->mpCIH = pCIH;
    if (pCIH != NULL)
    {
        pInst->mbIsRasterized = pCIH->IsRasterized();
    }
    return pInst;
}

/**
  \brief Shutdown of the render items.
  \return  true.
*/
// 0x839EF338
bool AptRenderItem::CleanUp()
{
    // The binary keeps only the final store
    gbRenderItemShuttingDown = true;
    gbRenderItemShuttingDown = false;
    return true;
}

/**
  \brief Adds a reference to an item (interlocked: both threads hold references).
  \param pObj  The item.
*/
// 0x839EF290
void AptRenderItem::AddReference(const AptRenderItem *pObj)
{
#line 1140 "AptRenderItem.cpp"
    APT_ASSERT(pObj != NULL);
    InterlockedIncrement((LONG volatile *)&pObj->mnReferenceCount);
}

/**
  \brief Releases a reference to an item; the last one deletes it (the value the interlocked
         operation returns decides, so only one thread can see zero).
  \param pObj  The item.
*/
// 0x839EF350
void AptRenderItem::ReleaseReference(const AptRenderItem *pObj)
{
#line 1207 "AptRenderItem.cpp"
    APT_ASSERT(pObj != NULL);
    if (InterlockedDecrement((LONG volatile *)&pObj->mnReferenceCount) == 0)
    {
        delete (AptRenderItem *)pObj;
    }
}

/**
  \brief Clones the item as a new item (only the matrices are copied), linked as its next
         revision.
  \param nCurrentUpdateTick  The tick the clone is created on.
  \return                    The clone.
*/
// 0x839EF3F0
AptRenderItem *AptRenderItem::Manager_CloneNewItem(int nCurrentUpdateTick)
{
#line 1252 "AptRenderItem.cpp"
    APT_ASSERT(!mbIsDeletionMark);
    AptRenderItem *pTmp = Clone(nCurrentUpdateTick, false);
    mpNextRevision = pTmp;
    APT_RI_INC(pTmp, this, "mpNextRevision");
    return pTmp;
}

/**
  \brief Creates the next revision of the item, for the simulation to write at a new tick.
  \param nCurrentUpdateTick  The tick being updated (not the item's own).
  \return                    The new revision.
*/
// 0x839EF488
AptRenderItem *AptRenderItem::Manager_CreateNewRevision(int nCurrentUpdateTick)
{
#line 1285 "AptRenderItem.cpp"
    APT_ASSERT(mnCreatedOnTick != nCurrentUpdateTick && "Apt Render Item Creating a revision that already exists!");
    AptRenderItem *pTmp = Clone(nCurrentUpdateTick, true);
    mpNextRevision = pTmp;
    APT_RI_INC(pTmp, this, "mpNextRevision");
    return pTmp;
}

/**
  \brief The newest revision of an item the render thread may draw at a tick.
  \param pItem               The oldest revision to consider (may be NULL).
  \param nCurrentRenderTick  The tick being rendered.
  \return                    The revision, or NULL for no item.
*/
// 0x839EF518
AptRenderItem *AptRenderItem::Manager_GetRenderRevision(AptRenderItem *pItem, int nCurrentRenderTick)
{
    if (pItem == NULL)
    {
        return pItem;
    }

    AptRenderItem *pCurrentRevision = pItem;
    AptRenderItem *pNextRevision = pItem->mpNextRevision;
    if (pNextRevision == NULL)
    {
#line 1335 "AptRenderItem.cpp"
        APT_ASSERT(pCurrentRevision->IsRenderableForThisTick(nCurrentRenderTick));
    }
    else
    {
        // Walk to the newest revision the render thread may see
        while (pNextRevision != NULL && pNextRevision->IsRenderableForThisTick(nCurrentRenderTick))
        {
            pCurrentRevision = pNextRevision;
            pNextRevision = pNextRevision->mpNextRevision;
        }
    }

#line 1345 "AptRenderItem.cpp"
    APT_ASSERT(pCurrentRevision->IsRenderableForThisTick(nCurrentRenderTick));
    return pCurrentRevision;
}

/**
  \brief Points this revision's next sibling at another item (none for a deleted one); used on
         revisions the render thread may be reading.
  \param pNew  The sibling.
*/
// 0x839EF638
void AptRenderItem::Manager_UpdateNextSibling(AptRenderItem *pNew) const
{
#line 1373 "AptRenderItem.cpp"
    APT_ASSERT(pNew != this);

    if (pNew != NULL && pNew->mbIsDeletionMark)
    {
        pNew = NULL;
    }

    if (pNew != mpNextSibling)
    {
        if (pNew != NULL)
        {
            APT_RI_INC(pNew, this, "mpNextSibling");
        }
        if (mpNextSibling != NULL)
        {
            APT_RI_DEC(mpNextSibling, this, "mpNextSibling");
        }
        mpNextSibling = pNew;
    }
}

/**
  \brief Replaces the character (on the item's creation tick only).
  \param pCharacter  The new character.
*/
// 0x839FABD8
void AptRenderItem::SetCharacter(AptCharacter *pCharacter)
{
#line 1419 "AptRenderItem.cpp"
    APT_ASSERT(gnCurrUpdateTick == mnCreatedOnTick);
    pCharacter->AddCharacterReference();
    mpCharacter->ReleaseCharacterReference();
    mpCharacter = pCharacter;
}

/**
  \brief Makes the item a mask (with its mask matrix) or not.
  \param bIsMask  True to make it a mask.
  \param pMatrix  The mask matrix.
*/
// 0x83A0EBC8
void AptRenderItem::SetIsMask(bool bIsMask, AptMatrix *pMatrix)
{
#line 1451 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));

    if (bIsMask == (mbIsMask ? true : false) && mpMaskPositionMatrix == pMatrix)
    {
        return;
    }

    if (bIsMask == false)
    {
        if (mpMaskPositionMatrix != NULL)
        {
            delete mpMaskPositionMatrix;
        }
        mpMaskPositionMatrix = NULL;
    }
    else
    {
        SetMaskMatrix(pMatrix);
    }

    mbIsMask = bIsMask ? 1 : 0;
}

/**
  \brief Links the next sibling (the newest revision of a live item); the sibling takes this
         item's tree visibility.
  \param pNew  The sibling, or NULL.
*/
// 0x839EF6F0
void AptRenderItem::Manager_SetNextSibling(const AptRenderItem *pNew)
{
#line 1501 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
    APT_ASSERT(pNew == NULL || !pNew->mbIsDeletionMark);
    APT_ASSERT(pNew == NULL || pNew->IsHighestRevisionItem());

    APT_ASSERT(pNew != this);

    if (pNew != NULL)
    {
        APT_RI_INC(pNew, this, "mpNextSibling");

        if (pNew->GetIsVisible() == false)
        {
            // An invisible sibling is the root of its own hidden branch, or hidden by our tree
            if (GetIsHiddenByTree() == false)
            {
                pNew->mbRootNonVisibleItem = 1;
                pNew->SetIsHiddenByTree(false);
            }
            else
            {
                pNew->mbRootNonVisibleItem = 0;
                pNew->SetIsHiddenByTree(true);
            }
        }
        else
        {
            pNew->mbRootNonVisibleItem = 0;
            if (GetIsHiddenByTree() == true)
            {
                if (pNew->GetIsHiddenByTree() == false)
                {
                    pNew->SetIsHiddenByTree(true);
                    pNew->PropagateTreeIsVisible(false);
                }
            }
            else
            {
                if (pNew->GetIsHiddenByTree() == true)
                {
                    pNew->SetIsHiddenByTree(false);
                    pNew->PropagateTreeIsVisible(true);
                }
            }
        }
    }

    if (mpNextSibling != NULL)
    {
        APT_RI_DEC(mpNextSibling, this, "mpNextSibling");
    }
    mpNextSibling = (AptRenderItem *)pNew;
}

/**
  \brief Links the first child; the child takes this item's visibility (hidden if this item is
         invisible or hidden).
  \param pNew  The child, or NULL.
*/
// 0x839EF910
void AptRenderItem::Manager_SetFirstChild(const AptRenderItem *pNew)
{
#line 1587 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
    APT_ASSERT(pNew != this);

    if (pNew != NULL)
    {
        APT_RI_INC(pNew, this, "mpFirstChild");

        if (pNew->GetIsVisible() == false)
        {
            // An invisible child is hidden by this item, or the root of its own hidden branch
            if (GetIsHiddenByTree() || mbRootNonVisibleItem)
            {
                pNew->mbRootNonVisibleItem = 0;
                pNew->SetIsHiddenByTree(true);
            }
            else
            {
                pNew->mbRootNonVisibleItem = 1;
                pNew->SetIsHiddenByTree(false);
            }
        }
        else
        {
            pNew->mbRootNonVisibleItem = 0;
            if (mbIsVisible == 0 || GetIsHiddenByTree() == true)
            {
                if (pNew->GetIsHiddenByTree() == false)
                {
                    pNew->SetIsHiddenByTree(true);
                    pNew->PropagateTreeIsVisible(false);
                }
            }
            else
            {
                if (pNew->GetIsHiddenByTree() == true)
                {
                    pNew->SetIsHiddenByTree(false);
                    pNew->PropagateTreeIsVisible(true);
                }
            }
        }
    }

    if (mpFirstChild != NULL)
    {
        APT_RI_DEC(mpFirstChild, this, "mpFirstChild");
    }
    mpFirstChild = (AptRenderItem *)pNew;
}

/**
  \brief Links the mask.
  \param pNew  The mask, or NULL.
*/
// 0x839EFAF8
void AptRenderItem::Manager_SetMask(const AptRenderItem *pNew)
{
#line 1670 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
    APT_ASSERT(pNew != this);

    if (pNew != mpMask)
    {
        if (pNew != NULL)
        {
            APT_RI_INC(pNew, this, "mpMask");
        }
        if (mpMask != NULL)
        {
            APT_RI_DEC(mpMask, this, "mpMask");
        }
        mpMask = (AptRenderItem *)pNew;
    }
}

/**
  \brief Marks the item deleted (or not); a deleted item drops all its links.
  \param bNewValue  True to mark it deleted.
*/
// 0x839EFBB0
void AptRenderItem::Manager_SetDeletionMark(bool bNewValue)
{
#line 1711 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));

    if (bNewValue)
    {
        APT_RI_DECSAFE(mpFirstChild, this, "mpFirstChild");
        APT_RI_DECSAFE(mpNextSibling, this, "mpNextSibling");
        APT_RI_DECSAFE(mpNextRevision, this, "mpNextRevision");
        APT_RI_DECSAFE(mpMask, this, "mpMask");
    }

    mbIsDeletionMark = bNewValue;
}

/**
  \brief Points this revision's mask at another item (none for a deleted one).
  \param pNew  The mask.
*/
// 0x839EFC78
void AptRenderItem::Manager_UpdateMask(AptRenderItem *pNew) const
{
#line 1761 "AptRenderItem.cpp"
    APT_ASSERT(pNew != this);

    if (pNew != NULL && pNew->mbIsDeletionMark)
    {
        pNew = NULL;
    }

    if (pNew != mpMask)
    {
        if (pNew != NULL)
        {
            APT_RI_INC(pNew, this, "mpMask");
        }
        if (mpMask != NULL)
        {
            APT_RI_DEC(mpMask, this, "mpMask");
        }
        mpMask = pNew;
#line 1781 "AptRenderItem.cpp"
        APT_ASSERT((mbHasMask == 0 || (mbHasMask == 1 && mpMask != NULL)) && "How can I say I have a mask, but not really have one?");
    }
}

/**
  \brief Points this revision's first child at another item (none for a deleted one).
  \param pNew  The child.
*/
// 0x839EFD50
void AptRenderItem::Manager_UpdateFirstChild(AptRenderItem *pNew) const
{
#line 1809 "AptRenderItem.cpp"
    APT_ASSERT(pNew != this);

    if (pNew != NULL && pNew->mbIsDeletionMark)
    {
        pNew = NULL;
    }

    if (pNew != mpFirstChild)
    {
        if (pNew != NULL)
        {
            APT_RI_INC(pNew, this, "mpFirstChild");
        }
        if (mpFirstChild != NULL)
        {
            APT_RI_DEC(mpFirstChild, this, "mpFirstChild");
        }
        mpFirstChild = pNew;
    }
}

/// Only items with children push render data: asserts.
// 0x839EFE08
void AptRenderItem::PushRenderData(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
#line 1858 "AptRenderItem.cpp"
    APT_ASSERT(false && "Attempting to render children of an object with none!");
}

/// Only items with children push render data: asserts.
// 0x839EFE30
void AptRenderItem::PushRenderDataAbsolute(AptRenderingContext *pRenderingContext) const
{
#line 1883 "AptRenderItem.cpp"
    APT_ASSERT(false && "Attempting to render children of an object with none!");
}

/// Only items with children pop render data: asserts.
// 0x839EFE58
void AptRenderItem::PopRenderData(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
#line 1910 "AptRenderItem.cpp"
    APT_ASSERT(false && "Attempting to render children of an object with none!");
}

/// Draws nothing.
// 0x839EFE80
void AptRenderItem::Render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
}

/**
  \brief Sets whether the item is masked, and by which item; the mask takes this item's
         visibility.
  \param newState  True if the item has a mask.
  \param pMask     The mask (NULL clears the flag).
*/
// 0x839EFE88
void AptRenderItem::SetHasMask(bool newState, AptRenderItem *pMask)
{
#line 1967 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));

    mbHasMask = newState ? 1 : 0;
    if (mpMask != pMask)
    {
        if (pMask != NULL)
        {
            APT_RI_INC(pMask, this, "mpMask");
            if (GetIsVisible() == false || GetIsHiddenByTree() == true)
            {
                pMask->mbRootNonVisibleItem = 0;        // the mask is not a root non-visible item
                pMask->SetIsHiddenByTree(true);         // it is hidden with the masked item
                pMask->PropagateTreeIsVisible(false);   // and so is its branch
            }
            else
            {
                pMask->mbRootNonVisibleItem = 0;
                pMask->SetIsHiddenByTree(false);
                pMask->PropagateTreeIsVisible(true);
            }
        }
        if (mpMask != NULL)
        {
            APT_RI_DEC(mpMask, this, "mpMask");
        }
        mpMask = pMask;
    }

    if (mpMask == NULL)
    {
        mbHasMask = 0;
    }

#line 2002 "AptRenderItem.cpp"
    APT_ASSERT((mbHasMask == 0 || (mbHasMask == 1 && mpMask != NULL)) && "How can I say I have a mask, but not really have one?");
}

/**
  \brief Sets (copies), replaces or removes the mask matrix.
  \param pMatrix  The matrix, or NULL to remove it.
*/
// 0x83A06F08
void AptRenderItem::SetMaskMatrix(AptMatrix *pMatrix)
{
    if (mpMaskPositionMatrix == NULL && pMatrix != NULL)
    {
        mpMaskPositionMatrix = new AptMatrix();
        mpMaskPositionMatrix->AptMatrixCopy(pMatrix);
    }
    else if (mpMaskPositionMatrix != NULL && pMatrix != NULL)
    {
        mpMaskPositionMatrix->AptMatrixCopy(pMatrix);
    }
    else if (mpMaskPositionMatrix != NULL && pMatrix == NULL)
    {
        delete mpMaskPositionMatrix;
        mpMaskPositionMatrix = NULL;
    }
}

/**
  \brief Copies the matrices, clip depth and visibility of another item.
  \param pModel  The item copied.
*/
// 0x83A07030
void AptRenderItem::CopyRenderDataFrom(const AptRenderItem *pModel)
{
    if (pModel->mpPositionMatrix != NULL)
    {
        if (mpPositionMatrix == NULL)
        {
            mpPositionMatrix = new AptMatrix();
        }
        mpPositionMatrix->AptMatrixCopy(pModel->mpPositionMatrix);
    }
    else
    {
        if (mpPositionMatrix != NULL)
        {
            mpPositionMatrix->AptMatrixCopy(&gIdentityMatrix);
        }
    }

    if (pModel->mpColorMatrix != NULL)
    {
        // An existing colour transform is kept as it is
        if (mpColorMatrix == NULL)
        {
            mpColorMatrix = new AptCXForm(pModel->mpColorMatrix);
        }
    }
    else
    {
        if (mpColorMatrix != NULL)
        {
            mpColorMatrix->AptCXFormCopy(&gIdentityCXForm);
        }
    }

    mnClipDepth = pModel->mnClipDepth;
    mbIsVisible = pModel->mbIsVisible;
}

// 0x83A0EC90
AptRenderItemLevel::AptRenderItemLevel(AptCharacter *pCharacter, int nCurrentUpdateTick)
    : AptRenderItem(pCharacter, nCurrentUpdateTick)
{
    SetCharacterType(AptCharacterType_Level);
}

// 0x83A0ED48
AptRenderItemLevel::AptRenderItemLevel(AptRenderItemLevel *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    : AptRenderItem(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj)
{
    SetCharacterType(AptCharacterType_Level);
}

// 0x83A0ED98
AptRenderItemSprite::AptRenderItemSprite(AptCharacter *pCharacter, int nCurrentUpdateTick)
    : AptRenderItem(pCharacter, nCurrentUpdateTick)
{
    SetCharacterType(AptCharacterType_Sprite);
}

/// Pushes the sprite's matrices for its children.
// 0x83A0EE50
void AptRenderItemSprite::PushRenderData(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
    PushMatrices(pRenderingContext, this);
}

/// Pushes the sprite's matrices as absolute ones (a mask).
// 0x83A0EE60
void AptRenderItemSprite::PushRenderDataAbsolute(AptRenderingContext *pRenderingContext) const
{
    PushMatricesAbsolute(pRenderingContext, this);
}

/// Pops the sprite's matrices.
// 0x83A071D0
void AptRenderItemSprite::PopRenderData(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
    PopMatrices(pRenderingContext, this);
}

// 0x83A0EE70
AptRenderItemSprite::AptRenderItemSprite(AptRenderItemSprite *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    : AptRenderItem(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj)
{
    SetCharacterType(AptCharacterType_Sprite);
}

// 0x83A14240
AptRenderItemAnimation::AptRenderItemAnimation(AptCharacter *pCharacter, int nCurrentUpdateTick)
    : AptRenderItemSprite(pCharacter, nCurrentUpdateTick)
{
    SetCharacterType(AptCharacterType_Animation);
}

// 0x83A14368
AptRenderItemAnimation::AptRenderItemAnimation(AptRenderItemAnimation *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    : AptRenderItemSprite(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj)
{
    SetCharacterType(AptCharacterType_Animation);
}

/// Makes the item of a custom control (its ZID is not set here).
// 0x83A143B8
AptRenderItemCustomControl::AptRenderItemCustomControl(AptCharacter *pCharacter, int nCurrentUpdateTick)
    : AptRenderItemSprite(pCharacter, nCurrentUpdateTick)
{
    SetCharacterType(AptCharacterType_CustomControl);
}

/// Copies a custom control item (its strings; no ZID).
// 0x83A14490
AptRenderItemCustomControl::AptRenderItemCustomControl(AptRenderItemCustomControl *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    : AptRenderItemSprite(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj),
      m_szType(pObj->m_szType),
      m_szTarget(pObj->m_szTarget),
      m_szProperties(pObj->m_szProperties),
      mZId(NULL)
{
    SetCharacterType(AptCharacterType_CustomControl);
}

/// Makes a custom control item from a sprite's (a sprite that turned out to be a custom control).
// 0x83A14530
AptRenderItemCustomControl::AptRenderItemCustomControl(AptRenderItemSprite *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    : AptRenderItemSprite(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj),
      mZId(NULL)
{
    SetCharacterType(AptCharacterType_CustomControl);
}

/// Nothing to push: custom controls draw themselves (Render).
// 0x839F0008
void AptRenderItemCustomControl::PushRenderData(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
}

/// Nothing to push: custom controls draw themselves (Render).
// 0x839F0010
void AptRenderItemCustomControl::PushRenderDataAbsolute(AptRenderingContext *pRenderingContext) const
{
}

/// Nothing to pop.
// 0x839F0018
void AptRenderItemCustomControl::PopRenderData(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
}

/// Destroys the game's custom control of a ZID-rendered control.
// 0x83A145A8
AptRenderItemCustomControl::~AptRenderItemCustomControl()
{
    if (gAptInitParms.bCustomControlUseZid)
    {
        if (gAptFuncs.pfnDestroyCustomControlZid != NULL && mZId != NULL)
        {
            gAptFuncs.pfnDestroyCustomControlZid(mZId);
            mZId = NULL;
        }
        mZId = NULL;
    }
}

// 0x83A14660
AptRenderItemButton::AptRenderItemButton(AptCharacter *pCharacter, int nCurrentUpdateTick)
    : AptRenderItemSprite(pCharacter, nCurrentUpdateTick)
{
    SetCharacterType(AptCharacterType_Button);
}

// 0x83A14798
AptRenderItemButton::AptRenderItemButton(AptRenderItemButton *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    : AptRenderItemSprite(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj)
{
    SetCharacterType(AptCharacterType_Button);
}

/**
  \brief Makes the item of a dynamic text field with its character's defaults (no string yet).
  \param pCharacter          The text character.
  \param nCurrentUpdateTick  The tick the item is created on.
*/
// 0x83A0EEC0
AptRenderItemDynamicText::AptRenderItemDynamicText(AptCharacter *pCharacter, int nCurrentUpdateTick)
    : AptRenderItem(pCharacter, nCurrentUpdateTick),
      mTextValue(),
      mVarValue(),
      mZID(0),
      mnColour(pCharacter->text.nColour),
      mnScroll(1),
      mnBackColor(0x00ffffff),
      mbBackground(0),
      meAlignment(pCharacter->text.eAlignment),
      mnBorderColor(0x00000000),
      mbBorder(0),
      mbMouseWheelEnabled(bDefaultMouseWheel),
      meBoxAlignment(AptStringAlignment_None),
      mbWordWrap(0),
      mbMultiline(0),
      mrBounds(),
      mfFontSize(pCharacter->text.fFontHeight),
      mnFontID(pCharacter->text.nFontID),
      mpMyTextFormat(NULL),
      meFlags(APT_TEXTFIELD_DIRTY)
{
    SetCharacterType(AptCharacterType_Text);

    mrBounds.fBottom = pCharacter->text.rBounds.fBottom;
    mrBounds.fLeft = pCharacter->text.rBounds.fLeft;
    mrBounds.fRight = pCharacter->text.rBounds.fRight;
    mrBounds.fTop = pCharacter->text.rBounds.fTop;
}

/**
  \brief Copies a dynamic text item (not its string, which the copy allocates again).
  \param pObj                       The item copied.
  \param nCurrentUpdateTick         The tick the copy is created on.
  \param bCreateAsNewRevisionOfObj  True for a new revision of \a pObj.
*/
// 0x83A147E8
AptRenderItemDynamicText::AptRenderItemDynamicText(AptRenderItemDynamicText *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    : AptRenderItem(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj),
      mTextValue(pObj->mTextValue),
      mVarValue(pObj->mVarValue),
      mZID(0),
      mnColour(pObj->mnColour),
      mnScroll(pObj->mnScroll),
      mnBackColor(pObj->mnBackColor),
      mbBackground(pObj->mbBackground),
      meAlignment(pObj->meAlignment),
      mnBorderColor(pObj->mnBorderColor),
      mbBorder(pObj->mbBorder),
      mbMouseWheelEnabled(pObj->mbMouseWheelEnabled),
      meBoxAlignment(pObj->meBoxAlignment),
      mbWordWrap(pObj->mbWordWrap),
      mbMultiline(pObj->mbMultiline),
      mrBounds(pObj->mrBounds),
      mfFontSize(pObj->mfFontSize),
      mnFontID(pObj->mnFontID),
      mpMyTextFormat(NULL),
      meFlags(APT_TEXTFIELD_DIRTY)
{
    SetCharacterType(AptCharacterType_Text);

    if (pObj->mpMyTextFormat != NULL)
    {
        mpMyTextFormat = new TextFormat(pObj->mpMyTextFormat);
    }
}

/// Frees the text format set by setTextFormat and the game's string.
// 0x83A14990
AptRenderItemDynamicText::~AptRenderItemDynamicText()
{
    if (mpMyTextFormat != NULL)
    {
        delete mpMyTextFormat;
        mpMyTextFormat = NULL;
    }

    if (mZID != NULL && mZID != &AptCIH::sEmptyAssetString)
    {
        gAptFuncs.pfnDeallocateString(mZID, APT_TEXTFIELD_FUPDATE);
        mZID = NULL;
    }
}

// 0x83A0F098
AptRenderItemStaticText::AptRenderItemStaticText(AptCharacter *pCharacter, int nCurrentUpdateTick)
    : AptRenderItem(pCharacter, nCurrentUpdateTick)
{
    SetCharacterType(AptCharacterType_StaticText);
}

// 0x83A0F150
AptRenderItemStaticText::AptRenderItemStaticText(AptRenderItemStaticText *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    : AptRenderItem(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj)
{
    SetCharacterType(AptCharacterType_StaticText);
}

/// Makes the item of a morph (the ratio is not initialized in this version).
// 0x83A0F1A0
AptRenderItemMorph::AptRenderItemMorph(AptCharacter *pCharacter, int nCurrentUpdateTick)
    : AptRenderItem(pCharacter, nCurrentUpdateTick)
{
    SetCharacterType(AptCharacterType_Morph);
}

/// Copies a morph item (the ratio is not copied in this version).
// 0x83A0F258
AptRenderItemMorph::AptRenderItemMorph(AptRenderItemMorph *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    : AptRenderItem(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj)
{
    SetCharacterType(AptCharacterType_Morph);
}

// 0x83A0F2A8
AptRenderItemShape::AptRenderItemShape(AptCharacter *pCharacter, int nCurrentUpdateTick)
    : AptRenderItem(pCharacter, nCurrentUpdateTick)
{
    SetCharacterType(AptCharacterType_Shape);
}

// 0x83A0F360
AptRenderItemShape::AptRenderItemShape(AptRenderItemShape *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    : AptRenderItem(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj)
{
    SetCharacterType(AptCharacterType_Shape);
}

/// A sprite draws nothing itself (its children are drawn by the tree traversal).
// 0x839F0020
void AptRenderItemSprite::Render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
}

/**
  \brief Draws a custom control through the game's callback, in the place of its shape (its
         first child), by its ZID or by its type, target and property strings.
  \param pRenderingContext  The rendering context.
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The mask depth.
*/
// 0x83A0F3B0
void AptRenderItemCustomControl::Render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
    const AptRenderItem *pChild = GetTargetRender()->GetRenderManager()->Render_GetChild(this, gnCurrRenderTick);
    const AptCharacter *pShape = pChild->GetCharacterConst();

    PushMatrices(pRenderingContext, this);
    PushMatrices(pRenderingContext, pChild);

    if (gAptInitParms.bCustomControlUseZid && m_szType.IsEmpty())
    {
        gAptFuncs.pfnCustomControlRenderWithZid(mZId, pShape->shape.zID, eMaskOperation, nMaskDepth);
    }
    else
    {
        gAptFuncs.pfnCustomControlRender((char *)m_szType.c_str(), (char *)m_szTarget.c_str(), pShape->shape.zID,
                                         m_szProperties.c_str(), eMaskOperation, nMaskDepth);
    }

    PopMatrices(pRenderingContext, pChild);
    PopMatrices(pRenderingContext, this);
}

/**
  \brief Creates a custom control item as the next revision of a sprite item.
  \param pObj                       The sprite item (without a newer revision).
  \param nCurrentUpdateTick         The tick of the new revision.
  \param bCreateAsNewRevisionOfObj  True to copy the sprite's whole state.
  \return                           The new item.
*/
// 0x83A14A30
AptRenderItemCustomControl *AptRenderItemCustomControl::CopyFromSprite(AptRenderItemSprite *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
{
    AptRenderItemCustomControl *pNextRevision = new AptRenderItemCustomControl(pObj, nCurrentUpdateTick, bCreateAsNewRevisionOfObj);
#line 2420 "AptRenderItem.cpp"
    APT_ASSERT((pObj->Manager_GetNextRevision() == NULL) && "Why would I create a new Revision if I already have one?");
    pObj->Manager_SetNextRevision(pNextRevision);
    APT_RI_INC(pNextRevision, pObj, "mpNextRevision");
    return pNextRevision;
}

/// An animation draws nothing itself (its children are drawn by the tree traversal).
// 0x839F0028
void AptRenderItemAnimation::Render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
}

/// A button draws nothing itself in this version.
// 0x839F0030
void AptRenderItemButton::Render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
}

/**
  \brief Draws the text field's string (the game's, allocated by the CIH) if it has one.
  \param pRenderingContext  The rendering context.
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The mask depth.
*/
// 0x83A0F4F0
void AptRenderItemDynamicText::Render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
    if (mZID != NULL && mZID != &AptCIH::sEmptyAssetString)
    {
        PushMatrices(pRenderingContext, this);
        gAptFuncs.pfnDrawString(mZID, eMaskOperation, nMaskDepth);
        PopMatrices(pRenderingContext, this);
    }
}

/**
  \brief Replaces the text format set by setTextFormat (the item owns it).
  \param pNewFormat  The new format.
*/
// 0x83A0F568
void AptRenderItemDynamicText::SetTextFormat(TextFormat *pNewFormat)
{
#line 2508 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
    delete mpMyTextFormat;
    mpMyTextFormat = pNewFormat;
}

/**
  \brief Replaces the game's string of the text field, freeing the old one.
  \param newValue  The new string.
*/
// 0x839F0038
void AptRenderItemDynamicText::SetZID(AptAssetString newValue)
{
#line 2516 "AptRenderItem.cpp"
    APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
    if (mZID != NULL && mZID != &AptCIH::sEmptyAssetString)
    {
        gAptFuncs.pfnDeallocateString(mZID, APT_TEXTFIELD_FUPDATE);
    }
    mZID = newValue;
}

/**
  \brief Draws a static text: each record in its font and colour, glyph by glyph (glyph
         advances are in twips, 1/20 pixel).
  \param pRenderingContext  The rendering context.
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The mask depth.
*/
// 0x83A29958
void AptRenderItemStaticText::Render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
    const AptCharacter *pCharacter = GetCharacterConst();
    AptMatrix translate = gIdentityMatrix;
    float fXOffset = -99999999.f, fYOffset = -99999999.f, fAdvance = 0.f, fScale = 1.f;

    PushMatrices(pRenderingContext, this);

    pRenderingContext->pushVertexMatrix();
    pRenderingContext->appendVertexMatrix(&pCharacter->statictext.matrix);

    for (int i = 0; i < pCharacter->statictext.nFontRecords; i++)
    {
        pRenderingContext->pushColourTransform();
        AptCXForm tmpCXForm;
        tmpCXForm.AptFloatArrayCXFormCopy(&(pCharacter->statictext.aRecords[i].cxform));
        pRenderingContext->appendColourTransform(&tmpCXForm);

        AptCharacter *pFont = pCharacter->pParentAnim->animation.apCharacters[pCharacter->statictext.aRecords[i].nFontID];
#line 2560 "AptRenderItem.cpp"
        APT_ASSERT(pFont->eType == AptCharacterType_Font);
        APT_ASSERT(pFont->font.apGlyphs);

        // A record that does not continue the previous line starts a new run
        if (fXOffset != pCharacter->statictext.aRecords[i].fXOffset || fYOffset != pCharacter->statictext.aRecords[i].fYOffset)
        {
            fAdvance = 0.f;
            fScale = 1.f;
        }
        fXOffset = pCharacter->statictext.aRecords[i].fXOffset;
        fYOffset = pCharacter->statictext.aRecords[i].fYOffset;
        fScale = pCharacter->statictext.aRecords[i].fScale;

        for (int j = 0; j < pCharacter->statictext.aRecords[i].nGlyphs; j++)
        {
            translate.tx = fXOffset + fAdvance;
            translate.ty = fYOffset;
            translate.a = fScale;
            translate.d = fScale;

            AptCharacterGlyphEntry *pGlyphEntry = &pCharacter->statictext.aRecords[i].aGlyphs[j];
#line 2582 "AptRenderItem.cpp"
            APT_ASSERT(pGlyphEntry->nIndex < pFont->font.nGlyphs);
            if (AptOptIsEnabled(APT_OPT_SPRTREE))
            {
                _drawCharacterInstOpti(&translate, &tmpCXForm);
            }
            pRenderingContext->pushVertexMatrix();
            pRenderingContext->appendVertexMatrix(&translate);
            pFont->font.apGlyphs[pGlyphEntry->nIndex]->render(pRenderingContext, eMaskOperation, nMaskDepth);
            pRenderingContext->popVertexMatrix();
            if (AptOptIsEnabled(APT_OPT_SPRTREE))
            {
                AptMath::ClipStackPop();
            }
            fAdvance += pGlyphEntry->nAdvance * 0.05f; // twips to pixels
        }

        pRenderingContext->popColourTransform();
    }

    pRenderingContext->popVertexMatrix();
    PopMatrices(pRenderingContext, this);
}

/**
  \brief Draws a morph: the start shape with alpha (1 - ratio), then the end shape with alpha
         ratio.
  \param pRenderingContext  The rendering context.
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The mask depth.
*/
// 0x83A29DD0
void AptRenderItemMorph::Render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
    const AptCharacter *pCharacter = this->GetCharacterConst();

    pRenderingContext->pushColourTransform();

    pRenderingContext->curCXForm.scale.SetValuef(AptColorHelper::Alpha, AptColorHelperScale::SCALE_FACTOR - (this->GetRatio() * AptColorHelperScale::SCALE_FACTOR));
    gAptFuncs.pfnSetColourTransform(&pRenderingContext->curCXForm);
    pCharacter->morph.pStartCharacter->render(pRenderingContext, eMaskOperation, nMaskDepth);

    pRenderingContext->curCXForm.scale.SetValuef(AptColorHelper::Alpha, this->GetRatio() * AptColorHelperScale::SCALE_FACTOR);
    gAptFuncs.pfnSetColourTransform(&pRenderingContext->curCXForm);
    pCharacter->morph.pEndCharacter->render(pRenderingContext, eMaskOperation, nMaskDepth);

    pRenderingContext->popColourTransform();
}

/**
  \brief Draws a shape.
  \param pRenderingContext  The rendering context.
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The mask depth.
*/
// 0x83A29EF0
void AptRenderItemShape::Render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth) const
{
    // render() is not const (it loads the shape on first use)
    AptCharacter *pCharacter = (AptCharacter *)this->GetCharacterConst();

    PushMatrices(pRenderingContext, this);
    pCharacter->render(pRenderingContext, eMaskOperation, nMaskDepth);
    PopMatrices(pRenderingContext, this);
}
