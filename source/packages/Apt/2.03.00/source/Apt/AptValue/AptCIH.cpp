// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptCIH: the character instance handle. The movie clip natives (gotoAndPlay, attachMovie,
/// getBounds ...), the handle's life cycle (creation, removal, clearing, GC references), the
/// ActionScript properties (objectMemberLookup / objectMemberSet, the procedural properties),
/// clip events and ticking, the generalised display list processes, masks, and the characters of
/// dynamically created text fields and movie clips (AptCharacterHelper).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions); Apt 3.02.02 AptCIH.cpp is the model and gives the
/// definition order (the binary's assert lines rise in that order, and the natives' psMethod_*
/// pointers lie in .bss in this order). Asserts sit on the binary's lines (#line). Version 2.03
/// differences from 3.02.02: no buttons, mouse, blend modes, filters, 3D or debugger; the handle
/// can be drawn from a prerasterized texture; the dirty and generalised-process flags are kept on
/// the handle; the native helpers differ where noted.

#include <float.h>
#include <string.h>
#include <stdio.h>

#include "_Apt.h"
#include "_AptValue.h"
#include "_AptLoad.h"
#include "AptTarget.h"
#include "AptAnimationTarget.h"
#include "AptRenderTree.h"
#include "AptRenderItem.h"
#include "AptCharacter/AptCharacter.h"
#include "AptCharacterInst.h"
#include "AptValue/AptCIH.h"
#include "AptValue/aptstring.h"
#include "AptValue/aptinteger.h"
#include "AptValue/aptfloat.h"
#include "AptValue/aptboolean.h"
#include "AptObject/AptObject.h"
#include "AptObject/AptTextFormat.h"
#include "AptObject/AptGlobalObject.h"
#include "AptObject/AptNativeFunction.h"
#include "Display/AptDisplayList.h"
#include "Display/AptDisplayListState.h"
#include "Display/AptRenderingContext.h"
#include "string/StringPool.h"
#include "TextFormat.h"
#include "AptGC.h"
#include "AptValue/AptValueVector.h"
#include "AptValue/AptTextMembers.h"
#include "AptSpriteMembersConsts.h"
#include "AptObject/AptScriptFunction.h"

#include "AptCIH.inl"

unsigned int (*AptCIH::sCIHProcessCb)(AptCIH *pCIH, void *pVoid) = NULL;
unsigned int (*AptCIH::sCIHProcessCb1)(AptCIH *pCIH, void *pVoid) = NULL;
unsigned int (*AptCIH::sCIHProcessCb2)(AptCIH *pCIH, void *pVoid) = NULL;
bool AptCIH::bEarlyReturn = true;       // default is set to true as we do want to return early
int AptCIH::nTreeDepth = 0;

int AptCIH::sEmptyAssetString = -1;
#define TODEGREES           57.2957795f
#define TORADIANS           0.01745329f

/// The clip events a movie clip can have handlers for, and their handler names. Accessed from
/// other files (AptAnimationTarget.cpp), so not static. This version has no mouse events.
ClipEventType _aClipEvents[] =
{
    { AptEventActionFlag_EnterFrame,        SC_onEnterFrame },
    { AptEventActionFlag_KeyUp,             SC_onKeyUp },
    { AptEventActionFlag_KeyDown,           SC_onKeyDown },
    { AptEventActionFlag_OnLoad,            SC_onLoad },
    { AptEventActionFlag_Unload,            SC_onUnload },
    { AptEventActionFlag_Data,              SC_onData },
};
#define APTACTION_CLIP_EVENT_ARRAY_SIZE   6

/**
  \brief Destructor: asserts the character instance is gone and that no delayed release still
         refers to the handle, and frees the rotation cache.
*/
// 0x83A09AF0
AptCIH::~AptCIH()
{
#line 135
    APT_ASSERT(mpCharacterInst == NULL);

    int nDelayedListSize = AptAnimationTarget::GetDelayedReleaseListSize();
    AptCIH **pDelayedReleaseList = AptAnimationTarget::GetDelayedReleaseList();
    for (int i = 0; i < nDelayedListSize; i++)
    {
        if (pDelayedReleaseList[i] == this)
        {
#line 144
            APT_ASSERT(0 && "Deleting a CIH with references!");
        }
    }

    if (fRot)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(fRot, sizeof(float));
    }
}

/**
  \brief The gotoAndPlay / gotoAndStop of ActionScript: jumps to a frame number or label and sets
         the playing state.
  \param pThis    The movie clip.
  \param nParams  The number of parameters on the stack (the frame).
  \param bPlay    Nonzero for gotoAndPlay.
  \return         undefined.
*/
// 0x83A40A10
AptValue *AptCIH::_gotoAndX(AptValue *pThis, int nParams, int bPlay)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pFrame = gAptActionInterpreter.stackAt(0);
    int nFrame;

    if (pThis->c_cih()->IsLevelInst()) return gpUndefinedValue;

    if (pFrame->isString())
    {
        nFrame = pThis->c_cih()->GetSpriteInstBase()->GetCharacterConst()->sprite.movie.labelToFrame(pFrame->c_string()->GetInternalString()) + 1;
    }
    else
    {
        nFrame = pFrame->toInteger();
    }

    // A gotoAndPlay to a frame < 0, or to a label which isn't defined, must not reset the
    // playing state.
    if (nFrame - 1 >= 0)
    {
        pThis->c_cih()->jumpToFrame(nFrame - 1);
        pThis->c_cih()->SetIsPlaying(bPlay ? 1 : 0);
    }
    return gpUndefinedValue;
}

/**
  \brief TextField.setTextFormat: copies the settings of a TextFormat object to the text field
         (the field gets its own TextFormat on first use) and marks what changed.
  \return  undefined.
*/
// 0x83A18C98
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, setTextFormat)
{
    if (nParams > 3)
    {
        return gpUndefinedValue;
    }
    AptValue *pParam = gAptActionInterpreter.stackAt(0);

    if (pParam->getIsDefined() && pParam->isTextFormat())
    {
        AptCharacterTextInst *pTextInst = pThis->c_cih()->GetDynamicTextInst();
        AptTextFormat *pTextFormat = pParam->c_textformat();

        // Keep the font style set so far before the copy overwrites it.
        unsigned int nTempFontStyle;

        // Create a new TextFormat object, or copy it to the text instance.
        if (pTextInst->GetTextFormatConst() == NULL)
        {
            pTextInst->SetTextFormat(new TextFormat(pTextFormat->GetTextFormat()));
            nTempFontStyle = pTextInst->GetTextFormatConst()->nFontStyle | pTextFormat->GetTextFormat()->nFontStyle;
        }
        else
        {
            nTempFontStyle = pTextInst->GetTextFormatConst()->nFontStyle | pTextFormat->GetTextFormat()->nFontStyle;
            pTextInst->GetTextFormatWritable()->copyTextFormatObj(pTextFormat->GetTextFormat());
        }

        pTextInst->GetTextFormatWritable()->nFontStyle = nTempFontStyle;

        // Update the font name in the text format object so it is passed back to the auxiliary
        // libraries.
        if (pTextFormat->GetTextFormat()->pFontName.IsEmpty() == false)
        {
            pTextInst->GetTextFormatWritable()->pFontName = pTextFormat->GetTextFormat()->pFontName;
        }

        // This version only flags the changes: the colour, size and alignment are not compared
        // with the field's, and the colour is not copied to the field.
        if (pTextFormat->GetTextFormat()->nColor != -1)
        {
            pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
            pTextInst->SetStateFlags(APT_TEXTFIELD_FONTSIZE | APT_TEXTFIELD_TEXTCOLOR);
        }
        if (pTextFormat->GetTextFormat()->fSize != -1)
        {
            if (pTextFormat->GetTextFormat()->fSize <= 0)           // a font size of zero becomes one
            {
                pTextFormat->GetTextFormat()->fSize = 1.f;
            }

            pTextInst->SetFontSize(pTextFormat->GetTextFormat()->fSize);
            pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
            pTextInst->SetStateFlags(APT_TEXTFIELD_FONTSIZE | APT_TEXTFIELD_DIRTY);
        }
        if (pTextFormat->GetTextFormat()->eAlignment != AptStringAlignment_None)
        {
            pTextInst->SetAlignment(pTextFormat->GetTextFormat()->eAlignment);
            pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
            pTextInst->SetStateFlags(APT_TEXTFIELD_ALIGNCHANGE | APT_TEXTFIELD_DIRTY);
        }
        if (pTextFormat->GetTextFormat()->nColor != -1)
        {
            pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
            pTextInst->SetStateFlags(APT_TEXTFIELD_TEXTCOLOR);
        }
    }
    return gpUndefinedValue;
}

/**
  \brief Sets the character instance (a level instance when NULL); the old one is destroyed after
         the new one is set (its render data moved over if asked), and an animation's timers are
         removed.
  \param pData                 The new character instance, or NULL.
  \param bMoveDataFromCurrent  true to move the old instance's render data to the new one.
*/
// 0x83A2F930
void AptCIH::SetCharacterInst(AptCharacterInst *pData, bool bMoveDataFromCurrent)
{
    if (pData == NULL)      // lets create level inst for this.
    {
        pData = AptCharacterInst::CreateCharacterInst(NULL, NULL);
#line 322
        APT_ASSERT(pData != NULL);
    }

    if (pData != mpCharacterInst)
    {
        // Set the new one before deleting the old one.
        AptCharacterInst *pOldCharInst = mpCharacterInst;
        mpCharacterInst = pData;

        if (pOldCharInst != NULL)
        {
            // If we are going to or from a level inst, store off render info.
            if (bMoveDataFromCurrent)
                mpCharacterInst->MoveRenderDataFrom(pOldCharInst);

            // Timers are not cleared when a movie is unloaded via loadMovie: clear them here.
            if (IsAnimationInst())
            {
                gpCurrentTargetSim->GetAnimationTarget()->RemoveTimerFunctions(this);
            }

            pOldCharInst->DestroyGCPointers();
            delete pOldCharInst;
        }

        // the new character inst (and its render item) need to be updated.
        AptCharacterInst::ItemMoved(this);
    }
}

/**
  \brief TextField.getNewTextFormat: a TextFormat object with the field's settings (the field
         gets an empty TextFormat first if it has none).
  \return  The new TextFormat object, or undefined when parameters are passed.
*/
// 0x83A252C8
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, getNewTextFormat)
{
    if (nParams > 0)
    {
        return gpUndefinedValue;
    }

    AptTextFormat *pTextFormatObj;

    if (pThis->c_cih()->GetDynamicTextInst()->GetTextFormatConst() == NULL)
    {
        pThis->c_cih()->GetDynamicTextInst()->SetTextFormat(new TextFormat(gpUndefinedValue, -1.0f, 0xFFFFFFFFu, -1, -1, -1, 0, 0, gpUndefinedValue, -1, -1, -1, -1));
    }

    pTextFormatObj = new AptTextFormat(pThis->c_cih()->GetDynamicTextInst()->GetTextFormatConst());

    if (pTextFormatObj->GetTextFormat()->nColor == -1)
    {
        pTextFormatObj->GetTextFormat()->nColor = pThis->c_cih()->GetDynamicTextInst()->GetTextColor();
    }

    AptCharacterAnimation *pAnim = &pThis->c_cih()->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation;

    if ((pThis->c_cih()->GetDynamicTextInst()->GetCharacterConst()->text.nFontID < pAnim->nCharacters) &&
        (pThis->c_cih()->GetDynamicTextInst()->GetCharacterConst()->text.nFontID != -1) &&
        (pAnim->apCharacters[pThis->c_cih()->GetDynamicTextInst()->GetCharacterConst()->text.nFontID]->eType == AptCharacterType_Font))
    {
        pTextFormatObj->GetTextFormat()->pFontName = pAnim->apCharacters[pThis->c_cih()->GetDynamicTextInst()->GetCharacterConst()->text.nFontID]->font.szName;
    }
    else
    {
        pTextFormatObj->GetTextFormat()->pFontName = "";
    }

    pTextFormatObj->GetTextFormat()->eAlignment = pThis->c_cih()->GetDynamicTextInst()->GetAlignment();
    pTextFormatObj->GetTextFormat()->fSize      = pThis->c_cih()->GetDynamicTextInst()->GetFontSize();
    return pTextFormatObj;
}

/**
  \brief TextField.getTextFormat: a TextFormat object with the field's settings, every style
         flag marked as set.
  \return  The new TextFormat object, or undefined for more than two parameters.
*/
// 0x83A25650
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, getTextFormat)
{
    if (nParams > 2)
    {
        return gpUndefinedValue;
    }

    AptTextFormat *pTextFormatObj = new AptTextFormat(gpUndefinedValue, 0.0f, 0xFFFFFFFFu, false, false, false, 0, 0, AptBoolean::Create(true), 0, 0, 0, 0);

    if (pThis->c_cih()->GetDynamicTextInst()->GetTextFormatConst() == NULL)
    {
        pThis->c_cih()->GetDynamicTextInst()->SetTextFormat(new TextFormat(gpUndefinedValue, -1.0f, 0xFFFFFFFFu, -1, -1, -1, 0, 0, gpUndefinedValue, -1, -1, -1, -1));
    }

    pTextFormatObj->GetTextFormat()->copyTextFormatObj(pThis->c_cih()->GetDynamicTextInst()->GetTextFormatConst());
    TextFormat *texFormat = pTextFormatObj->GetTextFormat();

    if ((texFormat->nFontStyle & AptFontStyle_isItalicSet) != AptFontStyle_isItalicSet)
    {
        texFormat->nFontStyle |= AptFontStyle_isItalicSet;
    }
    if ((texFormat->nFontStyle & AptFontStyle_isUnderlineSet) != AptFontStyle_isUnderlineSet)
    {
        texFormat->nFontStyle |= AptFontStyle_isUnderlineSet;
    }
    if ((texFormat->nFontStyle & AptFontStyle_isBoldSet) != AptFontStyle_isBoldSet)
    {
        texFormat->nFontStyle |= AptFontStyle_isBoldSet;
    }

    if (texFormat->nColor == -1)
    {
        texFormat->nColor = pThis->c_cih()->GetDynamicTextInst()->GetTextColor() & 0xffffff;
    }

    AptCharacterAnimation *pAnim = &pThis->c_cih()->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation;

    if ((pThis->c_cih()->GetDynamicTextInst()->GetCharacterConst()->text.nFontID < pAnim->nCharacters) &&
        (pThis->c_cih()->GetDynamicTextInst()->GetCharacterConst()->text.nFontID != -1) &&
        (pAnim->apCharacters[pThis->c_cih()->GetDynamicTextInst()->GetCharacterConst()->text.nFontID]->eType == AptCharacterType_Font))
    {
        texFormat->pFontName = pAnim->apCharacters[pThis->c_cih()->GetDynamicTextInst()->GetCharacterConst()->text.nFontID]->font.szName;
    }
    else
    {
        texFormat->pFontName = "";
    }

    texFormat->eAlignment = pThis->c_cih()->GetDynamicTextInst()->GetAlignment();
    texFormat->fSize      = pThis->c_cih()->GetDynamicTextInst()->GetFontSize();
    return pTextFormatObj;
}

/**
  \brief MovieClip.localToGlobal: converts the x and y members of the object passed from the
         movie clip's coordinates to the stage's.
  \return  undefined.
*/
// 0x83A1DBB0
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, localToGlobal)
{
#line 489
    APT_ASSERT(nParams < 2);                // only 1 parameter

    if (nParams > 0)
    {
        AptValue *pParam = gAptActionInterpreter.stackAt(0);    // Get parameter from stack
        AptObject *pObject = pParam->c_object();

        EAStringC xCoordinate = "x", yCoordinate = "y";

        // This version takes the members as floats without checking them.
        AptValue *pX = pObject->Lookup(&xCoordinate);
        AptValue *pY = pObject->Lookup(&yCoordinate);

        // This is the matrix for the object passed in, in local space.
        AptMatrix coords;
        coords.tx = pX->c_float()->GetFloat();
        coords.ty = pY->c_float()->GetFloat();

        // Transform it by the movie clip and its parents up to the stage.
        for (const AptCIH *pCur = pThis->c_cih(); pCur != NULL; pCur = pCur->GetDisplayListParent())
        {
            gpRenderingContext->multMatrix(pCur->GetPositionMatrixConst(), &coords, &coords);
        }

        // Set the global coords in the return object.
        pX = AptFloat::Create(coords.tx);
        pObject->Set(&xCoordinate, pX);
        pY = AptFloat::Create(coords.ty);
        pObject->Set(&yCoordinate, pY);
    }
    return gpUndefinedValue;
}

// 0x83A40B30
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, gotoAndStop)
{
    return AptCIH::_gotoAndX(pThis, nParams, 0);
}

// 0x83A40B38
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, gotoAndPlay)
{
    return AptCIH::_gotoAndX(pThis, nParams, 1);
}

/**
  \brief Finds a symbol to attach in the movie libraries: the exports of the instance's movie
         (giving the symbol the movie's file if it has none), then, if asked, its imports, then
         the parents' movies (imports included).
  \param pThis           The instance whose movie is searched first.
  \param sIDName         The symbol name.
  \param bSearchImports  true to search the imports of the first movie too.
  \return                The character, or NULL.
*/
// 0x83A287A0
AptCharacter *findCharacterInLibrary(AptCIH *pThis, EAStringC *sIDName, bool bSearchImports)
{
    int i;
    const AptCharacter *pCharacter = pThis->GetCharacterInst()->GetCharacterConst();
    AptCharacterAnimation *pAnim = &pCharacter->pParentAnim->animation;      // Get parent Animation
    for (i = 0; i < pAnim->nExports; i++)                                    // Search export items
    {
        if (sIDName->EqualNoCase(pAnim->aExports[i].szName))
        {
            AptCharacter *pRetValue = pAnim->apCharacters[pAnim->aExports[i].nID];
            if (pRetValue->m_pAnimFile.pData == NULL)
            {
                pRetValue->m_pAnimFile = pCharacter->m_pAnimFile;
            }
            return pRetValue;                                                // item found, return
        }
    }

    if (bSearchImports)
    {
        // Imported libraries' symbols can be attached too.
        for (i = 0; i < pAnim->nImports; i++)
        {
            if (sIDName->EqualNoCase(pAnim->aImports[i].szName))
            {
                return pAnim->apCharacters[pAnim->aImports[i].nID];
            }
        }
    }

    AptCIH *pThispParent = pThis->c_cih()->GetDisplayListParent();
    if (pThispParent)                                                        // If parent animation is valid, search it
    {
        // only search imports on first level, not parent level
        return findCharacterInLibrary(pThispParent, sIDName, true);
    }
    return NULL;                                                             // Nothing found, return NULL
}

/**
  \brief MovieClip.attachMovie(idName, newName, depth[, initObject]): attaches a library symbol
         (looked up from the parent when the clip itself was created dynamically).
  \return  The new instance, or undefined.
*/
// 0x83A40B40
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, attachMovie)
{
    AptValue *pIDName = gAptActionInterpreter.stackAt(0);
    AptValue *pTargetName = gAptActionInterpreter.stackAt(1);
    AptValue *pDepth = gAptActionInterpreter.stackAt(2);
    AptValue *pInitObject = (nParams >= 4) ? gAptActionInterpreter.stackAt(3) : NULL;

    EAStringC sIDName;
    pIDName->toString(sIDName);

    AptCharacter *pNewCharacter = 0;
    AptCIH *pCurCIH = pThis->c_cih();
    if (pCurCIH->GetSpriteInstBase()->GetCreatedDynamic() == true)
    {
        pCurCIH = pCurCIH->GetDisplayListParent();
    }
    pNewCharacter = findCharacterInLibrary(pCurCIH, &sIDName, true);     // search for the character

    if (!pNewCharacter)
    {
        AptDebuggerPrint(kAptDebugMsgDebugLvl, "Trying to attachMovie: '%s' could not be found.\n", sIDName.c_str());
    }
    else
    {
        EAStringC sBuf;
        pTargetName->toString(sBuf);
        AptCIH *pParentCIH = pThis->c_cih();

        AptCIH *pInserted = pParentCIH->InsertChild(pThis->c_cih(), pNewCharacter, pDepth->toInteger() + AptDisplayList::BASE_MOVIE_DEPTH, &sBuf, pInitObject);
        gpCurrentTargetSim->GetAnimationTarget()->TickNewInsts();

        if (pInserted)
        {
            return pInserted;
        }

        AptDebuggerPrint(kAptDebugMsgDebugLvl, "MovieClip instance not found after Attach Movie\n");
        AptDebuggerPrint(kAptDebugMsgDebugLvl, "Attaching: Item \'%s\' as \'%s\'.\n", sIDName.c_str(), sBuf.c_str());
#line 671
        APT_ASSERT(false && "attachMovie Failed see TTL for more info.");
    }

    return gpUndefinedValue;
}

