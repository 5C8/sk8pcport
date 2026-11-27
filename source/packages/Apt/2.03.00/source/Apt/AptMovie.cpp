// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptMovie: a movie's frames: resolving the loaded frame data, running a frame's controls (place,
/// remove, background colour, #initclip) on a sprite's display list or into a pseudo display list
/// (gotoAndX), and running or queueing its frame actions.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 AptMovie.cpp is the model and gives the definition order. The
/// binary's asserts name this file "AptMovie.cpp" without a path (the bulk unit must have included
/// it so); the #line directives give that name and the binary's lines. Version 2.03 differences from 3.02.02: no PlaceObject3, filters or sound,
/// no aggressive zombie clean-up flag around #initclip.

#include "_Apt.h"
#include "_AptValue.h"
#include "AptTarget.h"
#include "AptAnimationTarget.h"
#include "AptMovie.h"
#include "AptCharacter/AptCharacter.h"
#include "AptCharacterInst.h"
#include "AptValue/AptCIH.h"
#include "AptValue/aptinteger.h"
#include "Display/AptDisplayList.h"
#include "Display/AptDisplayListState.h"

/**
  \brief Turns the file offsets of the frames, their controls and action streams into pointers
         and builds the frame label hash.
  \param pBase                   The loaded movie data.
  \param aConstantFile           The constant file the action streams use.
  \param pnCurrentConstantIndex  The constant index the streams resolve against.
*/
// 0x83A20510
void AptMovie::resolve(unsigned char *pBase, AptConstFile *aConstantFile, int *pnCurrentConstantIndex)
{
#line 31 "AptMovie.cpp"
    APT_ASSERT(!phLabels);
    phLabels = new AptNativeHash(APTMOVIE_LABELHASHSIZE);

    APT_RESOLVE(aFrames);

    for (int i = 0; i < (int)nFrames; i++)
    {
        APT_RESOLVE(aFrames[i].apControls);
        for (int j = 0; j < aFrames[i].nControls; j++)
        {
            APT_RESOLVE(aFrames[i].apControls[j]);
            switch (aFrames[i].apControls[j]->eType)
            {
                case (AptControlType_DoAction):
                {
                    APT_RESOLVE(aFrames[i].apControls[j]->action.actions.aActionStream);
                    AptActionInterpreter::resolveStream(aFrames[i].apControls[j]->action.actions.aActionStream, pBase, aConstantFile, pnCurrentConstantIndex);
                }
                break;

                case AptControlType_DoInitAction:
                {
                    APT_RESOLVE(aFrames[i].apControls[j]->initAction.actions.aActionStream);
                    AptActionInterpreter::resolveStream(aFrames[i].apControls[j]->initAction.actions.aActionStream, pBase, aConstantFile, pnCurrentConstantIndex);
                }
                break;

                case AptControlType_PlaceObject2:
                {
                    APT_RESOLVE(aFrames[i].apControls[j]->placeObject2.szName);
                    APT_RESOLVE(aFrames[i].apControls[j]->placeObject2.pActions);
                    AptEventActionSet *pActions = aFrames[i].apControls[j]->placeObject2.pActions;
                    if (pActions)
                    {
                        APT_RESOLVE(pActions->aEventActions);
                        for (int k = 0; k < pActions->nEventActions; k++)
                        {
                            APT_RESOLVE(pActions->aEventActions[k].actions.aActionStream);
                            AptActionInterpreter::resolveStream(pActions->aEventActions[k].actions.aActionStream, pBase, aConstantFile, pnCurrentConstantIndex);
                        }
                    }
                }
                break;

                case AptControlType_FrameLabel:
                {
                    APT_RESOLVE(aFrames[i].apControls[j]->frameLabel.szLabel);

                    // Add this label to the hash of frame labels
                    EAStringC strLabel(aFrames[i].apControls[j]->frameLabel.szLabel);
                    phLabels->Set(&strLabel, AptInteger::Create(i));
                }
                break;

                default:
                {
                }
            }
        }
    }
}

