// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptRenderItem: the render thread's copy of a character instance's render state (matrix, color
/// transform, depth, mask, visibility), kept as a tree of reference counted revisions so the
/// simulation can write tick N+1 while the render thread draws tick N.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (its asserts name
/// source/apt/AptRenderItem.h), the Skate 2 PDB (Apt 2.07.01) and the Apt 3.02.02 AptRenderItem.h.
/// This version differs from both: each item also links its CIH, its next revision, its next
/// sibling and its first child (the tree lives in the items), and has an IsRasterized bit.
/// The asserts sit on the binary's lines (#line). Subclass layouts and character types come from
/// the inlined constructors in their Clone functions and the accessors (no subclass has a blend mode
/// here; the text field and custom control hold a plain ZID pointer).

#ifndef APT_APTRENDERITEM_H
#define APT_APTRENDERITEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "_Apt.h"
#include "AptStd/aptmatrix.h"
#include "AptStd/aptcxform.h"
#include "AptStd/aptrect.h"
#include "AptCharacter/AptCharacter.h"

class AptCIH;
struct AptCharacter;
struct AptRenderingContext;

/// The tick the simulation is updating (Apt.cpp).
extern int gnCurrUpdateTick;

// Reference counting of render items (Apt 3.02.02 forms without APT_RI_REFCOUNT_DEBUG; the owner
// and kind arguments only served the debug build). DEC clears the pointer before releasing.
#define APT_RI_DEC(_, refFrom, RefType)      { const AptRenderItem *pTTTemp = _; _ = NULL; AptRenderItem::ReleaseReference(pTTTemp); }
#define APT_RI_DECSAFE(_, refFrom, RefType)  if (_) { const AptRenderItem *pTTTemp = _; _ = NULL; AptRenderItem::ReleaseReference(pTTTemp); }
#define APT_RI_INC(_, refFrom, RefType)      AptRenderItem::AddReference(_);
#define APT_RI_INCSAFE(_, refFrom, RefType)  if (_) { AptRenderItem::AddReference(_); }

/// The render state of one character instance at one tick (56 bytes): the render thread reads
/// the revision valid for its tick, the simulation writes only a revision created on its own
/// tick (or one hidden by the tree). Items are reference counted (AddReference/ReleaseReference,
/// interlocked); the manager links revisions (mpNextRevision), siblings and first children.
class AptRenderItem
{
public:
    // 0x839E30F0
    AptCharacterType GetCharacterType() const
    {
        return (AptCharacterType)meCharacterType;
    }

    virtual AptRenderItem *Clone(int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj) = 0;

    // 0x839E3100
    int GetClipDepth() const
    {
        return mnClipDepth;
    }

    // 0x839E3110
    const AptCharacter *GetCharacterConst() const
    {
        return mpCharacter;
    }

    // 0x839E3118
    AptCIH *GetCIH() const
    {
        return mpCIH;
    }

    const AptMatrix *GetPositionMatrixConst() const;

    // 0x839E3120
    const AptMatrix *GetMaskPositionMatrixConst() const
    {
        return mpMaskPositionMatrix;
    }

    const AptCXForm *GetColorMatrixConst() const;

    // 0x839E3128
    int GetDepth() const
    {
        return mnDepth;
    }

    // 0x839E3138
    bool IsRasterized() const
    {
        return mbIsRasterized;
    }

    // 0x839E3148
    bool GetIsMask() const
    {
        return mbIsMask;
    }

    // 0x839E3158
    const AptRenderItem *GetMask() const
    {
        return mpMask;
    }

    /**
      \brief True when the item has a mask applied: the flag and the mask pointer must agree.
    */
    // 0x839E3160
    bool GetHasMask() const
    {
        return ((bool)mbHasMask) && (mpMask != NULL);
    }

    // 0x839E3190
    bool GetIsVisible() const
    {
        return mbIsVisible;
    }

    // Setters: only for the simulation, on a writable item (see IsWritableForThisTick).

