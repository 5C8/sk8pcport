// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptCharacterInst: creating the instance of a placed character, the instance's reference on its
/// render item (copy-on-write per update tick), the sprite instance base and the dynamic text
/// instance's variable binding.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions); Apt 3.02.02 AptCharacterInst.cpp is the model and gives
/// the definition order (the binary's assert lines rise in that order). Asserts sit on the binary's
/// lines (#line). Version 2.03 differences from 3.02.02: the constructors take the owning AptCIH,
/// GetRenderItemWritable takes this tick's writable copy of the render item from the render tree
/// manager, movie clip metrics are always gathered, and there are no blend modes. The accessors
/// are in AptCharacterInst.inl, included here (APT_INLINE is empty).

#include "_Apt.h"
#include "_AptValue.h"
#include "AptTarget.h"
#include "AptRenderTree.h"
#include "AptRenderItem.h"
#include "AptCharacter/AptCharacter.h"
#include "AptCharacterInst.h"
#include "AptValue/AptCIH.h"
#include "AptValue/aptstring.h"
#include "AptObject/AptGlobalObject.h"
#include "string/StringPool.h"

#include "AptCharacterInst.inl"

/**
  \brief Adds a change to the count of the instances of a character type in the movie clip
         metrics.
  \param eType    The instance's character type.
  \param pMCInfo  The metrics to change.
  \param nChange  +1 for a new instance, -1 for a destroyed one.
*/
// 0x839ED5C0
void AptCharacterInst::UpdateMovieClipInfo(AptCharacterType eType, AptMovieclipInformation *pMCInfo, int nChange)
{
    switch (eType)
    {
        case AptCharacterType_Shape:
            pMCInfo->nShapes += nChange;
            break;
        case AptCharacterType_Sprite:
            pMCInfo->nMovieClips += nChange;
            break;
        case AptCharacterType_Button:
            // Apt was built without APT_USE_BUTTONS: buttons are not counted.
            break;
        case AptCharacterType_Text:
            pMCInfo->nDynamicText += nChange;
            break;
        case AptCharacterType_StaticText:
            pMCInfo->nStaticText += nChange;
            break;
        case AptCharacterType_Morph:
            pMCInfo->nMorph += nChange;
            break;
        case AptCharacterType_Animation:
            pMCInfo->nAnimations += nChange;
            break;
        case AptCharacterType_CustomControl:
            pMCInfo->nCustomControls += nChange;
            break;
        default:
            break;
    }
}

/**
  \brief Creates the instance of a character (by its type).
  \param pOwner      The handle that owns the instance.
  \param pCharacter  The character, or NULL for a level instance.
  \return            The new instance, or NULL for a type that has none (buttons).
*/
// 0x83A2F1C0
AptCharacterInst *AptCharacterInst::CreateCharacterInst(AptCIH *pOwner, AptCharacter *pCharacter)
{
    AptCharacterInst *pInst = NULL;

    if (pCharacter == NULL)             // we will create a level inst for this.
    {
        pInst = new AptCharacterLevelInst(NULL, NULL);
        return pInst;
    }
    switch (pCharacter->eType)
    {
        case AptCharacterType_Sprite:       pInst = new AptCharacterSpriteInst(pOwner, pCharacter);      break;
        case AptCharacterType_Text:         pInst = new AptCharacterTextInst(pOwner, pCharacter);        break;
        case AptCharacterType_StaticText:   pInst = new AptCharacterStaticTextInst(pOwner, pCharacter);  break;
        case AptCharacterType_Shape:        pInst = new AptCharacterShapeInst(pOwner, pCharacter);       break;
        case AptCharacterType_Morph:        pInst = new AptCharacterMorphInst(pOwner, pCharacter);       break;

        case AptCharacterType_Button:
        {
#line 138
            APT_ASSERT(false && "Buttons are not compiled into this version, please recompile with buttons enabled.");
            break;
        }

        default:
        {
#line 160
            APT_ASSERT(NOT_REACHED);
            break;
        }
    }
    return pInst;
}

/**
  \brief Constructor: creates the instance's render item (when a simulation target is current)
         and counts the instance in the movie clip metrics.
  \param pOwner      The handle that owns the instance.
  \param pCharacter  The character, or NULL for a level instance.
*/
// 0x83A20218
AptCharacterInst::AptCharacterInst(AptCIH *pOwner, AptCharacter *pCharacter)
    : mpRenderItem(0), mpNativeHash(NULL)
{
    mpRenderItem    = (gpCurrentTargetSim == NULL) ? NULL : gpCurrentTargetSim->GetRenderManager()->Update_CreateItem(pOwner, pCharacter, gnCurrUpdateTick);
    mnCharInstType  = pCharacter ? pCharacter->eType : AptCharacterType_Level;

    AptCharacterInst::UpdateMovieClipInfo(mnCharInstType, &gAptMovieclipInformation, 1);

    if (mpRenderItem != NULL)
        APT_RI_INC(mpRenderItem, this, "CharacterInst");
}

