// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptCharacterInst accessors: the instance's render item cast to its kind (const, or this update
/// tick's writable copy), and the render state (matrices, depth, mask, visibility, text field
/// properties) read from and written to it. APT_INLINE is empty in the library build, so these
/// are ordinary functions; AptCharacterInst.cpp includes this file.
/// Apt.lib shipped without debug info: rebuilt from the binary and the Apt 3.02.02
/// AptCharacterInst.inl, which gives the definition order. Asserts sit on the binary's lines
/// (#line). Version 2.03 differences from 3.02.02: no 3D or blend mode members, the text field
/// has a zID instead of a renderable string, and ItemNextSiblingChanged, ItemFirstChildChanged and
/// SetMaskedItem forward the display list changes to the render tree manager.

#ifndef APT_APTCHARACTERINST_INL
#define APT_APTCHARACTERINST_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "AptRenderItem.h"
#include "AptRenderTree.h"
#include "AptTarget.h"

//----------------------------------------------------------------------------------------------
// GetRenderItem const and writable come first because the others call them and expect them to
// be inlined.

/**
  \brief The instance's render item (read only).
  \return  The item.
*/
// 0x839ECB50
const AptRenderItem *AptCharacterInst::GetRenderItem() const
{
#line 50
    APT_ASSERT(mpRenderItem);
    return mpRenderItem;
}

//----------------------------------------------------------------------------------------------
// The render item cast to the instance's kind.

/**
  \brief The render item of a sprite or animation instance.
  \return  The item.
*/
// 0x839ECBB0
const AptRenderItemSprite *AptCharacterInst::GetRenderItemSprite() const
{
#line 58
    APT_ASSERT(IsSpriteInst() || IsAnimationInst());
    return (const AptRenderItemSprite *)GetRenderItem();
}

/**
  \brief The render item of a dynamic text instance.
  \return  The item.
*/
// 0x839ECC50
const AptRenderItemDynamicText *AptCharacterInst::GetRenderItemDynamicText() const
{
#line 64
    APT_ASSERT(IsDynamicTextInst());
    return (const AptRenderItemDynamicText *)GetRenderItem();
}

/**
  \brief The render item of a static text instance.
  \return  The instance itself, not its render item: binary bug (also in Apt 3.02.02), kept.
*/
// 0x839ECCD0
const AptRenderItemStaticText *AptCharacterInst::GetRenderItemStaticText() const
{
#line 70
    APT_ASSERT(IsStaticTextInst());
    return (const AptRenderItemStaticText *)this;
}

/**
  \brief The render item of a morph instance.
  \return  The item.
*/
// 0x839ECD38
const AptRenderItemMorph *AptCharacterInst::GetRenderItemMorph() const
{
#line 76
    APT_ASSERT(IsMorphInst());
    return (const AptRenderItemMorph *)GetRenderItem();
}

/**
  \brief The render item of a button instance.
  \return  The item.
*/
// 0x839ECDB8
const AptRenderItemButton *AptCharacterInst::GetRenderItemButton() const
{
#line 82
    APT_ASSERT(IsButtonInst());
    return (const AptRenderItemButton *)GetRenderItem();
}

/**
  \brief The render item of an animation instance.
  \return  The item.
*/
// 0x839ECE38
const AptRenderItemAnimation *AptCharacterInst::GetRenderItemAnimation() const
{
#line 88
    APT_ASSERT(IsAnimationInst());
    return (const AptRenderItemAnimation *)GetRenderItem();
}

/**
  \brief The render item of a shape instance.
  \return  The item.
*/
// 0x839ECEB8
const AptRenderItemShape *AptCharacterInst::GetRenderItemShape() const
{
#line 94
    APT_ASSERT(IsShapeInst());
    return (const AptRenderItemShape *)GetRenderItem();
}

/**
  \brief The render item of a custom control instance.
  \return  The item.
*/
// 0x839ECF38
const AptRenderItemCustomControl *AptCharacterInst::GetRenderItemCustomControl() const
{
#line 100
    APT_ASSERT(IsCustomControlInst());
    return (const AptRenderItemCustomControl *)GetRenderItem();
}