    /**
      \brief The character, for writing.
      \return The character of the item.
    */
    // 0x839F2C60
    AptCharacter *GetCharacterWritable()
    {
#line 208
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        return mpCharacter;
    }

    AptMatrix *GetPositionMatrixWritable();

    AptCXForm *GetColorMatrixWritable();

    /**
      \brief Sets the depth of the item.
      \param newDepth  The new depth.
    */
    // 0x839F2CD0
    void SetDepth(int newDepth)
    {
#line 228
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mnDepth = (short)newDepth;
    }

    void SetCharacter(AptCharacter *pCharacter);

    void SetIsMask(bool bIsMask, AptMatrix *pMatrix);

    void SetHasMask(bool newState, AptRenderItem *pMask);

    void SetMaskMatrix(AptMatrix *pMatrix);

    void SetIsVisible(bool newState);

    // 0x839E31A0: true if the character was allocated dynamically.
    bool GetCreatedDynamic() const
    {
        return mbCreatedDynamic;
    }

    /**
      \brief Records whether the character was allocated dynamically.
      \param newValue  True for a dynamically created character.
    */
    // 0x839F2D48
    void SetCreatedDynamic(bool newValue)
    {
#line 264
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mbCreatedDynamic = newValue ? 1 : 0;
    }

    /**
      \brief Sets the clip depth of the item (the depth up to which it masks, for a mask).
      \param newClipDepth  The new clip depth.
    */
    // 0x839F2DD8
    void SetClipDepth(int newClipDepth)
    {
#line 270
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mnClipDepth = (short)newClipDepth;
    }

    // Manager functions: only the render tree manager uses these.

    // 0x839E31B0: whether the item is marked as deleted on its creation tick.
    bool Manager_IsDeletionMark() const
    {
        return mbIsDeletionMark;
    }

    // 0x839E31C0
    const AptRenderItem *Manager_GetNextSibling() const
    {
        return mpNextSibling;
    }

    // 0x839E31C8
    const AptRenderItem *Manager_GetFirstChild() const
    {
        return mpFirstChild;
    }

    // 0x839E31D0
    AptRenderItem *Manager_GetNextSibling()
    {
        return mpNextSibling;
    }

    // 0x839E31D8
    AptRenderItem *Manager_GetFirstChild()
    {
        return mpFirstChild;
    }

    // 0x839E31E0
    AptRenderItem *Manager_GetNextRevision()
    {
        return mpNextRevision;
    }

    // 0x839E31E8
    AptRenderItem *Manager_GetMask()
    {
        return mpMask;
    }

    /**
      \brief Links the revision that follows this one.
      \param pNextRevision  The newer revision (never NULL).
    */
    // 0x839E31F0
    void Manager_SetNextRevision(AptRenderItem *pNextRevision)
    {
#line 350
        APT_ASSERT(pNextRevision != NULL);
        mpNextRevision = pNextRevision;
    }

    static bool CleanUp();

    void Manager_UpdateNextSibling(AptRenderItem *pNew) const;
    void Manager_UpdateFirstChild(AptRenderItem *pNew) const;
    void Manager_UpdateMask(AptRenderItem *pNew) const;

    void Manager_SetNextSibling(const AptRenderItem *pNew);
    void Manager_SetFirstChild(const AptRenderItem *pNew);
    void Manager_SetMask(const AptRenderItem *pNew);
    void Manager_SetDeletionMark(bool bNewValue);

    static AptRenderItem *Manager_CreateItem(AptCIH *pCIH, AptCharacter *pCharacter, int nCurrentUpdateTick);
    AptRenderItem *Manager_CloneNewItem(int nCurrentUpdateTick);
    AptRenderItem *Manager_CreateNewRevision(int nCurrentUpdateTick);
    static AptRenderItem *Manager_GetRenderRevision(AptRenderItem *pItem, int nCurrentRenderTick);

