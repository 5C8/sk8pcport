// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptRenderingContext: the render thread's current vertex matrix and colour transform, their
/// push / pop stacks, and the matrix helpers of the render traversal.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 AptRenderingContext.cpp is the model and gives the definition
/// order. The binary's asserts name this file "AptRenderingContext.cpp" without a path; the #line
/// directives give that name and the binary's lines. Every member but the constructor and the
/// static helpers asserts the render thread (AptAssertIsRenderThread, Apt.cpp).

#include <string.h>

#include "_Apt.h"
#include "AptStd/aptrect.h"
#include "Display/AptRenderingContext.h"

/**
  \brief Makes the context: unit colour transform and vertex matrix, empty stacks.
*/
// 0x83A06AF8
AptRenderingContext::AptRenderingContext()
{
    AptColorHelperScale &vColorMul4 = curCXForm.scale;
    AptColorHelperTranslate &vColorAdd4 = curCXForm.translate;

    vColorMul4.SetValue(0xFFFFFFFF);    // 255 for every component
    vColorAdd4.SetValue(0x00000000);

    curVertexMatrix.a = 1.f;
    curVertexMatrix.b = 0.f;
    curVertexMatrix.c = 0.f;
    curVertexMatrix.d = 1.f;
    curVertexMatrix.tx = 0.f;
    curVertexMatrix.ty = 0.f;

    nCXFormStack = 0;
    nVertexMatrixStack = 0;

    pVertexMatrixInterator = aVertexMatrixStack;
    pCXFormInterator = aCXFormStack;
}

/**
  \brief Saves the current colour transform.
*/
// 0x83A0E3A8
void AptRenderingContext::pushColourTransform(void)
{
    AptAssertIsRenderThread();

#line 108 "AptRenderingContext.cpp"
    APT_ASSERT(nCXFormStack < APT_ARRAYSIZE(aCXFormStack));
    nCXFormStack++;
    *(pCXFormInterator++) = curCXForm;
}

/**
  \brief Restores the last saved colour transform.
*/
// 0x83A06BB8
void AptRenderingContext::popColourTransform(void)
{
    AptAssertIsRenderThread();
#line 138 "AptRenderingContext.cpp"
    APT_ASSERT(nCXFormStack > 0);
    --nCXFormStack;
    curCXForm = *(--pCXFormInterator);
}

/**
  \brief Combines a colour transform with the current one (scales multiplied, translations
         added; nothing for the identity transform).
  \param pCXForm  The colour transform.
*/
// 0x83A00470
void AptRenderingContext::appendColourTransform(const AptCXForm *pCXForm)
{
    AptAssertIsRenderThread();

    if (pCXForm != &gIdentityCXForm)
    {
        curCXForm.scale.SetValuef(AptColorHelper::Alpha, (curCXForm.scale.GetValuef(AptColorHelper::Alpha) * pCXForm->scale.GetValuef(AptColorHelper::Alpha)) / AptColorHelperScale::SCALE_FACTOR);
        curCXForm.scale.SetValuef(AptColorHelper::Red,   (curCXForm.scale.GetValuef(AptColorHelper::Red) * pCXForm->scale.GetValuef(AptColorHelper::Red)) / AptColorHelperScale::SCALE_FACTOR);
        curCXForm.scale.SetValuef(AptColorHelper::Green, (curCXForm.scale.GetValuef(AptColorHelper::Green) * pCXForm->scale.GetValuef(AptColorHelper::Green)) / AptColorHelperScale::SCALE_FACTOR);
        curCXForm.scale.SetValuef(AptColorHelper::Blue,  (curCXForm.scale.GetValuef(AptColorHelper::Blue) * pCXForm->scale.GetValuef(AptColorHelper::Blue)) / AptColorHelperScale::SCALE_FACTOR);
        curCXForm.translate.SetValuef(AptColorHelper::Alpha, curCXForm.translate.GetValuef(AptColorHelper::Alpha) + pCXForm->translate.GetValuef(AptColorHelper::Alpha));
        curCXForm.translate.SetValuef(AptColorHelper::Red,   curCXForm.translate.GetValuef(AptColorHelper::Red) + pCXForm->translate.GetValuef(AptColorHelper::Red));
        curCXForm.translate.SetValuef(AptColorHelper::Green, curCXForm.translate.GetValuef(AptColorHelper::Green) + pCXForm->translate.GetValuef(AptColorHelper::Green));
        curCXForm.translate.SetValuef(AptColorHelper::Blue,  curCXForm.translate.GetValuef(AptColorHelper::Blue) + pCXForm->translate.GetValuef(AptColorHelper::Blue));
    }

    // The final build hands the result to the game every time (0x829CE868 in sk8_na_f: the call through
    // gAptFuncs+0x6C ends the function); the game's renderer draws with what it last got.
    gAptFuncs.pfnSetColourTransform(&curCXForm);
}

/**
  \brief Copies the current vertex matrix.
  \param pMatrix  Gets the matrix.
*/
// 0x839EE940
void AptRenderingContext::getVertexMatrix(AptMatrix *pMatrix) const
{
    AptAssertIsRenderThread();

#line 230 "AptRenderingContext.cpp"
    APT_ASSERT(pMatrix);
    *pMatrix = curVertexMatrix;
}