/**
  \brief The writable render item of a sprite instance.
  \return  The item.
*/
// 0x839FE468
AptRenderItemSprite *AptCharacterInst::GetRenderItemSpriteWritable()
{
#line 106
    APT_ASSERT(IsSpriteInst());
    return (AptRenderItemSprite *)GetRenderItemWritable();
}

/**
  \brief The writable render item of a dynamic text instance.
  \return  The item.
*/
// 0x839FE4E8
AptRenderItemDynamicText *AptCharacterInst::GetRenderItemDynamicTextWritable()
{
#line 112
    APT_ASSERT(IsDynamicTextInst());
    return (AptRenderItemDynamicText *)GetRenderItemWritable();
}

/**
  \brief The writable render item of a static text instance.
  \return  The item.
*/
// 0x839FE550
AptRenderItemStaticText *AptCharacterInst::GetRenderItemStaticTextWritable()
{
#line 118
    APT_ASSERT(IsStaticTextInst());
    return (AptRenderItemStaticText *)GetRenderItemWritable();
}

/**
  \brief The writable render item of a morph instance.
  \return  The item.
*/
// 0x839FE5B8
AptRenderItemMorph *AptCharacterInst::GetRenderItemMorphWritable()
{
#line 124
    APT_ASSERT(IsMorphInst());
    return (AptRenderItemMorph *)GetRenderItemWritable();
}

/**
  \brief The writable render item of a button instance.
  \return  The item.
*/
// 0x839FE620
AptRenderItemButton *AptCharacterInst::GetRenderItemButtonWritable()
{
#line 130
    APT_ASSERT(IsButtonInst());
    return (AptRenderItemButton *)GetRenderItemWritable();
}

/**
  \brief The writable render item of an animation instance.
  \return  The item.
*/
// 0x839FE688
AptRenderItemAnimation *AptCharacterInst::GetRenderItemAnimationWritable()
{
#line 136
    APT_ASSERT(IsAnimationInst());
    return (AptRenderItemAnimation *)GetRenderItemWritable();
}

/**
  \brief The writable render item of a shape instance.
  \return  The item.
*/
// 0x839FE6F0
AptRenderItemShape *AptCharacterInst::GetRenderItemShapeWritable()
{
#line 142
    APT_ASSERT(IsShapeInst());
    return (AptRenderItemShape *)GetRenderItemWritable();
}

/**
  \brief The writable render item of a custom control instance.
  \return  The item.
*/
// 0x839FE758
AptRenderItemCustomControl *AptCharacterInst::GetRenderItemCustomControlWritable()
{
#line 148
    APT_ASSERT(IsCustomControlInst());
    return (AptRenderItemCustomControl *)GetRenderItemWritable();
}

/**
  \brief The position matrix (the identity when the item has none).
  \return  The matrix.
*/
// 0x839F9420
const AptMatrix *AptCharacterInst::GetPositionMatrixConst() const
{
    return GetRenderItem()->GetPositionMatrixConst();
}

/**
  \brief The colour transform (the identity when the item has none).
  \return  The transform.
*/
// 0x839F9490
const AptCXForm *AptCharacterInst::GetColorMatrixConst() const
{
    return GetRenderItem()->GetColorMatrixConst();
}

/**
  \brief The clip depth: the depth up to which this item masks the items above it.
  \return  The clip depth.
*/
// 0x839ECFB8
int AptCharacterInst::GetClipDepth() const
{
    return GetRenderItem()->GetClipDepth();
}

/**
  \brief The writable position matrix.
  \return  The matrix.
*/
// 0x83A0D0E0
AptMatrix *AptCharacterInst::GetPositionMatrixWritable()
{
    return GetRenderItemWritable()->GetPositionMatrixWritable();
}

/**
  \brief The writable colour transform.
  \return  The transform.
*/
// 0x83A0D108
AptCXForm *AptCharacterInst::GetColorMatrixWritable()
{
    return GetRenderItemWritable()->GetColorMatrixWritable();
}

/**
  \brief Sets the clip depth.
  \param nDepth  The new clip depth.
*/
// 0x839FE7C0
void AptCharacterInst::SetClipDepth(int nDepth)
{
    GetRenderItemWritable()->SetClipDepth(nDepth);
}

/**
  \brief Notifies the render tree that the instance moved in its display list.
  \param pItemOwner  The instance's handle.
*/
// 0x83A126A8
void AptCharacterInst::ItemMoved(AptCIH *pItemOwner)
{
    gpCurrentTargetSim->GetRenderManager()->Update_ItemMoved(pItemOwner, gnCurrUpdateTick);
}