/**
  \brief MovieClip.loadMovie(url): loads a movie into the clip. Only empty names and names ending
         in ".swf" (any case) are loaded; the extension is dropped from the file name.
  \return  undefined.
*/
// 0x83A38548
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, loadMovie)
{
    AptValue *pNewMovie = gAptActionInterpreter.stackAt(0);
#line 698
    APT_ASSERT(nParams == 1);

    EAStringC sMovieName;
    pNewMovie->toString(sMovieName);

    const int nLength = sMovieName.Size();
    const char *szMovieName = sMovieName.c_str();
    if (nLength == 0 ||
        ((szMovieName[nLength - 1] == 'f' || szMovieName[nLength - 1] == 'F') &&
         (szMovieName[nLength - 2] == 'w' || szMovieName[nLength - 2] == 'W') &&
         (szMovieName[nLength - 3] == 's' || szMovieName[nLength - 3] == 'S') &&
         szMovieName[nLength - 4] == '.'))
    {
        EAStringC sBuf = sMovieName;
        if (nLength >= 4)
        {
            sBuf.Delete(nLength - 4, 4);
        }

        // try to convert to a full path if possible
        AptActionInterpreter::getName(pThis->c_cih(), sMovieName);

        gpCurrentTargetSim->GetLinker()->Load(sBuf, sMovieName);
    }

    return gpUndefinedValue;
}

/**
  \brief MovieClip.unloadMovie(): unloads the clip's movie; the clip stays in the display list.
  \return  undefined.
*/
// 0x83A386D8
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, unloadMovie)
{
#line 743
    APT_ASSERT(nParams == 0);
    AptCIH *pCIH = pThis->c_cih();

    EAStringC sBuf;
    AptActionInterpreter::getName(pCIH, sBuf);
    gpCurrentTargetSim->GetLinker()->Load(EAStringC(""), sBuf);

    return gpUndefinedValue;
}

/**
  \brief MovieClip.duplicateMovieClip(newName, depth[, initObject]).
  \return  The new instance (or what the interpreter's clone returns).
*/
// 0x83A41C10
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, duplicateMovieClip)
{
    AptValue *pTarget = gAptActionInterpreter.stackAt(0);
    AptValue *pDepth = gAptActionInterpreter.stackAt(1);
    AptValue *pInitObject = (nParams >= 3) ? gAptActionInterpreter.stackAt(2) : NULL;
    int nDepthInt;

    nDepthInt = pDepth->toInteger();
    AptValue *pRef = gAptActionInterpreter._doCloneSprite(pThis->c_cih(), NULL, pThis->c_cih(), pTarget,
                                                          nDepthInt + AptDisplayList::BASE_MOVIE_DEPTH, pInitObject);
    return pRef;
}

/**
  \brief MovieClip.removeMovieClip(): removes a clip created by script from its parent.
  \return  undefined.
*/
// 0x83A3BC58
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, removeMovieClip)
{
    AptValue *pObject = NULL;
    gAptActionInterpreter.valueToObject(pThis->c_cih(), NULL, pThis->c_cih(), &pObject);
    if (pObject && pObject->isCIH())
    {
        AptCIH *pCIH = pObject->c_cih();
        AptCharacterSpriteInstBase *pParentInst = pCIH->GetDisplayListParent()->GetSpriteInstBase();
        pParentInst->mDisplayList.removeClonedObject(pCIH);
    }
    return gpUndefinedValue;
}

/**
  \brief TextField.removeTextField(): removes a field created by script from its parent.
  \return  undefined.
*/
// 0x83A3BD48
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, removeTextField)
{
    AptValue *pObject = NULL;
    gAptActionInterpreter.valueToObject(pThis->c_cih(), NULL, pThis->c_cih(), &pObject);
    if (pObject && pObject->isCIH())
    {
        AptCIH *pCIH = pObject->c_cih();
        AptCharacterSpriteInstBase *pParentInst = pCIH->GetDisplayListParent()->GetSpriteInstBase();
        pParentInst->mDisplayList.removeClonedObject(pCIH);
    }
    return gpUndefinedValue;
}

/**
  \brief MovieClip.createTextField(name, depth, x, y, width, height): a dynamic text field, visible
         and flagged for a forced update.
  \return  undefined.
*/
// 0x83A3EBD0
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, createTextField)
{
    if (nParams != 6)
        return gpUndefinedValue;
    AptValue *pInstName = gAptActionInterpreter.stackAt(0);
    AptValue *pDepth = gAptActionInterpreter.stackAt(1);
    AptValue *pX = gAptActionInterpreter.stackAt(2);
    AptValue *pY = gAptActionInterpreter.stackAt(3);
    AptValue *pWidth = gAptActionInterpreter.stackAt(4);
    AptValue *pHeight = gAptActionInterpreter.stackAt(5);

    int nDepth;
    float fX, fY, fWidth, fHeight;

    nDepth = pDepth->toInteger();
    fX = pX->toFloat();
    fY = pY->toFloat();
    fWidth = pWidth->toFloat();
    fHeight = pHeight->toFloat();

    EAStringC sInstName;
    pInstName->toString(sInstName);
    AptCIH *pSourceCIH = pThis->c_cih();

    AptCIH *pNewText = pSourceCIH->InsertChild(NULL, AptCharacterHelper::GetAptTextCharacter(), nDepth + AptDisplayList::BASE_MOVIE_DEPTH, &sInstName, NULL);

    // The new text instance is created dynamically, so its character is deleted with it.
    if (pNewText->IsDynamicTextInst())
    {
        AptCharacterTextInst *pTextInst = pNewText->GetDynamicTextInst();
        pTextInst->SetCreatedDynamic(true);
        pTextInst->SetIsVisible(true);

        // ensure the dynamic text field is handled correctly
        pTextInst->SetStateFlags(APT_TEXTFIELD_FUPDATE | APT_TEXTFIELD_DIRTY);

        pNewText->SetProceduralProperty(AptProceduralProperty_X, fX + 2.f);
        pNewText->SetProceduralProperty(AptProceduralProperty_Y, fY + 2.f);

        pTextInst->GetBoundsWritable().fRight = pTextInst->GetBoundsWritable().fLeft + fWidth;
        pTextInst->GetBoundsWritable().fBottom = pTextInst->GetBoundsWritable().fTop + fHeight;
    }

    return gpUndefinedValue;
}

/**
  \brief MovieClip.getDepth(): the depth as Flash numbers it (based off -16384).
  \return  The depth, or undefined.
*/
// 0x83A09CF0
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, getDepth)
{
    if (pThis->isCIH())
    {
        return AptInteger::Create(pThis->c_cih()->GetDepth() - AptDisplayList::BASE_MOVIE_DEPTH);
    }

    return gpUndefinedValue;
}

/**
  \brief MovieClip.swapDepths(target): swaps with another instance (by reference, name or depth)
         or moves to an empty depth.
  \return  undefined.
*/
// 0x83A25AA8
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, swapDepths)
{
    if (nParams != 1 && pThis->isCIH())
        return gpUndefinedValue;

    AptCIH *pThisInst = pThis->c_cih();
    AptValue *pTarget = gAptActionInterpreter.stackAt(0);

    AptCIH *pTargetCIH = NULL;
    if (pTarget->isCIH())
        pTargetCIH = pTarget->c_cih();
    else if (pTarget->isString())       // parameter is a target name and not a depth
    {
        // search on name in parents display list
        EAStringC sInstName;
        pTarget->toString(sInstName);

        pThisInst->GetDisplayListParent()->GetSpriteInstBase()->mDisplayList.pState->findInst(0, &sInstName, &pTargetCIH);
    }
    else if (pTarget->isInteger() || pTarget->isFloat()) // parameter is a depth number and not target string.
    {
        int targetDepth = pTarget->toInteger() + AptDisplayList::BASE_MOVIE_DEPTH; // re-normalize to a zero based index

        // If the inst is already at that depth, then there is nothing to do.
        if (targetDepth == pThisInst->GetDepth())
            return gpUndefinedValue;

        // search for depth number in parents display list
        pThisInst->GetDisplayListParent()->GetSpriteInstBase()->mDisplayList.pState->findInst(targetDepth, NULL, &pTargetCIH);
    }

    // Don't swap if the target isn't valid, and don't swap with yourself.
    if (pTargetCIH && (pTargetCIH->getIsDefined()) && pTargetCIH != pThisInst)
    {
        // the target movie clip is defined and in the parent's display list: swap the depths.
        AptDisplayListState *pState = pThisInst->GetDisplayListParent()->GetDisplayListState();
        if (pState == NULL)
        {
#line 993
            APT_ASSERT(false && "Attempting to operate on Display list of object with none!");
            return gpUndefinedValue;
        }
        pState->swapDepths(pTargetCIH, pThisInst);
    }
    else if (pTarget->isInteger() || pTarget->isFloat())
    {
        // no movie clip at the given depth: move this one there.
        pThisInst->GetDisplayListParent()->GetSpriteInstBase()->mDisplayList.pState->ChangeDepth(pTarget->toInteger() + AptDisplayList::BASE_MOVIE_DEPTH, pThisInst);
    }

    return gpUndefinedValue;
}

/**
  \brief MovieClip.setMask(mask): sets a defined movie clip as the clip's mask.
  \return  undefined.
*/
// 0x83A214B0
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, setMask)
{
    if (nParams != 1 && pThis->isCIH())
        return gpUndefinedValue;

    AptCIH *pThisInst = pThis->c_cih();
    AptValue *pTarget = gAptActionInterpreter.stackAt(0);

    // This version cannot remove a mask through setMask: only a defined clip is set.
    if (pTarget->isCIH())
    {
        AptCIH *pTargetCIH = pTarget->c_cih();
        if (pTargetCIH && pTargetCIH->getIsDefined())
        {
            pThisInst->SetMask(pTargetCIH);
        }
    }

    return gpUndefinedValue;
}

/**
  \brief MovieClip.getBounds([targetCoordinateSpace]): the clip's bounds as an object
         {xMin, xMax, yMin, yMax}. This version only subtracts the translation of the target
         space's matrix (rotation and scale are not taken into account).
  \return  The bounds object, or undefined.
*/
// 0x83A1DDB0
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, getBounds)
{
    if (nParams > 1)
        return gpUndefinedValue;

    AptCIH *pTargetSpace = pThis->c_cih();                          // default target space is local coords
    AptRect rect;

    if (nParams == 1)
    {
        AptValue *pNewSpace = gAptActionInterpreter.stackAt(0);     // get targetCoordinateSpace
        if (pNewSpace->isUndefined())
            return gpUndefinedValue;
        pTargetSpace = pNewSpace->c_cih();
    }
    AptObject *pObject = new AptObject(AptVFT_Object);              // create new bounds obj

    const AptMatrix *pMatrix = pTargetSpace->GetPositionMatrixConst();
    pThis->c_cih()->GetBoundingRect(&rect);
    rect.fRight  -= pMatrix->tx;
    rect.fLeft   -= pMatrix->tx;
    rect.fTop    -= pMatrix->ty;
    rect.fBottom -= pMatrix->ty;

    AptFloat *pXMax = AptFloat::Create(rect.fRight);
    pObject->Set(StringPool::GetString(SC_xMax), pXMax);
    AptFloat *pXMin = AptFloat::Create(rect.fLeft);
    pObject->Set(StringPool::GetString(SC_xMin), pXMin);
    AptFloat *pYMax = AptFloat::Create(rect.fBottom);
    pObject->Set(StringPool::GetString(SC_yMax), pYMax);
    AptFloat *pYMin = AptFloat::Create(rect.fTop);
    pObject->Set(StringPool::GetString(SC_yMin), pYMin);
    return pObject;
}

/**
  \brief MovieClip.startDrag(): not supported in this version (no mouse); it only adds a
         reference to the clip, which is never released (binary behaviour, kept).
  \return  undefined.
*/
// 0x839E7C40
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, startDrag)
{
    _APT_INC(pThis);
    return gpUndefinedValue;
}

/**
  \brief MovieClip.hitTest(target) or hitTest(x, y[, shapeFlag]): bounding box tests; with the
         shape flag the game's pfnPointHitTest decides.
  \return  1 for a hit, else 0.
*/
// 0x83A09D98
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, hitTest)
{
    if (nParams == 1)
    {
        // This case is hitTest for MovieClip to MovieClip
        AptValue *pValue = gAptActionInterpreter.stackAt(0);
        if (pValue->isCIH(true))
        {
            AptCIH *pTarget = pValue->c_cih();
            AptRect thisRect;
            AptRect targetRect;
            pThis->c_cih()->GetBoundingRect(&thisRect);
            pTarget->GetBoundingRect(&targetRect);
            // To overlap, each side of the target must be less (left, top) or greater (right,
            // bottom) than its opposite side of this clip.
            if (targetRect.fLeft   <= thisRect.fRight && targetRect.fRight >= thisRect.fLeft &&
                targetRect.fBottom >= thisRect.fTop   && targetRect.fTop   <= thisRect.fBottom)
            {
                return AptInteger::Create(1);
            }
        }
    }
    else if (nParams > 1)
    {
        // This case is for point in MovieClip hitTest
        float fX, fY;
        int bShapeHitTest = 0;
        fX = gAptActionInterpreter.stackAt(0)->toFloat();
        fY = gAptActionInterpreter.stackAt(1)->toFloat();

        if (nParams > 2)
        {
            bShapeHitTest = gAptActionInterpreter.stackAt(2)->toInteger();
        }

        if (bShapeHitTest)
        {
            // The shape test is up to the game. This version passes the shape flag where 3.02.02
            // passes the clip (binary behaviour, kept).
#line 1222
            APT_ASSERT(gAptFuncs.pfnPointHitTest);
            return AptInteger::Create(gAptFuncs.pfnPointHitTest(fX, fY, (void *)bShapeHitTest));
        }
        else
        {
            AptRect rect;
            pThis->c_cih()->GetBoundingRect(&rect);
            if (fX >= rect.fLeft && fX <= rect.fRight && fY >= rect.fTop && fY <= rect.fBottom)
            {
                return AptInteger::Create(1);
            }
        }
    }
    return AptInteger::Create(0);
}

/**
  \brief MovieClip.createEmptyMovieClip(name, depth): an empty movie clip created by script.
  \return  The new instance, or undefined.
*/
// 0x83A3EE10
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, createEmptyMovieClip)
{
    if (nParams != 2)
        return gpUndefinedValue;

    AptValue *pInstName = gAptActionInterpreter.stackAt(0);
    AptValue *pDepth = gAptActionInterpreter.stackAt(1);
    int nDepth;

    nDepth = pDepth->toInteger();

    EAStringC sInstName;
    pInstName->toString(sInstName);

    AptCIH *pSourceCIH = pThis->c_cih();

    // A movie clip without a character cannot have children.
    const AptCharacter *pMCCharacter = pThis->c_cih()->GetCharacterInst()->GetCharacterConst();
#line 1278
    APT_ASSERT(pMCCharacter && "Movieclip that is trying to call createEmptyMovieClip is not a valid movieclip");
    if (!pMCCharacter)
    {
        return gpUndefinedValue;
    }

    AptCIH *pNewInst = pSourceCIH->InsertChild(NULL, AptCharacterHelper::GetAptMovieCharacter(), nDepth + AptDisplayList::BASE_MOVIE_DEPTH, &sInstName, NULL);

    // The new sprite instance is created dynamically, so its character is deleted with it.
    if (pNewInst->isCIH())
        pNewInst->GetSpriteInst()->SetCreatedDynamic(true);

    if (pNewInst)
    {
        return pNewInst;
    }
    return gpUndefinedValue;
}

/**
  \brief MovieClip.loadVariables(url).
  \return  undefined.
*/
// 0x83A3BE38
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, loadVariables)
{
    if (nParams > 0)
    {
        AptValue *pFrame = gAptActionInterpreter.stackAt(0);
        EAStringC sBuf;
        pFrame->toString(sBuf);
        gAptActionInterpreter.loadVariables(pThis, NULL, &sBuf);
    }
    return gpUndefinedValue;
}

/**
  \brief MovieClip.stop().
  \return  undefined.
*/
// 0x839FD1E0
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, stop)
{
    if (pThis->c_cih()->IsSpriteInstBase())
    {
        pThis->c_cih()->SetIsPlaying(false);
    }
    return gpUndefinedValue;
}

/**
  \brief MovieClip.play().
  \return  undefined.
*/
// 0x839FD290
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, play)
{
    if (pThis->c_cih()->IsSpriteInstBase())
    {
        pThis->c_cih()->SetIsPlaying(true);
    }
    return gpUndefinedValue;
}

/**
  \brief MovieClip.nextFrame(): goes to the next frame and stops.
  \return  undefined.
*/
// 0x83A40DB8
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, nextFrame)
{
    pThis->c_cih()->jumpToFrame(pThis->c_cih()->GetSpriteInstBase()->mnFrame + 1);
    pThis->c_cih()->SetIsPlaying(false);
    return gpUndefinedValue;
}

/**
  \brief MovieClip.prevFrame(): goes to the previous frame and stops.
  \return  undefined.
*/
// 0x83A40EC0
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, prevFrame)
{
    pThis->c_cih()->jumpToFrame(pThis->c_cih()->GetSpriteInstBase()->mnFrame - 1);
    pThis->c_cih()->SetIsPlaying(false);
    return gpUndefinedValue;
}

/**
  \brief MovieClip.getBytesTotal(): the size of a loaded movie's file (from the game; 0 for
         other clips).
  \return  The size as a float.
*/
// 0x83A10ED8
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, getBytesTotal)
{
    EAStringC sBuf;

    if (pThis->c_cih()->GetCharacterInst() == NULL)
    {
        return AptFloat::Create(0.f);
    }
    if (pThis->isCIH())
    {
        if (pThis->c_cih()->IsAnimationInst())
        {
            sBuf += pThis->c_cih()->GetAnimationInst()->mpFile->GetName();
        }
    }

#line 1456
    APT_ASSERT(gAptFuncs.pfnGetBytesTotal);
    // Only an animation instance has a file the auxiliary library knows the size of.
    float fFloat = 0.0f;
    if (pThis->c_cih()->IsAnimationInst())
    {
        fFloat = (float)gAptFuncs.pfnGetBytesTotal(sBuf.c_str(), AptGetBytesEnum_MovieClip);
    }
    return AptFloat::Create(fFloat);
}

/**
  \brief MovieClip.getBytesLoaded(): the loaded size of a loaded movie's file (from the game; 0
         for other clips).
  \return  The size as a float.
*/
// 0x83A11068
APT_CIH_NATIVE_MEMBER_FUNCTION(AptCIH, getBytesLoaded)
{
    EAStringC sBuf;
    if (pThis->isCIH())
    {
        if (pThis->c_cih()->IsAnimationInst())
        {
            sBuf += pThis->c_cih()->GetAnimationInst()->mpFile->GetName();
        }
    }

#line 1496
    APT_ASSERT(gAptFuncs.pfnGetBytesLoaded);
    float fFloat = 0.0f;
    // Only an animation instance has a file the auxiliary library knows the size of.
    if (pThis->c_cih()->IsAnimationInst())
    {
        fFloat = (float)gAptFuncs.pfnGetBytesLoaded(sBuf.c_str(), AptGetBytesEnum_MovieClip);
    }
    return AptFloat::Create(fFloat);
}

/**
  \brief Releases the native function objects of the movie clip methods (at shutdown).
*/
// 0x839E7C78
void AptCIH::CleanNativeFunctions()
{
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(gotoAndPlay);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(gotoAndStop);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(prevFrame);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(nextFrame);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(stop);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(play);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(loadVariables);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(attachMovie);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(loadMovie);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(unloadMovie);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(duplicateMovieClip);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(removeMovieClip);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(createTextField);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(removeTextField);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(getDepth);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(getBounds);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(hitTest);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(startDrag);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(createEmptyMovieClip);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(getNewTextFormat);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(getTextFormat);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(setTextFormat);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(getBytesTotal);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(getBytesLoaded);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(swapDepths);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(setMask);
    APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(localToGlobal);
}

/**
  \brief Marks the handle as an instance of an ActionScript class (or not).
  \param bHasClass  Nonzero when a class is associated.
*/
// 0x839E80D8
void AptCIH::SetHasClass(int bHasClass)
{
    mbHasClass = (bHasClass) ? 1 : 0;
}

/// \return  true when the handle is an instance of an ActionScript class.
// 0x839E80F8
bool AptCIH::GetHasClass() const
{
    return mbHasClass;
}

/**
  \brief The length of the vector <1, 0> transformed by a matrix (the x scale; just a when the
         matrix has no rotation or skew).
  \param matrix  The matrix.
  \return        The length.
*/
// 0x839E8108
float AptCIH::GetVectorLength(const AptMatrix *const matrix)
{
    if (matrix->b == 0.f && matrix->c == 0.f)
    {
        return matrix->a;
    }
    return (float)sqrtf((matrix->a * matrix->a) + (matrix->b * matrix->b));
}

/**
  \brief The cosine of a matrix's rotation: the transformed vector <1, 0> dotted with <1, 0>,
         divided by its length.
  \param matrix  The matrix.
  \return        cos(angle).
*/
// 0x839E8148
float AptCIH::GetCosAngle(const AptMatrix *const matrix)
{
    if (matrix->b == 0.f && matrix->c == 0.f)
    {
        return 1.f;
    }
    return (matrix->a / GetVectorLength(matrix));       // = cos Angle
}