/**
  \brief Turns the frames, their controls and action streams back into file offsets (the reverse
         of resolve) and frees the frame label hash.
  \param pBase                   The loaded movie data.
  \param pnCurrentConstantIndex  The constant index the streams resolved against.
*/
// 0x83A1C518
void AptMovie::unresolve(unsigned char *pBase, int *pnCurrentConstantIndex)
{
    for (int i = 0; i < (int)nFrames; i++)
    {
        for (int j = 0; j < aFrames[i].nControls; j++)
        {
            switch (aFrames[i].apControls[j]->eType)
            {
                case (AptControlType_DoAction):
                {
                    AptActionInterpreter::unresolveStream(aFrames[i].apControls[j]->action.actions.aActionStream, pBase, pnCurrentConstantIndex);
                    APT_UNRESOLVE(aFrames[i].apControls[j]->action.actions.aActionStream);
                }
                break;

                case AptControlType_DoInitAction:
                {
                    AptActionInterpreter::unresolveStream(aFrames[i].apControls[j]->initAction.actions.aActionStream, pBase, pnCurrentConstantIndex);
                    APT_UNRESOLVE(aFrames[i].apControls[j]->initAction.actions.aActionStream);
                    // the sprite id was negated when the init action ran: give the file its
                    // original value back
                    if (aFrames[i].apControls[j]->initAction.nSpriteID < 0)
                    {
                        aFrames[i].apControls[j]->initAction.nSpriteID = -aFrames[i].apControls[j]->initAction.nSpriteID;
                    }
                }
                break;

                case AptControlType_PlaceObject2:
                {
                    AptEventActionSet *pActions = aFrames[i].apControls[j]->placeObject2.pActions;
                    if (pActions)
                    {
                        for (int k = 0; k < pActions->nEventActions; k++)
                        {
                            AptActionInterpreter::unresolveStream(pActions->aEventActions[k].actions.aActionStream, pBase, pnCurrentConstantIndex);
                            APT_UNRESOLVE(pActions->aEventActions[k].actions.aActionStream);
                        }
                        APT_UNRESOLVE(pActions->aEventActions);
                    }
                    APT_UNRESOLVE(aFrames[i].apControls[j]->placeObject2.szName);
                    APT_UNRESOLVE(aFrames[i].apControls[j]->placeObject2.pActions);
                }
                break;

                case AptControlType_FrameLabel:
                {
                    APT_UNRESOLVE(aFrames[i].apControls[j]->frameLabel.szLabel);
                }
                break;

                default:
                {
                }
            }
            APT_UNRESOLVE(aFrames[i].apControls[j]);
        }
        APT_UNRESOLVE(aFrames[i].apControls);
    }
    APT_UNRESOLVE(aFrames);

    if (phLabels)
    {
        phLabels->DestroyGCPointers();
        delete phLabels;
        phLabels = NULL;
    }
}

