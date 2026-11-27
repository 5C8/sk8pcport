// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptMath: the math types of the Apt renderer (4x4 matrix, clip transform) and its clip transform stack.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (its __FILE__ strings name
/// include/Apt/AptStd/AptMath.h), the Skate 2 PDB (Apt 2.07.01) and the Apt 3.02.02 AptMath.h. The clip stack
/// accessors are inline here (map f i; their asserts carry this file's name and lines 113-128, set with
/// #line), not in AptMath.inl as in later versions.

#ifndef APTSTD_APTMATH_H
#define APTSTD_APTMATH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptStd/aptcxform.h"
#include "AptValue/AptValue.h"

struct AptMatrix;

/// Apt's math helpers (no instances: every member is static): the 4x4 matrix and clip transform types the
/// renderer uses, conversions from and to AptMatrix, and the stack of clip transforms (position matrix and
/// color transform) the render traversal pushes and pops. The stack lives in one block from the non-GC pool,
/// aligned to m_nMinimumAlignment bytes.
class AptMath
{
public:
    AptMath();

    /// Element indices of a Mat44_t (row major; P, Q, R, W are the projective column).
    enum MatIndex_t
    {
        MAT_A, MAT_B, MAT_C, MAT_P,
        MAT_D, MAT_E, MAT_F, MAT_Q,
        MAT_G, MAT_H, MAT_I, MAT_R,
        MAT_X, MAT_Y, MAT_Z, MAT_W,

        MAT_NUMELEMENTS
    };
    typedef MatIndex_t MatIndexT;

    /// A 4x4 float matrix (64 bytes).
    struct Mat44_t
    {
        float m[MAT_NUMELEMENTS];

        // not in the binary (Apt 3.02.02 body)
        Mat44_t()
        {
            m[MAT_A] = 0.0f; m[MAT_B] = 0.0f; m[MAT_C] = 0.0f; m[MAT_P] = 0.0f;
            m[MAT_D] = 0.0f; m[MAT_E] = 0.0f; m[MAT_F] = 0.0f; m[MAT_Q] = 0.0f;
            m[MAT_G] = 0.0f; m[MAT_H] = 0.0f; m[MAT_I] = 0.0f; m[MAT_R] = 0.0f;
            m[MAT_X] = 0.0f; m[MAT_Y] = 0.0f; m[MAT_Z] = 0.0f; m[MAT_W] = 0.0f;
        }
    };
    typedef Mat44_t Mat44T;

    /// A 4-component float vector (16 bytes).
    struct Vec4_t
    {
        float vx;
        float vy;
        float vz;
        float vw;
    };
    typedef Vec4_t Vec4T;

    /// One entry of the clip stack (96 bytes, the stride of the binary's stack): position matrix, color scale
    /// (+0x40) and color translate (+0x48), padded to a multiple of 16 bytes. Skate 2 and Skate It have two
    /// padding words (88 bytes); this version's four are a reconstruction from the 96-byte stride.
    struct ClipTransform_t
    {
        Mat44T Pos44;
        AptColorHelperScale vColorMul4;
        AptColorHelperTranslate vColorAdd4;
        unsigned int padding0;
        unsigned int padding1;
        unsigned int padding2;
        unsigned int padding3;
    };
    typedef ClipTransform_t ClipTransformT;

    static void ClipStackInit(unsigned int nMaxTransforms);
    static void ClipStackShutdown();
    static void ClipStackPushUnit();
    static void ClipStackMakeUnit();

    /**
      \brief Pushes an entry onto the clip stack (its contents are left as they were).
      \return The new top entry.
    */
    // 0x839E4B88
    static ClipTransformT *ClipStackPush()
    {
#line 113
        APT_ASSERT((m_nStackCount+1) < m_nStackCapacity);
        return &m_pStackBase[++m_nStackCount];
    }
    // 0x839E4C20: pops the top entry and returns the one below it.
    static ClipTransformT *ClipStackPop()
    {
#line 118
        APT_ASSERT(m_nStackCount < m_nStackCapacity);
        return &m_pStackBase[--m_nStackCount];
    }
    // 0x839E4CB8: the top entry.
    static ClipTransformT *ClipStackGetTop()
    {
#line 123
        APT_ASSERT(m_nStackCount < m_nStackCapacity);
        return &m_pStackBase[m_nStackCount];
    }
    // 0x839E4D40: true when only the base entry is on the stack.
    static bool ClipStackIsEmpty()
    {
#line 128
        APT_ASSERT(m_nStackCount < m_nStackCapacity);
        return m_nStackCount == 0;
    }

    /// 2D matrix multiply: pOut = pA * pB.
    static void MatMul2d(Mat44T *pOut, const Mat44T *pA, const Mat44T *pB);

    /// Converts a 2D Apt matrix to a 4x4 matrix.
    static void MatConvert(Mat44T *pAptMat44, const AptMatrix *pAptMat);

    /// Converts a 4x4 matrix back to a 2D Apt matrix.
    static void MatConvert(AptMatrix *pAptMat, const Mat44T *pAptMat44);

private:
    static ClipTransformT *m_pStackBase;        // aligned to m_nMinimumAlignment
    static ClipTransformT *m_pAllocatedBase;    // the block as allocated
    static const unsigned char m_nMinimumAlignment = 0x10;  // must be a power of two
    static unsigned short m_nStackCapacity;
    static unsigned short m_nStackCount;
};

#endif // APTSTD_APTMATH_H