/**
  \brief Destructor: deletes a native hash that was not released (asserting it was), uncounts the
         instance and drops the render item reference.
*/
// 0x83A1B9F0
AptCharacterInst::~AptCharacterInst()
{
    // This assert points out that the GC pointers were not destroyed before deleting the object.
    // It happens when the object is garbage collected (swept); minor imperfection, harmless.
#line 281
    APT_ASSERT(mpNativeHash == NULL);
    if (mpNativeHash != NULL)
    {
        delete mpNativeHash;
        mpNativeHash = NULL;
    }

    if (mpRenderItem != NULL)
        AptCharacterInst::UpdateMovieClipInfo(mpRenderItem->GetCharacterType(), &gAptMovieclipInformation, -1);
    else
        AptCharacterInst::UpdateMovieClipInfo(mnCharInstType, &gAptMovieclipInformation, -1);

    if (mpRenderItem != NULL)
        APT_RI_DEC(mpRenderItem, this, "CharacterInst");
    mpRenderItem = NULL;
}

/**
  \brief Gets a writable render item: this update tick's copy from the render tree manager, which
         replaces the instance's reference when it is a new copy.
  \return  The writable item.
*/
// 0x839F9500
AptRenderItem *AptCharacterInst::GetRenderItemWritable()
{
#line 322
    APT_ASSERT(mpRenderItem);
    AptRenderItem *pItem = gpCurrentTargetSim->GetRenderManager()->Update_GetTickItemWritable(mpRenderItem, gnCurrUpdateTick);
    if (pItem != mpRenderItem)
    {
        APT_RI_INC(pItem, this, "CharacterInst");
        APT_RI_DEC(mpRenderItem, this, "CharacterInst");
        mpRenderItem = pItem;
    }
    return pItem;
}

/**
  \brief Swaps out the render item for the passed item.
  \param pItem  The new item.
*/
// 0x839F95A8
void AptCharacterInst::SetRenderItem(AptRenderItem *pItem)
{
#line 361
    APT_ASSERT(mpRenderItem);
    if (pItem != mpRenderItem)
    {
        APT_RI_INC(pItem, this, "CharacterInst");
        APT_RI_DEC(mpRenderItem, this, "CharacterInst");
        mpRenderItem = pItem;
    }
}

/**
  \brief Moves the render data, the depth and the native hash from another instance to this one
         (the model loses its hash).
  \param pModel  The instance to move from.
*/
// 0x83A1BAC0
void AptCharacterInst::MoveRenderDataFrom(const AptCharacterInst *pModel)
{
    CopyRenderDataFrom(pModel);

    SetDepth(pModel->GetDepth());

    if (pModel->mpNativeHash != NULL)
    {
        if (mpNativeHash != NULL)
        {
            mpNativeHash->DestroyGCPointers();
            delete mpNativeHash;
        }

        mpNativeHash = pModel->mpNativeHash;

        AptCharacterInst *pTemp = (AptCharacterInst *)pModel;
        pTemp->mpNativeHash = NULL;
    }
}

/**
  \brief Copies the render data of another instance to this one.
  \param pModel  The instance to copy from.
*/
// 0x839F9638
void AptCharacterInst::CopyRenderDataFrom(const AptCharacterInst *pModel)
{
    GetRenderItemWritable()->CopyRenderDataFrom(pModel->GetRenderItem());
}

/**
  \brief Constructor: an empty display list, no frame yet, playing; the native hash gets
         MovieClip.prototype as __proto__ (class registration may replace it later).
  \param pOwner      The handle that owns the instance.
  \param pCharacter  The sprite or animation character.
*/
// 0x83A2E890
AptCharacterSpriteInstBase::AptCharacterSpriteInstBase(AptCIH *pOwner, AptCharacter *pCharacter)
    : AptCharacterInst(pOwner, pCharacter), mDisplayList()
{
    mnFrame             = -1;
    mpClipActions       = 0;
    mnGotoAnded         = 0;
    mbJustLoaded        = 1;
    mbIsPlaying         = 1;
    mnIsCustomControl   = 0;        // CustomControlState_Unknown (Apt 3.02.02)
    mnObjectClipActions = 0;        // no clip events (3.02.02 AptEventActionFlag_Invalid)

    SetNativeHash(new AptNativeHash(APT_OBJECTHASHSIZE));

    // By default __proto__ is MovieClip.prototype; AssociateInstToClass overwrites it when a class
    // is registered. This covers every movie clip derived from AptCharacterSpriteInstBase.
    AptValue *pMovieClip = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_MovieClip));
    AptValue *pPrototypeMovieClip = pMovieClip->GetNativeHashVirtual()->GetPrototype();
    GetNativeHash()->Set__Proto__(pPrototypeMovieClip);
}

