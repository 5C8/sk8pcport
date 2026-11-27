// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptMath: the renderer's clip transform stack (allocation and unit entries) and its 2D matrix
/// helpers.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary; Apt 3.02.02
/// AptObject/AptMath.cpp is the model and gives the definition order. The binary's assert names
/// this file "AptObject\AptMath.cpp" (a relative path; #line gives it with the binary's line).
/// The AptMatrix conversion back is not in the binary (not written); the
/// stack accessors are inline in AptMath.h in this version; no 3D.

#include "_Apt.h"
#include "AptStd/AptMath.h"

AptMath::ClipTransformT *AptMath::m_pStackBase;
AptMath::ClipTransformT *AptMath::m_pAllocatedBase;
const unsigned char AptMath::m_nMinimumAlignment;
unsigned short AptMath::m_nStackCapacity;
unsigned short AptMath::m_nStackCount;

/**
  \brief Makes the top entry of the stack a unit transform (identity matrix, colour scale 1,
         translate 0).
*/
// 0x839F2F88
void AptMath::ClipStackMakeUnit()
{
    ClipTransformT *pTransform;

    pTransform = ClipStackGetTop();

    // unit position transform (every element written; 3.02.02 clears with memset first)
    pTransform->Pos44.m[MAT_A] = 1.0f;
    pTransform->Pos44.m[MAT_E] = 1.0f;
    pTransform->Pos44.m[MAT_I] = 1.0f;
    pTransform->Pos44.m[MAT_W] = 1.0f;
    pTransform->Pos44.m[MAT_B] = 0.0f;
    pTransform->Pos44.m[MAT_C] = 0.0f;
    pTransform->Pos44.m[MAT_P] = 0.0f;
    pTransform->Pos44.m[MAT_D] = 0.0f;
    pTransform->Pos44.m[MAT_F] = 0.0f;
    pTransform->Pos44.m[MAT_Q] = 0.0f;
    pTransform->Pos44.m[MAT_G] = 0.0f;
    pTransform->Pos44.m[MAT_H] = 0.0f;
    pTransform->Pos44.m[MAT_R] = 0.0f;
    pTransform->Pos44.m[MAT_X] = 0.0f;
    pTransform->Pos44.m[MAT_Y] = 0.0f;
    pTransform->Pos44.m[MAT_Z] = 0.0f;

    // unit color mul
    AptColorHelperScale &vColorMul4 = pTransform->vColorMul4;
    AptColorHelperTranslate &vColorAdd4 = pTransform->vColorAdd4;
    vColorMul4.SetValue(0xFFFFFFFF);
    vColorAdd4.SetValue(0x00000000);
}

/**
  \brief Pushes a unit transform onto the stack.
*/
// 0x839F3008
void AptMath::ClipStackPushUnit()
{
    ClipStackPush();
    ClipStackMakeUnit();
}

/**
  \brief Allocates the stack (aligned to m_nMinimumAlignment) and makes its base entry a unit
         transform.
  \param nMaxTransforms  The number of entries (at most 0xFFFF).
*/
// 0x83A029E8
void AptMath::ClipStackInit(unsigned int nMaxTransforms)
{
#line 170 "AptObject\\AptMath.cpp"
    APT_ASSERT(nMaxTransforms <= 0xFFFF && "Max Transforms is currently bounded by a uint 16.");

    {
        m_pAllocatedBase = (ClipTransformT *)gpNonGCPoolManager->SizeVerifyAllocate((sizeof(ClipTransformT) * nMaxTransforms) + m_nMinimumAlignment);
        unsigned int temp = (unsigned int)m_pAllocatedBase;
        if (temp & (m_nMinimumAlignment - 1))
        {
            temp += m_nMinimumAlignment;
            temp &= ~(m_nMinimumAlignment - 1);
        }
        m_pStackBase = (ClipTransformT *)temp;
    }
    m_nStackCapacity = nMaxTransforms;
    m_nStackCount = 0;
    ClipStackMakeUnit();
}

/**
  \brief Frees the stack.
*/
// 0x83A02A98
void AptMath::ClipStackShutdown()
{
    if (m_pStackBase)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(m_pAllocatedBase, (sizeof(ClipTransformT) * m_nStackCapacity) + m_nMinimumAlignment);
    }

    m_pStackBase = 0;
}

/**
  \brief Multiplies two 2D position matrices (the third column taken as (0, 0, 1)).
  \param pOut  Gets pB * pA (may be either).
  \param pA    The first matrix.
  \param pB    The second matrix.
*/
// 0x839E4DB8
void AptMath::MatMul2d(Mat44T *pOut, const Mat44T *pA, const Mat44T *pB)
{
    Mat44T temp = *pA;
    Mat44T temp2 = *pB;

    pOut->m[MAT_A] = temp2.m[MAT_A] * temp.m[MAT_A] + temp2.m[MAT_B] * temp.m[MAT_D];
    pOut->m[MAT_B] = temp2.m[MAT_A] * temp.m[MAT_B] + temp2.m[MAT_B] * temp.m[MAT_E];
    pOut->m[MAT_D] = temp2.m[MAT_D] * temp.m[MAT_A] + temp2.m[MAT_E] * temp.m[MAT_D];
    pOut->m[MAT_E] = temp2.m[MAT_D] * temp.m[MAT_B] + temp2.m[MAT_E] * temp.m[MAT_E];
    pOut->m[MAT_X] = temp2.m[MAT_X] * temp.m[MAT_A] + temp2.m[MAT_Y] * temp.m[MAT_D] + temp.m[MAT_X];
    pOut->m[MAT_Y] = temp2.m[MAT_X] * temp.m[MAT_B] + temp2.m[MAT_Y] * temp.m[MAT_E] + temp.m[MAT_Y];
}

/**
  \brief Converts a 2D Apt matrix to a 4x4 matrix (z 0).
  \param pAptMat44  Gets the 4x4 matrix.
  \param pAptMat    The 2D matrix.
*/
// 0x839E4E88
void AptMath::MatConvert(Mat44T *pAptMat44, const AptMatrix *pAptMat)
{
    // every element written (3.02.02 clears with memset first)
    pAptMat44->m[MAT_A] = pAptMat->a;
    pAptMat44->m[MAT_B] = pAptMat->b;
    pAptMat44->m[MAT_C] = 0.0f;
    pAptMat44->m[MAT_P] = 0.0f;
    pAptMat44->m[MAT_D] = pAptMat->c;
    pAptMat44->m[MAT_E] = pAptMat->d;
    pAptMat44->m[MAT_F] = 0.0f;
    pAptMat44->m[MAT_Q] = 0.0f;
    pAptMat44->m[MAT_G] = 0.0f;
    pAptMat44->m[MAT_H] = 0.0f;
    pAptMat44->m[MAT_I] = 1.0f;
    pAptMat44->m[MAT_R] = 0.0f;
    pAptMat44->m[MAT_X] = pAptMat->tx;
    pAptMat44->m[MAT_Y] = pAptMat->ty;
    pAptMat44->m[MAT_Z] = 0.0f;
    pAptMat44->m[MAT_W] = 1.0f;
}
