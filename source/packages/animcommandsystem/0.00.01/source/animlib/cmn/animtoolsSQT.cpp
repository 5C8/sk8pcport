// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The anim tools' pose (SQT) operations: blending, channel blending, mirroring, adding, replacing
/// and uniformly scaling the per-bone scale/rotation/translation transforms of poses.

#include "source/animlib/cmn/animtools.h"

#include "rw/math/math.h"

#include <xtl.h>

namespace AnimCore {
namespace Anim_Tools {

/**
  \brief Blends two poses: scales and translations linearly, rotations by normalized linear
         interpolation along the shorter arc.
  \param nbBones    Number of bones.
  \param srcA       The pose at blendCoef 0.
  \param srcB       The pose at blendCoef 1.
  \param blendCoef  Blend weight of srcB, between 0 and 1.
  \param dst        Receives the blended pose (may be srcA or srcB).
*/
#line 41
// 0x8378D9E8
void Blend(int nbBones, AnimCmdSys::SQTDataInternal *srcA, AnimCmdSys::SQTDataInternal *srcB, float blendCoef, AnimCmdSys::SQTDataInternal *dst)
{
    XCORE_ASSERT_MSG(!(blendCoef < -0.0001f || blendCoef > 1.0001f), "AnimTools ERROR::Blend- blendCoef not between 0 and 1");

    for (int i = 0; i < nbBones; ++i)
    {
        dst[i].mScale = rw::math::vpu::Lerp(srcA[i].mScale, srcB[i].mScale, rw::math::vpu::VecFloat(blendCoef));
        dst[i].mQuat = rw::math::vpu::NLerp(srcA[i].mQuat, srcB[i].mQuat, rw::math::vpu::VecFloat(blendCoef));
        dst[i].mTrans = rw::math::vpu::Lerp(srcA[i].mTrans, srcB[i].mTrans, rw::math::vpu::VecFloat(blendCoef));
    }
}

/**
  \brief Blends any number of poses: the weighted sum of their transforms, rotations normalized
         at the end.
  \param nbBones    Number of bones.
  \param sqts       The nDim poses.
  \param blendCoef  The weight of each pose, between 0 and 1.
  \param nDim       Number of poses (at least 1).
  \param dst        Receives the blended pose.
*/
#line 74
// 0x8378DB58
void NBlend(int nbBones, AnimCmdSys::SQTDataInternal **sqts, float *blendCoef, int nDim, AnimCmdSys::SQTDataInternal *dst)
{
    for (int dim = 0; dim < nDim; ++dim)
    {
        // Every weight must be between 0 and 1.
        const float coef = blendCoef[dim];
        XCORE_ASSERT_MSG(!(coef < -0.0001f || coef > 1.0001f), "AnimTools ERROR::NBlend- blendCoef not between 0 and 1");
    }

    // The first pose initializes the sum.
    const AnimCmdSys::SQTDataInternal *sqtTemp = sqts[0];
    float coef = blendCoef[0];
    for (int i = 0; i < nbBones; ++i)
    {
        dst[i].mScale = sqtTemp[i].mScale * coef;
        dst[i].mQuat = coef * sqtTemp[i].mQuat;
        dst[i].mTrans = sqtTemp[i].mTrans * coef;
    }

    for (int dim = 1; dim < nDim; ++dim)
    {
        sqtTemp = sqts[dim];
        coef = blendCoef[dim];
        for (int i = 0; i < nbBones; ++i)
        {
            dst[i].mScale = dst[i].mScale + sqtTemp[i].mScale * coef;
            dst[i].mQuat += coef * sqtTemp[i].mQuat;
            dst[i].mTrans = dst[i].mTrans + sqtTemp[i].mTrans * coef;
        }
    }

    for (int i = 0; i < nbBones; ++i)
        dst[i].mQuat = rw::math::vpu::Normalize(dst[i].mQuat);
}

/**
  \brief Blends two poses with a weight per bone: the w of the translation (the bone's channel) of
         one operand's bone, times coefmultiplier and clamped to [0, 1].
  \param nbBones                  Number of bones.
  \param srcA                     The pose at weight 0.
  \param srcB                     The pose at weight 1.
  \param coefmultiplier           Factor applied to every bone's weight.
  \param ChannelFromFirstOperand  true to take the weights from srcA, false from srcB.
  \param dst                      Receives the blended pose.
*/
// 0x8379DA50
void ChannelBlend(int nbBones, AnimCmdSys::SQTDataInternal *srcA, AnimCmdSys::SQTDataInternal *srcB, float coefmultiplier, bool ChannelFromFirstOperand, AnimCmdSys::SQTDataInternal *dst)
{
    const rw::math::vpu::VecFloat coefG(coefmultiplier);
    const rw::math::vpu::VecFloat vecOne(1.0f);
    const rw::math::vpu::VecFloat vecZero(0.0f);

    for (int i = 0; i < nbBones; ++i)
    {
        rw::math::vpu::VecFloat coef = coefG * (ChannelFromFirstOperand ? srcA : srcB)[i].mTrans.W();
        if (coef > 1.0f)
            coef = vecOne;
        if (0.0f > coef)
            coef = vecZero;

        dst[i].mScale = rw::math::vpu::Lerp(srcA[i].mScale, srcB[i].mScale, coef);
        dst[i].mQuat = rw::math::vpu::NLerp(srcA[i].mQuat, srcB[i].mQuat, coef);
        dst[i].mTrans = rw::math::vpu::Lerp(srcA[i].mTrans, srcB[i].mTrans, coef);
    }
}

/**
  \brief Negates the x of a vector.
*/
// 0x8379DC70
void Float4MirrorX(rw::math::vpu::Vector4 *r)
{
    r->SetX(r->X() * -1.0f);
}

/**
  \brief Negates the z of a vector.
*/
// 0x8379DCB8
void Float4MirrorZ(rw::math::vpu::Vector4 *r)
{
    r->SetZ(r->Z() * -1.0f);
}

/**
  \brief Mirrors a rotation in the plane x = 0: negates its y and z.
*/
// 0x8379DD00
void QuatMirrorX(rw::math::vpu::Quaternion *q)
{
    q->SetY(q->Y() * -1.0f);
    q->SetZ(q->Z() * -1.0f);
}

/**
  \brief Mirrors a rotation in the plane z = 0: negates its x and y.
*/
// 0x8379DD80
void QuatMirrorZ(rw::math::vpu::Quaternion *q)
{
    q->SetX(q->X() * -1.0f);
    q->SetY(q->Y() * -1.0f);
}

/**
  \brief Swaps two bone transforms.
*/
// 0x8379DE00
void SwapSQTs(AnimCmdSys::SQTDataInternal *sqt1, AnimCmdSys::SQTDataInternal *sqt2)
{
    const AnimCmdSys::SQTDataInternal tempSQT = *sqt1;
    *sqt1 = *sqt2;
    *sqt2 = tempSQT;
}

/**
  \brief Mirrors a pose in the plane z = 0, swapping the transforms of mirrored bone pairs.
  \param nbBones         Number of bones.
  \param MirrorBoneList  Two lists of nbBones ints: each bone's parent, then each bone's mirror bone.
  \param sqt             The pose.
  \param sqtmirror       Receives the mirrored pose (may be sqt).
  \param TrajUse         With UseTrajectoryWithAdjtoChildren the trajectory bone and the children of
                         bone 0 are mirrored in the plane x = 0 instead, the children turned half
                         a turn about y first.
*/
// 0x8379DE48
void Mirror(int nbBones, int *MirrorBoneList, AnimCmdSys::SQTDataInternal *sqt, AnimCmdSys::SQTDataInternal *sqtmirror, AnimCmdSys::TrajectoryUse TrajUse)
{
    if (sqtmirror != sqt)
        XMemCpy(sqtmirror, sqt, nbBones * sizeof(AnimCmdSys::SQTDataInternal));

    for (int i = 0; i < nbBones; ++i)
    {
        const int parent = MirrorBoneList[i];
        const int mirrorBone = MirrorBoneList[i + nbBones];

        // A pair is handled once, at its lower bone.
        if (mirrorBone < i)
            continue;

        AnimCmdSys::SQTDataInternal *bone = &sqtmirror[i];
        if (TrajUse == AnimCmdSys::UseTrajectoryWithAdjtoChildren && (i == 0 || parent == 0))
        {
            if (parent == 0)
                bone->mQuat = rw::math::vpu::Mult(bone->mQuat, rw::math::vpu::Quaternion(0.0f, 1.0f, 0.0f, 0.0f));
            QuatMirrorX(&bone->mQuat);
            Float4MirrorX(&bone->mTrans);
        }
        else
        {
            QuatMirrorZ(&bone->mQuat);
            Float4MirrorZ(&bone->mTrans);
        }

        if (mirrorBone > i)
        {
            SwapSQTs(bone, &sqtmirror[mirrorBone]);
            QuatMirrorZ(&bone->mQuat);
            Float4MirrorZ(&bone->mTrans);
        }
    }
}

/**
  \brief Adds a pose to another: srcA's transforms are applied in srcB's space (scales
         multiplied, rotations concatenated, srcA's translation rotated by srcB's rotation and
         offset by srcB's translation).
  \param nbBones                  Number of bones.
  \param srcA                     The pose added.
  \param srcB                     The pose added to.
  \param dst                      Receives the sum.
  \param ChannelFromFirstOperand  true to keep the translation w (the bone's channel) of srcA,
                                  false that of srcB.
*/
// 0x8379E240
void AddSQT(int nbBones, AnimCmdSys::SQTDataInternal *srcA, AnimCmdSys::SQTDataInternal *srcB, AnimCmdSys::SQTDataInternal *dst, bool ChannelFromFirstOperand)
{
    for (int i = 0; i < nbBones; ++i)
    {
        dst[i].mScale = srcB[i].mScale * srcA[i].mScale;
        const rw::math::vpu::Vector3 transA(srcA[i].mTrans.X(), srcA[i].mTrans.Y(), srcA[i].mTrans.Z());
        const rw::math::vpu::Vector3 transB(srcB[i].mTrans.X(), srcB[i].mTrans.Y(), srcB[i].mTrans.Z());
        const rw::math::vpu::Vector3 dTrans = rw::math::vpu::TransformVector(transA, srcB[i].mQuat) + transB;
        dst[i].mTrans = rw::math::vpu::Vector4(dTrans.X(), dTrans.Y(), dTrans.Z(), (ChannelFromFirstOperand ? srcA : srcB)[i].mTrans.W());
        dst[i].mQuat = rw::math::vpu::Mult(srcB[i].mQuat, srcA[i].mQuat);
    }
}

/**
  \brief Replaces a range of bone transforms of a pose by those of another.
  \param nbBones    Number of bones.
  \param srcA       The pose whose range is replaced.
  \param srcB       The pose the range comes from.
  \param srcAFixed  true when dst may already hold srcB: only the bones outside the range are
                    copied from srcA.
  \param StartA     First bone of the range in srcA and dst.
  \param StartB     First bone of the range in srcB.
  \param numSQTs    Number of bones in the range.
  \param dst        Receives the pose.
*/
// 0x8378DE58
void ReplaceSQT(int nbBones, AnimCmdSys::SQTDataInternal *srcA, AnimCmdSys::SQTDataInternal *srcB, bool srcAFixed, unsigned int StartA, unsigned int StartB, unsigned int numSQTs, AnimCmdSys::SQTDataInternal *dst)
{
    if (srcAFixed)
    {
        if (dst != srcB)
            XMemCpy(&dst[StartA], &srcB[StartB], numSQTs * sizeof(AnimCmdSys::SQTDataInternal));
        // The binary copies one bone fewer before the range, and (nbBones - numSQTs) bones after it.
        if (StartA != 0)
            XMemCpy(dst, srcA, (StartA - 1) * sizeof(AnimCmdSys::SQTDataInternal));
        if (StartA + numSQTs < (unsigned int)nbBones)
            XMemCpy(&dst[StartA + numSQTs], &srcA[StartA + numSQTs], (nbBones - numSQTs) * sizeof(AnimCmdSys::SQTDataInternal));
    }
    else
    {
        if (dst != srcA)
            XMemCpy(dst, srcA, nbBones * sizeof(AnimCmdSys::SQTDataInternal));
        XMemCpy(&dst[StartA], &srcB[StartB], numSQTs * sizeof(AnimCmdSys::SQTDataInternal));
    }
}

/**
  \brief Scales a pose uniformly from one bone down: the root bone's translation and its
         children's scales and translations (and the trajectory's translation if asked).
  \param nbBones              Number of bones.
  \param ParentBoneList       Parent of each bone.
  \param TrajNode             The trajectory bone.
  \param sqt                  The pose.
  \param ScaleFactor          The scale.
  \param scaleTrajectory      true to scale the trajectory bone's translation too.
  \param scaleFromRootBoneId  The bone the scaling starts from.
  \param sqtresult            Receives the scaled pose (may be sqt).
*/
// 0x8378DF78
void UniformScaleSQT(int nbBones, int *ParentBoneList, int TrajNode, AnimCmdSys::SQTDataInternal *sqt, float ScaleFactor, bool scaleTrajectory, unsigned int scaleFromRootBoneId, AnimCmdSys::SQTDataInternal *sqtresult)
{
    if (sqtresult != sqt)
        XMemCpy(sqtresult, sqt, nbBones * sizeof(AnimCmdSys::SQTDataInternal));

    for (int i = 0; i < nbBones; ++i)
    {
        if (i == TrajNode ? scaleTrajectory : i == scaleFromRootBoneId)
        {
            sqtresult[i].mTrans = sqt[i].mTrans * ScaleFactor;
        }
        else if (ParentBoneList[i] == scaleFromRootBoneId)
        {
            sqtresult[i].mScale = sqt[i].mScale * ScaleFactor;
            sqtresult[i].mTrans = sqt[i].mTrans * ScaleFactor;
        }
    }
}

} // namespace Anim_Tools
} // namespace AnimCore