/**
  \brief Notifies the render tree that the instance was inserted into a display list.
  \param pItemOwner  The instance's handle.
*/
// 0x83A126C8
void AptCharacterInst::ItemInserted(AptCIH *pItemOwner)
{
    gpCurrentTargetSim->GetRenderManager()->Update_ItemInserted(pItemOwner, gnCurrUpdateTick);
}

/**
  \brief Notifies the render tree that the instance's next sibling changed.
  \param pItemOwner  The instance's handle.
*/
// 0x839FE7F8
void AptCharacterInst::ItemNextSiblingChanged(AptCIH *pItemOwner)
{
    gpCurrentTargetSim->GetRenderManager()->Update_ItemNextSiblingChanged(pItemOwner, gnCurrUpdateTick);
}

/**
  \brief Notifies the render tree that the instance's first child changed.
  \param pItemOwner  The instance's handle.
*/
// 0x839FE840
void AptCharacterInst::ItemFirstChildChanged(AptCIH *pItemOwner)
{
    gpCurrentTargetSim->GetRenderManager()->Update_ItemFirstChildChanged(pItemOwner, gnCurrUpdateTick);
}

/**
  \brief Notifies the render tree that the instance became or stopped being a mask.
  \param pItemOwner  The instance's handle.
  \param bMasked     The new mask state.
*/
// 0x839FE818
void AptCharacterInst::SetMaskedItem(AptCIH *pItemOwner, bool bMasked)
{
    gpCurrentTargetSim->GetRenderManager()->Update_ItemSetMaskState(pItemOwner, gnCurrUpdateTick, bMasked);
}

/**
  \brief Requests a clone of an instance's render state for another instance.
  \param pSource  The instance whose render state is copied.
  \param pDest    The instance that gets the copy.
*/
// 0x839FE860
void AptCharacterInst::CloneItem(const AptCIH *pSource, AptCIH *pDest)
{
    gpCurrentTargetSim->GetRenderManager()->Update_CloneItem(pSource, pDest, gnCurrUpdateTick);
}

/**
  \brief Notifies the render tree manager that the root renderable instance changed.
  \param pRoot  The new root's handle.
*/
// 0x83A0D130
void AptCharacterInst::SetRootItem(AptCIH *pRoot)
{
    gpCurrentTargetSim->GetRenderManager()->Update_SetRootItem(pRoot, gnCurrUpdateTick);
}

/**
  \brief The depth of the instance in its display list.
  \return  The depth.
*/
// 0x839ED020
int AptCharacterInst::GetDepth() const
{
    return GetRenderItem()->GetDepth();
}

/**
  \brief The character the instance shows.
  \return  The character (read only).
*/
// 0x839ED088
const AptCharacter *AptCharacterInst::GetCharacterConst() const
{
    return GetRenderItem()->GetCharacterConst();
}

/**
  \brief The character the instance shows, from the writable render item.
  \return  The character.
*/
// 0x839FE888
AptCharacter *AptCharacterInst::GetCharacterWritable()
{
    return GetRenderItemWritable()->GetCharacterWritable();
}

/// \return  true when the instance is a mask.
// 0x839ED0E8
bool AptCharacterInst::GetIsMask() const
{
    return GetRenderItem()->GetIsMask();
}

/// \return  true when the instance is masked (and has a mask item).
// 0x839ED150
bool AptCharacterInst::GetHasMask() const
{
    return GetRenderItem()->GetHasMask();
}

/// \return  true when the instance is visible.
// 0x839ED1D8
bool AptCharacterInst::GetIsVisible() const
{
    return GetRenderItem()->GetIsVisible();
}

/**
  \brief Sets the depth of the instance.
  \param newDepth  The new depth.
*/
// 0x839FE8F8
void AptCharacterInst::SetDepth(int newDepth)
{
    GetRenderItemWritable()->SetDepth(newDepth);
}

/**
  \brief Sets the character the instance shows.
  \param pCharacter  The character.
*/
// 0x839FE930
void AptCharacterInst::SetCharacter(AptCharacter *pCharacter)
{
    GetRenderItemWritable()->SetCharacter(pCharacter);
}