/**
  \brief Removes the handle: cancels its loads and queued actions, clears it, undefines a still
         referenced (not zombie) handle, and drops the display list's reference.
  \param bDestroyGC  true to destroy the garbage-collected objects it holds.
*/
// 0x83A2D350
void AptCIH::Remove(const bool bDestroyGC)
{
    gpCurrentTargetSim->GetLinker()->CancelLoad(this);

    // remove any actions associated with the original context (since we're replacing it)
    gpCurrentTargetSim->GetAnimationTarget()->GetActionPool()->RemoveActionFor(this);

    ClearCIH(bDestroyGC);

    if (getRefCount() > 1)
    {
#line 1723
        APT_ASSERT(mpNext == NULL && mpPrev == NULL && "This should already be done!");
        AptCharacterInst::ItemNextSiblingChanged(this);
        AptCharacterInst::ItemFirstChildChanged(this);
        if (GetCIHState() == AptCIH::AptCIHState_Normal)
        {
            setIsDefined(0);
        }
    }
    _APT_DEC(this);
}

/**
  \brief Re-arms the #initclip actions of the first frame, clears the handle and removes its
         queued actions.
*/
// 0x83A2D448
void AptCIH::ClearDepends()
{
    if (GetSpriteInstBase() != NULL && GetSpriteInstBase()->GetCharacterConst()->sprite.movie.nFrames > 0)
    {
        for (int i = 0; i < GetSpriteInstBase()->GetCharacterConst()->sprite.movie.aFrames[0].nControls; i++)
        {
            AptControl *pControl = GetSpriteInstBase()->GetCharacterConst()->sprite.movie.aFrames[0].apControls[i];
            if (pControl->eType == AptControlType_DoInitAction)
            {
                // a negative sprite id marks #initclip actions that have run
                if (pControl->initAction.nSpriteID < 0)
                {
                    pControl->initAction.nSpriteID = -pControl->initAction.nSpriteID;
                }
            }
        }
    }

    ClearCIH(true);

    // remove any actions associated with the original context (since we're replacing it)
    gpCurrentTargetSim->GetAnimationTarget()->GetActionPool()->RemoveActionFor(this);
}

/**
  \brief Re-arms the #initclip actions of the first frame (called by AptLinker::Update before the
         instance ticks its first frame, so a file reloaded before it was unloaded runs them).
*/
// 0x839F3828
void AptCIH::ResetInitActions()
{
    if (GetSpriteInstBase() != NULL && GetSpriteInstBase()->GetCharacterConst()->sprite.movie.nFrames > 0)
    {
        AptFrame frame0 = GetSpriteInstBase()->GetCharacterConst()->sprite.movie.aFrames[0];
        for (int i = 0; i < frame0.nControls; i++)
        {
            AptControl *pControl = frame0.apControls[i];
            if (pControl->eType == AptControlType_DoInitAction)
            {
                if (pControl->initAction.nSpriteID < 0)
                {
                    pControl->initAction.nSpriteID = -pControl->initAction.nSpriteID;
                }
            }
        }
    }
}

/**
  \brief Constructor: a GC root holding a new character instance of the character, linked to its
         parent; no prerasterized texture yet (threshold 30 ticks). Display list owners start
         dirty; text, sprites and buttons need the generalised process.
  \param pCharacter  The character, or NULL for a level.
  \param _pParent    The parent movie clip.
*/
// 0x83A2FA60
AptCIH::AptCIH(AptCharacter *pCharacter, AptCIH *_pParent)
    : AptValueGC(AptVFT_CharacterInstHandle, CO_CIH),
      mbSkipEval(0),
      mbRasterized(0),
      mbRasterInvalid(0),
      mpRaster(NULL),
      mnRasterTicks(0),
      mnRasterThreshold(30),
      mpCharacterInst(NULL)
{
    mpParent = _pParent;
    if (mpParent)
    {
        _APT_INC(mpParent);
    }
    fRot = NULL;
    mpNext = NULL;
    mpPrev = NULL;
    mfRasterReserved0 = 65535.0f;
    mfRasterReserved1 = 65535.0f;
    mfRasterX = 65535.0f;
    mfRasterY = 65535.0f;
    mfRasterZ = 65535.0f;
    SetAllowDelayedDeletion(false);
    mnRasterWidth = 0xFFFF;
    mnRasterHeight = 0xFFFF;
    setGCRoot(1);
    mbASChange = 0;
    mbHasClass = 0;
    mbInRemList = 0;
    mbCIHState = AptCIHState_Normal;
    mbInCtor = 0;
    mnZombieCounter = 0;
    mnCreatedOnFrame = -1;

    // Don't call SetCharacterInst, it will try to place the character inst, but we are not ready.
    mpCharacterInst = AptCharacterInst::CreateCharacterInst(this, pCharacter);

    // Should not be NULL anymore.
#line 1903
    APT_ASSERT(mpCharacterInst != NULL);

    if (pCharacter == NULL || pCharacter->eType == AptCharacterType_Sprite || pCharacter->eType == AptCharacterType_Button ||
        pCharacter->eType == AptCharacterType_Morph || pCharacter->eType == AptCharacterType_Animation ||
        pCharacter->eType == AptCharacterType_CustomControl)
    {
        SetDirtyState(true, true);      // These objects should be dirty since they contain display lists
    }
    else
    {
        SetDirtyState(false, false);    // These are leaf nodes and do not need to be ticked
    }

    if (pCharacter != NULL && (pCharacter->eType == AptCharacterType_Text || pCharacter->eType == AptCharacterType_Button ||
                               pCharacter->eType == AptCharacterType_Sprite))
    {
        SetGeneralizedProcessDirtyState(true);
    }
    else
    {
        SetGeneralizedProcessDirtyState(false);
    }
}

/**
  \brief Tells the game the instance is unloaded (pfnOnUnload) before it is destroyed.
*/
// 0x839E81B8
void AptCIH::PreDestroy()
{
    if (gAptFuncs.pfnOnUnload)
        (gAptFuncs.pfnOnUnload)(this);
    // Go up the Chain.
    AptValueGC::PreDestroy();
}

/**
  \brief Releases the GC pointers the handle holds (its parent) and destroys its character
         instance; called just before destruction.
*/
// 0x83A1DF88
void AptCIH::DestroyGCPointers()
{
#line 1979
    APT_ASSERT(mpPrev == NULL);
#line 1980
    APT_ASSERT(mpNext == NULL);
    AptCharacterInst *pTemp = mpCharacterInst;
    mpCharacterInst = NULL;

    if (mpParent)
    {
        _APT_DEC(mpParent);
    }
    mpParent = 0;

    // Go up the Chain.
    AptValueGC::DestroyGCPointers();

    if (pTemp != NULL)
    {
        pTemp->DestroyGCPointers();
        delete pTemp;
    }
}

/**
  \brief Cleans up what is not needed once the instance is no longer displayed: input and
         listener sets, new instance list, timers, mask relationships, the onUnload handlers, and
         the character instance (replaced by a level instance when bDestroyGC). An animation that
         external functions still refer to becomes a zombie (kept in gpZombieVector, its file in
         the Zombie state) instead.
  \param bDestroyGC  If true, remove our references to other objects; if false (Apt shutdown)
                     don't de-reference outside pointers, they may not be there.
*/
// 0x83A2C630
void AptCIH::ClearCIH(const bool bDestroyGC)
{
    if (GetCIHState() == AptCIH::AptCIHState_Zombie)          // we don't need to re-clear a zombie sprite
    {
        return;
    }

    if (isUndefined()) return;

    SetDirtyState(false, false);                              // the sprite is going away
    gpCurrentTargetSim->GetAnimationTarget()->GetInputSet()->remove(this);

    // release the previously held onPress and onRollOver sprites
    if (gpCurrentTargetSim->GetAnimationTarget()->GetOnPressObject() == this)
    {
        gpCurrentTargetSim->GetAnimationTarget()->SetOnPressObject(gpUndefinedValue);
    }
    if (gpCurrentTargetSim->GetAnimationTarget()->GetOnRollOverObject() == this)
    {
        gpCurrentTargetSim->GetAnimationTarget()->SetOnRollOverObject(gpUndefinedValue);
    }
    // removeMovieClip must remove the key listeners too
    gpCurrentTargetSim->GetAnimationTarget()->GetListenerSet()->remove(this);

    for (int i = 0; i < gpCurrentTargetSim->GetAnimationTarget()->GetNewInstSize(); i++)
    {
        if (gpCurrentTargetSim->GetAnimationTarget()->GetNewInsts()[i] == this)
        {
            _APT_DEC(gpCurrentTargetSim->GetAnimationTarget()->GetNewInsts()[i]);
            gpCurrentTargetSim->GetAnimationTarget()->GetNewInsts()[i] = NULL;
        }
    }

    if (IsAnimationInst())
    {
        gpCurrentTargetSim->GetAnimationTarget()->RemoveTimerFunctions(this);
    }

    AptCharacterInst *pData = mpCharacterInst;

    if (HasMask())       // If this has a mask, clear the mask-maskee dependency
    {
        AptCIH *pMyMask = GetMask();
#line 2076
        APT_ASSERT(pMyMask != NULL);

        AptCharacterInst::SetMaskedItem(pMyMask, false);
        pMyMask->SetIsMask(false, NULL);

        EAStringC hashKey = APTCIH_MASK_HASHNAME;
        EAStringC hashKey2 = APTCIH_MASKEDITEM_HASHNAME;
        AptNativeHash *pHash = pMyMask->GetNativeHash();

        pHash->Unset(&hashKey2);

        pHash = GetNativeHash();
        pHash->Unset(&hashKey);
        SetHasMask(false, NULL);
    }
    if (IsMask())        // If this is a mask, clear the mask-maskee dependency
    {
        EAStringC hashKey = APTCIH_MASK_HASHNAME;
        EAStringC hashKey2 = APTCIH_MASKEDITEM_HASHNAME;
        AptNativeHash *pHash = GetNativeHash();

        AptValue *pMaskedItem = pHash->Lookup(&hashKey2);

#line 2099
        APT_ASSERT(pMaskedItem != NULL);
#line 2100
        APT_ASSERT(pMaskedItem->isCIH());
#line 2101
        APT_ASSERT(pMaskedItem->c_cih()->HasMask());

        pMaskedItem->c_cih()->SetHasMask(false, NULL);
        SetIsMask(false, NULL);

        pHash->Unset(&hashKey2);
        pHash = pMaskedItem->c_cih()->GetNativeHash();
        pHash->Unset(&hashKey);
    }

    if (pData != NULL)
    {
        if (gAptActionInterpreter.bShutDown == false)
        {
            // Don't call onUnload during Apt shutdown (the function may already have been deleted).
            if (IsSpriteInst() && HasEvent(AptEventActionFlag_Unload))
            {
                queueClipEvents(AptEventActionFlag_Unload, 0, false);           // handles unload clip action
                // Flash runs a defined onUnload function as well as the clip action.
                AptValue *pOnUnloadFnc = findChild(StringPool::GetString(SC_onUnload), NULL);
                if (pOnUnloadFnc && pOnUnloadFnc->getIsDefined() && pOnUnloadFnc->isScriptFunction())
                {
                    AptValue *pFunc = (AptValue *)pOnUnloadFnc->c_scriptfunction();
                    gAptActionInterpreter.callFunction(this, pFunc, 0, NULL, NULL);
                    gAptActionInterpreter.stackPop();
                }
            }
        }

        // An animation that external functions still refer to must not be deleted: it becomes a
        // zombie until the references go.
        if (!gAptActionInterpreter.bShutDown && GetZombieCount() > 0 && IsAnimationInst() && this != _AptGetAnimationAtLevel(0))
        {
            if (gpZombieVector != NULL && !gpZombieVector->IsVectorFull())
            {
                // Destroy everything associated with this sprite to use as little memory as possible.
                GetAnimationInst()->mDisplayList.clear(true);
                GetNativeHashVirtual()->ClearData();
                if ((gpValuesToRelease->GetNumValues() != 0))
                {
                    gpValuesToRelease->ReleaseValues();
                }
                // The object is not a zombie if clearing its display list sends the count back to
                // 0 (the objects on the display list held the references).
                if (GetZombieCount() > 0)
                {
                    SetASChanged(0);
                    SetHasClass(0);
                    AptDebuggerPrint(kAptDebugMsgWarningLvl, "WARNING :: ANIMATION[name = %s  file = %s.swf  size = %d bytes] HAS %d EXTERNAL FUNCTION REFERENCES, THEREFORE IT WILL NOT BE REMOVED FROM MEMORY UNTIL THEY ARE REMOVED\n",
                                     mMyName.c_str(),
                                     GetAnimationInst()->mpFile.Get()->GetName().c_str(),
                                     GetAnimationInst()->mpFile.Get()->GetFileSize(),
                                     GetZombieCount());
                    AptDebuggerPrint(kAptDebugMsgWarningLvl, "           REFER TO THIS LINK FOR MORE INFORMATION [http://globaltechdocs.ea.com/MediaWiki/index.php?title=Apt:External_function_references].  EVALUATION OF YOUR SWF FILES IS HIGHLY RECOMMENDED\n");
                    SetReleaseAtEnd();
                    gpZombieVector->PushValue(this);
                    SetCIHState(AptCIH::AptCIHState_Zombie);
                    GetAnimationInst()->mpFile.Get()->setState(AptFile::Zombie);

                    if (bPrintZombieReferences)
                        PrintZombieExternalReferenceMapXML(this);

                    if (gAptFuncs.pfnHandleZombieState != NULL)
                        gAptFuncs.pfnHandleZombieState(false, false, mMyName.c_str(), GetAnimationInst()->mpFile.Get()->GetName().c_str());
                    AptPartialGarbageCollection();
                    return;
                }
            }
            else
            {
                // The zombie vector is full: the animation is deleted anyway (which breaks the
                // references); the vector should be made bigger.
                AptDebuggerPrint(kAptDebugMsgWarningLvl, "WARNING :: ANIMATION[name = %s  file = %s.swf  size = %d bytes] HAS %d EXTERNAL FUNCTION REFERENCES.  THERE IS NO SPACE IS LEFT TO KEEP TRACK THEREFOR IT WILL BE REMOVED FROM MEMORY\n",
                                 mMyName.c_str(),
                                 GetAnimationInst()->mpFile.Get()->GetName().c_str(),
                                 GetAnimationInst()->mpFile.Get()->GetFileSize(),
                                 GetZombieCount());
                AptDebuggerPrint(kAptDebugMsgWarningLvl, "           REFER TO THIUS LINK FOR MORE INFORMATION [http://globaltechdocs.ea.com/MediaWiki/index.php?title=Apt:External_function_references].  EVALUATION OF YOUR SWF FILES IS HIGHLY RECOMMENDED\n");
                SetCIHState(AptCIH::AptCIHState_Deleted);

                if (bPrintZombieReferences)
                    PrintZombieExternalReferenceMapXML(this);
                if (gAptFuncs.pfnHandleZombieState != NULL)
                    gAptFuncs.pfnHandleZombieState(true, false, mMyName.c_str(), GetAnimationInst()->mpFile.Get()->GetName().c_str());
            }
        }
        setGCRoot(0);

        AptCharacterInst *pTemp = mpCharacterInst;
        if (bDestroyGC)
        {
            mpCharacterInst = AptCharacterInst::CreateCharacterInst(this, NULL);
            mpCharacterInst->MoveRenderDataFrom(pTemp);
        }
        else
        {
            mpCharacterInst = NULL;
        }
        // Don't call the accessor function for this, it would think we are moving it.
        pTemp->DestroyGCPointers();
        delete pTemp;
    }

    SetASChanged(0);
    SetHasClass(0);         // super fix
}

/**
  \brief Destroys the native hash (for a handle that gets a new movie loaded into it).
*/
// 0x83A1E058
void AptCIH::ForceCleanNativeHash()
{
    AptNativeHash *pNativeHash = mpCharacterInst->GetNativeHash();
    if (pNativeHash)
    {
        pNativeHash->DestroyGCPointers();
        delete pNativeHash;
        mpCharacterInst->SetNativeHash(NULL);
    }
}

/// \return  The display list state of a sprite or animation, or NULL.
// 0x839E81E0
AptDisplayListState *AptCIH::GetDisplayListState()
{
    if (IsSpriteInstBase())
    {
        return GetSpriteInstBase()->mDisplayList.getState();
    }
    return NULL;
}

/**
  \brief Puts a new instance in place of a child: it takes the old one's name, render data and
         place in the display list (the old one is released at the end of the frame), and its
         name member unless a movie clip of that name is set.
  \param pNew  The new instance.
  \param pOld  The child it replaces.
*/
// 0x83A2E138
void AptCIH::ReplaceChild(AptCIH *pNew, AptCIH *pOld)
{
    AptDisplayListState *pState = GetDisplayListState();
    if (pState == NULL)
    {
#line 2328
        APT_ASSERT(false && "Attempting to operate on Display list of object with none!");
        return;
    }

    AptCIH *pPrev = pOld->GetDisplayListPrevious();
    pNew->SetInstanceName(pOld->GetInstanceName());
    pNew->GetCharacterInst()->MoveRenderDataFrom(pOld->GetCharacterInst());
    pState->AddToDelayReleaseList(pOld, false);
    pState->insert(pPrev, pNew);

    if (pNew->GetInstanceName().IsEmpty() == false)
    {
        AptNativeHash *pHash = GetCharacterInst()->GetNativeHash();
        if (pHash)
        {
            AptValue *pCurrent = pHash->Lookup(&pOld->GetInstanceName());
            if (pCurrent == NULL || !pCurrent->isCIH(true))
            {
                pHash->Set(&pOld->GetInstanceName(), pNew);
            }
        }
    }
}

/**
  \brief Puts a new instance in place of a zombie child (its name, a copy of its render data and
         its place in the display list).
  \param pNew  The new instance.
  \param pOld  The zombie it replaces.
*/
// 0x83A2E250
void AptCIH::ReplaceZombieChild(AptCIH *pNew, AptCIH *pOld)
{
    AptDisplayListState *pState = GetDisplayListState();
    if (pState == NULL)
    {
#line 2378
        APT_ASSERT(false && "Attempting to operate on Display list of object with none!");
        return;
    }

    AptCIH *pPrev = pOld->GetDisplayListPrevious();
    pNew->SetInstanceName(pOld->GetInstanceName());
    pNew->GetCharacterInst()->CopyRenderDataFrom(pOld->GetCharacterInst());
    pState->AddToDelayReleaseList(pOld, false);
    pState->insert(pPrev, pNew);
}

/**
  \brief Creates a child of a character and places it (replacing what is at the depth), with the
         clip actions of a source instance and the properties of an init object.
  \param pSourceCIH     The instance whose clip actions the child gets, or NULL.
  \param pNew           The character.
  \param nDepth         The depth.
  \param sInstanceName  The instance name.
  \param pInitObject    The object whose members are copied to a new movie clip, or NULL.
  \return               The child.
*/
// 0x83A3BEC0
AptCIH *AptCIH::InsertChild(AptCIH *pSourceCIH, AptCharacter *pNew, int nDepth, EAStringC *sInstanceName, AptValue *pInitObject)
{
    AptCIH *pInserted = GetSpriteInstBase()->mDisplayList.placeObject(
        NULL,
        nDepth,
        pNew,
        sInstanceName,
        this,
        1,
        -1,
        NULL,
        NULL,
        (pSourceCIH != NULL) ? pSourceCIH->GetSpriteInstBase()->mpClipActions : NULL,
        0.f,
        pInitObject);
    return pInserted;
}

/**
  \brief Removes a child from the display list.
  \param pToRemove  The child.
*/
// 0x83A111D8
void AptCIH::RemoveChild(AptCIH *pToRemove)
{
    AptDisplayListState *pState = GetDisplayListState();
    if (pState == NULL)
    {
#line 2467
        APT_ASSERT(false && "Attempting to operate on Display list of object with none!");
        return;
    }
    pState->remove(pToRemove);
}

/**
  \brief Swaps the depths of two children.
  \param p0  The first child.
  \param p1  The second child.
*/
// 0x83A1E0B8
void AptCIH::SwapChildrenDepths(AptCIH *p0, AptCIH *p1)
{
    AptDisplayListState *pState = GetDisplayListState();
    if (pState == NULL)
    {
#line 2497
        APT_ASSERT(false && "Attempting to operate on Display list of object with none!");
        return;
    }
    pState->swapDepths(p0, p1);
}

/**
  \brief Registers the references the handle holds with the GC: its parent, its native hash and
         its display list.
*/
// 0x839F3970
void AptCIH::RegisterReferences()
{
    AptNativeHash *pNativeHash = GetNativeHash();

    APT_REGISTER_REFERENCE_SAFE(mpParent, "Parent", APT_REFREG_IS_APTCIH);

    if (pNativeHash)
    {
        pNativeHash->RegisterReferences(this);
    }

    if (mpCharacterInst)
    {
        if (mpCharacterInst->IsSpriteInstBase())
        {
            AptCharacterSpriteInstBase *pChar = GetSpriteInstBase();
            AptDisplayListState *pDisp = pChar->mDisplayList.getState();
#line 2589
            APT_ASSERT(pDisp);
            pDisp->RegisterReferences(this);
        }
    }
    return;
}

