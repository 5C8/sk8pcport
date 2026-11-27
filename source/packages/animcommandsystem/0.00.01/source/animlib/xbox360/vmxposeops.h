// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The anim tools' VMX pose operations (Xbox 360): bone transforms (scale, rotation, translation)
/// to local matrices four bones at a time, and local to global matrices through the bone hierarchy.

#ifndef SOURCE_ANIMLIB_XBOX360_VMXPOSEOPS_H
#define SOURCE_ANIMLIB_XBOX360_VMXPOSEOPS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/math.h"
#include "source/CmdLib/cmn/DataBuf.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector4.h"
#include "source/CmdLib/cmn/animcommandsystemImpl.h"

#include <xboxmath.h>

namespace AnimCore {
namespace Anim_Tools {

/**
  \brief Builds four matrices from four scale/rotation/translation transforms at once: each matrix
         is the quaternion's rotation with its rows scaled by the scale's x, y and z, and the
         translation (w = 1) as its last row.
  \param scale0   Scale of the first transform (x, y, z).
  \param q0       Rotation of the first transform (a unit quaternion).
  \param trans0   Translation of the first transform.
  \param scale1   Scale of the second transform.
  \param q1       Rotation of the second transform.
  \param trans1   Translation of the second transform.
  \param scale2   Scale of the third transform.
  \param q2       Rotation of the third transform.
  \param trans2   Translation of the third transform.
  \param scale3   Scale of the fourth transform.
  \param q3       Rotation of the fourth transform.
  \param trans3   Translation of the fourth transform.
  \param result0  Receives the first matrix.
  \param result1  Receives the second matrix.
  \param result2  Receives the third matrix.
  \param result3  Receives the fourth matrix.
*/
// 0x8378E0B8
inline void Matrix44FromScaleQuaternionTranslation4x(const __vector4 &scale0, const __vector4 &q0, const __vector4 &trans0, const __vector4 &scale1, const __vector4 &q1, const __vector4 &trans1, const __vector4 &scale2, const __vector4 &q2, const __vector4 &trans2, const __vector4 &scale3, const __vector4 &q3, const __vector4 &trans3, _XMMATRIX *result0, _XMMATRIX *result1, _XMMATRIX *result2, _XMMATRIX *result3)
{
    // Transpose the four quaternions into one vector per component (x0 x1 x2 x3, y0 y1 y2 y3, ...),
    // so that every vector operation below works on all four transforms.
    const __vector4 q02High = __vmrghw(q0, q2);     // x0 x2 y0 y2
    const __vector4 q02Low = __vmrglw(q0, q2);      // z0 z2 w0 w2
    const __vector4 two = __vcfux(__vspltisw(2), 0);
    const __vector4 q13High = __vmrghw(q1, q3);     // x1 x3 y1 y3
    const __vector4 q13Low = __vmrglw(q1, q3);      // z1 z3 w1 w3
    const __vector4 one = __vcfux(__vspltisw(1), 0);
    const __vector4 y = __vmrglw(q02High, q13High);
    const __vector4 x = __vmrghw(q02High, q13High);
    const __vector4 z = __vmrghw(q02Low, q13Low);
    const __vector4 w = __vmrglw(q02Low, q13Low);

    const __vector4 yy = __vmulfp(y, y);
    const __vector4 xx = __vmulfp(x, x);
    const __vector4 zz = __vmulfp(z, z);
    const __vector4 xz = __vmulfp(x, z);
    const __vector4 yz = __vmulfp(y, z);
    const __vector4 xy = __vmulfp(x, y);
    const __vector4 wz = __vmulfp(w, z);
    const __vector4 wx = __vmulfp(w, x);
    const __vector4 wy = __vmulfp(w, y);

    // The rotation matrix of each quaternion (row vectors), one vector per element.
    const __vector4 m00 = __vnmsubfp(__vaddfp(yy, zz), two, one);  // 1 - 2(yy + zz)
    const __vector4 m01 = __vmulfp(__vaddfp(xy, wz), two);
    const __vector4 m02 = __vmulfp(__vsubfp(xz, wy), two);
    const __vector4 m10 = __vmulfp(__vsubfp(xy, wz), two);
    const __vector4 m11 = __vnmsubfp(__vaddfp(xx, zz), two, one);  // 1 - 2(xx + zz)
    const __vector4 m12 = __vmulfp(__vaddfp(yz, wx), two);
    const __vector4 m20 = __vmulfp(__vaddfp(xz, wy), two);
    const __vector4 m21 = __vmulfp(__vsubfp(yz, wx), two);
    const __vector4 m22 = __vnmsubfp(__vaddfp(xx, yy), two, one);  // 1 - 2(xx + yy)

    // Transpose the scales the same way and scale each row by its axis' scale.
    const __vector4 scale13High = __vmrghw(scale1, scale3);
    const __vector4 scale02High = __vmrghw(scale0, scale2);
    const __vector4 zero = __vspltisw(0);
    const __vector4 scaleX = __vmrghw(scale02High, scale13High);
    const __vector4 scaleY = __vmrglw(scale02High, scale13High);
    const __vector4 scaleZ = __vmrghw(__vmrglw(scale0, scale2), __vmrglw(scale1, scale3));
    const __vector4 r00 = __vmulfp(m00, scaleX);
    const __vector4 r02 = __vmulfp(m02, scaleX);
    const __vector4 r01 = __vmulfp(m01, scaleX);
    const __vector4 r10 = __vmulfp(m10, scaleY);
    const __vector4 r11 = __vmulfp(m11, scaleY);
    const __vector4 r12 = __vmulfp(m12, scaleY);
    const __vector4 r20 = __vmulfp(m20, scaleZ);
    const __vector4 r21 = __vmulfp(m21, scaleZ);
    const __vector4 r22 = __vmulfp(m22, scaleZ);

    // Transpose back: one row (x, y, z, 0) per matrix.
    const __vector4 row0High = __vmrghw(r00, r02);
    const __vector4 row0Low = __vmrglw(r00, r02);
    const __vector4 row0HighY = __vmrghw(r01, zero);
    const __vector4 row1HighY = __vmrghw(r11, zero);
    const __vector4 row1High = __vmrghw(r10, r12);
    const __vector4 row1Low = __vmrglw(r10, r12);
    const __vector4 row1LowY = __vmrglw(r11, zero);
    const __vector4 row0LowY = __vmrglw(r01, zero);
    const __vector4 row2High = __vmrghw(r20, r22);
    const __vector4 row2HighY = __vmrghw(r21, zero);
    const __vector4 row2Low = __vmrglw(r20, r22);
    const __vector4 row2LowY = __vmrglw(r21, zero);
    result0->r[0] = __vmrghw(row0High, row0HighY);
    result1->r[0] = __vmrglw(row0High, row0HighY);
    result2->r[0] = __vmrghw(row0Low, row0LowY);
    result3->r[0] = __vmrglw(row0Low, row0LowY);
    result0->r[1] = __vmrghw(row1High, row1HighY);
    result1->r[1] = __vmrglw(row1High, row1HighY);
    result2->r[1] = __vmrghw(row1Low, row1LowY);
    result3->r[1] = __vmrglw(row1Low, row1LowY);
    result0->r[2] = __vmrghw(row2High, row2HighY);
    result1->r[2] = __vmrglw(row2High, row2HighY);
    result2->r[2] = __vmrghw(row2Low, row2LowY);
    result3->r[2] = __vmrglw(row2Low, row2LowY);

    result0->r[3] = trans0;
    result0->r[3].w = 1.0f;
    result1->r[3] = trans1;
    result1->r[3].w = 1.0f;
    result2->r[3] = trans2;
    result2->r[3].w = 1.0f;
    result3->r[3] = trans3;
    result3->r[3].w = 1.0f;
}

/**
  \brief Converts a pose (one scale/rotation/translation transform per bone) to local matrices,
         four bones at a time.
  \param nbBones        Number of bones.
  \param localMatrices  Receives one matrix per bone, rounded up to a multiple of four.
  \param sqt            The pose.
*/
// 0x8378E2B8
inline void ConvertPoseToLocalMatrices(int nbBones, rw::math::vpu::Matrix44 *__restrict localMatrices, const AnimCmdSys::SQTDataInternal *__restrict sqt)
{
    // Groups of four bones, the last one partly filled.
    unsigned int quadJoints = (unsigned int)nbBones >> 2;
    if (quadJoints * 4 < (unsigned int)nbBones)
        ++quadJoints;

    // Software pipelined: the transforms of the next four bones are loaded before the current four
    // are converted, so the last group reads four transforms past its own.
    __vector4 scale0_next = sqt[0].mScale.mV;
    __vector4 trans0_next = sqt[0].mTrans.mV;
    __vector4 quat0_next = sqt[0].mQuat.mV;
    __vector4 trans1_next = sqt[1].mTrans.mV;
    __vector4 quat1_next = sqt[1].mQuat.mV;
    __vector4 trans2_next = sqt[2].mTrans.mV;
    __vector4 quat2_next = sqt[2].mQuat.mV;
    __vector4 trans3_next = sqt[3].mTrans.mV;
    __vector4 quat3_next = sqt[3].mQuat.mV;
    __vector4 scale1_next = sqt[1].mScale.mV;
    __vector4 scale2_next = sqt[2].mScale.mV;
    __vector4 scale3_next = sqt[3].mScale.mV;
    const AnimCmdSys::SQTDataInternal *nextSqt = sqt + 4;

    int jj = 0;
    for (unsigned int i = 0; i < quadJoints; ++i)
    {
        const __vector4 trans0 = trans0_next;
        const __vector4 trans1 = trans1_next;
        const __vector4 quat1 = quat1_next;
        const __vector4 trans2 = trans2_next;
        const __vector4 quat2 = quat2_next;
        const __vector4 trans3 = trans3_next;
        const __vector4 scale0 = scale0_next;
        const __vector4 scale1 = scale1_next;
        const __vector4 scale2 = scale2_next;
        const __vector4 scale3 = scale3_next;
        const __vector4 quat0 = quat0_next;
        const __vector4 quat3 = quat3_next;
        quat0_next = nextSqt[0].mQuat.mV;
        quat3_next = nextSqt[3].mQuat.mV;
        trans0_next = nextSqt[0].mTrans.mV;
        trans1_next = nextSqt[1].mTrans.mV;
        quat1_next = nextSqt[1].mQuat.mV;
        trans2_next = nextSqt[2].mTrans.mV;
        quat2_next = nextSqt[2].mQuat.mV;
        trans3_next = nextSqt[3].mTrans.mV;
        scale0_next = nextSqt[0].mScale.mV;
        scale1_next = nextSqt[1].mScale.mV;
        scale2_next = nextSqt[2].mScale.mV;
        scale3_next = nextSqt[3].mScale.mV;
        __dcbt(512, nextSqt);
        __dcbz(256, &localMatrices[jj]);
        nextSqt += 4;

        Matrix44FromScaleQuaternionTranslation4x(scale0, quat0, trans0, scale1, quat1, trans1, scale2, quat2, trans2, scale3, quat3, trans3,
            reinterpret_cast<_XMMATRIX *>(&localMatrices[jj]), reinterpret_cast<_XMMATRIX *>(&localMatrices[jj + 1]),
            reinterpret_cast<_XMMATRIX *>(&localMatrices[jj + 2]), reinterpret_cast<_XMMATRIX *>(&localMatrices[jj + 3]));
        jj += 4;
    }
}

/**
  \brief Multiplies two affine matrices (row vectors: result = a * b); the w column of a is
         treated as (0, 0, 0, 1).
  \param a       The left matrix.
  \param b       The right matrix.
  \param result  Receives the product (may be a or b).
*/
// 0x8378E7E0
inline void MatrixMultSIMD3Affine(const rw::math::vpu::Matrix44 *a, const rw::math::vpu::Matrix44 *b, rw::math::vpu::Matrix44 *result)
{
    const __vector4 aX = a->xAxis.mV;
    const __vector4 aY = a->yAxis.mV;
    const __vector4 aZ = a->zAxis.mV;
    const __vector4 aW = a->wAxis.mV;
    const __vector4 bX = b->xAxis.mV;
    const __vector4 bY = b->yAxis.mV;
    const __vector4 bZ = b->zAxis.mV;
    const __vector4 bW = b->wAxis.mV;

    const __vector4 rX = __vmaddfp(bZ, __vspltw(aX, 2), __vmaddfp(bY, __vspltw(aX, 1), __vmulfp(bX, __vspltw(aX, 0))));
    const __vector4 rY = __vmaddfp(bZ, __vspltw(aY, 2), __vmaddfp(bY, __vspltw(aY, 1), __vmulfp(bX, __vspltw(aY, 0))));
    const __vector4 rZ = __vmaddfp(bZ, __vspltw(aZ, 2), __vmaddfp(bY, __vspltw(aZ, 1), __vmulfp(bX, __vspltw(aZ, 0))));
    const __vector4 rW = __vmaddfp(bZ, __vspltw(aW, 2), __vmaddfp(bY, __vspltw(aW, 1), __vmaddfp(bX, __vspltw(aW, 0), bW)));
    // All rows are read before the first store, so result may be a or b.
    result->xAxis.mV = rX;
    result->zAxis.mV = rZ;
    result->yAxis.mV = rY;
    result->wAxis.mV = rW;
}

/**
  \brief Converts local bone matrices to global ones through the bone hierarchy, optionally
         multiplying each global matrix by an extra matrix per bone.
  \param nbBones         Number of bones.
  \param ParentBones     Parent of each bone; -1 for a root.
  \param TrajNode        The trajectory bone: its children keep their local matrices.
  \param localMatrices   One local matrix per bone.
  \param globalMatrices  Receives one global matrix per bone.
  \param workBuffer      nbBones matrices for the hierarchy result when extraMat is used (may be NULL).
  \param extraMat        One matrix per bone to premultiply the global matrices with, or NULL.
*/
// 0x8378E888
inline void PoseLocalToGlobal(int nbBones, int *ParentBones, int TrajNode, const rw::math::vpu::Matrix44 *localMatrices, rw::math::vpu::Matrix44 *globalMatrices, rw::math::vpu::Matrix44 *workBuffer, rw::math::vpu::Matrix44 *extraMat)
{
    // With extra matrices the hierarchy goes to the work buffer first (when there is one) and the
    // extra pass then writes the global matrices.
    rw::math::vpu::Matrix44 *hierarchyMatrices = workBuffer;
    if (workBuffer == NULL)
        hierarchyMatrices = globalMatrices;
    if (extraMat == NULL)
        hierarchyMatrices = globalMatrices;

    hierarchyMatrices[0] = localMatrices[0];
    for (unsigned int bone = 0; bone < (unsigned int)nbBones; ++bone)
    {
        __dcbt(256, &localMatrices[bone]);
        __dcbt(256, &hierarchyMatrices[bone]);
        const int parent = ParentBones[bone];
        if (parent == -1 || parent == TrajNode)
            hierarchyMatrices[bone] = localMatrices[bone];
        else
            MatrixMultSIMD3Affine(&localMatrices[bone], &hierarchyMatrices[parent], &hierarchyMatrices[bone]);
    }

    if (extraMat != NULL)
    {
        for (unsigned int bone = 0; bone < (unsigned int)nbBones; ++bone)
            MatrixMultSIMD3Affine(&extraMat[bone], &hierarchyMatrices[bone], &globalMatrices[bone]);
    }
}

/**
  \brief Converts a pose to global bone matrices: local matrices from the transforms, then global
         ones through the bone hierarchy (see PoseLocalToGlobal).
  \param nbBones      Number of bones.
  \param ParentBones  Parent of each bone; -1 for a root.
  \param TrajNode     The trajectory bone.
  \param result       Receives one global matrix per bone (room for nbBones rounded up to a multiple of four).
  \param sqt          The pose.
  \param workBuffer   Matrices for the intermediate results, or NULL to use result.
  \param extraMat     One matrix per bone to premultiply the global matrices with, or NULL.
*/
// 0x8378EAE0
inline void ConvertPoseToGlobal(int nbBones, int *ParentBones, int TrajNode, rw::math::vpu::Matrix44 *result, const AnimCmdSys::SQTDataInternal *sqt, rw::math::vpu::Matrix44 *workBuffer, rw::math::vpu::Matrix44 *extraMat)
{
    rw::math::vpu::Matrix44 *output = workBuffer;
    if (workBuffer == NULL)
        output = result;

    ConvertPoseToLocalMatrices(nbBones, output, sqt);
    PoseLocalToGlobal(nbBones, ParentBones, TrajNode, output, result, workBuffer, extraMat);
}

/**
  \brief Converts the local bone matrices of four poses of one skeleton to global matrices at once.
  \param nbBones          Number of bones.
  \param skel             The skeleton (bone parents and trajectory node).
  \param localMatrices0   Local matrices of the first pose.
  \param globalMatrices0  Receives the global matrices of the first pose.
  \param localMatrices1   Local matrices of the second pose.
  \param globalMatrices1  Receives the global matrices of the second pose.
  \param localMatrices2   Local matrices of the third pose.
  \param globalMatrices2  Receives the global matrices of the third pose.
  \param localMatrices3   Local matrices of the fourth pose.
  \param globalMatrices3  Receives the global matrices of the fourth pose.
*/
// 0x8379E3A0
inline void PoseLocalToGlobal_4Skeletons(int nbBones, AnimCmdSys::Skeleton *skel, const rw::math::vpu::Matrix44 *localMatrices0, rw::math::vpu::Matrix44 *globalMatrices0, const rw::math::vpu::Matrix44 *localMatrices1, rw::math::vpu::Matrix44 *globalMatrices1, const rw::math::vpu::Matrix44 *localMatrices2, rw::math::vpu::Matrix44 *globalMatrices2, const rw::math::vpu::Matrix44 *localMatrices3, rw::math::vpu::Matrix44 *globalMatrices3)
{
    globalMatrices0[0] = localMatrices0[0];
    globalMatrices1[0] = localMatrices1[0];
    globalMatrices2[0] = localMatrices2[0];
    globalMatrices3[0] = localMatrices3[0];

    for (unsigned int bone = 1; bone < (unsigned int)nbBones; ++bone)
    {
        __dcbt(128, &localMatrices0[bone]);
        __dcbt(128, &globalMatrices0[bone]);
        __dcbt(128, &localMatrices1[bone]);
        __dcbt(128, &globalMatrices1[bone]);
        __dcbt(128, &localMatrices2[bone]);
        __dcbt(128, &globalMatrices2[bone]);
        __dcbt(128, &localMatrices3[bone]);
        __dcbt(128, &globalMatrices3[bone]);

        const int parent = skel->pImpl->GetParent(bone);
        if (parent == -1 || parent == skel->pImpl->GetTrajectoryNode())
        {
            globalMatrices0[bone] = localMatrices0[bone];
            globalMatrices1[bone] = localMatrices1[bone];
            globalMatrices2[bone] = localMatrices2[bone];
            globalMatrices3[bone] = localMatrices3[bone];
        }
        else
        {
            MatrixMultSIMD3Affine(&localMatrices0[bone], &globalMatrices0[parent], &globalMatrices0[bone]);
            MatrixMultSIMD3Affine(&localMatrices1[bone], &globalMatrices1[parent], &globalMatrices1[bone]);
            MatrixMultSIMD3Affine(&localMatrices2[bone], &globalMatrices2[parent], &globalMatrices2[bone]);
            MatrixMultSIMD3Affine(&localMatrices3[bone], &globalMatrices3[parent], &globalMatrices3[bone]);
        }
    }
}

} // namespace Anim_Tools
} // namespace AnimCore

#endif // SOURCE_ANIMLIB_XBOX360_VMXPOSEOPS_H