/**
  \brief Makes the instance a mask, or stops it being one.
  \param bIsMask  The new state.
  \param pMatrix  The mask's matrix.
*/
// 0x83A12718
void AptCharacterInst::SetIsMask(bool bIsMask, AptMatrix *pMatrix)
{
    GetRenderItemWritable()->SetIsMask(bIsMask, pMatrix);
}

/**
  \brief Sets whether the instance is masked, and by what.
  \param bNewState  The new state.
  \param pMask      The mask's render item.
*/
// 0x839FE968
void AptCharacterInst::SetHasMask(bool bNewState, AptRenderItem *pMask)
{
    GetRenderItemWritable()->SetHasMask(bNewState, pMask);
}

/**
  \brief Shows or hides the instance.
  \param bNewState  true to show it.
*/
// 0x839FE9B0
void AptCharacterInst::SetIsVisible(bool bNewState)
{
    GetRenderItemWritable()->SetIsVisible(bNewState);
}

/**
  \brief Destroys the instance's GC references: marks its render item removed and releases its
         native hash.
*/
// 0x83A1B980
void AptCharacterInst::DestroyGCPointers()
{
    if (mpRenderItem != NULL)
    {
        gpCurrentTargetSim->GetRenderManager()->Update_ItemRemoved(GetRenderItemWritable(), gnCurrUpdateTick);
    }

    if (mpNativeHash != NULL)
    {
        mpNativeHash->DestroyGCPointers();
        delete mpNativeHash;
        mpNativeHash = NULL;
    }
}

//----------------------------------------------------------------------------------------------
// AptCharacterTextInst: the text field state lives in the dynamic text render item.

/// \return  The text shown.
// 0x839ED240
const EAStringC &AptCharacterTextInst::GetTextValueConst() const
{
    return GetRenderItemDynamicText()->GetTextValueConst();
}

/// \return  The text shown (writable).
// 0x839FE9E8
EAStringC &AptCharacterTextInst::GetTextValueWritable()
{
    return GetRenderItemDynamicTextWritable()->GetTextValueWritable();
}

/// Sets the text shown.
// 0x83A0D150
void AptCharacterTextInst::SetTextValue(const EAStringC &newValue)
{
    GetRenderItemDynamicTextWritable()->SetTextValue(newValue);
}

/// \return  The name of the variable the field is bound to.
// 0x839ED268
const EAStringC &AptCharacterTextInst::GetVarValueConst() const
{
    return GetRenderItemDynamicText()->GetVarValueConst();
}

/// \return  The name of the variable the field is bound to (writable).
// 0x839FEA98
EAStringC &AptCharacterTextInst::GetVarValueWritable()
{
    return GetRenderItemDynamicTextWritable()->GetVarValueWritable();
}

/// Sets the name of the variable the field is bound to.
// 0x83A0D1D0
void AptCharacterTextInst::SetVarValue(const EAStringC &newValue)
{
    GetRenderItemDynamicTextWritable()->SetVarValue(newValue);
}

/// \return  The game's handle of the rendered string.
// 0x839ED290
void *const AptCharacterTextInst::GetZID() const
{
    return GetRenderItemDynamicText()->GetZID();
}

/// Sets the game's handle of the rendered string.
// 0x839FEB48
void AptCharacterTextInst::SetZID(void *newValue)
{
    GetRenderItemDynamicTextWritable()->SetZID(newValue);
}

/// \return  The text colour (ARGB).
// 0x839ED2B8
unsigned int AptCharacterTextInst::GetTextColor() const
{
    return GetRenderItemDynamicText()->GetTextColor();
}

/// Sets the text colour (ARGB).
// 0x839FEBC8
void AptCharacterTextInst::SetTextColor(unsigned int newTextColor)
{
    GetRenderItemDynamicTextWritable()->SetTextColor(newTextColor);
}

/// \return  The cached maxscroll property.
// 0x839ED2E0
unsigned int AptCharacterTextInst::GetMaxScroll() const
{
    return mnMaxScroll;
}

/// Sets the cached maxscroll property.
// 0x839ED2E8
void AptCharacterTextInst::SetMaxScroll(unsigned int maxScroll)
{
    mnMaxScroll = maxScroll;
}

/// \return  The scroll position (first visible line).
// 0x839ED2F0
unsigned int AptCharacterTextInst::GetScroll() const
{
    return GetRenderItemDynamicText()->GetScroll();
}