/// \return  The native member hash of the instance (NULL without a character instance).
// 0x839E8240
AptNativeHash *AptCIH::GetNativeHashVirtual()
{
    return GetNativeHash();
}

/// \return  true when the instance has a native member hash.
// 0x839E8260
bool AptCIH::ContainsNativeHashVirtual() const
{
    return (GetNativeHash() != NULL);
}

/**
  \brief Looks up a member of the instance: the text field properties of a dynamic text field,
         then the movie clip properties (_x, _alpha, _target ...) and methods (the natives,
         created on first use).
  \param pContext  The instance (a handle).
  \param pName     The member name.
  \return          The value, undefined, or NULL when it is not a built-in member (the native hash
                   is searched next).
*/
// 0x83A41D10
AptValue *AptCIH::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    if (pContext->c_cih()->IsNone())    // simply return undefined if this is the gpUndefinedCIH handle
    {
        return gpUndefinedValue;
    }
    if (pContext->c_cih()->IsDynamicTextInst())
    {
        // If the character instance is a text instance, first check the text properties.
        TextMembers *pProp = TextMembersIndex::in_word_set(pName->c_str(), pName->Size());
        if (pProp)
        {
            AptCharacterTextInst *pTextInst = ((AptCIH *)pContext)->GetDynamicTextInst();
            switch (pProp->nIndex)
            {
                case AptTextPropertyautoSize:
                {
                    AptString *pTemp = AptString::Create();
                    switch (pTextInst->GetBoxAlignment())
                    {
                        case AptStringAlignment_Left:
                            pTemp->cpy(StringPool::GetString(SC_left));
                            break;
                        case AptStringAlignment_Right:
                            pTemp->cpy(StringPool::GetString(SC_right));
                            break;
                        case AptStringAlignment_Center:
                            pTemp->cpy(StringPool::GetString(SC_center));
                            break;
                        case AptStringAlignment_None:
                        default:
                            pTemp->cpy(StringPool::GetString(SC_none));
                            break;
                    }
                    return pTemp;
                }
                case AptTextPropertybackground:
                {
                    return AptBoolean::Create(pTextInst->GetDrawsBackground());
                }
                case AptTextPropertybackgroundColor:
                {
                    return AptInteger::Create(pTextInst->GetBackgroundColor() & 0x00ffffff);
                }
                case AptTextPropertyborder:
                {
                    return AptBoolean::Create(pTextInst->GetDrawsBorder() != 0);
                }
                case AptTextPropertyborderColor:
                {
                    return AptInteger::Create(pTextInst->GetBorderColor() & 0x00ffffff);
                }
                case AptTextPropertylength:
                {
                    AptCIH *pCIH = pContext->c_cih();
                    pTextInst->UpdateText(pCIH);
                    return AptInteger::Create(pTextInst->GetTextValueConst().Size());
                }
                case AptTextPropertymaxChars:
                {
                    return gpUndefinedValue;
                }
                case AptTextPropertymaxscroll:
                {
                    // maxscroll must be up to date: reallocate a dirty field first
                    if (pTextInst->GetStateFlags() & (APT_TEXTFIELD_DIRTY))
                    {
                        pContext->c_cih()->EnsureStringAllocated(pContext->c_cih()->GetDisplayListParent());
                    }
                    return AptInteger::Create(pTextInst->GetMaxScroll());
                }
                case AptTextPropertymultiline:
                {
                    return AptBoolean::Create(pTextInst->GetMultiline());
                }
                case AptTextPropertyscroll:
                {
                    if (pTextInst->GetStateFlags() & (APT_TEXTFIELD_DIRTY))
                    {
                        pContext->c_cih()->EnsureStringAllocated(pContext->c_cih()->GetDisplayListParent());
                    }
                    return AptInteger::Create(pTextInst->GetScroll());
                }
                case AptTextPropertytext:
                {
                    AptCIH *pCIH = pContext->c_cih();
                    pTextInst->UpdateText(pCIH);
                    AptString *pString = AptString::Create();
                    *pString->GetInternalString() = pTextInst->GetTextValueConst();
                    return (pString);
                }
                case AptTextPropertytextColor:
                {
                    return AptInteger::Create(pTextInst->GetTextColor() & 0xffffff);
                }
                case AptTextPropertytextHeight:
                {
                    if (pTextInst->GetTextValueConst().IsEmpty())
                    {
                        return AptFloat::Create(0.f);
                    }
                    if (pTextInst->GetStateFlags() & (APT_TEXTFIELD_DIRTY))
                    {
                        pContext->c_cih()->EnsureStringAllocated(pContext->c_cih()->GetDisplayListParent());
                    }
                    return AptFloat::Create(pTextInst->GetTextHeight());
                }
                case AptTextPropertytextWidth:
                {
                    if (pTextInst->GetTextValueConst().IsEmpty())
                    {
                        return AptFloat::Create(0.f);
                    }
                    // this version tests the dirty flag here (3.02.02: APT_TEXTFIELD_TEXTWIDTH)
                    if (pTextInst->GetStateFlags() & (APT_TEXTFIELD_DIRTY))
                    {
                        pContext->c_cih()->EnsureStringAllocated(pContext->c_cih()->GetDisplayListParent());
                    }
                    return AptFloat::Create(pTextInst->GetTextWidth());
                }
                case AptTextPropertytype:
                {
                    // Apt does not support input TextFields so just return dynamic
                    AptString *pTemp = AptString::Create();
                    pTemp->cpy("dynamic");
                    return pTemp;
                }
                case AptTextPropertyvariable:
                {
                    if (pTextInst->GetVarValueConst().IsEmpty() == false)
                    {
                        AptString *pString = AptString::Create();
                        *pString->GetInternalString() = pTextInst->GetVarValueConst();
                        return (pString);
                    }
                    return (gpUndefinedValue);
                }
                case AptTextPropertywordWrap:
                {
                    return AptBoolean::Create(pTextInst->GetWordWrap());
                }
                case AptTextProperty_height:
                {
                    if (pTextInst->GetStateFlags() & (APT_TEXTFIELD_DIRTY))
                    {
                        pContext->c_cih()->EnsureStringAllocated(pContext->c_cih()->GetDisplayListParent());
                    }
                    float fFloat = 0.0f;
                    bool bWordWrap = pTextInst->GetWordWrap();
                    if (pTextInst->GetBoxAlignment() == AptStringAlignment_None || bWordWrap)
                    {
                        // the original bounding box
                        AptRect rect;
                        pContext->c_cih()->GetBoundingRect(&rect);
                        fFloat = rect.fBottom - rect.fTop;
                        fFloat = (fFloat < 0) ? 0 : fFloat;
                    }
                    else
                    {
                        // the text height plus the two gutters
                        fFloat = pTextInst->GetTextHeight() + 4.0f;
                    }
                    return AptFloat::Create(fFloat);
                }
                case AptTextProperty_width:
                {
                    if (pTextInst->GetStateFlags() & (APT_TEXTFIELD_DIRTY))
                    {
                        pContext->c_cih()->EnsureStringAllocated(pContext->c_cih()->GetDisplayListParent());
                    }

                    float fFloat = 0.0f;
                    bool bWordWrap = pTextInst->GetWordWrap();
                    if (pTextInst->GetBoxAlignment() == AptStringAlignment_None || bWordWrap)
                    {
                        // the original bounding box
                        AptRect rect;
                        pContext->c_cih()->GetBoundingRect(&rect);
                        fFloat = rect.fRight - rect.fLeft;
                        fFloat = (fFloat < 0) ? 0 : fFloat;
                    }
                    else
                    {
                        // the text width plus the two gutters
                        fFloat = pTextInst->GetTextWidth() + 4.0f;
                    }
                    return AptFloat::Create(fFloat);
                }
                case AptTextPropertymouseWheelEnabled:
                {
                    return AptBoolean::Create(pTextInst->GetMouseWheelEnabled());
                }
            }
        }
    }

    SpriteMembers *pProp = pContext && pContext->isCIH() ? SpriteMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        AptCIH *pCIH = pContext->c_cih();
        AptCharacterInst *pCharInst = pCIH->mpCharacterInst;
        float fFloat;
        switch (pProp->nIndex)
        {
            case AptPropertyNumber_x:
            {
                // When the autosize is not "none" or "left", a dirty text field's _x changes:
                // reallocate to get the new value.
                if (pCIH->IsDynamicTextInst())
                {
                    AptCharacterTextInst *pTextInst = pCIH->GetDynamicTextInst();

                    if (pTextInst->GetBoxAlignment() != AptStringAlignment_None &&
                        pTextInst->GetBoxAlignment() != AptStringAlignment_Left &&
                        pTextInst->GetStateFlags() & (APT_TEXTFIELD_DIRTY))
                    {
                        pCIH->EnsureStringAllocated(pCIH->GetDisplayListParent());
                    }
                }
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_X);
                // Flash adds the bounding box left and top to a text field's position.
                if (pCIH->IsDynamicTextInst())
                {
                    float fLeft = pCIH->GetDynamicTextInst()->GetBoundsConst().fLeft;
                    fFloat += fLeft;
                }
            }
            break;

            case AptPropertyNumber_y:
            {
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Y);
                if (pCIH->IsDynamicTextInst())
                {
                    fFloat += pCIH->GetDynamicTextInst()->GetBoundsConst().fTop;
                }
            }
            break;

            case AptPropertyNumber_alpha:
            {
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Alpha);
            }
            break;

            case AptPropertyNumber_visible:
            {
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Visible);
                return AptBoolean::Create(fFloat == 1.f ? true : false);
            }

            case AptPropertyNumber_currentframe:
            {
                AptCharacterSpriteInstBase *pSprInst = pCIH->GetSpriteInstBase();
                fFloat = (float)(pSprInst->mnFrame + 1);
            }
            break;

            case AptPropertyNumbersetInterval:
            {
                return gpCBsetInterval;
            }

            case AptPropertyNumberclearInterval:
            {
                return gpCBclearInterval;
            }

            case AptPropertyNumberisNaN:
            {
                return gpCBisNaN;
            }
            case AptPropertyNumberunescape:
            {
                return gpCBunescape;
            }
            case AptPropertyNumberescape:
            {
                return gpCBescape;
            }
            case AptPropertyNumber_boolean:
            {
                return gpCBboolean;
            }
            case AptPropertyNumber_target:
            {
                EAStringC sBuf;
                AptActionInterpreter::getName2(pCIH, sBuf);
                AptString *pRet = AptString::Create();
                *pRet->GetInternalString() = sBuf;
                return pRet;
            }

            case AptPropertyNumber_width:
            {
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Width);
            }
            break;

            case AptPropertyNumber_height:
            {
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Height);
            }
            break;

            case AptPropertyNumber_xscale:
            {
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_XScale);
            }
            break;

            case AptPropertyNumber_yscale:
            {
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_YScale);
            }
            break;

            case AptPropertyNumber_rotation:
            {
                fFloat = pCIH->GetProceduralProperty(AptProceduralProperty_Rotation);
            }
            break;

            case AptPropertyNumber_totalframes:
            {
                fFloat = (float)pCharInst->GetCharacterConst()->sprite.movie.nFrames;
            }
            break;

            case AptPropertyNumber_framesloaded:
            {
                fFloat = (float)pCharInst->GetCharacterConst()->sprite.movie.nFrames;
            }
            break;

            case AptPropertyNumber_xmouse:
            {
                AptMatrix cur = gIdentityMatrix;
                for (const AptCIH *pCur = pCIH; pCur != NULL; pCur = pCur->GetDisplayListParent())
                {
                    gpRenderingContext->multMatrix(&cur, pCur->GetPositionMatrixConst(), &cur);
                }
                float nx = (float)gpCurrentTargetSim->GetAnimationTarget()->GetXMousePos() - cur.tx;      // Translate then rotate mouse position
                float ny = (float)gpCurrentTargetSim->GetAnimationTarget()->GetYMousePos() - cur.ty;
                fFloat = nx * cur.a - ny * cur.b;
            }
            break;

            case AptPropertyNumber_ymouse:
            {
                AptMatrix cur = gIdentityMatrix;
                for (const AptCIH *pCur = pCIH; pCur != NULL; pCur = pCur->GetDisplayListParent())
                {
                    gpRenderingContext->multMatrix(&cur, pCur->GetPositionMatrixConst(), &cur);
                }
                float nx = (float)gpCurrentTargetSim->GetAnimationTarget()->GetXMousePos() - cur.tx;      // Translate then rotate mouse position
                float ny = (float)gpCurrentTargetSim->GetAnimationTarget()->GetYMousePos() - cur.ty;
                fFloat = nx * cur.c + ny * cur.d;
            }
            break;

            case AptSpriteMethod_hitTest:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(hitTest);
            }
            case AptSpriteMethod_startDrag:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(startDrag);
            }
            case AptSpriteMethod_loadVariables:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(loadVariables);
            }
            case AptSpriteMethod_gotoAndPlay:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(gotoAndPlay);
            }
            case AptSpriteMethod_gotoAndStop:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(gotoAndStop);
            }
            case AptSpriteMethod_attachMovie:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(attachMovie);
            }
            case AptSpriteMethod_play:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(play);
            }
            case AptSpriteMethod_stop:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(stop);
            }
            case AptSpriteMethod_prevFrame:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(prevFrame);
            }
            case AptSpriteMethod_nextFrame:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(nextFrame);
            }
            case AptSpriteMethod_getBytesTotal:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(getBytesTotal);
            }
            case AptSpriteMethod_getBytesLoaded:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(getBytesLoaded);
            }
            case AptSpriteMethod_duplicateMovieClip:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(duplicateMovieClip);
            }
            case AptSpriteMethod_removeMovieClip:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(removeMovieClip);
            }
            case AptSpriteMethod_loadMovie:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(loadMovie);
            }
            case AptSpriteMethod_unloadMovie:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(unloadMovie);
            }
            case AptSpriteMethod_createTextField:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(createTextField);
            }
            case AptSpriteMethod_removeTextField:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(removeTextField);
            }
            case AptSpriteMethod_getDepth:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(getDepth);
            }
            case AptSpriteMethod_getBounds:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(getBounds);
            }
            case AptSpriteMethod_createEmptyMovieClip:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(createEmptyMovieClip);
            }
            case AptSpriteMethod_swapDepths:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(swapDepths);
            }
            case AptSpriteMethod_setMask:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(setMask);
            }
            case AptSpriteMethod_localToGlobal:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(localToGlobal);
            }

            case AptPropertyNumber_raster:
            {
                return AptBoolean::Create(pCIH->IsRasterized());
            }
            case AptPropertyNumber_rasterthreshold:
            {
                return AptInteger::Create(pCIH->GetRasterThreshold());
            }
            case AptPropertyNumber_skipeval:
            {
                AptBoolean *pBoolean = AptBoolean::Create(pCIH->IsSkipEval());
                return pBoolean;
            }

            case AptPropertyNumber_name:
            {
                AptString *pString = AptString::Create();
                *pString->GetInternalString() = pCIH->GetInstanceName();
                return (pString);
            }
            case AptPropertyNumber_url:
            {
                AptString *pTemp = AptString::Create();
                EAStringC sBuf;
                AptActionInterpreter::getName(pContext->c_cih(), sBuf);
                pTemp->cpy(sBuf.c_str());
                return pTemp;
            }
            case AptSpriteMethod_getTextFormat:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(getTextFormat);
            }
            case AptSpriteMethod_getNewTextFormat:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(getNewTextFormat);
            }
            case AptSpriteMethod_setTextFormat:
            {
                APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(setTextFormat);
            }
            default:
            {
                // not a built-in member: objectMemberLookup is called first from getVariable
                return NULL;
            }
        }
        return AptFloat::Create(fFloat);
    }
    else
    {
        return 0;
    }
}

