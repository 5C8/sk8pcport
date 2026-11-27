// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptRenderingContext: the transformation stacks the renderer pushes and pops while it walks
/// the display list.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\display\aptrenderingcontext.h; its layout is Skate 1's) and the
/// Apt 3.02.02 AptRenderingContext.h. Member names are the Skate 2 PDB's.

#ifndef DISPLAY_APTRENDERINGCONTEXT_H
#define DISPLAY_APTRENDERINGCONTEXT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aptdefine.h"
#include "AptStd/aptmatrix.h"
#include "AptStd/aptcxform.h"

struct AptRect;

/// The render state (696 bytes; AptValueInitialize creates the shared one, gpRenderingContext): the current vertex
/// matrix and colour transform, each with a 16-entry stack the push/pop calls save them on
/// (the n*Stack counts are the asserted stack depths of the library's debug build).
struct AptRenderingContext
{
    AptMatrix curVertexMatrix;
    AptMatrix *pVertexMatrixInterator;
    AptMatrix aVertexMatrixStack[16];
    AptCXForm curCXForm;
    AptCXForm *pCXFormInterator;
    AptCXForm aCXFormStack[16];
    int nCXFormStack;
    int nVertexMatrixStack;

public:
    // 0x83A06AF8
    AptRenderingContext();

    // 0x83A0E3A8
    void pushColourTransform();

    // 0x83A06BB8
    void popColourTransform();

    // 0x83A00470
    void appendColourTransform(const AptCXForm *pCXForm);

    // 0x839EE9E0
    void pushVertexMatrix();

    // 0x839EEB28
    void popVertexMatrix();

    // 0x839EE940
    void getVertexMatrix(AptMatrix *pMatrix) const;

    // 0x839EEAB0
    void setVertexMatrix(AptMatrix *pSetMatrix);

    // 0x839EED10
    void appendVertexMatrix(const AptMatrix *pMatrix);

    // 0x839EEC00
    static void multMatrix(const AptMatrix *pA, const AptMatrix *pB, AptMatrix *pOut);

    // 0x839EED98
    static void expandBoundingRect(const AptRect *pNewRect, const AptMatrix *pCurrentTransform, AptRect *pBoundingRect);

    /**
      \brief Allocates a rendering context from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A03470
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns a rendering context to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A03480
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }
};

#endif // DISPLAY_APTRENDERINGCONTEXT_H