/**
  \brief Builds the pseudo display list state of a frame (gotoAndX): place controls insert entries
         (a move without a character updates the entry at its depth), remove controls insert
         removal entries.
  \param pPseudoDisplayList  The pseudo display list (its parent is the sprite).
  \param nFrame              The frame.
*/
// 0x83A139C8
void AptMovie::DoTemporaryFrameControls(AptPseudoDisplayList *pPseudoDisplayList, int nFrame) const
{
    if (gAptInitParms.bUseNewClassInitOrder)
    {
#line 198 "AptMovie.cpp"
        APT_ASSERT(nFrame < (int)nFrames);
    }
    else
    {
#line 202 "AptMovie.cpp"
        APT_ASSERT(nFrame >= 0 && nFrame < (int)nFrames);
    }

    if (nFrame < 0)
        return;

    AptCIH *pSprInst = pPseudoDisplayList->GetParentSprite();
    for (int i = 0; i < aFrames[nFrame].nControls; i++)
    {
        AptControl *pControl = aFrames[nFrame].apControls[i];
#line 213 "AptMovie.cpp"
        APT_ASSERT(nFrame == pSprInst->GetSpriteInstBase()->mnFrame);
        switch (pControl->eType)
        {
            case AptControlType_PlaceObject2:
            {
                AptCharacter *pCharacter = NULL;
                AptPseudoCIHT *pPrev, *pItem;
                AptControlPlaceObject2 *pPlaceObject2 = &pControl->placeObject2;

                pPseudoDisplayList->FindInst(pControl->placeObject2.nDepth, &pPrev, &pItem);

                if (pControl->placeObject2.nCharacterID != -1)
                {
                    pCharacter = pSprInst->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation.apCharacters[pControl->placeObject2.nCharacterID];
                }

                if (pItem != NULL && pControl->placeObject2.nCharacterID == -1)
                {
                    // A move: only update the given information in pItem.
#line 231 "AptMovie.cpp"
                    APT_ASSERT(pItem->pControlInfo != NULL);
#line 232 "AptMovie.cpp"
                    APT_ASSERT(pItem->pControl->eType == AptControlType_PlaceObject2);
                    pItem->pControlInfo->matrix = pPlaceObject2->eFlags & AptPlaceObjectFlag_Matrix ? &pPlaceObject2->matrix : pItem->pControlInfo->matrix;
                    pItem->pControlInfo->ncxform = pPlaceObject2->eFlags & AptPlaceObjectFlag_CXForm ? &pPlaceObject2->ncxform : pItem->pControlInfo->ncxform;
                    pItem->pControlInfo->pActions = pPlaceObject2->eFlags & AptPlaceObjectFlag_Actions ? pPlaceObject2->pActions : pItem->pControlInfo->pActions;
                    pItem->pControlInfo->fRatio = pPlaceObject2->eFlags & AptPlaceObjectFlag_Ratio ? pPlaceObject2->fRatio : pItem->pControlInfo->fRatio;
                    pItem->pControlInfo->eFlags |= pPlaceObject2->eFlags;
                }
                else
                {
                    pPseudoDisplayList->Insert(new AptPseudoCIHT(pControl, nFrame, pControl->placeObject2.nDepth, pCharacter));
                }
                break;
            }

            case AptControlType_RemoveObject2:
            {
                pPseudoDisplayList->Insert(new AptPseudoCIHT(pControl, nFrame, pControl->removeObject2.nDepth, NULL));
                break;
            }

            case AptControlType_StartSound:
            case AptControlType_BackgroundColour:
            case AptControlType_DoAction:
            case AptControlType_DoInitAction:
            case AptControlType_FrameLabel:
            case AptControlType_StartSoundStream:
                break;

            default:
            {
#line 276 "AptMovie.cpp"
                APT_ASSERT(NOT_REACHED);
            }
        }
    }
}

