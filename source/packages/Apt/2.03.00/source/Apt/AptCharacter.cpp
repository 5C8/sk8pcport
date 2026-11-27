// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptCharacter: setting up a loaded character, its render reference count (which keeps its movie
/// file alive), drawing a shape (loading and binding its movie's textures on first use) and its
/// bounding rectangle.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions); Apt 3.02.02 AptCharacter.cpp is the model and gives the
/// definition order (the binary's assert lines rise in that order). Asserts sit on the binary's
/// lines (#line). Version 2.03 differences from 3.02.02: no Image characters, render() loads the
/// textures itself (3.02.02 LoadResourcesFromCharacter) and draws the shape through
/// pfnDrawRenderingUnit, and the movie file is a plain AptFile.

#include "_Apt.h"
#include "_AptLoad.h"
#include "AptCharacter/AptCharacter.h"
#include "Display/AptRenderingContext.h"

/**
  \brief Sets up a character after loading: clears its reference count, drops the movie file
         reference and sets the texture load flags of shapes and bitmaps.
*/
// 0x83A29018
void AptCharacter::SetupCharacter()
{
    m_pAnimFile = AptSharedPtr<AptFile>(0);

    switch (eType)
    {
        case AptCharacterType_Shape:
            m_shapeData.m_nRef = 0;
            if (m_shapeData.m_textID != 0)
            {
                m_shapeData.m_bNotLoaded = 1;
            }
            else
            {
                m_shapeData.m_bNotLoaded = 0;
            }
            break;

        case AptCharacterType_Bitmap:
            m_bitmapData.m_nRef = 0;
            m_bitmapData.m_bLoaded = 0;
            m_bitmapData.m_bBinded = 0;
            break;

        default:
#line 79
            APT_ASSERT(false);
            // fall through
        case AptCharacterType_Font:
        case AptCharacterType_Sound:
        case AptCharacterType_Morph:
        case AptCharacterType_StaticText:
        case AptCharacterType_Video:
        case AptCharacterType_Text:
        case AptCharacterType_Button:
        case AptCharacterType_Sprite:
        case AptCharacterType_Animation:
        case AptCharacterType_None:
            m_data.m_nRef = 0;
            break;
    }
}

/**
  \brief Releases the movie file reference (when the last render reference goes).
*/
// 0x839F92C0
void AptCharacter::ReleaseAnimationFile() const
{
    m_pAnimFile = AptSharedPtr<AptFile>(0);
}

/**
  \brief Adds a render reference to the character.
*/
// 0x839ECA70
void AptCharacter::AddCharacterReference() const
{
#line 147
    APT_ASSERT(this != NULL);
    if (eType != AptCharacterType_Animation && m_pAnimFile.pData == NULL)
    {
        if (eType == AptCharacterType_Shape || eType == AptCharacterType_Bitmap)
        {
#line 153
            APT_ASSERT(this->m_pAnimFile.pData != NULL && "pData should not be NULL!");
        }
        else if (m_data.m_nDynamic != 1)
        {
#line 157
            APT_ASSERT(this->m_pAnimFile.pData != NULL && "pData should not be NULL!");
        }
    }

    if (m_data.m_nRef >= APT_RENDER_MAX_REFCOUNT)
    {
#line 164
        APT_ASSERT(false && "APT_RENDER_MAX_REFCOUNT hit for pCharacter");
        m_data.m_nRef = APT_RENDER_MAX_REFCOUNT;
    }
    // The binary increments in both cases (no else as in 3.02.02), so the count wraps to 0 after
    // the assert (kept as it is).
    ++m_data.m_nRef;
}

/**
  \brief Releases a render reference; the last one releases the movie file.
*/
// 0x839F9330
void AptCharacter::ReleaseCharacterReference() const
{
    unsigned int uRefCountLocal;
#line 214
    APT_ASSERT(this != NULL);

    APT_ASSERT(m_shapeData.m_nRef > 0 && "pCharacter ref count hitting negative values");

    uRefCountLocal = --m_data.m_nRef;

    if (uRefCountLocal == 0)
    {
        ReleaseAnimationFile();
    }
}