/**
  \brief Sets a member of the instance: the text field properties of a dynamic text field (some
         fall through to the movie clip properties), then the movie clip properties and the clip
         event handlers (which update the event bits, the dirty state and the input set).
  \param pContext  The instance (a handle).
  \param pName     The member name.
  \param pValue    The value.
  \return          true when the member was a built-in one.
*/
// 0x83A3C120
bool AptCIH::objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue)
{
    if (pContext->c_cih()->IsDynamicTextInst())
    {
        TextMembers *pProp = TextMembersIndex::in_word_set(pName->c_str(), pName->Size());
        if (pProp)
        {
            AptCharacterTextInst *pTextInst = pContext->c_cih()->GetDynamicTextInst();
            switch (pProp->nIndex)
            {
                case AptTextPropertyautoSize:
                {
                    EAStringC szBuf;
                    pValue->toString(szBuf);
                    szBuf.MakeLower();      // string compares are case insensitive, as in Flash

                    if (pTextInst->GetBoxAlignment() == AptStringAlignment_None &&
                        (szBuf != *StringPool::GetString(SC_false) || szBuf != *StringPool::GetString(SC_none)))
                    {
                        pTextInst->SetStateFlags(APT_TEXTFIELD_AUTOSIZE);
                    }
                    else
                    {
                        pTextInst->SetStateFlags(APT_TEXTFIELD_ASCHANGE);
                    }

                    if (szBuf == *StringPool::GetString(SC_left) || szBuf == *StringPool::GetString(SC_true))
                    {
                        pTextInst->SetBoxAlignment(AptStringAlignment_Left);
                    }
                    else if (szBuf == *StringPool::GetString(SC_center))
                    {
                        pTextInst->SetBoxAlignment(AptStringAlignment_Center);
                    }
                    else if (szBuf == *StringPool::GetString(SC_right))
                    {
                        pTextInst->SetBoxAlignment(AptStringAlignment_Right);
                    }
                    else if (szBuf == *StringPool::GetString(SC_false) || szBuf == *StringPool::GetString(SC_none))
                    {
                        pTextInst->SetBoxAlignment(AptStringAlignment_None);
                    }
                    pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                    pTextInst->SetStateFlags(APT_TEXTFIELD_DIRTY);
                    return (true);
                }
                case AptTextPropertybackground:
                {
                    bool nVal = pValue->toBool();
                    pTextInst->SetDrawsBackground((bool)nVal);
                    pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                    pTextInst->SetStateFlags(APT_TEXTFIELD_BACKGROUND);
                    return (true);
                }
                case AptTextPropertybackgroundColor:
                {
                    pTextInst->SetBackgroundColor(pValue->toInteger());
                    pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                    pTextInst->SetStateFlags(APT_TEXTFIELD_BGCOLOR);
                    return (true);
                }
                case AptTextPropertyborder:
                {
                    bool nVal = pValue->toBool();
                    pTextInst->SetDrawsBorder((bool)nVal);
                    pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                    pTextInst->SetStateFlags(APT_TEXTFIELD_BORDER);
                    return (true);
                }
                case AptTextPropertyborderColor:
                {
                    pTextInst->SetBorderColor(pValue->toInteger());
                    pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                    pTextInst->SetStateFlags(APT_TEXTFIELD_BORDERCOLOR);
                    return (true);
                }
                case AptTextPropertyhscroll:
                {
                    // Indicates the horizontal scroll value of a text field.
                    return (true);
                }
                case AptTextPropertymaxChars:
                {
                    // The maximum number of characters of an input field: not supported.
                    return (true);
                }
                case AptTextPropertymultiline:
                {
                    bool bVal = pValue->toBool();
                    pTextInst->SetMultiline(bVal);
                }
                break;
                case AptTextPropertyscroll:
                {
                    int nNewScroll = pValue->toInteger();
                    unsigned int nOldScroll = pTextInst->GetScroll();

                    // Reallocate first to compare with an up to date maxscroll.
                    if (pTextInst->GetStateFlags() & (APT_TEXTFIELD_DIRTY))
                    {
                        pContext->c_cih()->EnsureStringAllocated(pContext->c_cih()->GetDisplayListParent());
                    }

                    pTextInst->SetScroll(nNewScroll);
                    // scroll is 1 based and ranges from 1 to maxscroll (total lines - visible lines).
                    if (pTextInst->GetScroll() > pTextInst->GetMaxScroll())
                    {
                        pTextInst->SetScroll(pTextInst->GetMaxScroll());
                    }
                    if (pTextInst->GetScroll() < 1)
                    {
                        pTextInst->SetScroll(1);
                    }

                    // compare after the bounds checking of the passed in value
                    if (nOldScroll != pTextInst->GetScroll())
                    {
                        pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                        pTextInst->SetStateFlags(APT_TEXTFIELD_TEXTCHANGE | APT_TEXTFIELD_DIRTY);
                    }
                }
                break;
                case AptTextPropertytext:
                {
                    EAStringC sBuf;
                    pValue->toString(sBuf);

                    if (pTextInst->GetTextValueConst() != sBuf)
                    {
                        pTextInst->SetTextValue(sBuf);

                        if (pTextInst->GetVarValueConst().IsEmpty() == false)
                        {
                            AptString *pString;
                            AptCIH *pCIH = pContext->c_cih();
                            while (pCIH && !pCIH->IsSpriteInstBase())
                            {
                                if (pCIH->GetDisplayListParent() == NULL)
                                {
                                    break;
                                }
                                pCIH = pCIH->GetDisplayListParent();
                            }

                            // Set the variable to a new string (modifying the string in place
                            // once modified a constant string).
                            pString = AptString::Create();
                            *pString->GetInternalString() = sBuf;
                            gAptActionInterpreter.setVariable(pCIH, NULL, &pTextInst->GetVarValueConst(), pString);
                        }
                        pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                        pTextInst->SetStateFlags(APT_TEXTFIELD_TEXTCHANGE | APT_TEXTFIELD_DIRTY);
                    }
                    return (true);
                }
                case AptTextPropertytextColor:
                {
                    pTextInst->SetTextColor(pValue->toInteger() | 0xff000000);
                    pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                    pTextInst->SetStateFlags(APT_TEXTFIELD_TEXTCOLOR);
                    if (pTextInst->GetTextFormatConst() != NULL)
                    {
                        pTextInst->GetTextFormatWritable()->nColor = pTextInst->GetTextColor() & 0xffffff;
                    }
                    return (true);
                }
                case AptTextPropertytype:
                {
                    // no need to set: can only be dynamic
                    return (true);
                }
                case AptTextPropertyvariable:
                {
                    EAStringC strBuf;
                    pValue->toString(strBuf);

                    if (pTextInst->GetVarValueConst() != strBuf)
                    {
                        pTextInst->SetVarValue(strBuf);
                        pTextInst->SetText(pContext->c_cih());
                        pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                        pTextInst->SetStateFlags(APT_TEXTFIELD_TEXTCHANGE | APT_TEXTFIELD_DIRTY);
                    }
                    return (true);
                }
                case AptTextPropertywordWrap:
                {
                    bool bVal = pValue->toBool();
                    pTextInst->SetWordWrap(bVal);
                    pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                    pTextInst->SetStateFlags(APT_TEXTFIELD_WORDWRAP | APT_TEXTFIELD_DIRTY);
                    return (true);
                }
                case AptTextProperty_height:
                {
                    // Flash does not change the size if a negative number is passed in.
                    if (!pValue->isUndefined())
                    {
                        float fFloat = pValue->toFloat();
                        if (fFloat < 0.0f)
                            return 1;
                        // the height is relative to the top side, not 0
                        pTextInst->GetBoundsWritable().fBottom = pTextInst->GetBoundsWritable().fTop + fFloat;
                        pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                        pTextInst->SetStateFlags(APT_TEXTFIELD_HEIGHT | APT_TEXTFIELD_DIRTY);
                        return (true);
                    }
                    return (false);
                }
                case AptTextProperty_width:
                {
                    // Flash does not change the size if a negative number is passed in.
                    if (!pValue->isUndefined())
                    {
                        float fFloat = pValue->toFloat();
                        if (fFloat < 0.0f)
                            return 1;
                        // the width is relative to the left side, not 0
                        pTextInst->GetBoundsWritable().fRight = pTextInst->GetBoundsWritable().fLeft + fFloat;
                        pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
                        pTextInst->SetStateFlags(APT_TEXTFIELD_WIDTH | APT_TEXTFIELD_DIRTY);
                        return (true);
                    }
                    return (false);
                }
                case AptTextPropertymouseWheelEnabled:
                {
                    // no mouse in this version
                }
                break;
            }
        }
    }

    if (pContext->c_cih()->IsSpriteInstBase() || pContext->c_cih()->IsButtonInst() ||
        pContext->c_cih()->IsDynamicTextInst() || pContext->c_cih()->IsLevelInst())
    {
        SpriteMembers *pProp = SpriteMembersIndex::in_word_set(pName->c_str(), pName->Size());
        if (pProp)
        {
            AptCIH *pCIH = pContext->c_cih();
            float fFloat;
            switch (pProp->nIndex)
            {
                case AptPropertyNumber_x:
                {
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        if (pCIH->IsDynamicTextInst())
                        {
                            fFloat += 2.f;
                        }
                        pCIH->SetProceduralProperty(AptProceduralProperty_X, fFloat, true);
                        return (true);
                    }
                    return (false);
                }
                case AptPropertyNumber_y:
                {
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        if (pCIH->IsDynamicTextInst())
                        {
                            fFloat += 2.f;
                        }
                        pCIH->SetProceduralProperty(AptProceduralProperty_Y, fFloat, true);
                        return (true);
                    }
                    return (false);
                }
                case AptPropertyNumber_rotation:
                {
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->SetProceduralProperty(AptProceduralProperty_Rotation, fFloat, true);
                        return (true);
                    }
                    return (false);
                }
                case AptPropertyNumber_alpha:
                {
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->SetProceduralProperty(AptProceduralProperty_Alpha, fFloat, true);
                        return (true);
                    }
                    return (false);
                }
                case AptPropertyNumber_xscale:
                {
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->SetProceduralProperty(AptProceduralProperty_XScale, fFloat, true);
                        return (true);
                    }
                    return (false);
                }
                case AptPropertyNumber_yscale:
                {
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->SetProceduralProperty(AptProceduralProperty_YScale, fFloat, true);
                        return (true);
                    }
                    return (false);
                }
                case AptPropertyNumber_visible:
                {
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->SetProceduralProperty(AptProceduralProperty_Visible, fFloat, true);
                        return (true);
                    }
                    return (false);
                }
                case AptPropertyNumber_width:
                {
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->SetProceduralProperty(AptProceduralProperty_Width, fFloat, true);
                        return (true);
                    }
                    return (false);
                }
                case AptPropertyNumber_height:
                {
                    if (!pValue->isUndefined())
                    {
                        fFloat = pValue->toFloat();
                        pCIH->SetProceduralProperty(AptProceduralProperty_Height, fFloat, true);
                        return (true);
                    }
                    return (false);
                }

                case AptPropertyNumber_skipeval:
                {
                    if (pValue != NULL && pValue->isBoolean())
                    {
                        pCIH->SetSkipEval(pValue->c_boolean()->GetBool());
                    }
                    else
                    {
#line 3928
                        APT_ASSERT(pValue->isBoolean() && "_skipeval property has to be a boolean");
                    }
                }
                break;

                case AptPropertyNumber_raster:
                {
                    if (pValue != NULL && pValue->isBoolean())
                    {
                        pCIH->SetRasterized(pValue->c_boolean()->GetBool());
                    }
                    else
                    {
#line 3943
                        APT_ASSERT(pValue->isBoolean() && "_raster property has to be a boolean");
                    }
                }
                break;

                case AptPropertyNumber_rasterthreshold:
                {
                    if (pValue != NULL && pValue->isInteger())
                    {
                        pCIH->SetRasterThreshold((unsigned short)pValue->c_integer()->GetInt());
                    }
                    else
                    {
#line 3956
                        APT_ASSERT(pValue->isInteger() && "_rasterthreshold property has to be an integer");
                    }
                }
                break;

                case AptPropertyNumber_name:
                {
                    if (!pValue->isUndefined())
                    {
                        AptCIH *pParent = pCIH->GetDisplayListParent();

                        if (pParent)
                        {
                            // Unset the current name.
                            _APT_INC(pCIH);
                            pParent->GetCharacterInst()->GetNativeHash()->Unset(&pCIH->mMyName);

                            // Set the name of the CIH to the new name.
                            pValue->toString(pCIH->mMyName);

                            // The parent's native hash maps the new name to the CIH.
                            pParent->GetCharacterInst()->GetNativeHash()->Set(&pCIH->mMyName, pCIH);
                            _APT_DEC(pCIH);
                        }
                        else
                        {
                            // Set the name of the CIH to the new name (root level case).
                            pValue->toString(pCIH->mMyName);
                        }

                        return (true);
                    }
                    return (false);
                }

                case AptSpriteMethod_onData:
                case AptSpriteMethod_onEnterFrame:
                case AptSpriteMethod_onLoad:
                case AptSpriteMethod_onUnload:
                {
                    if (pContext->c_cih()->IsDynamicTextInst()) return false;
                    int nTableIndex = pProp->nIndex - AptSpriteMethod_onData;
                    int nFlag = aSpriteGperfToActionFlag[nTableIndex];

                    pCIH->GetNativeHashVirtual()->Set(pName, pValue);
                    if (pValue == NULL || pValue->isUndefined())
                    {
                        pCIH->RemoveEventHandler(nFlag);
                    }
                    else
                    {
                        pCIH->SetEventHandler(nFlag);
                        // A movie clip with an onEnterFrame function must be ticked: it is dirty.
                        if (pProp->nIndex == AptSpriteMethod_onEnterFrame)
                        {
                            pCIH->SetDirtyState(true, true);
                        }
                    }
                    return true;
                }
                case AptSpriteMethod_onDragOut:
                case AptSpriteMethod_onDragOver:
                case AptSpriteMethod_onKeyDown:
                case AptSpriteMethod_onKeyUp:
                case AptSpriteMethod_onMouseDown:
                case AptSpriteMethod_onMouseMove:
                case AptSpriteMethod_onMouseUp:
                case AptSpriteMethod_onPress:
                case AptSpriteMethod_onRelease:
                case AptSpriteMethod_onReleaseOutside:
                case AptSpriteMethod_onRollOut:
                case AptSpriteMethod_onRollOver:
                {
                    if (pContext->c_cih()->IsDynamicTextInst()) return false;
                    int nTableIndex = pProp->nIndex - AptSpriteMethod_onData;
                    int nFlag = aSpriteGperfToActionFlag[nTableIndex];

                    AptNativeHash *pNativeHash = pCIH->GetNativeHashVirtual();
                    pNativeHash->Set(pName, pValue);
                    if (pValue == NULL || pValue->isUndefined())
                    {
                        pCIH->RemoveEventHandler(nFlag);
                        // only the input set events count here
                        if (pContext->c_cih()->IsSpriteInst() && !(pCIH->HasEvent(AptEventActionFlag_InputEvents)))
                        {
                            if (gpCurrentTargetSim->GetAnimationTarget()->GetInputSet()->has(pCIH))
                            {
                                gpCurrentTargetSim->GetAnimationTarget()->GetInputSet()->remove(pCIH);
                            }
                        }
                    }
                    else
                    {
                        pCIH->SetEventHandler(nFlag);
                        // animation instances go in the input set too
                        if ((pContext->c_cih()->IsSpriteInst() || pContext->c_cih()->IsAnimationInst()) && !gpCurrentTargetSim->GetAnimationTarget()->GetInputSet()->has(pCIH))
                        {
                            gpCurrentTargetSim->GetAnimationTarget()->GetInputSet()->add(pCIH);
                        }
                    }
                    return true;
                }
            }

            if ((pName->EqualNoCase("x")) ||
                (pName->EqualNoCase("y")) ||
                (pName->EqualNoCase("rotation")) ||
                (pName->EqualNoCase("alpha")) ||
                (pName->EqualNoCase("xscale")) ||
                (pName->EqualNoCase("yscale")) ||
                (pName->EqualNoCase("visible")) ||
                (pName->EqualNoCase("width")) ||
                (pName->EqualNoCase("height")))
            {
                AptDebuggerPrint(kAptDebugMsgWarningLvl, "AptCharacterInst (MovieClip): Incorrect case for '%s'.\n", pName->c_str());
#line 4089
                APT_ASSERT(0);
            }

            return (false);
        }
        else if (pName->EqualNoCase("this"))         // keeping this code as original
        {
#line 4098
            APT_ASSERT(NOT_REACHED);
        }
    }
    return (false);
}

/**
  \brief Drops a reference. A zombie keeps its last reference (the zombie vector's); a handle
         losing its last reference must be off any display list.
*/
// 0x83A03930
void AptCIH::Release()
{
    int nRefCount = getRefCount();

#line 4139
    APT_ASSERT(nRefCount > 0);

    if (GetCIHState() == AptCIH::AptCIHState_Zombie && nRefCount == 1)
    {
        return;
    }

    if (nRefCount == 1)
    {
#line 4148
        APT_ASSERT(mpNext == NULL && mpPrev == NULL);
    }

    AptValueGC::Release();
}

/**
  \brief For a dynamic text instance: updates the text from its variable and, when the field
         changed, has the game allocate its rendered string again (pfnAllocateString), taking
         back the bounds, scroll range and text size the game measured.
  \param pCIH  The instance's display list parent (where the variable lives).
*/
// 0x83A387C0
void AptCIH::EnsureStringAllocated(AptCIH *pCIH)
{
    AptCharacterTextInst *pTextInst = this->GetDynamicTextInst();
    const AptCharacter *pChar = pTextInst->GetCharacterConst();

    pTextInst->UpdateText(pCIH);

    if ((pTextInst->GetStateFlags() & APT_TEXTFIELD_NONE) == 0)
    {
        // Need a new string allocation: if there was an old one, get rid of it.
        if (pTextInst->GetZID() && pTextInst->GetZID() != &sEmptyAssetString)
        {
            pTextInst->SetZID(NULL);
        }

        AptCharacterAnimation *pParentAnim = &pCIH->c_cih()->mpCharacterInst->GetCharacterConst()->pParentAnim->animation;
#line 4198
        APT_ASSERT(pParentAnim);

        // and allocate the new one
        if (pTextInst->GetTextValueConst().IsEmpty())
        {
            pTextInst->SetZID(&sEmptyAssetString);

            if (pTextInst->GetBoxAlignment() != AptStringAlignment_None)
            {
                if (pTextInst->GetWordWrap() == false)
                {
                    pTextInst->GetBoundsWritable().fRight = pTextInst->GetBoundsConst().fLeft + 4.f;
                }
                pTextInst->GetBoundsWritable().fBottom = pTextInst->GetBoundsConst().fTop + 4.f;
            }

            pTextInst->SetTextWidth(0.f);
            pTextInst->SetTextHeight(0.f);
            pTextInst->SetMaxScroll(1);     // maxscroll of an empty string
        }
        else
        {
            AptAllocateStringParameters asp;
            asp.bMultiline      = pTextInst->GetMultiline();
            asp.bWordWrap       = pTextInst->GetWordWrap();
            asp.eAlignment      = pTextInst->GetAlignment();
            asp.eBoxAlignment   = pTextInst->GetBoxAlignment();
            asp.fFontHeight     = pTextInst->GetFontSize();

            // A setTextFormat colour overrides the field's.
            if (pTextInst->GetTextFormatConst() && pTextInst->GetTextFormatConst()->nColor != -1)
            {
                asp.nColour = pTextInst->GetTextFormatConst()->nColor | 0xff000000;
            }
            else
            {
                asp.nColour = pTextInst->GetTextColor();
            }

            asp.nLineOffset = pTextInst->GetScroll();

            // A setTextFormat font name overrides the field's font.
            if (pTextInst->GetTextFormatConst() && !pTextInst->GetTextFormatConst()->pFontName.IsEmpty())
            {
                asp.szFontName = pTextInst->GetTextFormatConst()->pFontName.c_str();
            }
            else if (pChar->text.nFontID >= 0)
            {
                asp.szFontName = pParentAnim->apCharacters[pTextInst->GetFontID()]->font.szName;
            }
            else
            {
                asp.szFontName = NULL;
            }

            asp.szString = pTextInst->GetTextValueConst().c_str();

            // the text field's bounding box
            asp.x0 = pTextInst->GetBoundsConst().fLeft;
            asp.x1 = pTextInst->GetBoundsConst().fRight;
            asp.y0 = pTextInst->GetBoundsConst().fTop;
            asp.y1 = pTextInst->GetBoundsConst().fBottom;

            asp.nBackColor      = pTextInst->GetBackgroundColor();
            asp.nBorderColor    = pTextInst->GetBorderColor();
            asp.bBackground     = pTextInst->GetDrawsBackground();
            asp.bBorder         = pTextInst->GetDrawsBorder();
            asp.eFlags          = pTextInst->GetStateFlags();
            asp.pCurrString     = pTextInst->GetZID();
            if (asp.pCurrString == &AptCIH::sEmptyAssetString)
            {
                asp.pCurrString = NULL;
            }

            if (pTextInst->GetTextFormatConst() == NULL)
            {
                asp.nFontStyle   = AptFontStyle_Normal;
                asp.nIndent      = -1;
                asp.nLeftMargin  = -1;
                asp.nRightMargin = -1;
            }
            else
            {
                if (pTextInst->GetTextFormatConst()->nFontStyle == AptFontStyle_None)
                {
                    asp.nFontStyle = AptFontStyle_Normal;
                }
                else
                {
                    asp.nFontStyle = pTextInst->GetTextFormatConst()->nFontStyle;
                }
                asp.nIndent      = pTextInst->GetTextFormatConst()->nIndent;
                asp.nLeftMargin  = pTextInst->GetTextFormatConst()->nLeftMargin;
                asp.nRightMargin = pTextInst->GetTextFormatConst()->nRightMargin;
            }

            // Create the new string.
            pTextInst->SetZID(gAptFuncs.pfnAllocateString(&asp));

            // With autoSize, get the new boundary.
            if (pTextInst->GetBoxAlignment() != AptStringAlignment_None)
            {
                // autoSize right or center moves the field's _x
                float fW = pTextInst->GetBoundsConst().fRight - pTextInst->GetBoundsConst().fLeft;
                float fW2 = asp.x1 - asp.x0;
                if (pTextInst->GetBoxAlignment() == AptStringAlignment_Center)
                {
                    this->SetProceduralProperty(AptProceduralProperty_X, (this->GetPositionMatrixConst()->tx - (fW2 - fW) / 2.f), true);
                }
                else if (pTextInst->GetBoxAlignment() == AptStringAlignment_Right)
                {
                    this->SetProceduralProperty(AptProceduralProperty_X, (this->GetPositionMatrixConst()->tx + fW) - fW2, true);
                }
            }

            if (pTextInst->GetBoundsConst().fLeft != asp.x0)
                pTextInst->GetBoundsWritable().fLeft = asp.x0;
            if (pTextInst->GetBoundsConst().fRight != asp.x1)
                pTextInst->GetBoundsWritable().fRight = asp.x1;
            if (pTextInst->GetBoundsConst().fTop != asp.y0)
                pTextInst->GetBoundsWritable().fTop = asp.y0;
            if (pTextInst->GetBoundsConst().fBottom != asp.y1)
                pTextInst->GetBoundsWritable().fBottom = asp.y1;
            if (pTextInst->GetMaxScroll() != asp.nMaxScroll)
                pTextInst->SetMaxScroll(asp.nMaxScroll);

            // adjust scroll
            if (pTextInst->GetScroll() > pTextInst->GetMaxScroll())
            {
                pTextInst->SetScroll(pTextInst->GetMaxScroll());
            }

            if (pTextInst->GetTextWidth() != asp.fTextWidth)
                pTextInst->SetTextWidth(asp.fTextWidth);
            if (pTextInst->GetTextHeight() != asp.fTextHeight)
                pTextInst->SetTextHeight(asp.fTextHeight);
            if (pTextInst->GetLength() != asp.fStrLen)
                pTextInst->SetLength(asp.fStrLen);
        }

        pTextInst->SetStateFlags(APT_TEXTFIELD_NONE);
    }
}

/**
  \brief Gives back the game's rendered strings of every text field below the instance (they are
         allocated again, AptDeallocAllAssetString).
*/
// 0x83A039F0
void AptCIH::DeallocAssetStringRecursive()
{
    if (IsSpriteInstBase())
    {
        AptCharacterSpriteInstBase *pSpriteInst = GetSpriteInstBase();
        pSpriteInst->mDisplayList.DeallocAssetStringRecursive();
    }
    else if (IsDynamicTextInst())
    {
        AptCharacterTextInst *pTextInst = GetDynamicTextInst();
        if (pTextInst->GetZID() && pTextInst->GetZID() != &sEmptyAssetString)
        {
            // The string must be allocated again: clear APT_TEXTFIELD_NONE too, or the next
            // EnsureStringAllocated would not call pfnAllocateString.
            pTextInst->SetStateFlags(APT_TEXTFIELD_FUPDATE | APT_TEXTFIELD_DIRTY);
            pTextInst->ClearStateFlags(APT_TEXTFIELD_NONE);
            gAptFuncs.pfnDeallocateString(pTextInst->GetZID(), APT_TEXTFIELD_FUPDATE);
        }
        pTextInst->SetZID(0);
    }
}

/**
  \brief Grows a bounding rectangle by the instance's bounds under a transform (recursively for
         display lists; morphs are not supported).
  \param pRenderingContext  The rendering context.
  \param pCurrentTransform  The transform to the target space.
  \param pRect              The rectangle to grow.
*/
// 0x83A03AF8
void AptCIH::GetBoundingRect(AptRenderingContext *pRenderingContext, const AptMatrix *pCurrentTransform, AptRect *pRect) const
{
    const AptMatrix *pMyTransformMatrix = GetPositionMatrixConst();
    const AptCharacterInst *pInst = mpCharacterInst;

    if (pInst == NULL || IsLevelInst())
        return;

    // This function recurses, so put the matrix on the heap to avoid a stack overflow.
    AptMatrix *pMatrixMult = (AptMatrix *)gpNonGCPoolManager->SizeVerifyAllocate(sizeof(AptMatrix));

    pRenderingContext->multMatrix(pCurrentTransform, pMyTransformMatrix, pMatrixMult);

    if (pInst->IsSpriteInstBase())
    {
        const AptCharacterSpriteInstBase *pSpriteInst = GetSpriteInstBase();
        pSpriteInst->mDisplayList.GetBoundingRect(pRenderingContext, pMatrixMult, pRect);
    }
    else if (pInst->IsDynamicTextInst())
    {
        const AptCharacterTextInst *pTextInst = GetDynamicTextInst();

        // the text field's bounds
        pRenderingContext->expandBoundingRect(&pTextInst->GetBoundsConst(), pMatrixMult, pRect);
    }
    else if (pInst->IsMorphInst())
    {
        AptDebuggerPrint(kAptDebugMsgDebugLvl, " [APT] Attempting to get the bounding box or shape morphed object\n [APT] bounding box calculation on morphs is not supported...\n");
    }
    else
    {
        pInst->GetCharacterConst()->GetBoundingRect(pRenderingContext, pMatrixMult, pRect);
    }

    gpNonGCPoolManager->SizeVerifyDeallocate(pMatrixMult, sizeof(AptMatrix));
}

