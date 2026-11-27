// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptAnimation: maps a loaded .apt movie onto its AptCharacterAnimation (resolve, link, unresolve),
/// runs the #initclip actions of its movie clips and implements the animation instance.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions); Apt 3.02.02 AptAnimation.cpp is the model and gives the
/// definition order (the binary's assert lines rise in that order). Asserts sit on the binary's
/// lines (#line). Version 2.03 differences from 3.02.02: a shape holds the rendering unit itself
/// (no AptRenderableGeometry), no PlaceObject3, no packed-texture (None) characters, no
/// bRunningInitActions, unresolve frees bitmaps through the render thread's queue when called on
/// the simulation thread, and the morph case of Unresolve runs into the button assert.

#include <string.h>

#include "eathread/eathread.h"
#include "eathread/eathread_mutex.h"
#include "_Apt.h"
#include "_AptLoad.h"
#include "_AptFile.h"
#include "AptTarget.h"
#include "AptCharacter/AptCharacter.h"
#include "AptCharacterInst.h"
#include "AptValue/AptCIH.h"
#include "Display/AptDisplayList.h"

/**
  \brief Checks the movie data's tag for swfc's --decouple option ("Apt Data:1...").
  \param pAptData  The movie data.
  \return          True when the file was built for decoupled rendering.
*/
// 0x839EBFA0
bool IsBuiltForDecoupling(void *pAptData)
{
    char *sAptTag = static_cast<char *>(pAptData);

    if (sAptTag[8] == ':')
    {
        return (sAptTag[9] == '1');
    }
    return false;
}

/**
  \brief Checks the pointer size the movie data was built for (the digit after the tag's second ':').
  \param pAptData  The movie data.
  \return          True when it is this platform's 4.
*/
// 0x839EBFD0
bool CheckCorrectPtrSize(void *pAptData)
{
    char *sAptTag = static_cast<char *>(pAptData);

    if (sAptTag[12] == ':')
    {
        return ((sAptTag[13] - '0') == 4);
    }
    return true;
}

// Warns about and asserts on movie data built without --decouple or for another pointer size
// (one line, so both asserts pass the line of the macro's use).
#define APT_CHECK_FILE_BUILD_TYPE(_)    \
    if (!IsBuiltForDecoupling(_))       \
    {                                   \
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "FILE[%s.swf] IS NOT BUILT FOR DECOUPLING, PLEASE REBUILD THIS FILE USING THE --decouple OPTION IN SWFC\n", pFile.pData->GetName().c_str()); \
    }                                   \
    APT_ASSERT(IsBuiltForDecoupling(pAptData) && "THIS FILE IS NOT BUILT FOR DECOUPLING, PLEASE REBUILD THIS FILE USING THE --decouple OPTION IN SWFC"); \
    if (!CheckCorrectPtrSize(_))        \
    {                                   \
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "FILE[%s.swf] IS NOT BUILT WITH CORRECT POINTER SIZE, PLEASE REBUILD THIS FILE USING --ptrsize=%i IN SWFC\n", pFile.pData->GetName().c_str(), 4); \
    }                                   \
    APT_ASSERT(CheckCorrectPtrSize(pAptData) && "THIS FILE IS NOT BUILT WITH CORRECT POINTER SIZE, PLEASE REBUILD THIS FILE USING THE --ptrsize OPTION IN SWFC");

// The parent animation of a character in unresolved movie data (swfc's marker).
#define APT_UNRESOLVED_PARENT_ANIM  0x09876543