/// Sets the scroll position.
// 0x839FEC48
void AptCharacterTextInst::SetScroll(unsigned int newScroll)
{
    GetRenderItemDynamicTextWritable()->SetScroll(newScroll);
}

/// \return  The background colour (opaque ARGB).
// 0x839ED318
unsigned int AptCharacterTextInst::GetBackgroundColor() const
{
    return GetRenderItemDynamicText()->GetBackgroundColor();
}

/// Sets the background colour.
// 0x839FECC8
void AptCharacterTextInst::SetBackgroundColor(unsigned int newBackgroundColor)
{
    GetRenderItemDynamicTextWritable()->SetBackgroundColor(newBackgroundColor);
}

/// \return  The border colour (opaque ARGB).
// 0x839ED348
unsigned int AptCharacterTextInst::GetBorderColor() const
{
    return GetRenderItemDynamicText()->GetBorderColor();
}

/// Sets the border colour.
// 0x839FED48
void AptCharacterTextInst::SetBorderColor(unsigned int newBorderColor)
{
    GetRenderItemDynamicTextWritable()->SetBorderColor(newBorderColor);
}

/// \return  The alignment of the text box (autoSize).
// 0x839ED378
AptStringAlignment AptCharacterTextInst::GetBoxAlignment() const
{
    return GetRenderItemDynamicText()->GetBoxAlignment();
}

/// Sets the alignment of the text box.
// 0x839FEDC8
void AptCharacterTextInst::SetBoxAlignment(AptStringAlignment newBoxAlignment)
{
    GetRenderItemDynamicTextWritable()->SetBoxAlignment(newBoxAlignment);
}

/// \return  The alignment of the text.
// 0x839ED3A8
AptStringAlignment AptCharacterTextInst::GetAlignment() const
{
    return GetRenderItemDynamicText()->GetAlignment();
}

/// Sets the alignment of the text.
// 0x839FEE48
void AptCharacterTextInst::SetAlignment(AptStringAlignment newAlignment)
{
    GetRenderItemDynamicTextWritable()->SetAlignment(newAlignment);
}

/// \return  The cached _textWidth property.
// 0x839ED3D8
float AptCharacterTextInst::GetTextWidth() const
{
    return mfTextWidth;
}

/// Sets the cached _textWidth property.
// 0x839ED3E0
void AptCharacterTextInst::SetTextWidth(float newTextWidth)
{
    mfTextWidth = newTextWidth;
}

/// \return  The cached _textHeight property.
// 0x839ED3E8
float AptCharacterTextInst::GetTextHeight() const
{
    return mfTextHeight;
}

/// Sets the cached _textHeight property.
// 0x839ED3F0
void AptCharacterTextInst::SetTextHeight(float newTextHeight)
{
    mfTextHeight = newTextHeight;
}

/// \return  The cached length property.
// 0x839ED3F8
float AptCharacterTextInst::GetLength() const
{
    return mfLength;
}

/// Sets the cached length property.
// 0x839ED400
void AptCharacterTextInst::SetLength(float newLength)
{
    mfLength = newLength;
}

/// \return  The field's bounds.
// 0x839ED408
const AptRect &AptCharacterTextInst::GetBoundsConst() const
{
    return GetRenderItemDynamicText()->GetBoundsConst();
}

/// \return  The field's bounds (writable).
// 0x839FEEC8
AptRect &AptCharacterTextInst::GetBoundsWritable()
{
    return GetRenderItemDynamicTextWritable()->GetBoundsWritable();
}

/// Sets the field's bounds.
// 0x839FEF78
void AptCharacterTextInst::SetBounds(const AptRect &newBounds)
{
    GetRenderItemDynamicTextWritable()->SetBounds(newBounds);
}

/// \return  The font size.
// 0x839ED430
float AptCharacterTextInst::GetFontSize() const
{
    return GetRenderItemDynamicText()->GetFontSize();
}

/// Sets the font size.
// 0x839FEFF8
void AptCharacterTextInst::SetFontSize(float newFontSize)
{
    GetRenderItemDynamicTextWritable()->SetFontSize(newFontSize);
}

/// \return  The id of the field's font character.
// 0x839ED458
int AptCharacterTextInst::GetFontID() const
{
    return GetRenderItemDynamicText()->GetFontID();
}

