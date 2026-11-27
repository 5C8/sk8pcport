// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptCharacterInst: the instance data of a character placed on a display list (shape, text,
/// morph, sprite, animation, level instances), linked to its render item for the render thread.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (its asserts name
/// AptCharacterInst.h and pass the lines the #line directives restore), the Skate 2 PDB
/// (Apt 2.07.01) and the Apt 3.02.02 AptCharacterInst.h. In this version the constructors take the
/// owning AptCIH as well, the classes have no blend mode virtuals, and AptCharacterButtonInst has
/// no members in the binary (Apt was built without APT_USE_BUTTONS). APT_INLINE was empty: the
/// members AptCharacterInst.inl defines are out of line.

#ifndef APT_APTCHARACTERINST_H
#define APT_APTCHARACTERINST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "_AptValue.h"
#include "aptsharedptr.h"
#include "AptCharacter/AptCharacter.h"
#include "Display/AptDisplayList.h"
#include "DogmaAllocator.h"

class AptCIH;
class AptNativeHash;
class AptRenderItem;
class AptRenderItemSprite;
class AptRenderItemDynamicText;
class AptRenderItemStaticText;
class AptRenderItemMorph;
class AptRenderItemButton;
class AptRenderItemAnimation;
class AptRenderItemShape;
class AptRenderItemCustomControl;
class AptCharacterSpriteInst;
class AptCharacterSpriteInstBase;
class AptCharacterTextInst;
class AptCharacterStaticTextInst;
class AptCharacterMorphInst;
class AptCharacterButtonInst;
class AptCharacterAnimationInst;
class AptCharacterShapeInst;
class AptCharacterLevelInst;
struct AptCharacter;
struct AptCXForm;
struct AptEventActionSet;
struct AptFile;
struct AptMatrix;
struct AptMovieclipInformation;
struct AptRect;
struct TextFormat;

/**
  \brief Base of the character instances (16 bytes): the character type, the instance's native
  member hash and the render item that carries its render state (matrix, colour transform, depth,
  mask and visibility) to the render thread.

  The Get*Inst functions assert the type and cast to the derived instance class.
*/
class AptCharacterInst
{
public:
    static void UpdateMovieClipInfo(AptCharacterType eType, AptMovieclipInformation *pMCInfo, int nChange);

    static AptCharacterInst *CreateCharacterInst(AptCIH *pOwner, AptCharacter *pCharacter);

    void CopyRenderDataFrom(const AptCharacterInst *pModel);

    void MoveRenderDataFrom(const AptCharacterInst *pModel);

    // 0x839E3E48
    AptCharacterType GetCharacterType() const
    {
        return (AptCharacterType)mnCharInstType;
    }

    // 0x839E3E58
    bool IsSpriteInst() const
    {
        return GetCharacterType() == AptCharacterType_Sprite || GetCharacterType() == AptCharacterType_CustomControl;
    }

    // 0x839E3E80
    bool IsSpriteInstBase() const
    {
        return GetCharacterType() == AptCharacterType_Sprite || GetCharacterType() == AptCharacterType_Animation;
    }

    // 0x839E3EA8
    bool IsAnimationInst() const
    {
        return GetCharacterType() == AptCharacterType_Animation;
    }

    // 0x839E3EC8
    bool IsButtonInst() const
    {
        return GetCharacterType() == AptCharacterType_Button;
    }

    // 0x839E3EE8
    bool IsDynamicTextInst() const
    {
        return GetCharacterType() == AptCharacterType_Text;
    }

    // 0x839E3F08
    bool IsStaticTextInst() const
    {
        return GetCharacterType() == AptCharacterType_StaticText;
    }

    // 0x839E3F28
    bool IsMorphInst() const
    {
        return GetCharacterType() == AptCharacterType_Morph;
    }

    // 0x839E3F48
    bool IsShapeInst() const
    {
        return GetCharacterType() == AptCharacterType_Shape;
    }

    // 0x839E3F68
    bool IsLevelInst() const
    {
        return GetCharacterType() == AptCharacterType_Level;
    }

    // 0x839E3F88
    bool IsCustomControlInst() const
    {
        return GetCharacterType() == AptCharacterType_CustomControl;
    }

    // 0x839E3FA8
    AptNativeHash *GetNativeHash() const
    {
        return mpNativeHash;
    }

    void DestroyGCPointers();