    /**
      \brief True when the render thread may draw this revision at \a nCurrentRenderTick: it was
      created on or before that tick (compared as a difference, safe across wrap-around) and is
      not hidden by the tree.
      \param nCurrentRenderTick  The tick being rendered.
    */
    // 0x839E3258
    bool IsRenderableForThisTick(int nCurrentRenderTick)
    {
#line 373
        APT_ASSERT(this != NULL);
        if ((nCurrentRenderTick - mnCreatedOnTick) >= 0 && mbIsHiddenByTree == 0)
        {
            return true;
        }
        return false;
    }

    // 0x839E32E0: true when no newer revision of the item exists.
    bool IsHighestRevisionItem() const
    {
#line 392
        APT_ASSERT(this != NULL);
        return mpNextRevision == NULL;
    }

    /**
      \brief True when the simulation may write this revision at \a nCurrentUpdateTick: it was
      created on that tick, or the tree hides it (then no render thread reads it).
      \param nCurrentUpdateTick  The tick being updated.
    */
    // 0x839E3348
    bool IsWritableForThisTick(int nCurrentUpdateTick) const
    {
#line 403
        APT_ASSERT(this != NULL);
        return nCurrentUpdateTick == mnCreatedOnTick || mbIsHiddenByTree == 1;
    }

    static void AddReference(const AptRenderItem *pObj);
    static void ReleaseReference(const AptRenderItem *pObj);

