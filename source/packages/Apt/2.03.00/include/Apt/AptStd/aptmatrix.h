// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptMatrix: the 2D transformation matrix of the Apt (Flash) interpreter.

#ifndef APTSTD_APTMATRIX_H
#define APTSTD_APTMATRIX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aptdefine.h"
#include "DogmaAllocator.h"

/// A Flash 2D affine transformation (24 bytes): a, b, c, d combine scale and rotation (a = Sx * cos(rotation),
/// b = Sx * sin(rotation), c = -Sy * sin(rotation), d = Sy * cos(rotation)), tx and ty are the translation.
/// Allocated from the Apt non-GC pool (operator new calls gpNonGCPoolManager->SizeVerifyAllocate).
struct AptMatrix
{
    float a;
    float b;
    float c;
    float d;
    float tx;
    float ty;

    // 0x839E2178: inline (the final map has it as an inline COMDAT of Apt-xenon-BulkBuild.obj,
    // 0x40 bytes: the six members copied)
    void AptMatrixCopy(const AptMatrix *pMatrix)
    {
        a = pMatrix->a;
        b = pMatrix->b;
        c = pMatrix->c;
        d = pMatrix->d;
        tx = pMatrix->tx;
        ty = pMatrix->ty;
    }

    // 0x83A013E8: from the non-GC pool
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    // 0x83A013F8
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int size);

    static void operator delete[](void *p);
};

#endif // APTSTD_APTMATRIX_H