/// \return  The field's text format, or NULL.
// 0x839ED480
const TextFormat *AptCharacterTextInst::GetTextFormatConst() const
{
    return GetRenderItemDynamicText()->GetTextFormatConst();
}

/// \return  The field's text format (writable), or NULL.
// 0x839FF078
TextFormat *AptCharacterTextInst::GetTextFormatWritable()
{
    return GetRenderItemDynamicTextWritable()->GetTextFormatWritable();
}

/// Sets the field's text format.
// 0x83A12760
void AptCharacterTextInst::SetTextFormat(TextFormat *pNewFormat)
{
    GetRenderItemDynamicTextWritable()->SetTextFormat(pNewFormat);
}

/// Clears change flags (APT_TEXTFIELD_*) of the field.
// 0x839FF128
void AptCharacterTextInst::ClearStateFlags(unsigned int uFlags)
{
    GetRenderItemDynamicTextWritable()->ClearStateFlags(uFlags);
}

/// Sets change flags (APT_TEXTFIELD_*) of the field.
// 0x839FF1A8
void AptCharacterTextInst::SetStateFlags(unsigned int uFlags)
{
    GetRenderItemDynamicTextWritable()->SetStateFlags(uFlags);
}

/// \return  The change flags (APT_TEXTFIELD_*) of the field.
// 0x839ED4A8
unsigned int AptCharacterTextInst::GetStateFlags() const
{
    return GetRenderItemDynamicText()->GetStateFlags();
}

/// \return  true when the field was created by script (createTextField).
// 0x839ED4D0
bool AptCharacterTextInst::GetCreatedDynamic() const
{
    return GetRenderItemDynamicText()->GetCreatedDynamic();
}

/// Sets whether the field was created by script.
// 0x839FF228
void AptCharacterTextInst::SetCreatedDynamic(bool newValue)
{
    GetRenderItemDynamicTextWritable()->SetCreatedDynamic(newValue);
}

/// \return  true when the field draws its border.
// 0x839ED4F8
bool AptCharacterTextInst::GetDrawsBorder() const
{
    return GetRenderItemDynamicText()->GetDrawsBorder();
}

/// Sets whether the field draws its border.
// 0x839FF2A8
void AptCharacterTextInst::SetDrawsBorder(bool bDrawsBorder)
{
    GetRenderItemDynamicTextWritable()->SetDrawsBorder(bDrawsBorder);
}

/// \return  true when the field draws its background.
// 0x839ED520
bool AptCharacterTextInst::GetDrawsBackground() const
{
    return GetRenderItemDynamicText()->GetDrawsBackground();
}

/// Sets whether the field draws its background.
// 0x839FF328
void AptCharacterTextInst::SetDrawsBackground(bool bDrawsBackground)
{
    GetRenderItemDynamicTextWritable()->SetDrawsBackground(bDrawsBackground);
}

/// \return  true when the mouse wheel scrolls the field.
// 0x839ED548
bool AptCharacterTextInst::GetMouseWheelEnabled() const
{
    return GetRenderItemDynamicText()->GetMouseWheelEnabled();
}

/// Sets whether the mouse wheel scrolls the field.
// 0x839FF3A8
void AptCharacterTextInst::SetMouseWheelEnabled(bool newValue)
{
    GetRenderItemDynamicTextWritable()->SetMouseWheelEnabled(newValue);
}

/// \return  true when the field wraps words.
// 0x839ED570
bool AptCharacterTextInst::GetWordWrap() const
{
    return GetRenderItemDynamicText()->GetWordWrap();
}

/// Sets whether the field wraps words.
// 0x839FF428
void AptCharacterTextInst::SetWordWrap(bool newValue)
{
    GetRenderItemDynamicTextWritable()->SetWordWrap(newValue);
}

/// \return  true for a multi-line field.
// 0x839ED598
bool AptCharacterTextInst::GetMultiline() const
{
    return GetRenderItemDynamicText()->GetMultiline();
}

/// Sets whether the field is multi-line.
// 0x839FF4B0
void AptCharacterTextInst::SetMultiline(bool newValue)
{
    GetRenderItemDynamicTextWritable()->SetMultiline(newValue);
}

#endif // APT_APTCHARACTERINST_INL