    virtual void PushRenderData(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;
    virtual void PushRenderDataAbsolute(AptRenderingContext *pContext) const;
    virtual void PopRenderData(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;
    virtual void Render(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;
    virtual void CopyRenderDataFrom(const AptRenderItem *pSource);

    // 0x839E33D8: true if the item is hidden by the tree or about to be.
    bool GetIsHiddenByTree() const
    {
        return mbPendingHiddenByTree == 1 || mbIsHiddenByTree == 1;
    }

    // 0x839E3410
    bool GetIsPendingHiddenByTree() const
    {
        return mbPendingHiddenByTree == 1;
    }

    static unsigned int sItemsAllocated;

protected:
    /**
      \brief Marks the item hidden by a parent that is not visible. Clearing takes effect at once;
      setting only marks it pending (it takes effect with the next revision, for thread safety).
      \param newValue  True to hide the item.
    */
    // 0x839E3420
    void SetIsHiddenByTree(bool newValue) const
    {
        mbPendingHiddenByTree = newValue ? 1 : 0;
        if (newValue == false)
        {
            mbIsHiddenByTree = 0;
        }
    }

    // 0x839E3450
    void SetCharacterType(AptCharacterType type)
    {
        meCharacterType = type;
    }

    void PropagateTreeIsVisible(bool bNewState) const;

    AptRenderItem(AptCharacter *pCharacter, int nCurrentTick);
    AptRenderItem(AptRenderItem *pObj, int nCurrentTick, bool bCreateAsNewRevisionOfObj);

    virtual ~AptRenderItem();

    AptCharacter *mpCharacter;

private:
    AptCIH *mpCIH;
    AptMatrix *mpPositionMatrix;
    AptCXForm *mpColorMatrix;
    AptMatrix *mpMaskPositionMatrix;
    short mnDepth;
    short mnClipDepth;
    unsigned int mbIsVisible : 1;
    unsigned int mbIsMask : 1;
    unsigned int mbHasMask : 1;
    unsigned int mbIsDeletionMark : 1;
    unsigned int mbCreatedDynamic : 1;
    mutable unsigned int mbPendingHiddenByTree : 1;
    mutable unsigned int mbIsHiddenByTree : 1;
    unsigned int mbIsRasterized : 1;
    mutable unsigned int mbRootNonVisibleItem : 1;  // name from Skate 2 (UNPROVEN: no accessor here)
    unsigned int meCharacterType : 6;
    mutable AptRenderItem *mpMask;
    const int mnCreatedOnTick;
    mutable volatile int mnReferenceCount;
    AptRenderItem *mpNextRevision;
    mutable AptRenderItem *mpNextSibling;
    mutable AptRenderItem *mpFirstChild;

    // Not implemented: items are never copied or dereferenced.
    AptRenderItem &operator=(const AptRenderItem &);
    AptRenderItem &operator*() const;
};

/// The operator new/delete pair of the render item classes: non-GC pool blocks that keep their size
/// in front (each subclass defines its own).
#define APT_RI_NEW_DELETE_OPERATORS                                     \
    static void *operator new(unsigned int size)                        \
    {                                                                   \
        return gpNonGCPoolManager->SizeVerifyAllocate(size);            \
    }                                                                   \
    static void operator delete(void *p, unsigned int size)             \
    {                                                                   \
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);              \
    }                                                                   \
    static void *operator new[](unsigned int);                          \
    static void operator delete[](void *);

/// The render item of a level (a loaded movie's root): no state beyond the base (56 bytes).
class AptRenderItemLevel : public AptRenderItem
{
public:
    // 0x83A01580: operator new
    // 0x83A0ECE0: operator delete
    APT_RI_NEW_DELETE_OPERATORS

    AptRenderItemLevel(AptCharacter *pCharacter, int nCurrentUpdateTick);
    AptRenderItemLevel(AptRenderItemLevel *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);

    // 0x83A10640
    virtual ~AptRenderItemLevel()
    {
    }

    // 0x83A10650
    virtual AptRenderItem *Clone(int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    {
        return new AptRenderItemLevel(this, nCurrentUpdateTick, bCreateAsNewRevisionOfObj);
    }
};

/// The render item of a sprite (movie clip): pushes its matrix and color transform for its
/// children (56 bytes; this version has no blend mode).
class AptRenderItemSprite : public AptRenderItem
{
public:
    // 0x83A01590: operator new
    // 0x83A0EDE8: operator delete
    APT_RI_NEW_DELETE_OPERATORS

    AptRenderItemSprite(AptCharacter *pCharacter, int nCurrentUpdateTick);
    AptRenderItemSprite(AptRenderItemSprite *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);

    // 0x83A10738
    virtual ~AptRenderItemSprite()
    {
    }

    virtual void PushRenderData(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;
    virtual void PushRenderDataAbsolute(AptRenderingContext *pContext) const;
    virtual void PopRenderData(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;

    // 0x83A10748
    virtual AptRenderItem *Clone(int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    {
        return new AptRenderItemSprite(this, nCurrentUpdateTick, bCreateAsNewRevisionOfObj);
    }

    virtual void Render(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;
};

/// The render item of an animation (a sprite drawn as an animation character; 56 bytes).
class AptRenderItemAnimation : public AptRenderItemSprite
{
public:
    // 0x83A015A0: operator new
    // 0x83A14290: operator delete
    APT_RI_NEW_DELETE_OPERATORS

    AptRenderItemAnimation(AptCharacter *pCharacter, int nCurrentUpdateTick);
    AptRenderItemAnimation(AptRenderItemAnimation *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);

    // 0x83A142F8
    virtual ~AptRenderItemAnimation()
    {
    }

    // 0x83A15018
    virtual AptRenderItem *Clone(int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    {
        return new AptRenderItemAnimation(this, nCurrentUpdateTick, bCreateAsNewRevisionOfObj);
    }

    virtual void Render(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;
};

/// The render item of a custom control: a sprite the game draws itself, described by type,
/// target and property strings, with the game's ZID handle (72 bytes).
class AptRenderItemCustomControl : public AptRenderItemSprite
{
public:
    // 0x83A015B0: operator new
    // 0x83A14428: operator delete
    APT_RI_NEW_DELETE_OPERATORS

    AptRenderItemCustomControl(AptCharacter *pCharacter, int nCurrentUpdateTick);
    AptRenderItemCustomControl(AptRenderItemCustomControl *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);
    AptRenderItemCustomControl(AptRenderItemSprite *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);
    virtual ~AptRenderItemCustomControl();

    virtual void PushRenderData(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;
    virtual void PushRenderDataAbsolute(AptRenderingContext *pContext) const;
    virtual void PopRenderData(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;

    // 0x83A150A0
    virtual AptRenderItem *Clone(int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    {
        return new AptRenderItemCustomControl(this, nCurrentUpdateTick, bCreateAsNewRevisionOfObj);
    }

    static AptRenderItemCustomControl *CopyFromSprite(AptRenderItemSprite *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);

    virtual void Render(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;

    // 0x83A080E8
    void SetCustomPropertiesStr(const EAStringC &szProperties)
    {
        m_szProperties = szProperties;
    }

    // 0x83A08138
    void SetTypeStr(const EAStringC &szType)
    {
        m_szType = szType;
    }

    // 0x83A08188
    void SetTargetStr(const EAStringC &szTarget)
    {
        m_szTarget = szTarget;
    }

    // 0x839E3460
    const AptAssetCustomControlZId GetZId() const
    {
        return mZId;
    }

    // 0x839E3468
    void SetZId(AptAssetCustomControlZId zid)
    {
        mZId = zid;
    }

protected:
    EAStringC m_szType;
    EAStringC m_szTarget;
    EAStringC m_szProperties;
    AptAssetCustomControlZId mZId;  // name UNPROVEN
};

/// The render item of a button (56 bytes).
class AptRenderItemButton : public AptRenderItemSprite
{
public:
    // 0x83A146B0: operator new
    // 0x83A146C0: operator delete
    APT_RI_NEW_DELETE_OPERATORS

    AptRenderItemButton(AptCharacter *pCharacter, int nCurrentUpdateTick);
    AptRenderItemButton(AptRenderItemButton *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);

    // 0x83A14728
    virtual ~AptRenderItemButton()
    {
    }

    // 0x83A15108
    virtual AptRenderItem *Clone(int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    {
        return new AptRenderItemButton(this, nCurrentUpdateTick, bCreateAsNewRevisionOfObj);
    }

    virtual void Render(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;
};

struct TextFormat;

/// The render item of a dynamic (edit) text field: its text and variable strings, colors,
/// alignment, bounds, font and state flags (116 bytes). Setters assert the item is writable on the
/// simulation's tick, except SetWordWrap and SetMultiline.
class AptRenderItemDynamicText : public AptRenderItem
{
public:
    // 0x83A015C0: operator new
    // 0x83A0EFD8: operator delete
    APT_RI_NEW_DELETE_OPERATORS

    AptRenderItemDynamicText(AptCharacter *pCharacter, int nCurrentUpdateTick);
    AptRenderItemDynamicText(AptRenderItemDynamicText *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);
    virtual ~AptRenderItemDynamicText();

    virtual void Render(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;

    // 0x83A15190
    virtual AptRenderItem *Clone(int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    {
        return new AptRenderItemDynamicText(this, nCurrentUpdateTick, bCreateAsNewRevisionOfObj);
    }

    // 0x839E3470
    const EAStringC &GetTextValueConst() const
    {
        return mTextValue;
    }

    // 0x839E3478
    EAStringC &GetTextValueWritable()
    {
#line 771
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        return mTextValue;
    }

    // 0x83A081D8
    void SetTextValue(const EAStringC &newValue)
    {
#line 777
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mTextValue = newValue;
    }

    // 0x839E34E8
    const EAStringC &GetVarValueConst() const
    {
        return mVarValue;
    }

    // 0x839E34F0
    EAStringC &GetVarValueWritable()
    {
#line 788
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        return mVarValue;
    }

    // 0x83A08268
    void SetVarValue(const EAStringC &newValue)
    {
#line 793
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mVarValue = newValue;
    }

    // 0x839E3560
    const AptAssetString GetZID() const
    {
        return mZID;
    }

    void SetZID(AptAssetString newValue);

    // 0x839E3568
    unsigned int GetTextColor() const
    {
        return mnColour;
    }

    // 0x839E3570
    void SetTextColor(unsigned int newTextColor)
    {
#line 811
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mnColour = newTextColor;
    }

    // 0x839E35E8
    unsigned int GetScroll() const
    {
        return mnScroll;
    }

    // 0x839E35F0
    void SetScroll(unsigned int newScroll)
    {
#line 822
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mnScroll = newScroll;
    }

    // 0x839E3668: the stored color has no alpha; it reads back opaque.
    unsigned int GetBackgroundColor() const
    {
        return mnBackColor | 0xFF000000;
    }

    // 0x839E3678
    void SetBackgroundColor(unsigned int newBackgroundColor)
    {
#line 834
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mnBackColor = newBackgroundColor;
    }

    // 0x839E3700: the stored color has no alpha; it reads back opaque.
    unsigned int GetBorderColor() const
    {
        return mnBorderColor | 0xFF000000;
    }

    // 0x839E3710
    void SetBorderColor(unsigned int newBorderColor)
    {
#line 846
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mnBorderColor = newBorderColor;
    }

    // 0x839E3798
    AptStringAlignment GetBoxAlignment() const
    {
        return meBoxAlignment;
    }

    // 0x839E37A8
    void SetBoxAlignment(AptStringAlignment newBoxAlignment)
    {
#line 858
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        meBoxAlignment = newBoxAlignment;
    }

    // 0x839E3828
    AptStringAlignment GetAlignment() const
    {
        return meAlignment;
    }

    // 0x839E3838
    void SetAlignment(AptStringAlignment newAlignment)
    {
#line 870
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        meAlignment = newAlignment;
    }

    // 0x839E38B8
    const AptRect &GetBoundsConst() const
    {
        return mrBounds;
    }

    // 0x839E38C0
    AptRect &GetBoundsWritable()
    {
#line 881
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        return mrBounds;
    }

    // 0x839E3930
    void SetBounds(const AptRect &newBounds)
    {
#line 887
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mrBounds = newBounds;
    }

    // 0x839E39C8
    float GetFontSize() const
    {
        return mfFontSize;
    }

    // 0x839E39D0
    void SetFontSize(float newFontSize)
    {
#line 899
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mfFontSize = newFontSize;
    }

    // 0x839E3A48
    int GetFontID() const
    {
        return mnFontID;
    }

    // 0x839E3A50
    const TextFormat *GetTextFormatConst() const
    {
        return mpMyTextFormat;
    }

    // 0x839E3A58
    TextFormat *GetTextFormatWritable()
    {
#line 917
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        return mpMyTextFormat;
    }

    void SetTextFormat(TextFormat *pNewFormat);

    // 0x839E3AC8
    void ClearStateFlags(unsigned int uFlags)
    {
#line 925
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        meFlags &= ~uFlags;
    }

    // 0x839E3B48
    void SetStateFlags(unsigned int uFlags)
    {
#line 931
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        meFlags |= uFlags;
    }

    // 0x839E3BC8
    unsigned int GetStateFlags() const
    {
        return meFlags;
    }

    // 0x839E3BD0
    bool GetDrawsBorder() const
    {
        return mbBorder;
    }

    // 0x839E3BE0
    void SetDrawsBorder(bool bDrawsBorder)
    {
#line 948
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mbBorder = bDrawsBorder;
    }

    // 0x839E3C68
    bool GetDrawsBackground() const
    {
        return mbBackground;
    }

    // 0x839E3C78
    void SetDrawsBackground(bool bDrawsBackground)
    {
#line 960
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mbBackground = bDrawsBackground;
    }

    // 0x839E3D00
    bool GetMouseWheelEnabled() const
    {
        return mbMouseWheelEnabled;
    }

    // 0x839E3D10
    void SetMouseWheelEnabled(bool newValue)
    {
#line 972
        APT_ASSERT(IsWritableForThisTick(gnCurrUpdateTick));
        mbMouseWheelEnabled = newValue;
    }

    // 0x839E3D98
    bool GetWordWrap() const
    {
        return mbWordWrap;
    }

    // 0x839E3DA8
    void SetWordWrap(bool bEnable)
    {
        mbWordWrap = bEnable;
    }

    // 0x839E3DC0
    bool GetMultiline() const
    {
        return mbMultiline;
    }

    // 0x839E3DD0
    void SetMultiline(bool bEnable)
    {
        mbMultiline = bEnable;
    }

protected:
    EAStringC mTextValue;
    EAStringC mVarValue;
    AptAssetString mZID;  // name UNPROVEN
    unsigned int mnColour;
    int mnScroll;

    unsigned int mnBackColor : 24;
    unsigned int mbBackground : 1;
    AptStringAlignment meAlignment : 4;

    unsigned int mnBorderColor : 24;
    unsigned int mbBorder : 1;
    unsigned int mbMouseWheelEnabled : 1;
    AptStringAlignment meBoxAlignment : 4;
    unsigned int mbWordWrap : 1;
    unsigned int mbMultiline : 1;

    AptRect mrBounds;
    float mfFontSize;
    int mnFontID;
    TextFormat *mpMyTextFormat;
    unsigned int meFlags;
};

/// The render item of a static text (56 bytes).
class AptRenderItemStaticText : public AptRenderItem
{
public:
    // 0x83A015D0: operator new
    // 0x83A0F0E8: operator delete
    APT_RI_NEW_DELETE_OPERATORS

    AptRenderItemStaticText(AptCharacter *pCharacter, int nCurrentUpdateTick);
    AptRenderItemStaticText(AptRenderItemStaticText *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);

    // 0x83A10830
    virtual ~AptRenderItemStaticText()
    {
    }

    // 0x83A10840
    virtual AptRenderItem *Clone(int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    {
        return new AptRenderItemStaticText(this, nCurrentUpdateTick, bCreateAsNewRevisionOfObj);
    }

    virtual void Render(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;
};

/// The render item of a morph shape: the blend ratio between its start and end shapes (60 bytes).
class AptRenderItemMorph : public AptRenderItem
{
public:
    // 0x83A015E0: operator new
    // 0x83A0F1F0: operator delete
    APT_RI_NEW_DELETE_OPERATORS

    AptRenderItemMorph(AptCharacter *pCharacter, int nCurrentUpdateTick);
    AptRenderItemMorph(AptRenderItemMorph *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);

    // 0x83A10928
    virtual ~AptRenderItemMorph()
    {
    }

    // 0x83A10938
    virtual AptRenderItem *Clone(int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    {
        return new AptRenderItemMorph(this, nCurrentUpdateTick, bCreateAsNewRevisionOfObj);
    }

    virtual void Render(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;

    // 0x839E3DE0
    float GetRatio() const
    {
        return fRatio;
    }

private:
    float fRatio;
};

/// The render item of a shape (56 bytes).
class AptRenderItemShape : public AptRenderItem
{
public:
    // 0x83A015F0: operator new
    // 0x83A0F2F8: operator delete
    APT_RI_NEW_DELETE_OPERATORS

    AptRenderItemShape(AptCharacter *pCharacter, int nCurrentUpdateTick);
    AptRenderItemShape(AptRenderItemShape *pObj, int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj);

    // 0x83A10A20
    virtual ~AptRenderItemShape()
    {
    }

    // 0x83A10A30
    virtual AptRenderItem *Clone(int nCurrentUpdateTick, bool bCreateAsNewRevisionOfObj)
    {
        return new AptRenderItemShape(this, nCurrentUpdateTick, bCreateAsNewRevisionOfObj);
    }

    virtual void Render(AptRenderingContext *pContext, AptMaskRenderOperation eMaskOp, int nMaskDepth) const;
};

#endif // APT_APTRENDERITEM_H