/**
  \brief Destructor.
*/
// 0x83A2E9B8
AptCharacterSpriteInstBase::~AptCharacterSpriteInstBase()
{
}

/**
  \brief Returns whether the movie clip was created by script (attachMovie, duplicateMovieClip,
         createEmptyMovieClip).
  \return  true for a dynamically created clip.
*/
// 0x839ED698
bool AptCharacterSpriteInstBase::GetCreatedDynamic() const
{
    return GetRenderItemSprite()->GetCreatedDynamic();
}

/**
  \brief Sets whether the movie clip was created by script.
  \param bNewValue  The new state.
*/
// 0x839FF530
void AptCharacterSpriteInstBase::SetCreatedDynamic(bool bNewValue)
{
    GetRenderItemSpriteWritable()->SetCreatedDynamic(bNewValue);
}

/**
  \brief Destroys the dependencies of the instance (its display list's children).
*/
// 0x83A2E4F8
void AptCharacterSpriteInstBase::PreDestroy()
{
    mDisplayList.PreDestroy();
}

/**
  \brief Binds the text field to its variable: a $-string is shown as is; otherwise the variable
         is looked up on the nearest sprite (or the top of the display list chain) and its value
         shown, or created with the field's initial text when it is undefined.
  \param pParent  The handle the text field is on.
*/
// 0x83A37418
void AptCharacterTextInst::SetText(AptCIH *const pParent)
{
    const EAStringC &varValue = GetVarValueConst();
    if (varValue.IsEmpty())
    {
        return;
    }

    if (varValue.c_str()[0] == '$')
    {
        SetTextValue(varValue);     // localized strings still set the text value (to the $ string)
        return;
    }

    // The text is associated with a variable: find the movie clip it lives on.
    AptCIH *pLocalParent = pParent;

    while (pLocalParent && !pLocalParent->IsSpriteInstBase())
    {
        if (pLocalParent->GetDisplayListParent() == NULL)
        {
            break;
        }
        pLocalParent = pLocalParent->GetDisplayListParent();
    }

    AptValue *pValue = gAptActionInterpreter.getVariable(pLocalParent, NULL, &varValue);
    if (pValue->isUndefined())
    {
        // The variable does not exist (or holds undefined; the two cannot be told apart):
        // create it with the field's initial text.
        AptString *pString = AptString::Create();
        *pString->GetInternalString() = (GetCharacterConst()->text.szInitialText != NULL) ? GetCharacterConst()->text.szInitialText : "";

        SetTextValue(*pString->GetInternalString());
        if (gAptActionInterpreter.setVariable(pLocalParent, NULL, &varValue, pString) == false)
        {
            // The variable could not be set: nobody keeps the string, the deferred release frees it.
        }
    }
    else
    {
        // The variable is defined: show its value.
        pValue->toString(GetTextValueWritable());
    }
}

/**
  \brief Updates the text field from its variable (not for $-strings); marks the field for a
         forced update when the text changed.
  \param pParent  The handle the text field is on.
*/
// 0x83A375E8
void AptCharacterTextInst::UpdateText(AptCIH *const pParent)
{
    const EAStringC &varValue = GetVarValueConst();

    if (varValue.IsEmpty())
    {
        return;
    }

    if (varValue.c_str()[0] == '$')
    {
        return;
    }

    // The text is associated with a variable: find the movie clip it lives on.
    EAStringC strNewText;
    AptCIH *pLocalParent = pParent;

    while (pLocalParent && !pLocalParent->IsSpriteInstBase())
    {
        if (pLocalParent->GetDisplayListParent() == NULL)
        {
            break;
        }
        pLocalParent = pLocalParent->GetDisplayListParent();
    }

    AptValue *pValue = gAptActionInterpreter.getVariable(pLocalParent, NULL, &varValue);
#line 742
    APT_ASSERT(pValue != NULL);

    if (pValue->isUndefined())          // an undefined variable shows the initial text
    {
        if (GetCharacterConst()->text.szInitialText)
        {
            strNewText = GetCharacterConst()->text.szInitialText;
        }
        else
        {
            strNewText = "";
        }
    }
    else
    {
        pValue->toString(strNewText);
    }

    if (GetTextValueConst() != strNewText)
    {
        // The text is different: update it.
        SetTextValue(strNewText);

        ClearStateFlags(APT_TEXTFIELD_NONE);
        SetStateFlags(APT_TEXTFIELD_FUPDATE);
    }
}

/**
  \brief Constructor. The cached properties are not cleared in this version.
  \param pOwner      The handle that owns the instance.
  \param pCharacter  The text character.
*/
// 0x83A20328
AptCharacterTextInst::AptCharacterTextInst(AptCIH *pOwner, AptCharacter *pCharacter)
    : AptCharacterInst(pOwner, pCharacter)
{
}

/**
  \brief Destructor.
*/
// 0x83A1BB70
AptCharacterTextInst::~AptCharacterTextInst()
{
}