/**
  \brief Saves the current vertex matrix.
*/
// 0x839EE9E0
void AptRenderingContext::pushVertexMatrix(void)
{
    AptAssertIsRenderThread();

#line 258 "AptRenderingContext.cpp"
    APT_ASSERT(nVertexMatrixStack < APT_ARRAYSIZE(aVertexMatrixStack));
    nVertexMatrixStack++;
    *(pVertexMatrixInterator++) = curVertexMatrix;
}

/**
  \brief Sets the current vertex matrix.
  \param pSetMatrix  The matrix.
*/
// 0x839EEAB0
void AptRenderingContext::setVertexMatrix(AptMatrix *pSetMatrix)
{
    AptAssertIsRenderThread();
    curVertexMatrix = *pSetMatrix;
}

/**
  \brief Restores the last saved vertex matrix.
*/
// 0x839EEB28
void AptRenderingContext::popVertexMatrix(void)
{
    AptAssertIsRenderThread();

#line 318 "AptRenderingContext.cpp"
    APT_ASSERT(nVertexMatrixStack > 0);
    --nVertexMatrixStack;
    curVertexMatrix = *(--pVertexMatrixInterator);

    // Final build: a tail call through gAptFuncs+0x68 (0x829CE944 in sk8_na_f).
    gAptFuncs.pfnSetVertexMatrix(&curVertexMatrix);
}

/**
  \brief Multiplies two 2D matrices (pB applied first); a copy when either is gIdentityMatrix.
  \param pA    The outer matrix.
  \param pB    The inner matrix.
  \param pOut  Gets the product (may be pA or pB).
*/
// 0x839EEC00
void AptRenderingContext::multMatrix(const AptMatrix *pA, const AptMatrix *pB, AptMatrix *pOut)
{
    if (pA != &gIdentityMatrix && pB != &gIdentityMatrix)
    {
        // both are real matrices: multiply (copies, pOut may be either)
        AptMatrix temp = *pA;
        AptMatrix temp2 = *pB;

        pOut->a  = temp2.a  * temp.a + temp2.b  * temp.c;
        pOut->b  = temp2.a  * temp.b + temp2.b  * temp.d;
        pOut->c  = temp2.c  * temp.a + temp2.d  * temp.c;
        pOut->d  = temp2.c  * temp.b + temp2.d  * temp.d;
        pOut->tx = temp2.tx * temp.a + temp2.ty * temp.c + temp.tx;
        pOut->ty = temp2.tx * temp.b + temp2.ty * temp.d + temp.ty;
    }
    else
    {
        // multiplying by the identity: the other matrix
        memcpy(pOut, pA == &gIdentityMatrix ? pB : pA, sizeof(AptMatrix));
    }
}

/**
  \brief Applies a matrix inside the current vertex matrix.
  \param pMatrix  The matrix.
*/
// 0x839EED10
void AptRenderingContext::appendVertexMatrix(const AptMatrix *pMatrix)
{
    AptAssertIsRenderThread();

    if (pMatrix != &gIdentityMatrix)
        multMatrix(&curVertexMatrix, pMatrix, &curVertexMatrix);

    // Final build: always (also for the identity), through gAptFuncs+0x68 (0x829CEA8C in sk8_na_f).
    gAptFuncs.pfnSetVertexMatrix(&curVertexMatrix);
}

/**
  \brief Grows a bounding rectangle by a rectangle seen through a matrix (the identity matrix
         only translates).
  \param pNewRect           The rectangle.
  \param pCurrentTransform  The matrix (NULL: none).
  \param pBoundingRect      The bounding rectangle grown.
*/
// 0x839EED98
void AptRenderingContext::expandBoundingRect(const AptRect *pNewRect, const AptMatrix *pCurrentTransform, AptRect *pBoundingRect)
{
    float x[4], y[4];
    float xfX[4], xfY[4];
    int i;

    xfX[0] = x[0] = pNewRect->fLeft;
    xfY[0] = y[0] = pNewRect->fTop;
    xfX[1] = x[1] = pNewRect->fRight;
    xfY[1] = y[1] = pNewRect->fTop;
    xfX[2] = x[2] = pNewRect->fRight;
    xfY[2] = y[2] = pNewRect->fBottom;
    xfX[3] = x[3] = pNewRect->fLeft;
    xfY[3] = y[3] = pNewRect->fBottom;

    if (pCurrentTransform != NULL)
    {
        if (pCurrentTransform == &gIdentityMatrix)
        {
            // the identity: only the translation
            for (i = 0; i < 4; i++)
            {
                xfX[i] = x[i] + pCurrentTransform->tx;
                xfY[i] = y[i] + pCurrentTransform->ty;
            }
        }
        else
        {
            for (i = 0; i < 4; i++)
            {
                xfX[i] = pCurrentTransform->a * x[i] + pCurrentTransform->c * y[i] + pCurrentTransform->tx;
                xfY[i] = pCurrentTransform->b * x[i] + pCurrentTransform->d * y[i] + pCurrentTransform->ty;
            }
        }
    }

    // the bounding rectangle of the transformed corners and the old one
    for (i = 0; i < 4; i++)
    {
        if (xfX[i] < pBoundingRect->fLeft)
            pBoundingRect->fLeft = xfX[i];
        if (xfX[i] > pBoundingRect->fRight)
            pBoundingRect->fRight = xfX[i];
        if (xfY[i] < pBoundingRect->fTop)
            pBoundingRect->fTop = xfY[i];
        if (xfY[i] > pBoundingRect->fBottom)
            pBoundingRect->fBottom = xfY[i];
    }
}