/**
  \brief Memory maps the .apt data onto this animation: resolves its characters, exports and
         imports, loads the shapes' rendering units and queues the imported files for loading.
  \param pAptData    The movie data.
  \param pConstFile  The constant file (its constants resolved).
  \param pUserData   The game's data for the file (passed to pfnLoadRenderingUnit).
  \param pFile       The file being resolved.
*/
// 0x83A2A290
void AptCharacterAnimation::Fixup(void *pAptData, AptConstFile *pConstFile, void *pUserData, AptSharedPtr<AptFile> pFile)
{
#line 156
    APT_CHECK_FILE_BUILD_TYPE(pAptData);
    int i;
    unsigned char *pBase = (unsigned char *)pAptData;

    APT_RESOLVE(apCharacters);

    // resolve exports first to pass down export names to pfnLoadSound
    APT_RESOLVE(aExports);
    for (i = 0; i < nExports; i++)
    {
        APT_RESOLVE(aExports[i].szName);
    }

    for (i = 0; i < nCharacters; i++)
    {
        APT_RESOLVE(apCharacters[i]);
        if (apCharacters[i])
        {
#line 176
            APT_ASSERT((uintptr_t)apCharacters[i]->pParentAnim == 0x09876543);
            apCharacters[i]->pParentAnim = apCharacters[0];
            switch (apCharacters[i]->eType)
            {
                case AptCharacterType_Shape:
                {
                    // the unresolved data holds the character's index in place of the rendering unit
#line 183
                    APT_ASSERT((intptr_t)apCharacters[i]->shape.zID == i);
                    apCharacters[i]->shape.zID = gAptFuncs.pfnLoadRenderingUnit(pUserData, i);
                }
                break;

                case AptCharacterType_Text:
                {
                    APT_RESOLVE(apCharacters[i]->text.szInitialText);
                    APT_RESOLVE(apCharacters[i]->text.szVariable);
                }
                break;

                case AptCharacterType_Font:
                {
                    APT_RESOLVE(apCharacters[i]->font.szName);
                    APT_RESOLVE(apCharacters[i]->font.apGlyphs);
                }
                break;

                case AptCharacterType_Button:
                {
#line 223
                    APT_ASSERT(0 && "DEFINE APT_USE_BUTTONS TO USE BUTTONS");
                }
                break;

                case AptCharacterType_Sprite:
                {
                    apCharacters[i]->sprite.movie.resolve(pBase, pConstFile, &nCurrentConstantIndex);
                }
                break;

                case AptCharacterType_Sound:
                {
#line 266
                    APT_ASSERT(0 && "DEFINE APT_USE_SOUND_OBJECT TO USE SOUND");
                }
                break;

                case AptCharacterType_Bitmap:
                {
                    // the texture is loaded later, by the render thread
#line 274
                    APT_ASSERT((intptr_t)apCharacters[i]->bitmap.zID == i);
                }
                break;

                case AptCharacterType_Morph:
                {
                }
                break;

                case AptCharacterType_Animation:
                {
                    apCharacters[i]->animation.movie.resolve(pBase, pConstFile, &nCurrentConstantIndex);
#line 292
                    APT_ASSERT(i == 0);
                }
                break;

                case AptCharacterType_StaticText:
                {
                    int j;

                    APT_RESOLVE(apCharacters[i]->statictext.aRecords);
                    for (j = 0; j < apCharacters[i]->statictext.nFontRecords; j++)
                    {
                        APT_RESOLVE(apCharacters[i]->statictext.aRecords[j].aGlyphs);
                    }
                }
                break;

                case AptCharacterType_Video:
                {
                }
                break;

                default:
                {
#line 315
                    APT_ASSERT(NOT_REACHED);
                }
            }
            apCharacters[i]->SetupCharacter();       // set up each character after being resolved
        }
    }

    APT_RESOLVE(aImports);
    for (i = 0; i < nImports; i++)
    {
        APT_RESOLVE(aImports[i].szFile);
        APT_RESOLVE(aImports[i].szName);
        aImports[i].file = GetTargetSim()->GetLoader()->Load(EAStringC(aImports[i].szFile));
    }
}

/**
  \brief Resolves a newly loaded file: the constant table, then the movie data (Fixup).
  \param pAptData    The movie data.
  \param pConstFile  The constant file; its constant table is resolved only while Fixup runs.
  \param pUserData   The game's data for the file.
  \param pFile       The file being resolved.
*/
// 0x83A2AA48
void AptCharacterAnimation::Resolve(void *pAptData, AptConstFile *pConstFile, void *pUserData, AptSharedPtr<AptFile> pFile)
{
    unsigned char *pBase = (unsigned char *)pConstFile;

    APT_RESOLVE(pConstFile->aConstants);

    nCurrentConstantIndex = 0;
    Fixup(pAptData, pConstFile, pUserData, pFile);

    APT_UNRESOLVE(pConstFile->aConstants);
}

/**
  \brief Finds a character's index in this animation's character list.
  \param pCharacter  The character.
  \return            Its index; -1 (after an assert) if it is not in the list.
*/
// 0x839EC000
int AptCharacterAnimation::UnmapCharacter(AptCharacter *pCharacter)
{
    for (int i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i] == pCharacter)
        {
            return i;
        }
    }
#line 384
    APT_ASSERT(NOT_REACHED);
    return -1;
}