/**
  \brief The instance's bounds in its own coordinates (all zero for an empty movie clip).
  \param pRect  Receives the bounds.
*/
// 0x83A03C60
void AptCIH::GetBoundingRect(AptRect *pRect) const
{
#line 4542
    APT_ASSERT(pRect);
    pRect->fLeft = FLT_MAX;
    pRect->fTop = FLT_MAX;
    pRect->fRight = -FLT_MAX;
    pRect->fBottom = -FLT_MAX;
    GetBoundingRect(gpRenderingContext, &gIdentityMatrix, pRect);

    // empty movie clips have 0-size extents
    if ((pRect->fBottom == -FLT_MAX) && (pRect->fTop == FLT_MAX) &&
        (pRect->fLeft == FLT_MAX) && (pRect->fRight == -FLT_MAX))
    {
        pRect->fBottom = pRect->fTop = 0;
        pRect->fLeft = pRect->fRight = 0;
    }
}

/**
  \brief The instance's bounds in stage coordinates.
  \param pRect  Receives the bounds.
*/
// 0x83A03D58
void AptCIH::GetGlobalBoundingRect(AptRect *pRect) const
{
#line 4579
    APT_ASSERT(pRect);

    // The transform of the parents to the stage (this call does not recurse).
    AptMatrix MatrixCur = gIdentityMatrix;
    for (const AptCIH *pCur = this->GetDisplayListParent(); pCur != NULL; pCur = pCur->GetDisplayListParent())
    {
        gpRenderingContext->multMatrix(pCur->GetPositionMatrixConst(), &MatrixCur, &MatrixCur);
    }

    pRect->fLeft = FLT_MAX;
    pRect->fTop = FLT_MAX;
    pRect->fRight = -FLT_MAX;
    pRect->fBottom = -FLT_MAX;
    GetBoundingRect(gpRenderingContext, &MatrixCur, pRect);
}

/**
  \brief The instance's position on the stage.
  \param pfX  Receives x (may be NULL).
  \param pfY  Receives y (may be NULL).
*/
// 0x839FD340
void AptCIH::GetGlobalTranslation(float *pfX, float *pfY) const
{
    AptMatrix cur = gIdentityMatrix;
    for (const AptCIH *pCur = this; pCur != NULL; pCur = pCur->GetDisplayListParent())
    {
        gpRenderingContext->multMatrix(&cur, pCur->GetPositionMatrixConst(), &cur);
    }

    if (pfX)
    {
        *pfX = cur.tx;
    }
    if (pfY)
    {
        *pfY = cur.ty;
    }
}

#define EPSILON             0.0001f

/**
  \brief A movie clip property from the instance's matrix, colour transform, bounds or render
         state (_x, _xscale, _rotation, _alpha, _visible ...).
  \param eProperty  The property.
  \return           Its value (-1 for an unknown property).
*/
// 0x83A03E98
float AptCIH::GetProceduralProperty(AptProceduralProperty eProperty) const
{
    const AptMatrix *matrix = GetPositionMatrixConst();
    const AptCXForm *cxform = GetColorMatrixConst();

    switch (eProperty)
    {
        case AptProceduralProperty_X:
        {
            return matrix->tx;
        }
        case AptProceduralProperty_Y:
        {
            return matrix->ty;
        }
        case AptProceduralProperty_XScale:
        {
            if (fabsf(matrix->b) < EPSILON && fabsf(matrix->c) < EPSILON)
            {
                return matrix->a * 100.f;
            }
            return (matrix->a / GetCosAngle(matrix)) * 100.f;
        }
        case AptProceduralProperty_YScale:
        {
            if (fabsf(matrix->b) < EPSILON && fabsf(matrix->c) < EPSILON)
            {
                return matrix->d * 100.f;
            }
            return (matrix->d / GetCosAngle(matrix)) * 100.f;
        }
        case AptProceduralProperty_Width:
        {
            AptRect rect;
            GetBoundingRect(&rect);
            float fFloat = rect.fRight - rect.fLeft;
            return fFloat = (fFloat < 0) ? 0 : fFloat;
        }
        case AptProceduralProperty_Height:
        {
            AptRect rect;
            GetBoundingRect(&rect);
            float fFloat = rect.fBottom - rect.fTop;
            return fFloat = (fFloat < 0) ? 0 : fFloat;
        }
        case AptProceduralProperty_Rotation:
        {
            if (fRot != NULL)
            {
                return *fRot;
            }
            else
            {
                if (fabsf(matrix->b) < EPSILON && fabsf(matrix->c) < EPSILON)
                {
                    return 0.f;
                }
                float t2 = (float)acos(GetCosAngle(matrix)) * TODEGREES;
                return matrix->b < 0.f ? -t2 : t2;
            }
        }
        case AptProceduralProperty_Alpha:
        {
            // Flash wants this value in the 0-100 range, not 0-255.
            return cxform->scale.GetValuef(AptColorHelper::Alpha) * (100.f / AptColorHelperScale::SCALE_FACTOR);
        }
        case AptProceduralProperty_TR:
        {
            return cxform->translate.GetValuef(AptColorHelper::Red);
        }
        case AptProceduralProperty_TG:
        {
            return cxform->translate.GetValuef(AptColorHelper::Green);
        }
        case AptProceduralProperty_TB:
        {
            return cxform->translate.GetValuef(AptColorHelper::Blue);
        }
        case AptProceduralProperty_Visible:
        {
            return ((float)mpCharacterInst->GetIsVisible());
        }
        default:
        {
            break;
        }
    }
    return -1;
}

#define FLASH_SCALE_LIMIT   1.13225728740063f

/**
  \brief Sets a movie clip property in the instance's matrix, colour transform or render state.
  \param eProperty  The property.
  \param fValue     The value.
  \param bASFlag    true when ActionScript sets it (marks the handle as changed by script).
*/
// 0x83A11260
void AptCIH::SetProceduralProperty(AptProceduralProperty eProperty, float fValue, bool bASFlag)
{
    AptMatrix *matrix = NULL;
    AptCXForm *cxform = NULL;

    switch (eProperty)
    {
        case AptProceduralProperty_Width:
        {
            SetASChanged(bASFlag);
            AptRect rect;
            if (fValue < 0.f)
            {
                return;                           // flash does not change the size if a negative number is passed in.
            }
            else if (fValue == 0.f)
            {
                fValue = EPSILON;                 // Set to a small precision value if set to zero
            }

            // Apt doesn't handle setting the size of an empty movie clip.
            GetBoundingRect(&rect);
            float fWidthVal = (rect.fRight - rect.fLeft);
            if (fWidthVal == 0.0f)
            {
                return;
            }

            matrix = GetPositionMatrixWritable();
            // Without rotation the width sets the xscale; with rotation (or a scale applied
            // before a rotation) the local X axis is scaled by newValue / width.
            float newValue = 0.f;

            if (fabsf(matrix->b) < EPSILON && fabsf(matrix->c) < EPSILON)
            {
                float fScaleScale = (fValue / (fWidthVal));
                if (fScaleScale < EPSILON)               // precision problem
                {
                    fScaleScale = EPSILON;
                }
                newValue = matrix->a * fScaleScale * 100.f;

                if (newValue < FLASH_SCALE_LIMIT)
                {
                    newValue = FLASH_SCALE_LIMIT;
                }

                SetProceduralProperty(AptProceduralProperty_XScale, newValue, true);
            }
            else
            {
                float fCurrentWidth = GetProceduralProperty(AptProceduralProperty_Width);
                if (fCurrentWidth == 0.0f)
                {
                    return;
                }

                // percentage by which the X scale changes
                float fScaleScale = fValue / fCurrentWidth;
                if (fScaleScale < EPSILON)
                {
                    fScaleScale = EPSILON;
                }

                // transform the local X axis
                matrix->a *= fScaleScale;
                matrix->b *= fScaleScale;
            }
            break;
        }
        case AptProceduralProperty_Height:
        {
            SetASChanged(bASFlag);
            AptRect rect;
            if (fValue < 0.f)
            {
                return;                           // flash does not change the size if a negative number is passed in.
            }
            else if (fValue == 0.f)
            {
                fValue = EPSILON;                 // Set to a small precision value if set to zero
            }

            // Apt doesn't handle setting the size of an empty movie clip.
            GetBoundingRect(&rect);
            float fHeightVal = (rect.fBottom - rect.fTop);
            if (fHeightVal == 0.0f)
            {
                return;
            }

            matrix = GetPositionMatrixWritable();
            float newValue = 0.f;

            if (fabsf(matrix->b) < EPSILON && fabsf(matrix->c) < EPSILON)
            {
                float fScaleScale = (fValue / (fHeightVal));
                if (fScaleScale < EPSILON)               // precision problem
                {
                    fScaleScale = EPSILON;
                }
                newValue = matrix->d * fScaleScale * 100.f;

                if (newValue < FLASH_SCALE_LIMIT)
                {
                    newValue = FLASH_SCALE_LIMIT;
                }

                SetProceduralProperty(AptProceduralProperty_YScale, newValue, true);
            }
            else
            {
                float fCurrentHeight = GetProceduralProperty(AptProceduralProperty_Height);
                if (fCurrentHeight == 0.0f)
                {
                    return;
                }

                // percentage by which the Y scale changes
                float fScaleScale = fValue / fCurrentHeight;
                if (fScaleScale < EPSILON)
                {
                    fScaleScale = EPSILON;
                }

                // transform the local Y axis
                matrix->c *= fScaleScale;
                matrix->d *= fScaleScale;
            }
            break;
        }
        case AptProceduralProperty_Rotation:
        {
            SetASChanged(bASFlag);
            // _rotation values in flash are forced to -180 to +180: 190 becomes -170.
            // (The fmod result is discarded: binary behaviour, also in 3.02.02, kept.)
            if (fValue > 180.0f || fValue < -180.0f)
            {
                fmod(fValue, 360.f);
            }
            if (fValue > 180.f)
            {
                fValue -= 360.f;
            }
            if (fRot == NULL)
            {
                fRot = (float *)gpNonGCPoolManager->SizeVerifyAllocate(sizeof(float));
            }
            *fRot = fValue;

            matrix = GetPositionMatrixWritable();

            fValue *= TORADIANS;
            // the scales, assuming the axes are perpendicular (divided by the cosine)
            float fInvCos = 1.f / GetCosAngle(matrix);
            float fXS = matrix->a * fInvCos;
            float fYS = fInvCos * matrix->d;

            float c = (float)cos(fValue);
            float s = (float)sin(fValue);

            matrix->a = fXS * c;
            matrix->d = fYS * c;
            matrix->b = s * fXS;
            matrix->c = -(s * fYS);
            break;
        }
        case AptProceduralProperty_XScale:
        {
            fValue *= 0.01f;
            SetASChanged(bASFlag);
            if (fValue == 0.0f)
            {
                fValue = 0.0001f;
            }

            matrix = GetPositionMatrixWritable();
            if (fabsf(matrix->b) < EPSILON && fabsf(matrix->c) < EPSILON)
            {
                matrix->a = fValue;
            }
            else
            {
                // keep the direction of the X axis
                float fInvLength = 1.f / GetVectorLength(matrix);
                float c = fInvLength * matrix->a;
                float s = fInvLength * matrix->b;
                matrix->a = c * fValue;
                matrix->b = s * fValue;
            }
            break;
        }
        case AptProceduralProperty_YScale:
        {
            fValue *= 0.01f;
            SetASChanged(bASFlag);
            if (fValue == 0.0f)
            {
                fValue = 0.0001f;
            }
            matrix = GetPositionMatrixWritable();
            if (fabsf(matrix->b) < EPSILON && fabsf(matrix->c) < EPSILON)
            {
                matrix->d = fValue;
            }
            else
            {
                // the Y axis is taken perpendicular to the X axis
                float fInvLength = 1.f / GetVectorLength(matrix);
                float c = fInvLength * matrix->a;
                float s = fInvLength * matrix->b;
                matrix->d = c * fValue;
                matrix->c = -(s * fValue);
            }
            break;
        }
        case AptProceduralProperty_X:
        {
            SetASChanged(bASFlag);
            matrix = GetPositionMatrixWritable();
            matrix->tx = fValue;
            break;
        }
        case AptProceduralProperty_Y:
        {
            SetASChanged(bASFlag);
            matrix = GetPositionMatrixWritable();
            matrix->ty = fValue;
            break;
        }
        case AptProceduralProperty_Alpha:
        {
            SetASChanged(bASFlag);
            cxform = GetColorMatrixWritable();
            // negative alpha values are capped at zero
            if (fValue < 0.f)
            {
                cxform->scale.SetValuef(AptColorHelper::Alpha, 0.f);
            }
            else
            {
                cxform->scale.SetValuef(AptColorHelper::Alpha, (float)(int)((fValue * 0.01f) * AptColorHelperScale::SCALE_FACTOR));
            }
            break;
        }
        case AptProceduralProperty_TR:
        {
            SetASChanged(bASFlag);
            cxform = GetColorMatrixWritable();
            cxform->translate.SetValuef(AptColorHelper::Red, fValue);
            break;
        }
        case AptProceduralProperty_TG:
        {
            SetASChanged(bASFlag);
            cxform = GetColorMatrixWritable();
            cxform->translate.SetValuef(AptColorHelper::Green, fValue);
            break;
        }
        case AptProceduralProperty_TB:
        {
            SetASChanged(bASFlag);
            cxform = GetColorMatrixWritable();
            cxform->translate.SetValuef(AptColorHelper::Blue, fValue);
            break;
        }
        case AptProceduralProperty_Visible:
        {
            bool boolValue;
            boolValue = (fValue > 0.5f) ? true : false;

            mpCharacterInst->SetIsVisible(boolValue);
            SetGeneralizedProcessDirtyState(boolValue);
            break;
        }
        default:
        {
            break;
        }
    }
}

/**
  \brief Associates a placed movie clip with its ActionScript class (Object.registerClass, kept
         in gpObjRegistrationHash): gives it a prototype, MovieClip.prototype or the class's as
         __proto__, runs the class constructor on it and adds it to the input set when the class
         handles input events.
*/
// 0x83A38EB0
void AptCIH::AssociateInstToClass()
{
    // This creates the prototype of the instance and sets its __proto__ to MovieClip.prototype,
    // which was already created as a global object.
    AptCharacterInst *pCharInst = mpCharacterInst;

    if (mpCharacterInst == NULL || (!IsSpriteInst() && !IsAnimationInst()))
    {
        // currently no need to register any class for any other type of characters.
        return;
    }

    if (GetSpriteInstBase()->GetCreatedDynamic())
    {
        return;
    }

    AptCharacterAnimation *pAnim = &pCharInst->GetCharacterConst()->pParentAnim->animation;
    const AptCharacter *pCharacter = pCharInst->GetCharacterConst();

    // this should be done in any case whether a class is associated to it or not
    AptValue *pConstructorPrototypeMC = new AptPrototype();
    pCharInst->GetNativeHash()->SetPrototype(pConstructorPrototypeMC);

    // __proto__ is MovieClip.prototype unless a class registration is found
    AptValue *pMovieClip = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_MovieClip));
    AptValue *pPrototypeMovieClip = pMovieClip->GetNativeHashVirtual()->GetPrototype();
    pCharInst->GetNativeHash()->Set__Proto__(pPrototypeMovieClip);

    // look for the character in the exports (the library)
    for (int i = 0; i < pAnim->nExports; i++)
    {
        if (pCharacter == pAnim->apCharacters[pAnim->aExports[i].nID])
        {
            // character found - now get its name
            if (gpObjRegistrationHash)
            {
                EAStringC strName(pAnim->aExports[i].szName);
                AptValue *pValue1 = gpObjRegistrationHash->Lookup(&strName);

                // check if you get any association
                if (pValue1 && pValue1->getIsDefined())
                {
                    // A class is associated with this movie clip: set the instance's prototype.
                    AptValue *pClassPrototype = pValue1->GetNativeHashVirtual()->GetPrototype();
                    if (pClassPrototype && pClassPrototype->getIsDefined())
                    {
                        pCharInst->GetNativeHash()->Set__Proto__(pClassPrototype);
                    }
                    AptValue *pFuncDef = (AptValue *)pValue1->c_scriptfunction();

                    // Tick the sprite so its properties are set for the constructor (this places
                    // the children, whose class constructors then run before the parent's).
                    if (!gAptInitParms.bUseNewClassInitOrder)
                    {
                        this->tick();
                    }
                    this->SetHasClass(1);

                    APT_DEFINE_ACTION_SETUP(this, pFuncDef, pAnim->aExports[i].szName, AptActionType_AssoInstToClass);
                    void *pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);

                    gAptActionInterpreter.withStack.push(this);

                    // The created objects stack lets super() use the right instance.
                    gAptActionInterpreter.createdObjectsStack.push(this);

                    this->SetInCtor(1);         // for super.function()
                    gAptActionInterpreter.callFunction(this, pFuncDef, 0, NULL, NULL);
                    this->SetInCtor(0);

                    gAptActionInterpreter.createdObjectsStack.pop();
                    gAptActionInterpreter.withStack.pop();

                    gAptActionInterpreter.stackPop();

                    gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);

                    // If the class (or a base class) defines input event handlers, the
                    // instance goes in the input set.
                    if (FindAndSetEvents())
                    {
                        if (!gpCurrentTargetSim->GetAnimationTarget()->GetInputSet()->has(this))
                        {
                            gpCurrentTargetSim->GetAnimationTarget()->GetInputSet()->add(this);
                        }
                    }
                }
            }
            break;      // there is only one class registered
        }
    }
}

/**
  \brief Goes to a frame of the timeline: the next frame by its controls, any other through a
         pseudo display list rebuilt from the start (or from the current frame when jumping
         ahead) and merged; then queues the frame's actions.
  \param nTargetFrame  The frame (0 based).
*/
// 0x83A3EF98
void AptCIH::jumpToFrame(int nTargetFrame)
{
    if (IsNone())
        return;
    AptCharacterSpriteInstBase *pSprInstBase = GetSpriteInstBase();
#line 5360
    APT_ASSERT(pSprInstBase->GetCharacterConst()->sprite.movie.nFrames >= 0);
    if (nTargetFrame < 0 || nTargetFrame >= (int)pSprInstBase->GetCharacterConst()->sprite.movie.nFrames)
    {
        return;
    }

    if (nTargetFrame == pSprInstBase->mnFrame)
    {
        return;
    }
    else if (nTargetFrame == pSprInstBase->mnFrame + 1)
    {
        pSprInstBase->mnFrame = nTargetFrame;
        pSprInstBase->GetCharacterConst()->sprite.movie.doFrameControls(&pSprInstBase->mDisplayList, this, pSprInstBase->mnFrame);
    }
    else
    {
        AptNativeHash *pOldObject = pSprInstBase->GetNativeHash();
        AptPseudoDisplayList *pDisplayTest = new AptPseudoDisplayList(this);

        bool bJumpAhead = pSprInstBase->mnFrame < nTargetFrame ? true : false;        // a jump ahead needs less work

        // a newly added movie clip starts from frame 0
        if (pSprInstBase->mbJustLoaded == 1)
            pSprInstBase->mnFrame = 0;

        for (pSprInstBase->mnFrame = pSprInstBase->mnFrame < nTargetFrame ? pSprInstBase->mnFrame : 0;
             pSprInstBase->mnFrame <= nTargetFrame && pSprInstBase->mnFrame < (int)pSprInstBase->GetCharacterConst()->sprite.movie.nFrames;
             pSprInstBase->mnFrame++)
        {
            pSprInstBase->GetCharacterConst()->sprite.movie.DoTemporaryFrameControls(pDisplayTest, pSprInstBase->mnFrame);
        }

        pSprInstBase->mnFrame = nTargetFrame;
        pSprInstBase->mDisplayList.mergeState(pDisplayTest, pOldObject, bJumpAhead);
        delete pDisplayTest;
    }

    // now, one way or the other we have an up to date display list for the target frame; queue its actions
    pSprInstBase->mnGotoAnded = pSprInstBase->mnFrame;  // set to the current frame number
    pSprInstBase->GetCharacterConst()->sprite.movie.queueFrameActions(this, pSprInstBase->mnFrame);
}