    const AptMatrix *GetPositionMatrixConst() const;

    const AptCXForm *GetColorMatrixConst() const;

    int GetClipDepth() const;

    AptMatrix *GetPositionMatrixWritable();

    AptCXForm *GetColorMatrixWritable();

    void SetClipDepth(int nDepth);

    // Render item management (forwarded to the target's render tree manager).
    static void ItemMoved(AptCIH *pItemOwner);

    static void ItemInserted(AptCIH *pItemOwner);

    static void ItemNextSiblingChanged(AptCIH *pItemOwner);

    static void ItemFirstChildChanged(AptCIH *pItemOwner);

    static void SetMaskedItem(AptCIH *pItemOwner, bool bMasked);

    static void SetRootItem(AptCIH *pRoot);

    static void CloneItem(const AptCIH *pSource, AptCIH *pDest);

    // 0x839E3FB0
    AptCharacterInst *GetCharacterInst()
    {
#line 158
        APT_ASSERT(this);
        return this;
    }

    // 0x839E4010
    AptCharacterSpriteInst *GetSpriteInst()
    {
#line 163
        APT_ASSERT(IsSpriteInst());
        return (AptCharacterSpriteInst *)this;
    }

    // 0x839E4090
    AptCharacterSpriteInstBase *GetSpriteInstBase()
    {
#line 168
        APT_ASSERT(IsSpriteInstBase());
        return (AptCharacterSpriteInstBase *)this;
    }

    // 0x839E4110
    AptCharacterTextInst *GetDynamicTextInst()
    {
#line 173
        APT_ASSERT(IsDynamicTextInst());
        return (AptCharacterTextInst *)this;
    }

    // 0x839E4178
    AptCharacterStaticTextInst *GetStaticTextInst()
    {
#line 178
        APT_ASSERT(IsStaticTextInst());
        return (AptCharacterStaticTextInst *)this;
    }

    // 0x839E41E0
    AptCharacterMorphInst *GetMorphInst()
    {
#line 183
        APT_ASSERT(IsMorphInst());
        return (AptCharacterMorphInst *)this;
    }

    // 0x839E4248
    AptCharacterButtonInst *GetButtonInst()
    {
#line 188
        APT_ASSERT(IsButtonInst());
        return (AptCharacterButtonInst *)this;
    }

    // 0x839E42B0
    AptCharacterAnimationInst *GetAnimationInst()
    {
#line 193
        APT_ASSERT(IsAnimationInst());
        return (AptCharacterAnimationInst *)this;
    }

    // 0x839E4318
    AptCharacterShapeInst *GetShapeInst()
    {
#line 198
        APT_ASSERT(IsShapeInst());
        return (AptCharacterShapeInst *)this;
    }

    // not in the binary
    AptCharacterLevelInst *GetLevelInst()
    {
#line 203
        APT_ASSERT(IsLevelInst());
        return (AptCharacterLevelInst *)this;
    }

    AptCharacter *GetCharacterWritable();

    const AptCharacter *GetCharacterConst() const;

    int GetDepth() const;

    bool GetIsMask() const;

    bool GetHasMask() const;

    bool GetIsVisible() const;

    void SetDepth(int newDepth);

    void SetCharacter(AptCharacter *pCharacter);

    void SetIsMask(bool bIsMask, AptMatrix *pMatrix);

    void SetHasMask(bool bNewState, AptRenderItem *pMask);

    void SetIsVisible(bool bNewState);

    const AptRenderItem *mpRenderItem;      // use GetRenderItem: the manager's copy may be newer

    AptCharacterInst(AptCIH *pOwner, AptCharacter *pCharacter);

    virtual ~AptCharacterInst();

    const AptRenderItem *GetRenderItem() const;

    AptRenderItem *GetRenderItemWritable();

    void SetRenderItem(AptRenderItem *pItem);

    // 0x839E4380
    void SetNativeHash(AptNativeHash *pNativeHash)
    {
        mpNativeHash = pNativeHash;
    }

protected:
    const AptRenderItemSprite *GetRenderItemSprite() const;

    const AptRenderItemDynamicText *GetRenderItemDynamicText() const;

    const AptRenderItemStaticText *GetRenderItemStaticText() const;

    const AptRenderItemMorph *GetRenderItemMorph() const;

    const AptRenderItemButton *GetRenderItemButton() const;