/**
  \brief Tells whether a character id of this animation is imported from another file.
  \param nID  The character id.
  \return     The index of its import, -1 if it is not imported.
*/
// 0x839EC088
int AptCharacterAnimation::IsImport(int nID)
{
    for (int i = 0; i < nImports; i++)
    {
        if (aImports[i].nID == nID)
        {
            return i;
        }
    }
    return -1;
}

/**
  \brief Turns the animation back into file offsets (the reverse of Fixup and Link): frees the
         rendering units and textures, releases the imported characters and files.
  \param pAptData  The movie data.
*/
// 0x83A1FA08
void AptCharacterAnimation::Unresolve(void *pAptData)
{
    int i;
    unsigned char *pBase = (unsigned char *)pAptData;

    nCurrentConstantIndex = 0;

    for (i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i] == NULL)
        {
            continue;
        }
        if (IsImport(i) == -1)
        {
            switch (apCharacters[i]->eType)
            {
                case AptCharacterType_Morph:
                {
                    apCharacters[i]->morph.pStartCharacter = (AptCharacter *)UnmapCharacter(apCharacters[i]->morph.pStartCharacter);
                    apCharacters[i]->morph.pEndCharacter = (AptCharacter *)UnmapCharacter(apCharacters[i]->morph.pEndCharacter);
                    // Binary: the morph case runs on into the button assert, while a button
                    // character asserts nothing here (the button case label went out with
                    // APT_USE_BUTTONS); kept.
#line 482
                    APT_ASSERT(0 && "DEFINE APT_USE_BUTTONS TO USE BUTTONS");
                }
                break;

                default:
                {
                }
            }
        }
        else
        {
            // an imported character: drop the reference Link took
            apCharacters[i]->ReleaseCharacterReference();
        }
    }

    for (i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i] && IsImport(i) == -1)
        {
            switch (apCharacters[i]->eType)
            {
                case AptCharacterType_Sprite:
                {
                    apCharacters[i]->sprite.movie.unresolve(pBase, &nCurrentConstantIndex);
                }
                break;

                case AptCharacterType_Shape:
                {
                    apCharacters[i]->m_shapeData.m_bNotLoaded = 0;
                    gAptFuncs.pfnFreeRenderingUnit(apCharacters[i]->shape.zID);
                    apCharacters[i]->shape.zID = (void *)i;
                }
                break;

                case AptCharacterType_Button:
                {
#line 546
                    APT_ASSERT(0 && "DEFINE APT_USE_BUTTONS TO USE BUTTONS");
                }
                break;

                case AptCharacterType_Font:
                {
                    APT_UNRESOLVE(apCharacters[i]->font.szName);

                    for (int j = 0; j < apCharacters[i]->font.nGlyphs; j++)
                    {
                        apCharacters[i]->font.apGlyphs[j] = (AptCharacter *)UnmapCharacter(apCharacters[i]->font.apGlyphs[j]);
                    }
                    APT_UNRESOLVE(apCharacters[i]->font.apGlyphs);
                }
                break;

                case AptCharacterType_Sound:
                {
#line 573
                    APT_ASSERT(0 && "DEFINE APT_USE_SOUND_OBJECT TO USE SOUND");
                }
                break;

                case AptCharacterType_Text:
                {
                    APT_UNRESOLVE(apCharacters[i]->text.szInitialText);
                    APT_UNRESOLVE(apCharacters[i]->text.szVariable);
                }
                break;

                case AptCharacterType_Bitmap:
                {
                    if (apCharacters[i]->m_bitmapData.m_bLoaded)
                    {
                        if (AptIsSimulationThread())
                        {
                            // textures belong to the render thread: queue it, Apt frees the
                            // queue at the next render
#line 596
                            APT_ASSERT(gnCurrFreeTexture < gnMaxFreeTextureArrSize);
                            gAptFreeTextureMutex.Lock();
                            APT_ASSERT(gpFreeTextureArray != NULL && "THIS HAS ALREADY BEEN DELETED!");
                            gpFreeTextureArray[gnCurrFreeTexture++] = apCharacters[i]->bitmap.zID;
                            gAptFreeTextureMutex.Unlock();
                        }
                        else
                        {
                            gAptFuncs.pfnFreeTexture(apCharacters[i]->bitmap.zID);
                        }
                    }
                    apCharacters[i]->m_bitmapData.m_bLoaded = 0;
                    apCharacters[i]->m_bitmapData.m_bBinded = 0;
                    apCharacters[i]->bitmap.zID = (void *)i;
                }
                break;

                case AptCharacterType_Animation:
                {
                    apCharacters[i]->animation.movie.unresolve(pBase, &nCurrentConstantIndex);
#line 629
                    APT_ASSERT(i == 0);
                }
                break;

                case AptCharacterType_StaticText:
                {
                    int j;

                    for (j = 0; j < apCharacters[i]->statictext.nFontRecords; j++)
                    {
                        APT_UNRESOLVE(apCharacters[i]->statictext.aRecords[j].aGlyphs);
                    }
                    APT_UNRESOLVE(apCharacters[i]->statictext.aRecords);
                }
                break;

                default:
                {
                }
            }
        }
    }

    for (i = 0; i < nImports; i++)
    {
        aImports[i].file = AptSharedPtr<AptFile>(0);
        apCharacters[aImports[i].nID] = 0;
    }

    for (i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i])
        {
            apCharacters[i]->pParentAnim = (AptCharacter *)APT_UNRESOLVED_PARENT_ANIM;
            APT_UNRESOLVE(apCharacters[i]);
        }
    }

    APT_UNRESOLVE(apCharacters);

    for (i = 0; i < nImports; i++)
    {
        APT_UNRESOLVE(aImports[i].szFile);
        APT_UNRESOLVE(aImports[i].szName);
    }

    for (i = 0; i < nExports; i++)
    {
        APT_UNRESOLVE(aExports[i].szName);
        if (aExports[i].nID < 0)
        {
            // un-negate the ids ExportClassDefinitionAssets marked as run
            aExports[i].nID = -aExports[i].nID;
        }
    }

    APT_UNRESOLVE(aImports);
    APT_UNRESOLVE(aExports);

    nCurrentConstantIndex = 0;
}

