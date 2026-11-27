// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptCIH accessors: the character instance cast to its kind, the kind tests, the native hash's
/// event handler bits, the display list links and the render state forwarded to the character
/// instance. APT_INLINE is empty in the library build, so these are ordinary functions;
/// AptCIH.cpp includes this file.
/// Apt.lib shipped without debug info: rebuilt from the binary and the Apt 3.02.02 AptCIH.inl,
/// which gives the definition order. Asserts sit on the binary's lines (#line). Version 2.03
/// differences from 3.02.02: no image instances, blend modes or filters; SetEventHandler and
/// RemoveEventHandler assert the native hash instead of testing it; HasMouseEvent tests the clip
/// events and the event members; SetIsMask also marks the generalised process dirty.

#ifndef APT_APTCIH_INL
#define APT_APTCIH_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "AptCharacterInst.h"
#include "AptRenderItem.h"

//-------------------------------------------------------------------------------------------------
// The character instance cast to its kind (asserting the kind).

// 0x839E6AC0
AptCharacterSpriteInst *AptCIH::GetSpriteInst()
{
#line 28
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetSpriteInst();
}

// 0x839E6B20
AptCharacterSpriteInstBase *AptCIH::GetSpriteInstBase()
{
#line 34
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetSpriteInstBase();
}

// 0x839E6B80
AptCharacterTextInst *AptCIH::GetDynamicTextInst()
{
#line 40
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetDynamicTextInst();
}

// 0x839E6C20
AptCharacterStaticTextInst *AptCIH::GetStaticTextInst()
{
#line 46
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetStaticTextInst();
}

// 0x839E6CC0
AptCharacterMorphInst *AptCIH::GetMorphInst()
{
#line 52
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetMorphInst();
}

// 0x839E6D60
AptCharacterButtonInst *AptCIH::GetButtonInst()
{
#line 58
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetButtonInst();
}

// 0x839E6E00
AptCharacterAnimationInst *AptCIH::GetAnimationInst()
{
#line 64
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetAnimationInst();
}

// 0x839E6EA0
AptCharacterShapeInst *AptCIH::GetShapeInst()
{
#line 70
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetShapeInst();
}

/// \return  The character instance (NULL for a removed handle; no assert here).
// 0x839E6F40
AptCharacterInst *AptCIH::GetCharacterInst()
{
    return mpCharacterInst;
}

// 0x839E6F48
const AptCharacterSpriteInst *AptCIH::GetSpriteInst() const
{
#line 84
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetSpriteInst();
}

// 0x839E6FA8
const AptCharacterSpriteInstBase *AptCIH::GetSpriteInstBase() const
{
#line 90
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetSpriteInstBase();
}

// 0x839E7008
const AptCharacterTextInst *AptCIH::GetDynamicTextInst() const
{
#line 96
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetDynamicTextInst();
}

// 0x839E70A8
const AptCharacterStaticTextInst *AptCIH::GetStaticTextInst() const
{
#line 102
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetStaticTextInst();
}

// 0x839E7148
const AptCharacterMorphInst *AptCIH::GetMorphInst() const
{
#line 108
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetMorphInst();
}

// 0x839E71E8
const AptCharacterButtonInst *AptCIH::GetButtonInst() const
{
#line 114
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetButtonInst();
}

// 0x839E7288
const AptCharacterAnimationInst *AptCIH::GetAnimationInst() const
{
#line 120
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetAnimationInst();
}

// 0x839E7328
const AptCharacterShapeInst *AptCIH::GetShapeInst() const
{
#line 126
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetShapeInst();
}

// 0x839E73C8
const AptCharacterInst *AptCIH::GetCharacterInst() const
{
#line 132
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetCharacterInst();
}

//-------------------------------------------------------------------------------------------------
// Each function returns true if the character instance is of the kind.

// 0x839E7458
bool AptCIH::IsSpriteInst() const
{
#line 142
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->IsSpriteInst();
}

// 0x839E74D8
bool AptCIH::IsSpriteInstBase() const
{
#line 148
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->IsSpriteInstBase();
}

// 0x839E7558
bool AptCIH::IsButtonInst() const
{
#line 154
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->IsButtonInst();
}

// 0x839E75D0
bool AptCIH::IsShapeInst() const
{
#line 160
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->IsShapeInst();
}

// 0x839E7648
bool AptCIH::IsDynamicTextInst() const
{
#line 166
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->IsDynamicTextInst();
}

// 0x839E76C0
bool AptCIH::IsStaticTextInst() const
{
#line 172
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->IsStaticTextInst();
}

// 0x839E7738
bool AptCIH::IsMorphInst() const
{
#line 178
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->IsMorphInst();
}

// 0x839E77B0
bool AptCIH::IsAnimationInst() const
{
#line 184
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->IsAnimationInst();
}

// 0x839E7828
bool AptCIH::IsLevelInst() const
{
#line 190
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->IsLevelInst();
}

/// \return  true for the shared handle of removed instances (gpUndefinedCIH).
// 0x839E78A0
bool AptCIH::IsNone() const
{
#line 196
    APT_ASSERT(this);
    return getVtblIndex() == AptVFT_CIHNone;
}

// 0x839E7908
bool AptCIH::IsCustomControlInst() const
{
#line 202
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->IsCustomControlInst();
}

/**
  \brief The native member hash of the instance. Call this rather than the virtual
         GetNativeHashVirtual where the type is known.
  \return  The hash, or NULL when the handle has no character instance.
*/
// 0x839E7980
AptNativeHash *AptCIH::GetNativeHash() const
{
    const AptCharacterInst *pData = mpCharacterInst;

    if (pData)
    {
        return (pData->GetNativeHash());
    }
    return (NULL);
}