    const AptRenderItemAnimation *GetRenderItemAnimation() const;

    const AptRenderItemShape *GetRenderItemShape() const;

    const AptRenderItemCustomControl *GetRenderItemCustomControl() const;

    AptRenderItemSprite *GetRenderItemSpriteWritable();

    AptRenderItemDynamicText *GetRenderItemDynamicTextWritable();

    AptRenderItemStaticText *GetRenderItemStaticTextWritable();

    AptRenderItemMorph *GetRenderItemMorphWritable();

    AptRenderItemButton *GetRenderItemButtonWritable();

    AptRenderItemAnimation *GetRenderItemAnimationWritable();

    AptRenderItemShape *GetRenderItemShapeWritable();

    AptRenderItemCustomControl *GetRenderItemCustomControlWritable();

    // An enum bit-field is signed: values above 31 would read back negative.
    AptCharacterType mnCharInstType : 6;

    AptNativeHash *mpNativeHash;
};

/// The operator new/delete pair of the character instance classes: non-GC pool blocks that keep
/// their size in front (AptCharacterTextInst ... AptCharacterLevelInst each define their own).
#define APTCHARACTERINST_NEW_DELETE                                     \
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

/// A shape instance (16 bytes).
class AptCharacterShapeInst : public AptCharacterInst
{
public:
    // 0x83A20D58
    AptCharacterShapeInst(AptCIH *pOwner, AptCharacter *pCharacter)
        : AptCharacterInst(pOwner, pCharacter)
    {
    }

    // 0x83A01830: operator new
    // 0x83A20D98: operator delete
    APTCHARACTERINST_NEW_DELETE
};

/// A static text instance (16 bytes).
class AptCharacterStaticTextInst : public AptCharacterInst
{
public:
    // 0x83A20E60
    AptCharacterStaticTextInst(AptCIH *pOwner, AptCharacter *pCharacter)
        : AptCharacterInst(pOwner, pCharacter)
    {
    }

    // 0x83A01840: operator new
    // 0x83A20EA0: operator delete
    APTCHARACTERINST_NEW_DELETE
};

/// A morph shape instance (20 bytes): the current morph ratio.
class AptCharacterMorphInst : public AptCharacterInst
{
public:
    // 0x83A20F68
    AptCharacterMorphInst(AptCIH *pOwner, AptCharacter *pCharacter)
        : AptCharacterInst(pOwner, pCharacter)
    {
    }

    float mfRatio;

    // 0x83A01850: operator new
    // 0x83A20FA8: operator delete
    APTCHARACTERINST_NEW_DELETE
};

/// Base of the instances with a timeline and display list (sprites and animations, 36 bytes):
/// current frame, the clip events it has handlers for, its clip actions and children.
class AptCharacterSpriteInstBase : public AptCharacterInst
{
public:
    AptCharacterSpriteInstBase(AptCIH *pOwner, AptCharacter *pCharacter);

    int mnFrame;
    int mnObjectClipActions : 24;
    unsigned int mbJustLoaded : 1;
    unsigned int mbIsPlaying : 1;
    unsigned int mnIsCustomControl : 2;
    AptEventActionSet *mpClipActions;
    AptDisplayList mDisplayList;
    int mnGotoAnded;                        // checks the frame number is valid on this instance

    virtual ~AptCharacterSpriteInstBase();

    virtual void PreDestroy();

    // 0x839E4388
    void SetClipAction(int nEvent)
    {
        mnObjectClipActions |= nEvent;
    }

    // 0x839E43A0
    void RemoveClipAction(int nEvent)
    {
        mnObjectClipActions &= ~nEvent;
    }

    // 0x839E43C0
    int HasClipAction(int nEvent)
    {
        return (mnObjectClipActions & nEvent);
    }

    bool GetCreatedDynamic() const;

    void SetCreatedDynamic(bool bNewValue);
};

/// A sprite (movie clip) instance (36 bytes).
class AptCharacterSpriteInst : public AptCharacterSpriteInstBase
{
public:
    // 0x83A2EDE8
    AptCharacterSpriteInst(AptCIH *pOwner, AptCharacter *pCharacter)
        : AptCharacterSpriteInstBase(pOwner, pCharacter)
    {
    }

    // 0x83A01860: operator new
    // 0x83A2EE28: operator delete
    APTCHARACTERINST_NEW_DELETE
};