/**
  \brief Makes the instance of a loaded movie's main timeline. The character references are
         taken here rather than when the file is resolved: a file loaded several times is resolved
         once, but every animation instance made from it holds its characters.
  \param pOwner      The value that owns the instance.
  \param pCharacter  The animation character.
  \param file        The file it was loaded from (kept referenced by the instance).
*/
// 0x83A2EED8
AptCharacterAnimationInst::AptCharacterAnimationInst(AptCIH *pOwner, AptCharacter *pCharacter, AptSharedPtr<AptFile> file) :
    AptCharacterSpriteInstBase(pOwner, pCharacter)
{
    mnLeftoverTime = 0;
    pCharacter->m_pAnimFile = file;
    mpFile = file; // this must be stored to keep a reference to it
    GetCharacterConst()->animation.IncCharacterList(file);
}

/// Releases the animation's characters and lets its movie clips be initialized again.
// 0x83A2F0B8
AptCharacterAnimationInst::~AptCharacterAnimationInst()
{
    GetCharacterConst()->animation.ClearCharacterList(); // decrement each character in the character list
    if (GetCharacterWritable() != NULL)
    {
        GetCharacterWritable()->animation.ResetInitIndicators();
    }
}

/**
  \brief Reads the Flash version from the movie data's tag ("Apt Data:1:X", X the SWF version).
  \return  The SWF version: 6 (default) or 7.
*/
// 0x839F81F0
int AptCharacterAnimationInst::GetSwfVersion()
{
    int nRetVal;
    char *sAptTag = (char *)mpFile.pData->GetAptData();

    if (sAptTag[10] == ':')
    {
        // convert from single digit to numeric value
        nRetVal = sAptTag[11] - '0';
    }
    else
    {
        // assume SWF 6
        nRetVal = 6;
    }
    return nRetVal;
}

/// Clears the display list before the instance goes, so no unload event runs on unresolved data.
// 0x83A2E310
void AptCharacterAnimationInst::PreDestroy()
{
    mDisplayList.clear();
}