/**
  \brief Whether the instance handles any of the events, as clip events or as members.
  \param nEvent  AptEventActionFlag bits.
  \return        1 when it does.
*/
// 0x839F3A60
int AptCIH::HasEvent(int nEvent)
{
    return HasClipEvent(nEvent) || HasEventMember(nEvent);
}

/**
  \brief The events of nEvent the instance has clip actions for (defined on the instance).
  \param nEvent  AptEventActionFlag bits.
  \return        The bits found.
*/
// 0x839E8298
int AptCIH::HasClipEvent(int nEvent)
{
    return GetSpriteInstBase()->HasClipAction(nEvent);
}

/**
  \brief The events of nEvent the instance has handler members for (defined by its class or by
         script), searching the prototype chain.
  \param nEvent  AptEventActionFlag bits.
  \return        The bits found.
*/
// 0x839E8310
int AptCIH::HasEventMember(int nEvent)
{
    AptNativeHash *pHash = GetNativeHashVirtual();

    while (pHash)
    {
        int iRet = pHash->HasEventHandler(nEvent);
        if (iRet) return iRet;
        AptValue *pProto = pHash->Get__Proto__();
        if (pProto)
        {
            pHash = pProto->GetNativeHashVirtual();
        }
        else
        {
            break;
        }
    }
    // Not found in the CIH or its prototype chain
    return 0;
}

/**
  \brief Records which clip events the instance (with its prototype chain) has handlers for.
  \return  1 when a key event handler was found (the instance must be in the input set).
*/
// 0x83A32020
int AptCIH::FindAndSetEvents()
{
    int iFound = 0;
    AptNativeHash *pNativeHash = GetNativeHashVirtual();

    for (int i = 0; i < APTACTION_CLIP_EVENT_ARRAY_SIZE; i++)
    {
        if (!pNativeHash->HasEventHandler(_aClipEvents[i].nFlag) && _aClipEvents[i].nFlag & AptEventActionFlag_AllEvents)
        {
            AptValue *pRet = findChild(StringPool::GetString(_aClipEvents[i].eName), NULL);
            if (pRet)
            {
                pNativeHash->SetEventHandler(_aClipEvents[i].nFlag);
                if (_aClipEvents[i].nFlag & (AptEventActionFlag_KeyEvents))
                {
                    iFound = 1;
                }
            }
        }
    }
    return iFound;
}

/**
  \brief Queues the handlers of events: the instance's clip actions (onEnterFrame first, key
         presses matching the key, onLoad/onUnload/construct run at once), then, for listener
         events, the handler member (duplicated onto this instance when it belongs to another).
  \param nEventFlags       The events (AptEventActionFlag bits).
  \param input             The input of a key event.
  \param bFromListenerSet  Nonzero to queue the handler members too.
  \return                  true when something was queued or run.
*/
// 0x83A2B7F8
bool AptCIH::queueClipEvents(int nEventFlags, AptInput input, int bFromListenerSet)
{
    if (IsDynamicTextInst())            // ignore events for text fields
    {
        return false;
    }
    AptCharacterSpriteInstBase *pSprInstBase = GetSpriteInstBase();

    if (!HasEvent(nEventFlags))
    {
        return false;
    }

    bool bQueuedClipEvent = false;

    // With a class associated with the movie clip, mnObjectClipActions does not tell whether a
    // handler exists (it only covers this instance), so the clip actions are searched.
    if (pSprInstBase->mpClipActions)
    {
        for (int i = 0; i < pSprInstBase->mpClipActions->nEventActions; i++)
        {
            if (pSprInstBase->mpClipActions->aEventActions[i].nTriggers & nEventFlags)
            {
                switch (nEventFlags)
                {
                    case AptEventActionFlag_EnterFrame:
                    {
                        gpCurrentTargetSim->GetAnimationTarget()->AddActionFront(&pSprInstBase->mpClipActions->aEventActions[i].actions, this,
                                                                                 AptEventActionFlag_EnterFrame, gNullInput);

                        bQueuedClipEvent = true;
                    }
                    break;
                    case AptEventActionFlag_KeyPress:
                    {
                        AptInputType eType;
                        GET_ACTION_TYPE(input, eType);
                        if (pSprInstBase->mpClipActions->aEventActions[i].nKeyCode == eType)
                        {
                            gpCurrentTargetSim->GetAnimationTarget()->AddActionFront(&pSprInstBase->mpClipActions->aEventActions[i].actions, this,
                                                                                     AptEventActionFlag_KeyPress, input);

                            bQueuedClipEvent = true;
                        }
                    }
                    break;
                    case AptEventActionFlag_Initialize:
                    case AptEventActionFlag_Construct:
                    case AptEventActionFlag_Unload:
                    {
                        const EAStringC *sEvent = StringPool::GetString((nEventFlags == AptEventActionFlag_Initialize) ? SC_onLoad : SC_onUnload);

                        AptScriptFunctionByteCodeBlock *pFuncValue = new AptScriptFunctionByteCodeBlock(
                            pSprInstBase->mpClipActions->aEventActions[i].actions.aActionStream,
                            -1,
                            gAptActionInterpreter.constantPool,     // should be the current constant pool
                            sEvent->c_str(),
                            this);

                        APT_DEFINE_ACTION_SETUP(this, pFuncValue, "AptClipEvents", (AptActionType)nEventFlags);
                        void *pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);

                        gAptActionInterpreter.thisStack.push(this);

                        _APT_INC(pFuncValue);
                        gAptActionInterpreter.callFunction(this, pFuncValue, 0, NULL, NULL);
#line 5648
                        APT_ASSERT(pFuncValue->getRefCount() == 1);
                        _APT_DEC(pFuncValue);

                        gAptActionInterpreter.thisStack.pop();
                        gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);

                        bQueuedClipEvent = true;
                        return bQueuedClipEvent;
                    }
                    break;
                    default:
                    {
                        gpCurrentTargetSim->GetAnimationTarget()->AddActionBack(&pSprInstBase->mpClipActions->aEventActions[i].actions, this,
                                                                                nEventFlags, input);

                        bQueuedClipEvent = true;
                    }
                    break;
                }
            }
        }
    }

    if (bFromListenerSet == false)
        return bQueuedClipEvent;
    // again mnObjectClipActions is not up to date with the event handlers of an associated class

    if (!HasEventMember(nEventFlags))
    {
        return bQueuedClipEvent;
    }

    int nEventIndex = -1;
    for (int i = 0; i < APTACTION_CLIP_EVENT_ARRAY_SIZE; i++)
    {
        if (_aClipEvents[i].nFlag & nEventFlags)
        {
            nEventIndex = i;
            break;
        }
    }

    if (nEventIndex == -1)
    {
        return bQueuedClipEvent;
    }

    AptNativeHash *pThisNativeHash = GetNativeHashVirtual();
    AptValue *pValue = pThisNativeHash->Lookup(StringPool::GetString(_aClipEvents[nEventIndex].eName));
    if (pValue)
    {
        if (_aClipEvents[nEventIndex].nFlag == AptEventActionFlag_RollOut || _aClipEvents[nEventIndex].nFlag == AptEventActionFlag_RollOver)
        {
            // RollOver/Out go to the back so they run in the correct order.
            gpCurrentTargetSim->GetAnimationTarget()->AddFunctionBack(this, pValue, 0, _aClipEvents[nEventIndex].nFlag, input);
        }
        else
        {
            gpCurrentTargetSim->GetAnimationTarget()->AddFunctionFront(this, pValue, 0, _aClipEvents[nEventIndex].nFlag, input);
        }
        bQueuedClipEvent = true;
    }
    else
    {
        AptValue *pValue = findChild(StringPool::GetString(_aClipEvents[nEventIndex].eName), NULL);
        if (pValue && pValue->getIsDefined())
        {
            AptScriptFunctionBase *pFuncBase = (AptScriptFunctionBase *)pValue->c_scriptfunction();
            if (pFuncBase->mpCIH != this)
            {
                pValue = pFuncBase->Duplicate(this);

                AptCIH *pTempCIH = pFuncBase->mpCIH;

                // The duplicate's animation reference moves to this instance's root animation
                // (mpParentAnim keeps the zombie references, so it is never just replaced).
                ((AptScriptFunctionBase *)pValue->c_scriptfunction())->mpParentAnim->DecZombieCount();
                _APT_DEC(((AptScriptFunctionBase *)pValue->c_scriptfunction())->mpParentAnim);
                ((AptScriptFunctionBase *)pValue->c_scriptfunction())->mpParentAnim = pTempCIH->GetRootAnimation();
                ((AptScriptFunctionBase *)pValue->c_scriptfunction())->mpParentAnim->IncZombieCount();
                _APT_INC(((AptScriptFunctionBase *)pValue->c_scriptfunction())->mpParentAnim);

                pValue->setGCRoot(1);     // event handlers must not be garbage collected
            }

            if (_aClipEvents[nEventIndex].nFlag == AptEventActionFlag_RollOut || _aClipEvents[nEventIndex].nFlag == AptEventActionFlag_RollOver || _aClipEvents[nEventIndex].nFlag == AptEventActionFlag_OnLoad)
            {
                // RollOver/Out (and onLoad) go to the back so they run in the correct order.
                gpCurrentTargetSim->GetAnimationTarget()->AddFunctionBack(this, pValue, 0, _aClipEvents[nEventIndex].nFlag, input);
            }
            else
            {
                gpCurrentTargetSim->GetAnimationTarget()->AddFunctionFront(this, pValue, 0, _aClipEvents[nEventIndex].nFlag, input);
            }

            bQueuedClipEvent = true;
        }
    }
    return bQueuedClipEvent;
}

/**
  \brief Advances a dirty movie clip one frame (looping at the end), runs the frame's controls and
         queues its actions and the onEnterFrame / onLoad events, then ticks its display list.
  \return  The dirty state: nonzero when the instance must be ticked again.
*/
// 0x83A3F1A8
unsigned int AptCIH::tick()
{
    if (mbDirty == 0 || IsSkipEval())        // If we are not dirty, jump out early
    {
        return 0;
    }

    bool bDoFrameControls = true;

    if (IsSpriteInstBase())
    {
        AptCharacterSpriteInstBase *pSpriteInst = GetSpriteInstBase();

        pSpriteInst->mnGotoAnded = 0;                       // We can simply reset the nGotoAnded flag here..

        if (pSpriteInst->mbIsPlaying || (pSpriteInst->mbJustLoaded && gAptInitParms.bUseNewClassInitOrder))
        {
            // a dynamically created empty movie clip stays on frame 0
            if (pSpriteInst->GetCreatedDynamic())
            {
                pSpriteInst->mnFrame = 0;
            }
            else
            {
                pSpriteInst->mnFrame++;
            }
            if (pSpriteInst->mnFrame == 1 && pSpriteInst->GetCharacterConst()->sprite.movie.nFrames == 1)
            {
                pSpriteInst->mnFrame = 0;
                bDoFrameControls = false;
            }
            else if (pSpriteInst->mnFrame == (int)pSpriteInst->GetCharacterConst()->sprite.movie.nFrames)
            {
                // Jump to frame 0 (not just clear the display list and replay the first frame):
                // buttons and sprites keep their state from the last frame to the first.
                jumpToFrame(0);
                // onEnterFrame must still be queued on the last frame (an empty movie clip is
                // always on it).
                bDoFrameControls = false;
            }
        }

        if (bDoFrameControls)
        {
            if (pSpriteInst->mbIsPlaying || (pSpriteInst->mbJustLoaded && gAptInitParms.bUseNewClassInitOrder))
            {
                // do control tags (but not actions)
                pSpriteInst->GetCharacterConst()->sprite.movie.doFrameControls(&pSpriteInst->mDisplayList, this, pSpriteInst->mnFrame);
            }

            if (pSpriteInst->mbIsPlaying || (pSpriteInst->mbJustLoaded && gAptInitParms.bUseNewClassInitOrder))
            {
                pSpriteInst->mnGotoAnded = -1 * pSpriteInst->mnFrame;               // negative while the frame actions are queued
                pSpriteInst->GetCharacterConst()->sprite.movie.queueFrameActions(this, pSpriteInst->mnFrame);
                pSpriteInst->mnGotoAnded = pSpriteInst->mnFrame;                    // reset to original val
            }
        }

        // onEnterFrame is not queued on the load tick (except for an animation)
        if (!pSpriteInst->mbJustLoaded || IsAnimationInst())
        {
            if (HasEvent(AptEventActionFlag_EnterFrame))
            {
                queueClipEvents(AptEventActionFlag_EnterFrame, gNullInput, true);
            }
        }
        if (pSpriteInst->mbJustLoaded)
        {
            if (HasEvent(AptEventActionFlag_OnLoad))
            {
                queueClipEvents(AptEventActionFlag_OnLoad, gNullInput, true);
            }
            pSpriteInst->mbJustLoaded = 0;
        }

        unsigned int bDirty = pSpriteInst->mDisplayList.tick();         // Get the branch dirty state
        if (!HasEvent(AptEventActionFlag_EnterFrame))                   // Do only if we don't have a onEnterFrame
        {
            if (pSpriteInst->mbIsPlaying == false || pSpriteInst->GetCharacterConst()->sprite.movie.nFrames == 1)    // If I'm not playing or I only have one frame, update
            {
                mbDirty = bDirty;
            }
        }
        else                                                            // Else I must be dirty
        {
            mbDirty = 1;
        }
    }
    return mbDirty;
}

/**
  \brief The generalised display list process of one instance: runs the process callbacks on it
         and recurses into its display list. With bEarlyReturn, skipped (or undefined, unloaded,
         clean, or invisible non-mask) instances are not processed.
  \param pCIH   The instance.
  \param pVoid  Passed to the callbacks.
  \return       Nonzero when the instance or a child still needs the process (mbChildGPDirty).
*/
// 0x839F3AC0
unsigned int AptCIH::GeneralisedProcess(AptCIH *pCIH, void *pVoid)
{
    AptCharacterInst *aptChar = pCIH->GetCharacterInst();

    if (pCIH->IsSkipEval())
    {
        return 0;
    }

    if ((AptCIH::bEarlyReturn) &&
        (pCIH->getIsDefined() == false
         || pCIH->GetCIHState() == AptCIHState_Unloaded
         || (pCIH->mbGPDirty == 0 && pCIH->mbChildGPDirty == 0)
         || (!aptChar->GetIsVisible() && !pCIH->IsMask())))
    {
        return 0;
    }

    unsigned int bState = 0;
    if (AptCIH::sCIHProcessCb != NULL)
        bState = AptCIH::sCIHProcessCb(pCIH, pVoid);
    if (AptCIH::sCIHProcessCb1 != NULL)
        bState |= AptCIH::sCIHProcessCb1(pCIH, pVoid);
    if (AptCIH::sCIHProcessCb2 != NULL)
        bState |= AptCIH::sCIHProcessCb2(pCIH, pVoid);

    if (pCIH->IsSpriteInstBase())
    {
        AptCIH::nTreeDepth++;
        AptCharacterSpriteInstBase *pSpriteInst = pCIH->GetSpriteInstBase();
        bState |= AptDisplayList::GeneralisedProcess(&pSpriteInst->mDisplayList, pVoid);
        AptCIH::nTreeDepth--;
    }

    pCIH->mbChildGPDirty = bState;
    return pCIH->mbChildGPDirty;
}

/// The custom control states of a sprite instance (AptCharacterSpriteInstBase::mnIsCustomControl;
/// Apt 3.02.02 AptCharacterSpriteInstBase::CustomControlState values).
enum
{
    CustomControlState_Unknown = 0,
    CustomControlState_IsCustomControl = 1,
    CustomControlState_IsNotCustomControl = 2,
    CustomControlState_IsCustomControlZid = 3
};

/**
  \brief Text process callback: has a visible text field's string allocated when it has none or
         changed (run over the display list at the end of AptUpdate).
  \param pCIH   The instance.
  \param pVoid  Not used.
  \return       1 for a text field.
*/
// 0x83A391D0
unsigned int AptCIH::ProcessTextInst(AptCIH *pCIH, void *pVoid)
{
    if (pCIH->IsDynamicTextInst())
    {
        if (pCIH->IsVisible())
        {
            AptCharacterTextInst *pTextInst = pCIH->GetDynamicTextInst();
            void *const zID = pTextInst->GetZID();
            if (zID == NULL || zID == &AptCIH::sEmptyAssetString || ((pTextInst->GetStateFlags() & APT_TEXTFIELD_NONE) == 0))
            {
                pCIH->EnsureStringAllocated(pCIH->c_cih()->GetDisplayListParent());
            }
        }
        return 1;
    }
    return 0;
}

/**
  \brief Print callback of AptPrintAllDynamicText: prints a text field.
  \param pCIH   The instance.
  \param pVoid  Not used.
  \return       1.
*/
// 0x839F3C48
unsigned int AptCIH::ProcessTextInstPrint(AptCIH *pCIH, void *pVoid)
{
    if (pCIH->IsDynamicTextInst())
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "Dynamic Text [0X%p visible = %d  name =\"%s\"  parent =\"%s\"  text =\"%s\"]\n",
                         pCIH,
                         pCIH->GetDynamicTextInst()->GetIsVisible(),
                         pCIH->mMyName.c_str(),
                         pCIH->GetDisplayListParent() ? pCIH->GetDisplayListParent()->mMyName.c_str() : "",
                         pCIH->GetDynamicTextInst()->GetTextValueConst().c_str());
    }
    return 1;
}

static char s_aPrintChar[64];
static char s_cPrintChar = '\t';
static char s_aEndChar1[] = ">";
static char s_aEndChar2[] = "/>";
static char s_aEndTag[] = "</TreeDepth";

/**
  \brief Print callback of AptPrintMovieclipTree: prints the instance as an XML element indented
         by its tree depth, closing the elements that end with it.
  \param pCIH   The instance.
  \param pVoid  Not used.
  \return       1.
*/
// 0x839F3CE8
unsigned int AptCIH::PrintMovieclipTree(AptCIH *pCIH, void *pVoid)
{
    memset((void *)s_aPrintChar, s_cPrintChar, AptCIH::nTreeDepth);
    s_aPrintChar[AptCIH::nTreeDepth] = 0;
    char *pszEndChars = s_aEndChar2;
    char aszEndTag[128] = "";
    char aszEndTag1[16] = "";

    if (pCIH->GetFirstChild())
    {
        pszEndChars = s_aEndChar1;
    }

    // The last item of a list closes its parents' elements.
    if (pCIH->GetDisplayListNext() == NULL && pCIH->GetFirstChild() == NULL && AptCIH::nTreeDepth > 0)
    {
        AptCIH *pTemp = pCIH;
        int nTempTreeDepth = AptCIH::nTreeDepth;

        do
        {
            sprintf(aszEndTag1, "%s%d>", s_aEndTag, nTempTreeDepth - 1);
            strcat(aszEndTag, aszEndTag1);
            pTemp = pTemp->GetDisplayListParent();
            nTempTreeDepth--;
        } while (pTemp && pTemp->GetDisplayListNext() == NULL && nTempTreeDepth > 1);
    }
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "%s<TreeDepth%d value=\"0X%p\" type=\"%d\" visible=\"%d\" depth=\"%d\" name=\"%s\"%s %s\n",
                     s_aPrintChar,
                     AptCIH::nTreeDepth,
                     pCIH,
                     pCIH->GetCharacterInst()->GetCharacterType(),
                     pCIH->GetCharacterInst()->GetIsVisible(),
                     pCIH->GetDepth(),
                     pCIH->mMyName.c_str(),
                     pszEndChars,
                     aszEndTag);

    return 1;
}