/**
  \brief Caches that the instance has handlers for clip events (the bits mean nothing to the
         handle itself).
  \param nEvent  The AptEventActionFlag bits.
*/
// 0x839E79A0
void AptCIH::SetEventHandler(int nEvent)
{
#line 259
    APT_ASSERT(GetNativeHash() != NULL);
    GetNativeHash()->SetEventHandler(nEvent);
}

/**
  \brief Clears cached clip event handler bits.
  \param nEvent  The AptEventActionFlag bits.
*/
// 0x839E7A38
void AptCIH::RemoveEventHandler(int nEvent)
{
#line 288
    APT_ASSERT(GetNativeHash() != NULL);
    GetNativeHash()->RemoveEventHandler(nEvent);
}

/**
  \brief Whether any mouse event has a handler, as a clip event or as an event member.
  \return  1 when one has.
*/
// 0x839FD0C0
int AptCIH::HasMouseEvent()
{
    return (HasClipEvent(AptEventActionFlag_MouseEvents) || HasEventMember(AptEventActionFlag_MouseEvents));
}

/**
  \brief Notifies the render tree manager that the instance is being added.
*/
// 0x83A18BD0
void AptCIH::SetIsInserted()
{
    if (mpCharacterInst != NULL)
    {
        AptCharacterInst::ItemInserted(this);
    }
}

/**
  \brief Sets the next item of the display list (not on a handle on the removed list).
  \param pNew  The next item.
*/
// 0x839E7AD0
void AptCIH::SetDisplayListNext(AptCIH *pNew)
{
#line 370
    APT_ASSERT(mbInRemList == false);
    mpNext = pNew;
}

/**
  \brief Sets the previous item of the display list (not on a handle on the removed list).
  \param pNew  The previous item.
*/
// 0x839E7B40
void AptCIH::SetDisplayListPrevious(AptCIH *pNew)
{
#line 396
    APT_ASSERT(mbInRemList == false);
    mpPrev = pNew;
}

/// \return  true when the instance is itself a mask.
// 0x839F3698
bool AptCIH::IsMask() const
{
#line 422
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetIsMask();
}

/// \return  true when the instance is masked.
// 0x839F3730
bool AptCIH::HasMask() const
{
#line 448
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetHasMask();
}

/**
  \brief Makes the instance a mask (or not) and marks it for the generalised process.
  \param bNewValue  The new state.
  \param pMatrix    The mask's matrix.
*/
// 0x83A18C28
void AptCIH::SetIsMask(bool bNewValue, AptMatrix *pMatrix)
{
#line 476
    APT_ASSERT(mpCharacterInst != NULL);
    mpCharacterInst->SetIsMask(bNewValue, pMatrix);
    SetGeneralizedProcessDirtyState(bNewValue);
}

/**
  \brief Sets whether the instance is masked, and by what.
  \param bNewValue  The new state.
  \param pMask      The mask's render item.
*/
// 0x83A03850
void AptCIH::SetHasMask(bool bNewValue, AptRenderItem *pMask)
{
#line 507
    APT_ASSERT(mpCharacterInst != NULL);
    mpCharacterInst->SetHasMask(bNewValue, pMask);
}

/// \return  The depth of the instance in its display list.
// 0x839F3790
int AptCIH::GetDepth() const
{
#line 532
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetDepth();
}

/**
  \brief Sets the depth of the instance.
  \param nDepth  The new depth.
*/
// 0x83A038B8
void AptCIH::SetDepth(unsigned int nDepth)
{
#line 557
    APT_ASSERT(mpCharacterInst != NULL);
    mpCharacterInst->SetDepth(nDepth);
}

/**
  \brief Sets the parent of the instance in the display list tree.
  \param pNew  The parent.
*/
// 0x839E7BB0
void AptCIH::SetDisplayListParent(AptCIH *pNew)
{
    mpParent = pNew;
}

/// \return  The writable position matrix.
// 0x83A10E08
AptMatrix *AptCIH::GetPositionMatrixWritable()
{
#line 607
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetPositionMatrixWritable();
}

/// \return  The position matrix.
// 0x839FD120
const AptMatrix *AptCIH::GetPositionMatrixConst() const
{
#line 632
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetPositionMatrixConst();
}

/// \return  The writable colour transform.
// 0x83A10E70
AptCXForm *AptCIH::GetColorMatrixWritable()
{
#line 658
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetColorMatrixWritable();
}

/// \return  The colour transform.
// 0x839FD180
const AptCXForm *AptCIH::GetColorMatrixConst() const
{
#line 683
    APT_ASSERT(mpCharacterInst != NULL);
    return mpCharacterInst->GetColorMatrixConst();
}

/// \return  true when the movie clip is playing.
// 0x839E7BB8
bool AptCIH::GetIsPlaying() const
{
    return GetSpriteInstBase()->mbIsPlaying == 1;
}

/// \return  true when the instance needs ticking.
// 0x839E7C20
bool AptCIH::GetDirtyState() const
{
    return mbDirty == 1;
}

/// \return  true when the instance needs the generalised process.
// 0x839E7C30
bool AptCIH::GetGeneralizedProcessDirtyState() const
{
    return mbGPDirty == 1;
}

/**
  \brief The head item of the child display list.
  \return  The first child, or NULL (also for instances without a display list).
*/
// 0x839F3908
const AptCIH *AptCIH::GetFirstChild() const
{
    if (IsSpriteInstBase())
    {
        const AptCharacterSpriteInstBase *base = GetSpriteInstBase();
        if (base->mDisplayList.getState())
        {
            const AptDisplayListState *state = base->mDisplayList.getState();
            return state->GetFirstItem();
        }
    }
    return NULL;
}

#endif // APT_APTCIH_INL