/**
  \brief Links a resolved animation: fills the imported characters from their files' exports and
         turns the character indices of morphs and font glyphs into pointers.
  \param pParentAnim  The animation's main character (unused).
  \param pUserData    The game's data for the file (unused).
*/
// 0x83A28C98
void AptCharacterAnimation::Link(AptCharacter *pParentAnim, void *pUserData)
{
    int i;

    for (i = 0; i < nImports; i++)
    {
#line 822
        APT_ASSERT(apCharacters[aImports[i].nID] == NULL);
        apCharacters[aImports[i].nID] = aImports[i].file->FindExport(aImports[i].szName);
        if (apCharacters[aImports[i].nID])
        {
            apCharacters[aImports[i].nID]->m_pAnimFile = aImports[i].file;
            apCharacters[aImports[i].nID]->AddCharacterReference();
        }
    }

    for (i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i])
        {
            switch (apCharacters[i]->eType)
            {
                case AptCharacterType_Morph:
                {
                    apCharacters[i]->morph.pStartCharacter = apCharacters[(uintptr_t)apCharacters[i]->morph.pStartCharacter];
                    apCharacters[i]->morph.pEndCharacter = apCharacters[(uintptr_t)apCharacters[i]->morph.pEndCharacter];
                }
                break;

                case AptCharacterType_Button:
                {
#line 878
                    APT_ASSERT(0 && "DEFINE APT_USE_BUTTONS TO USE BUTTONS");
                }
                break;

                case AptCharacterType_Font:
                {
                    int j;
                    for (j = 0; j < apCharacters[i]->font.nGlyphs; j++)
                    {
                        apCharacters[i]->font.apGlyphs[j] = apCharacters[(uintptr_t)apCharacters[i]->font.apGlyphs[j]];
                    }
                }
                break;

                default:
                {
                }
            }
        }
    }
}

/// Releases each character's reference held by this animation (not the animation itself).
// 0x839FE2B0
void AptCharacterAnimation::ClearCharacterList() const
{
    // if the reference count of the file goes to zero, we would be working in deleted memory
    int storedCharacters = nCharacters;

    // don't decrement the animation itself (which is at character[0])
    for (int i = 1; i < storedCharacters; i++)
    {
        if (apCharacters[i] && apCharacters[i]->eType != AptCharacterType_Animation)
        {
            apCharacters[i]->ReleaseCharacterReference();
        }
    }
}

/**
  \brief Takes a reference to each character for an animation instance (not the animation itself).
  \param pFile  The file the characters come from (given to characters that have none yet).
*/
// 0x83A28F18
void AptCharacterAnimation::IncCharacterList(AptSharedPtr<AptFile> pFile) const
{
    // don't increment the animation itself (which is at character[0])
    for (int i = 1; i < nCharacters; i++)
    {
        if (apCharacters[i])
        {
            if (apCharacters[i]->m_pAnimFile.pData == NULL)
            {
                apCharacters[i]->m_pAnimFile = pFile;
            }
            apCharacters[i]->AddCharacterReference();
        }
    }
}

/**
  \brief Finds the id an imported character has in the animation that exports it.
  \param nID  The index of the import.
  \return     The character id in the exporting animation, -1 if it exports no such name.
*/
// 0x839F8220
int AptCharacterAnimation::GetIDFromImportFile(int nID)
{
    AptCharacter *pImportChar = aImports[nID].file->GetMainCharacter();
    for (int i = 0; i < pImportChar[0].animation.nExports; i++)
    {
        if (strcmp(aImports[nID].szName, pImportChar[0].animation.aExports[i].szName) == 0)
        {
            return pImportChar[0].animation.aExports[i].nID;
        }
    }
    return -1;
}

/**
  \brief Runs the #initclip actions of an item being placed on the display list: first those of
         the items on the first frame of its movie, then its own. An imported item's actions are
         looked up in the animation that exports it.
  \param pInst  The movie clip the actions run in.
  \param nID    The character id of the placed item.
*/
// 0x83A23640
void AptCharacterAnimation::ExecuteInitActions(AptCIH *pInst, int nID)
{
    AptCharacterAnimation *pTmpAnim = this;
    const AptMovie *pMov = &pInst->GetCharacterInst()->GetCharacterConst()->sprite.movie;
    int nImportIndex = pTmpAnim->IsImport(nID);

    // an imported item: switch to the animation and movie it comes from
    if (nImportIndex != -1)
    {
        nID = pTmpAnim->GetIDFromImportFile(nImportIndex);
        if (nID != -1)
        {
            pTmpAnim = &(pTmpAnim->aImports[nImportIndex].file->GetMainCharacter()->animation);
            pMov = &(pTmpAnim->apCharacters[nID]->sprite.movie);
        }
    }

    // the items placed on the movie's first frame run their #initclip blocks first
    if (pMov->nFrames > 0)
    {
        for (int i = 0; i < pMov->aFrames[0].nControls; i++)
        {
            const AptControl *pControl = pMov->aFrames[0].apControls[i];
            if (pControl->eType == AptControlType_PlaceObject2 && pControl->placeObject2.nCharacterID != -1)
            {
                pTmpAnim->ExecuteInitAction(pInst, pControl->placeObject2.nCharacterID);
            }
        }
    }
    if (nID != -1)
    {
        pTmpAnim->ExecuteInitAction(pInst, nID);
    }
}