/// The instance of a loaded movie's main timeline (44 bytes): time carried over to the next frame
/// and the file it came from.
class AptCharacterAnimationInst : public AptCharacterSpriteInstBase
{
public:
    AptCharacterAnimationInst(AptCIH *pOwner, AptCharacter *pCharacter, AptSharedPtr<AptFile> file);

    virtual ~AptCharacterAnimationInst();

    unsigned int mnLeftoverTime;
    AptSharedPtr<AptFile> mpFile;

    int GetSwfVersion();

    virtual void PreDestroy();

    // 0x83A01870: operator new
    // 0x83A2F050: operator delete
    APTCHARACTERINST_NEW_DELETE
};

/// A dynamic (edit) text instance (32 bytes): the text state lives in its render item; this keeps
/// the cached scroll and size properties.
class AptCharacterTextInst : public AptCharacterInst
{
public:
    AptCharacterTextInst(AptCIH *pOwner, AptCharacter *pCharacter);

    const EAStringC &GetTextValueConst() const;

    EAStringC &GetTextValueWritable();

    void SetTextValue(const EAStringC &newValue);

    const EAStringC &GetVarValueConst() const;

    EAStringC &GetVarValueWritable();

    void SetVarValue(const EAStringC &newValue);

    void *const GetZID() const;

    void SetZID(void *newValue);

    unsigned int GetTextColor() const;

    void SetTextColor(unsigned int newTextColor);

    unsigned int GetMaxScroll() const;

    void SetMaxScroll(unsigned int maxScroll);

    unsigned int GetScroll() const;

    void SetScroll(unsigned int newScroll);

    unsigned int GetBackgroundColor() const;

    void SetBackgroundColor(unsigned int newBackgroundColor);

    unsigned int GetBorderColor() const;

    void SetBorderColor(unsigned int newBorderColor);

    AptStringAlignment GetBoxAlignment() const;

    void SetBoxAlignment(AptStringAlignment newBoxAlignment);

    AptStringAlignment GetAlignment() const;

    void SetAlignment(AptStringAlignment newAlignment);

    float GetTextWidth() const;

    void SetTextWidth(float newTextWidth);

    float GetTextHeight() const;

    void SetTextHeight(float newTextHeight);

    float GetLength() const;

    void SetLength(float newLength);

    const AptRect &GetBoundsConst() const;

    AptRect &GetBoundsWritable();

    void SetBounds(const AptRect &newBounds);

    float GetFontSize() const;

    void SetFontSize(float newFontSize);

    int GetFontID() const;

    const TextFormat *GetTextFormatConst() const;

    TextFormat *GetTextFormatWritable();

    void SetTextFormat(TextFormat *pNewFormat);

    void ClearStateFlags(unsigned int uFlags);

    void SetStateFlags(unsigned int uFlags);

    unsigned int GetStateFlags() const;

    bool GetCreatedDynamic() const;

    void SetCreatedDynamic(bool newValue);

    bool GetDrawsBorder() const;

    void SetDrawsBorder(bool bDrawsBorder);

    bool GetDrawsBackground() const;

    void SetDrawsBackground(bool bDrawsBackground);

    bool GetMouseWheelEnabled() const;

    void SetMouseWheelEnabled(bool newValue);

    bool GetWordWrap() const;

    void SetWordWrap(bool newValue);

    bool GetMultiline() const;

    void SetMultiline(bool newValue);

    virtual ~AptCharacterTextInst();

    void SetText(AptCIH *const pParent);

    void UpdateText(AptCIH *const pParent);

    // 0x83A01880: operator new
    // 0x83A1BB80: operator delete
    APTCHARACTERINST_NEW_DELETE

private:
    int mnMaxScroll;        // cached property
    float mfTextWidth;      // cached property
    float mfTextHeight;     // cached property
    float mfLength;         // cached property
};

/// The instance of a level (_level0, _level1...) root (16 bytes).
class AptCharacterLevelInst : public AptCharacterInst
{
public:
    // 0x83A21070
    AptCharacterLevelInst(AptCIH *pOwner, AptCharacter *pCharacter)
        : AptCharacterInst(pOwner, pCharacter)
    {
    }

    // 0x83A01890: operator new
    // 0x83A210B0: operator delete
    APTCHARACTERINST_NEW_DELETE
};

#undef APTCHARACTERINST_NEW_DELETE

#endif // APT_APTCHARACTERINST_H