/**
  \brief Draws a shape character. The first time a shape that uses a texture is drawn, every
         bitmap of its movie is loaded and bound (imported bitmaps through the exporting movie).
  \param pRenderingContext  The rendering context (unused).
  \param eMaskOperation     The mask operation.
  \param nMaskDepth         The number of nested masks.
*/
// 0x83A29120
void AptCharacter::render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth)
{
    switch (eType)
    {
        case AptCharacterType_Shape:
        {
#line 281
            APT_ASSERT(shape.zID);

            if (m_shapeData.m_bNotLoaded == 1)
            {
#line 286
                APT_ASSERT(pParentAnim->animation.apCharacters[m_shapeData.m_textID]->eType == AptCharacterType_Bitmap);

                // A shape can use several bitmaps: load and bind every bitmap of the parent
                // animation before drawing it.
                int nTemp = pParentAnim->animation.nCharacters;
                for (int i = 0; i < nTemp; i++)
                {
                    AptCharacter *pCharacter = pParentAnim->animation.apCharacters[i];
                    if (pCharacter == NULL)
                    {
                        continue;
                    }

                    if (pCharacter->eType == AptCharacterType_Bitmap)
                    {
                        if (pCharacter->m_bitmapData.m_bLoaded == 0)
                        {
                            int nTempId = pParentAnim->animation.IsImport(i);
                            if (nTempId != -1)
                            {
                                // an imported bitmap: load it from its own movie and bind it to both
                                pCharacter->bitmap.zID = gAptFuncs.pfnLoadTexture(pCharacter->m_pAnimFile->GetUserData(), pParentAnim->animation.GetIDFromImportFile(nTempId));
                                gAptFuncs.pfnBindTexture(m_pAnimFile->GetUserData(), i, pParentAnim->animation.apCharacters[i]->bitmap.zID);
                                gAptFuncs.pfnBindTexture(pParentAnim->animation.apCharacters[i]->m_pAnimFile->GetUserData(), pParentAnim->animation.GetIDFromImportFile(nTempId), pParentAnim->animation.apCharacters[i]->bitmap.zID);
                                pParentAnim->animation.apCharacters[i]->m_bitmapData.m_bLoaded = 1;
                                pParentAnim->animation.apCharacters[i]->m_bitmapData.m_bBinded = 1;
                            }
                            else
                            {
                                // $bug944: without a movie file of its own, take the file of an
                                // exported character that has one (one of them is in use).
                                AptSharedPtr<AptFile> pTmp = m_pAnimFile;
                                if (pTmp.pData == NULL)
                                {
                                    int ii;
                                    for (ii = 0; ii < pParentAnim->animation.nExports; ii++)
                                    {
                                        AptCharacter *pExport = pParentAnim->animation.apCharacters[pParentAnim->animation.aExports[ii].nID];
                                        if (pExport != NULL && pExport->m_pAnimFile.pData != NULL)
                                        {
                                            pTmp = pParentAnim->animation.apCharacters[pParentAnim->animation.aExports[ii].nID]->m_pAnimFile;
                                            break;
                                        }
                                    }
#line 329
                                    APT_ASSERT(ii != pParentAnim->animation.nExports);
                                }
                                pParentAnim->animation.apCharacters[i]->bitmap.zID = gAptFuncs.pfnLoadTexture(pTmp->GetUserData(), i);
                                gAptFuncs.pfnBindTexture(pTmp->GetUserData(), i, pParentAnim->animation.apCharacters[i]->bitmap.zID);
                                pParentAnim->animation.apCharacters[i]->m_bitmapData.m_bLoaded = 1;
                            }
                        }
                        else if (pCharacter->m_pAnimFile.pData != m_pAnimFile.pData && pCharacter->m_pAnimFile.pData != NULL)
                        {
                            // an imported bitmap already loaded: bind it to this animation's shapes
                            if (pCharacter->m_bitmapData.m_bBinded == 0 || m_shapeData.m_bNotLoaded == 1)
                            {
                                gAptFuncs.pfnBindTexture(m_pAnimFile->GetUserData(), i, pCharacter->bitmap.zID);
                                pParentAnim->animation.apCharacters[i]->m_bitmapData.m_bBinded = 1;
                            }
                        }
                        else if (pCharacter->m_pAnimFile.pData == NULL && m_shapeData.m_bNotLoaded == 1)
                        {
                            gAptFuncs.pfnBindTexture(m_pAnimFile->GetUserData(), i, pCharacter->bitmap.zID);
                        }
                    }
                    else if (pCharacter->eType == AptCharacterType_Shape)
                    {
                        pParentAnim->animation.apCharacters[i]->m_shapeData.m_bNotLoaded = 0;
                    }
                }
            }

            gAptFuncs.pfnDrawRenderingUnit(shape.zID, eMaskOperation, nMaskDepth);
            break;
        }

        case AptCharacterType_None:
        {
            // ignore
            break;
        }

        default:
        {
#line 376
            APT_ASSERT(NOT_REACHED);
        }
    }
}

/**
  \brief Grows a rectangle by the bounds of a shape or static text character.
  \param pRenderingContext  The rendering context (unused; expandBoundingRect is static).
  \param pMatrix            The transform to apply to the bounds.
  \param pRect              The rectangle to grow.
*/
// 0x839F93C0
void AptCharacter::GetBoundingRect(AptRenderingContext *pRenderingContext, const AptMatrix *pMatrix, AptRect *pRect) const
{
    switch (eType)
    {
        case AptCharacterType_Shape:
        {
            pRenderingContext->expandBoundingRect(&shape.rBounds, pMatrix, pRect);
            break;
        }

        case AptCharacterType_None:
        {
            // ignore
            break;
        }

        case AptCharacterType_StaticText:
        {
            pRenderingContext->expandBoundingRect(&statictext.rBounds, pMatrix, pRect);
            break;
        }

        default:
        {
#line 489
            APT_ASSERT(NOT_REACHED);
            break;
        }
    }
}