/**
  \brief Runs the #initclip block (DoInitAction on the first frame) of one character, once: its
         sprite id is negated after running.
  \param pInst  The movie clip the actions run in.
  \param nID    The character id.
*/
// 0x83A20108
void AptCharacterAnimation::ExecuteInitAction(AptCIH *pInst, int nID)
{
    for (int i = 0; i < movie.aFrames->nControls; i++)
    {
        AptControl *pInitTagControl = movie.aFrames->apControls[i];
        if (pInitTagControl->eType == AptControlType_DoInitAction && pInitTagControl->initAction.nSpriteID == nID)
        {
            ExportClassDefinitionAssets(pInst);
            APT_DEFINE_ACTION_SETUP(pInst, NULL, "AptImported_Init_Actions", AptActionType_Initclip);
            void *pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
            AptCharacterInst *pCharacterInst = pInst ? pInst->GetRootAnimation()->GetAnimationInst() : NULL;
            gAptActionInterpreter.runStream(movie.aFrames->apControls[i]->initAction.actions.aActionStream, pInst, -1, pCharacterInst);
            gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
            pInitTagControl->initAction.nSpriteID = -pInitTagControl->initAction.nSpriteID; // negate the id so it only happens once
            return;
        }
    }
}

/// Un-negates the sprite ids of run #initclip blocks and of exported classes, so the movie clips
/// can be initialized again.
// 0x839EC0D0
void AptCharacterAnimation::ResetInitIndicators()
{
    AptCharacter *pChar;
    AptCharacterSprite *pSpriteChar;
    AptFrame *aFrames;
    AptControl *pControl;
    AptControl **apControls;
    AptControlDoInitAction *initAction;
    for (int i = 0, sz = nCharacters; i < sz; i++)
    {
        if ((pChar = apCharacters[i]) != NULL)
        {
            switch (pChar->eType)
            {
            case AptCharacterType_Animation:
                pSpriteChar = &pChar->animation;
                break;
            case AptCharacterType_Sprite:
                pSpriteChar = &pChar->sprite;
                break;
            default:
                pSpriteChar = NULL;
                break;
            }
            if (pSpriteChar &&
                (aFrames = pSpriteChar->movie.aFrames) != NULL &&
                (apControls = aFrames->apControls) != NULL)
            {
                for (int j = 0, nControls = aFrames->nControls; j < nControls; j++)
                {
                    pControl = apControls[j];
                    if (pControl && pControl->eType == AptControlType_DoInitAction &&
                        (initAction = &(pControl->initAction))->nSpriteID < 0)
                    {
                        initAction->nSpriteID = -initAction->nSpriteID;   // un-negate the id so that it can be re-init'ed
                        break;
                    }
                }
            }
        }
    }
    AptExport *pExport;
    for (int i = 0, sz = nExports; i < sz; i++)
    {
        if ((pExport = &(aExports[i])) != NULL)
        {
            if (pExport->nID < 0)
            {
                pExport->nID = -pExport->nID;   // un-negate the id so that it can be re-init'ed
            }
        }
    }
}

/**
  \brief Runs the #initclip blocks of the exported ActionScript 2 classes ("__Packages." exports)
         once; their export ids are negated after running. Stops at the first export already run.
  \param pInst  The movie clip the actions run in.
*/
// 0x83A1B4F0
void AptCharacterAnimation::ExportClassDefinitionAssets(AptCIH *pInst)
{
    for (int j = 0; j < nExports; j++)
    {
        if (aExports[j].nID < 0)
        {
            return;
        }
        if (strstr(aExports[j].szName, "__Packages.") != NULL)
        {
            int nID = aExports[j].nID;
            for (int k = 0; k < movie.aFrames->nControls; k++)
            {
                AptControl *pInitTC = movie.aFrames->apControls[k];
                if (pInitTC->eType == AptControlType_DoInitAction && pInitTC->initAction.nSpriteID == nID)
                {
                    APT_DEFINE_ACTION_SETUP(pInst, NULL, "AptImported_Init_Actions", AptActionType_Initclip);
                    void *pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
                    AptCharacterInst *pCharacterInst = pInst ? pInst->GetRootAnimation()->GetAnimationInst() : NULL;
                    gAptActionInterpreter.runStream(movie.aFrames->apControls[k]->initAction.actions.aActionStream, pInst, -1, pCharacterInst);
                    gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
                    break;
                }
            }
            aExports[j].nID = -aExports[j].nID;
        }
    }
}