/**
  \brief Runs a frame's controls on a sprite: the #initclip actions first (once each), then the
         place, remove and background colour controls.
  \param pDisplayList  The sprite's display list.
  \param pInst         The sprite.
  \param nFrame        The frame.
*/
// 0x83A3E830
void AptMovie::doFrameControls(AptDisplayList *pDisplayList, AptCIH *pInst, int nFrame) const
{
#line 308 "AptMovie.cpp"
    APT_ASSERT(nFrame >= 0 && nFrame < (int)nFrames);

    // All the #initclip actions run before the other tags.
    for (int i = 0; i < aFrames[nFrame].nControls; i++)
    {
        AptControl *pControl = aFrames[nFrame].apControls[i];
        if (pControl->eType == AptControlType_DoInitAction)
        {
            if (pControl->initAction.nSpriteID >= 0)
            {
                // nSpriteID is negated so the actions run only once.
                APT_DEFINE_ACTION_SETUP(pInst, NULL, "AptDoFrameControls", AptActionType_Initclip);
                void *pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
                int nStackSizePre = gAptActionInterpreter.stack.GetSize();
                AptCharacterInst *pCharacterInst = pInst ? pInst->GetRootAnimation()->GetAnimationInst() : NULL;
                gAptActionInterpreter.runStream(pControl->initAction.actions.aActionStream, pInst, -1, pCharacterInst);

                pControl->initAction.nSpriteID = -pControl->initAction.nSpriteID;
                int nStackSizePost = gAptActionInterpreter.stack.GetSize();
#line 343 "AptMovie.cpp"
                APT_ASSERT(nStackSizePre == nStackSizePost);
                gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
            }
        }
    }

    for (int i = 0; i < aFrames[nFrame].nControls; i++)
    {
        AptControl *pControl = aFrames[nFrame].apControls[i];
        switch (pControl->eType)
        {
            case AptControlType_BackgroundColour:
            {
                // The background is only set once per loaded animation.
                if (gbBackgroundColorSet == false)
                {
                    gAptFuncs.pfnSetBackgroundColour(pControl->backgroundColour.nColour);
                    gbBackgroundColorSet = true;
                }
            }
            break;

            case AptControlType_PlaceObject2:
            {
                AptCharacterAnimation *pTmpAnim = &pInst->GetCharacterInst()->GetCharacterConst()->pParentAnim->animation;
                pTmpAnim->ExecuteInitActions(pInst, pControl->placeObject2.nCharacterID);

                if (pControl->placeObject2.nCharacterID != -1)
                {
                    AptCharacter *pCharacter = pTmpAnim->apCharacters[pControl->placeObject2.nCharacterID];
                    if (pCharacter->m_pAnimFile.pData == NULL)
                    {
                        int nImpID = pTmpAnim->IsImport(pControl->placeObject2.nCharacterID);
                        if (nImpID != -1)
                        {
#line 386 "AptMovie.cpp"
                            APT_ASSERT(pTmpAnim->aImports[nImpID].nID == pControl->placeObject2.nCharacterID);
                            pCharacter->m_pAnimFile = pTmpAnim->aImports[nImpID].file;
                        }
                        else
                        {
#line 391 "AptMovie.cpp"
                            APT_ASSERT(pCharacter->pParentAnim == pInst->GetCharacterInst()->GetCharacterConst()->pParentAnim);
                            pCharacter->m_pAnimFile = pInst->GetCharacterInst()->GetCharacterConst()->m_pAnimFile;
                        }
                    }
                }

                pDisplayList->placeObject(&pControl->placeObject2, pInst);
            }
            break;

            case AptControlType_DoAction:
            {
            }
            break;

            case AptControlType_DoInitAction:
            {
                // already run by the loop above
            }
            break;

            case AptControlType_RemoveObject2:
            {
                pDisplayList->removeObject(&pControl->removeObject2);
            }
            break;

            case AptControlType_FrameLabel:
            {
            }
            break;

            case AptControlType_StartSound:
            {
            }
            break;

            case AptControlType_StartSoundStream:
            {
            }
            break;

            default:
            {
#line 451 "AptMovie.cpp"
                APT_ASSERT(NOT_REACHED);
            }
        }
    }
}

/**
  \brief Runs a frame's DoAction streams on a sprite now.
  \param pInst   The sprite.
  \param nFrame  The frame.
*/
// 0x83A1C888
void AptMovie::runFrameActions(AptCIH *pInst, int nFrame) const
{
    for (int i = 0; i < aFrames[nFrame].nControls; i++)
    {
        AptControl *pControl = aFrames[nFrame].apControls[i];
        if (pControl->eType == AptControlType_DoAction)
        {
            APT_DEFINE_ACTION_SETUP(pInst, NULL, "AptFrameActions", AptActionType_FrameActions);
            void *pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
            AptCharacterInst *pCharacterInst = pInst ? pInst->GetRootAnimation()->GetAnimationInst() : NULL;
            gAptActionInterpreter.runStream(pControl->action.actions.aActionStream, pInst, -1, pCharacterInst);
            gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
        }
    }
}

/**
  \brief Queues a frame's DoAction streams for a sprite on the animation target's action queue.
  \param pInst   The sprite.
  \param nFrame  The frame.
*/
// 0x839FA570
void AptMovie::queueFrameActions(AptCIH *pInst, int nFrame) const
{
    for (int i = 0; i < aFrames[nFrame].nControls; i++)
    {
        AptControl *pControl = aFrames[nFrame].apControls[i];
        if (pControl->eType == AptControlType_DoAction)
        {
            GetTargetSim()->GetAnimationTarget()->AddActionBack(&pControl->action.actions, pInst, AptActionType_FrameActions, gNullInput);
        }
    }
}

/**
  \brief The frame of a label.
  \param pLabel  The label.
  \return        The frame, or -1.
*/
// 0x83A003F0
int AptMovie::labelToFrame(const EAStringC *pLabel) const
{
    if (!pLabel)
    {
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "WARNING: AptMovie::labelToFrame: movie not yet loaded\n");
        return -1;
    }

    AptValue *pFrame = phLabels->Lookup(pLabel);
    if (pFrame)
        return pFrame->toInteger();
    else
        return -1;
}