/**
  \brief Custom control process callback: finds out once whether a sprite is a custom control
         (it has a _type member, or a _CustomControlType one for the zID variant), gives it a
         custom control render item, and passes its properties, target and type (or has the game
         create its zID) every update.
  \param pCIH   The instance.
  \param pVoid  Not used.
  \return       1 for a custom control.
*/
// 0x83A39290
unsigned int AptCIH::ProcessCustomControls(AptCIH *pCIH, void *pVoid)
{
    if (pCIH->IsSpriteInstBase())
    {
        AptCharacterSpriteInstBase *pSpriteInst = pCIH->GetSpriteInstBase();
        if (pSpriteInst->mnIsCustomControl == CustomControlState_Unknown)
        {
            EAStringC strCustomControlType("_CustomControlType");
            AptNativeHash *pHash = pSpriteInst->GetNativeHash();
            AptValue *pType = pHash ? pHash->Lookup(StringPool::GetString(SC__type)) : NULL;
            AptValue *pZid = pHash ? pHash->Lookup(&strCustomControlType) : NULL;

            if (pType)
            {
                pSpriteInst->mnIsCustomControl = CustomControlState_IsCustomControl;
            }
            else if (pZid)
            {
                pSpriteInst->mnIsCustomControl = CustomControlState_IsCustomControlZid;
            }
            else
            {
                pSpriteInst->mnIsCustomControl = CustomControlState_IsNotCustomControl;
                pCIH->SetGeneralizedProcessDirtyState(false);
            }
        }

        if (pSpriteInst->mnIsCustomControl == CustomControlState_IsNotCustomControl)
        {
            return 0;
        }

        // A custom control is processed every update.
        pCIH->SetGeneralizedProcessDirtyState(true);

        if (pSpriteInst->GetCharacterType() != AptCharacterType_CustomControl)
        {
            const AptRenderItem *pOriginal = pSpriteInst->GetRenderItem();
#line 6232
            APT_ASSERT(pOriginal);

            if (pOriginal->GetCharacterType() == AptCharacterType_Sprite)
            {
                AptRenderItemCustomControl *pItem = AptRenderItemCustomControl::CopyFromSprite((AptRenderItemSprite *)pOriginal, gnCurrUpdateTick, true);
                pSpriteInst->SetRenderItem(pItem);

                AptCharacterInst::UpdateMovieClipInfo(pOriginal->GetCharacterType(), &gAptMovieclipInformation, -1);
                AptCharacterInst::UpdateMovieClipInfo(pItem->GetCharacterType(), &gAptMovieclipInformation, 1);
            }
            AptCharacterInst::ItemMoved(pCIH);
        }

        // The movie clip turned into a custom control holds one shape: its rectangle.
        AptCIH *pRectObject = pSpriteInst->mDisplayList.getState()->GetFirstItem();
#line 6248
        APT_ASSERT(pRectObject->IsShapeInst());
        AptValue *pTarget = gAptActionInterpreter.getVariable(pCIH, NULL, StringPool::GetString(SC__target));

        AptRenderItemCustomControl *pItem = (AptRenderItemCustomControl *)pSpriteInst->GetRenderItemWritable();

        if (pSpriteInst->mnIsCustomControl == CustomControlState_IsCustomControl)
        {
            AptValue *pType = pSpriteInst->GetNativeHash() ? pSpriteInst->GetNativeHash()->Lookup(StringPool::GetString(SC__type)) : NULL;

            EAStringC sCustomProp1;     // unused

            if (gAptFuncs.pfnCustomControlUpdate == NULL || gAptFuncs.pfnCustomControlUpdate(pRectObject->GetShapeInst()->GetCharacterConst()->shape.zID) == true)
            {
                pItem->SetCustomPropertiesStr(pCIH->urlEncodeCustomRender());
            }
            pItem->SetTargetStr(*pTarget->c_string()->GetInternalString());
            pItem->SetTypeStr(*pType->c_string()->GetInternalString());
        }
        else if (gAptInitParms.bCustomControlUseZid && pSpriteInst->mnIsCustomControl == CustomControlState_IsCustomControlZid)
        {
            // Have the game create (or update) the control's zID, every update.
#line 6275
            APT_ASSERT(gAptFuncs.pfnCreateCustomControlZid != NULL);

            AptAssetCustomControlZId pZid = gAptFuncs.pfnCreateCustomControlZid(
                pRectObject->GetShapeInst()->GetCharacterConst()->shape.zID,
                pTarget->c_string()->GetInternalString()->c_str(),
                (AptValue *)pCIH,
                pItem->GetZId(),
                pItem->IsWritableForThisTick(gnCurrUpdateTick));

            if (pZid != NULL)
            {
                pItem->SetZId(pZid);
            }
        }
        return 1;
    }
    return 0;
}

/**
  \brief Mask process callback: gives a mask some alpha (some auxiliary libraries need it; masks
         are not drawn visibly) and its matrix to the stage, multiplied from the root down (the
         parents are collected in the animation target's matrix helper array).
  \param pCIH   The instance.
  \param pVoid  Not used.
  \return       1 for a mask.
*/
// 0x83A18F48
unsigned int AptCIH::ProcessMaskMatricies(AptCIH *pCIH, void *pVoid)
{
    if (pCIH->IsMask())
    {
        if (pCIH->GetCharacterInst()->GetColorMatrixConst()->scale.GetValuef(AptColorHelper::Alpha) < (float)0x33)    // this used to be compared to 0.20f
        {
            pCIH->GetCharacterInst()->GetColorMatrixWritable()->scale.SetValuef(AptColorHelper::Alpha, 0x33);
        }

        AptMatrix cur = gIdentityMatrix;
        AptCIH *pParent = pCIH->GetDisplayListParent();
        AptCIH **ppMatrixHelper = gpCurrentTargetSim->GetAnimationTarget()->GetCIHMatrixHelper();
        int nCount = 0;

#line 6334
        APT_ASSERT(ppMatrixHelper[nCount] == NULL);
        while (pParent != NULL)
        {
#line 6339
            APT_ASSERT(ppMatrixHelper[nCount] == NULL);
            ppMatrixHelper[nCount++] = pParent;
            pParent = pParent->GetDisplayListParent();
        }

        while (nCount != 0)
        {
            nCount--;
            AptCIH *pCur = ppMatrixHelper[nCount];
            ppMatrixHelper[nCount] = NULL;
            gpRenderingContext->multMatrix(&cur, pCur->GetPositionMatrixConst(), &cur);
        }

        pCIH->SetIsMask(true, &cur);
        return 1;
    }
    return 0;
}

/**
  \brief Whether this instance is drawn above another (comparing the depths along the parent
         chains from the root).
  \param pSptTmp  The other instance.
  \return         true when this one is higher.
*/
// 0x839FD448
bool AptCIH::CheckIfHigher(const AptCIH *pSptTmp) const
{
    int nCount = GetParentCount();

    if (this == pSptTmp || nCount == 0)
    {
        return false;                   // Either they are the same, or this is the root
    }

    for (int i = 0; i <= nCount; i++)
    {
        int i1 = this->GetDepthOfParentAt(i);
        int i2 = pSptTmp->GetDepthOfParentAt(i);
        if (i1 > i2)
        {
            return true;                // This sprite is higher than the one passed in
        }
        else if (i2 > i1)
        {
            return false;
        }
    }
    return false;                       // The passed in sprite is higher
}

/// \return  The number of parents up the parent chain.
// 0x839E83A0
int AptCIH::GetParentCount() const
{
    int nCount = 0;
    AptCIH *pSprtTmp = this->GetDisplayListParent();

    while (pSprtTmp)
    {
        nCount++;
        pSprtTmp = pSprtTmp->GetDisplayListParent();
    }
    return nCount;
}

/**
  \brief The depth of the ancestor at a level of the parent chain.
  \param nLvl  The level (0: the root).
  \return      Its depth, or -1 when the chain is shorter.
*/
// 0x839F3ED0
int AptCIH::GetDepthOfParentAt(int nLvl) const
{
#line 6509
    APT_ASSERT(nLvl >= 0);
    int nMyDepth = GetParentCount();

    const AptCIH *pSprtTmp = mpParent;

    if (nLvl > nMyDepth)
    {
        return -1;
    }

    pSprtTmp = this;
    while (nMyDepth != nLvl)
    {
        pSprtTmp = pSprtTmp->GetDisplayListParent();
        nMyDepth--;
    }
    return pSprtTmp->GetDepth();
}

/// \return  true when the instance and all its parents are visible.
// 0x83A041D8
bool AptCIH::IsVisible() const
{
#line 6547
    APT_ASSERT(!this->isUndefined());

    const AptCIH *pSprite = this;
    while (pSprite)
    {
        if (pSprite->GetProceduralProperty(AptProceduralProperty_Visible) == 0.f)
        {
            return false;
        }
        pSprite = pSprite->GetDisplayListParent();
    }
    return true;
}

/**
  \brief Whether an instance is in this one's parent chain.
  \param pParentTmp  The instance.
  \return            true when it is.
*/
// 0x839E83C8
bool AptCIH::IsParent(AptCIH *pParentTmp) const
{
#line 6582
    APT_ASSERT(!this->isUndefined());

    const AptCIH *pSprite = mpParent;
    while (pSprite)
    {
        if (pParentTmp == pSprite)
        {
            return true;
        }
        pSprite = pSprite->GetDisplayListParent();
    }
    return false;
}

/// \return  The animation or level instance this one is in (level 0's for gpUndefinedCIH).
// 0x839E8470
AptCIH *AptCIH::GetRootAnimation()
{
    AptCIH *pSprtTmp = this;

    if (IsNone())
        return _AptGetAnimationAtLevel(0);

    while (!pSprtTmp->IsAnimationInst() && !pSprtTmp->IsLevelInst())
    {
        pSprtTmp = pSprtTmp->GetDisplayListParent();
    }
    return pSprtTmp;
}

/**
  \brief Drops one external reference that keeps the animation a zombie; the last one lets the
         zombie vector release it.
*/
// 0x83A2A1C8
void AptCIH::DecZombieCount()
{
    mnZombieCounter = mnZombieCounter - 1;
    if (mnZombieCounter == 0)
    {
        AptUpdateZombieVector(false);
    }
}

/**
  \brief Whether the instance displays anything: a shape, text or button, or a sprite with such a
         child.
  \return  true when it has render data.
*/
// 0x839F3F88
bool AptCIH::HasRenderData() const
{
    if (IsSpriteInstBase())
    {
        return (GetSpriteInstBase()->mDisplayList.getState()->HasRenderData());
    }
    else if (IsShapeInst() || IsDynamicTextInst() || IsStaticTextInst() || IsButtonInst())
    {
        return (true);
    }
    return (false);
}

/**
  \brief Counts the instance (and, if asked, its children) in movie clip metrics by kind.
  \param pMCInfo   The counts to add to.
  \param bRecurse  true to count the display list too.
*/
// 0x839F4068
void AptCIH::GetMovieclipInfo(AptMovieclipInformation *pMCInfo, bool bRecurse) const
{
#line 6711
    APT_ASSERT(pMCInfo);
    AptCharacterType eType = GetCharacterInst()->GetRenderItem()->GetCharacterType();

    switch (eType)
    {
        case AptCharacterType_Shape:
            pMCInfo->nShapes++;
            break;
        case AptCharacterType_Sprite:
            pMCInfo->nMovieClips++;
            break;
        case AptCharacterType_Button:
            // no buttons in this version
            break;
        case AptCharacterType_Text:
            pMCInfo->nDynamicText++;
            break;
        case AptCharacterType_StaticText:
            pMCInfo->nStaticText++;
            break;
        case AptCharacterType_Morph:
            pMCInfo->nMorph++;
            break;
        case AptCharacterType_Animation:
            pMCInfo->nAnimations++;
            break;
        case AptCharacterType_CustomControl:
            pMCInfo->nCustomControls++;
            break;
        default:
            break;
    }

    if (bRecurse == true && IsSpriteInstBase())
    {
        GetSpriteInstBase()->mDisplayList.getState()->GetMovieclipInfo(pMCInfo);
    }

    return;
}

/**
  \brief Sets a movie clip as the instance's mask (releasing an earlier relationship of either):
         the mask gets its matrix to the stage and the render tree its mask state, and each side
         keeps the other in its native hash.
  \param pMask  The mask (must be a handle).
*/
// 0x83A1E138
void AptCIH::SetMask(AptCIH *pMask)
{
    AptNativeHash *pHash = NULL;

    if (!pMask->isCIH())
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "Apt Warning: Attempting to set an invalid object as a mask to a movieclip.\n");
        return;
    }

    // Remove the mask we have first.
    if (pMask == NULL || HasMask())
    {
        if (HasMask())
        {
            AptCIH *pMyMask = GetMask();
            if (pMyMask != NULL)
            {
                pMyMask->SetIsMask(false, NULL);
                // The render tree is told about the new mask here, not the one released
                // (binary behaviour, kept).
                AptCharacterInst::SetMaskedItem(pMask, false);
                EAStringC hashKey = APTCIH_MASKEDITEM_HASHNAME;
                pHash = pMyMask->GetNativeHash();
                pHash->Unset(&hashKey);
            }
        }

        if (ContainsNativeHashVirtual())
        {
            EAStringC hashKey = APTCIH_MASK_HASHNAME;
            pHash = GetNativeHash();
            pHash->Unset(&hashKey);
        }
    }

    if (pMask != NULL && pMask->isCIH())
    {
        if (pMask->IsMask())
        {
            // A mask already masking something releases that relationship first.
            pMask->SetIsMask(false, NULL);
            AptCharacterInst::SetMaskedItem(pMask, false);
            EAStringC hashKey = APTCIH_MASKEDITEM_HASHNAME;
            pHash = pMask->GetNativeHash();
            AptValue *pMaskedItem = pHash->Lookup(&hashKey);

#line 6820
            APT_ASSERT(pMaskedItem != NULL);
#line 6821
            APT_ASSERT(pMaskedItem->isCIH());
#line 6822
            APT_ASSERT(pMaskedItem->c_cih()->HasMask());

            pMaskedItem->c_cih()->SetHasMask(false, NULL);

            EAStringC hashKey2 = APTCIH_MASK_HASHNAME;
            AptNativeHash *pHash2 = pMaskedItem->c_cih()->GetCharacterInst()->GetNativeHash();
            pHash2->Unset(&hashKey2);
            pHash->Unset(&hashKey);
        }

        // the mask's matrix to the stage
        AptMatrix cur = gIdentityMatrix;
        for (const AptCIH *pCur = GetDisplayListParent(); pCur != NULL; pCur = pCur->GetDisplayListParent())
        {
            gpRenderingContext->multMatrix(&cur, pCur->GetPositionMatrixConst(), &cur);
        }

        // Good to Go.
        pMask->SetIsMask(true, &cur);
        AptCharacterInst::SetMaskedItem(pMask, true);

        EAStringC hashKey = APTCIH_MASKEDITEM_HASHNAME;
        pHash = pMask->GetNativeHash();
        pHash->Set(&hashKey, this);

        // anything with a hash may have a dynamic mask
        if (ContainsNativeHashVirtual())
        {
            EAStringC hashKey = APTCIH_MASK_HASHNAME;
            pHash = GetNativeHash();
            pHash->Set(&hashKey, pMask);
        }
        SetHasMask(true, pMask->GetSpriteInstBase()->GetRenderItemWritable());
    }
    else
    {
        SetHasMask(false, NULL);
    }
}

/// \return  The instance's mask, or NULL.
// 0x83A09F88
AptCIH *AptCIH::GetMask() const
{
    if (HasMask())
    {
        // anything with a hash may have a dynamic mask
        if (this->ContainsNativeHashVirtual())
        {
            EAStringC hashKey = APTCIH_MASK_HASHNAME;
            AptNativeHash *pHash = this->GetNativeHash();
            return (AptCIH *)pHash->Lookup(&hashKey);
        }
    }
    return NULL;
}

/**
  \brief Sets the playing flag; a playing clip is marked dirty (up the parent chain).
  \param bFlag  true to play.
*/
// 0x839F4218
void AptCIH::SetIsPlaying(bool bFlag)
{
    GetSpriteInstBase()->mbIsPlaying = bFlag ? 1 : 0;
    if (bFlag == true)               // Only update if we are setting dirty
    {
        SetDirtyState(bFlag, true);
    }
}

/**
  \brief Sets whether the instance needs the generalised process; when set, its parents are
         marked as having a child that needs it.
  \param bFlag  The new state.
*/
// 0x839F42B8
void AptCIH::SetGeneralizedProcessDirtyState(bool bFlag)
{
    if (bFlag)
    {
        mbGPDirty = 1;
        for (AptCIH *pCIH = GetDisplayListParent(); pCIH != NULL && pCIH->mbChildGPDirty == 0; pCIH = pCIH->GetDisplayListParent())
        {
            pCIH->mbChildGPDirty = 1;
        }
    }
    else
    {
        unsigned int bChildGPDirty = mbChildGPDirty;
        mbGPDirty = 0;
        if (bChildGPDirty == 0)
        {
            // Walks up the parents while none of this instance's children needs the process.
            // Binary behaviour, kept: the children tested are always this instance's (not the
            // parent's) and no parent flag is cleared, so the walk has no effect.
            for (AptCIH *pParent = GetDisplayListParent(); pParent != NULL; pParent = pParent->GetDisplayListParent())
            {
                const AptCIH *pThis = this;
                if (pThis->IsSpriteInstBase() && pThis->GetSpriteInstBase()->mDisplayList.getState() != NULL)
                {
                    for (const AptCIH *pChild = pThis->GetSpriteInstBase()->mDisplayList.getState()->GetFirstItem();
                         pChild != NULL; pChild = pChild->GetDisplayListNext())
                    {
                        if (pChild->mbChildGPDirty || pChild->mbGPDirty)
                        {
                            return;
                        }
                    }
                }
            }
        }
    }
}

/**
  \brief Sets the dirty flag (needs ticking; never for shapes, text and gpUndefinedCIH) and, if
         asked, marks the parent chain dirty too.
  \param bFlag      The new state.
  \param bTraverse  true to set the dirty state up the parent chain.
*/
// 0x839E8558
void AptCIH::SetDirtyState(bool bFlag, bool bTraverse)
{
    if (bFlag == false || IsShapeInst() || IsDynamicTextInst() || IsStaticTextInst() || IsNone())    // leaves are never dirty
    {
        mbDirty = 0;
        return;
    }

    mbDirty = 1;

    if (bTraverse == false)
    {
        return;
    }

    AptCIH *pCIH = GetDisplayListParent();          // Set the dirty state up the parent chain

    while (pCIH != NULL && pCIH->mbDirty == 0)
    {
        pCIH->mbDirty = 1;
        pCIH = pCIH->GetDisplayListParent();
    }
}

/// The characters of the text fields and movie clips created by script.
AptCharacter *AptCharacterHelper::pDynamicText = NULL;
AptCharacter *AptCharacterHelper::pDynamicMovie = NULL;

/**
  \brief Creates the character of dynamically created text fields (one for all): a 4x4 text box
         with a 12 point font, the first font of the movie at level 0.
*/
// 0x83A30720
void AptCharacterHelper::CreateTextCharacterInst()
{
#line 7204
    APT_ASSERT(pDynamicText == NULL);
    pDynamicText = (AptCharacter *)gpNonGCPoolManager->SizeVerifyAllocate(sizeof(AptCharacter));
    memset(pDynamicText, 0, sizeof(AptCharacter));

#line 7208
    APT_ASSERT(pDynamicText);
    pDynamicText->eType = AptCharacterType_Text;

    pDynamicText->text.rBounds.fLeft   = -2.f;
    pDynamicText->text.rBounds.fTop    = -2.f;
    pDynamicText->text.rBounds.fRight  = 2.f;
    pDynamicText->text.rBounds.fBottom = 2.f;

    pDynamicText->text.eAlignment  = AptStringAlignment_Left;
    pDynamicText->text.nColour     = 0x00000000;
    pDynamicText->text.fFontHeight = 12.0f;
    pDynamicText->text.bReadOnly   = 0;
    pDynamicText->text.bMultiLine  = 0;
    pDynamicText->text.bWordWrap   = 0;

    // NULL signifies that they are not set up (i.e. dynamically created)
    pDynamicText->text.szInitialText = NULL;
    pDynamicText->text.szVariable = NULL;

    pDynamicText->text.nFontID = -1;
    AptCIH *pCIH = _AptGetAnimationAtLevel(0);
    AptCharacterAnimation *pAnim = &pCIH->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation;
    pDynamicText->pParentAnim = pAnim->apCharacters[0];
    pDynamicText->m_data.m_nDynamic = 1;

    for (int i = 0; i < pAnim->nCharacters; i++)        // Set a default font
    {
        if (pAnim->apCharacters[i]->eType == AptCharacterType_Font)
        {
            pDynamicText->text.nFontID = i;            // default
            break;
        }
    }
}

/**
  \brief Creates the character of dynamically created movie clips (one for all), in the movie at
         level 0.
*/
// 0x83A308E0
void AptCharacterHelper::CreateMovieCharacterInst()
{
    pDynamicMovie = (AptCharacter *)gpNonGCPoolManager->SizeVerifyAllocate(sizeof(AptCharacter));
#line 7271
    APT_ASSERT(pDynamicMovie);
    memset(pDynamicMovie, 0, sizeof(AptCharacter));
    pDynamicMovie->eType = AptCharacterType_Sprite;

    AptCIH *pCIH = _AptGetAnimationAtLevel(0);
    AptCharacterAnimation *pAnim = &pCIH->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation;
    pDynamicMovie->pParentAnim = pAnim->apCharacters[0];
    pDynamicMovie->m_data.m_nDynamic = 1;
}

/**
  \brief Clears the dynamic characters' pointers.
*/
// 0x839E8640
void AptCharacterHelper::Initialize()
{
    pDynamicText = NULL;
    pDynamicMovie = NULL;
}

/**
  \brief Frees the dynamic characters if they were created.
*/
// 0x83A04348
void AptCharacterHelper::Shutdown()
{
    if (pDynamicText != NULL)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(pDynamicText, sizeof(AptCharacter));
    }
    if (pDynamicMovie != NULL)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(pDynamicMovie, sizeof(AptCharacter));
    }
    pDynamicText = NULL;
    pDynamicMovie = NULL;
}

/// \return  The character of dynamically created text fields (created on first use).
// 0x83A309C0
AptCharacter *AptCharacterHelper::GetAptTextCharacter()
{
    if (pDynamicText == NULL)
    {
        CreateTextCharacterInst();
    }
    return pDynamicText;
}

/// \return  The character of dynamically created movie clips (created on first use).
// 0x83A30A00
AptCharacter *AptCharacterHelper::GetAptMovieCharacter()
{
    if (pDynamicMovie == NULL)
    {
        CreateMovieCharacterInst();
    }
    return pDynamicMovie;
}
