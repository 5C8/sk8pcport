// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLivingWorldPostAdjust: turns a pedestrian's spine, neck and head (yaw) and head (pitch) towards a target.
#include "livingworldpostadjust.h"

#include "anim/shared/quatcompress.h"
#include "debug/debugoverlay.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"

#include <xboxmath.h>
namespace Sk8 {
namespace LivingWorld {

#line 9
static cVarBoolRef kEnableHeadTracking("Animation_Debug_HeadTracking", "kEnableHeadTracking", "Enable Head Tracking", true, NULL);
static cVarBoolRef kDrawHeadYawTarget("Animation_Debug_HeadTracking", "kDrawHeadYawTarget", "Draw Head Yaw Target", false, NULL);
static cVarBoolRef kDrawHeadPitchTarget("Animation_Debug_HeadTracking", "kDrawHeadPitchTarget", "Draw Head Pitch Target", false, NULL);

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

/**
  \brief Looks up the adjusted bones in the pedestrian's hierarchy and reads their yaw limits.
  \param info           The pedestrian's bind pose and hierarchy.
  \param postAdjustRef  The livingworld_entity_animation_postadjust attributes.
*/
#line 15
// 0x82B051E8
cLivingWorldPostAdjust::cLivingWorldPostAdjust(const Sk8::tPedestrianAnimConstructInfo &info, const Attrib::RefSpec &postAdjustRef)
    : PedAnimInfo(info)
    , PostAdjustAttribInfo(postAdjustRef, 0)
{
    // The hierarchy names of the ePedestrianBoneAdjust bones.
    static const char *postAdjustBoneName[ePedestrianBoneAdjust_Count] =
    {
        "Head",
        "Neck1",
        "Neck",
        "Spine3",
        "Spine2",
        "Spine1",
    };

    const rw::math::vpu::VecFloat zero(0.0f);
    const rw::math::vpu::Quaternion identityQuat = rw::math::vpu::GetQuaternion_Identity();
    Anim::tQuatAxisAngle identityQuatCompressed;
    Anim::QuatCompressAxisAngle(identityQuat, identityQuatCompressed);

    MaxHeadPitch = PostAdjustAttribInfo.MaxHeadPitch() * rw::math::fpu::DEGREES_TO_RADIANS;
    MaxHeadYaw = zero;

    const unsigned int numBoneYaws = PostAdjustAttribInfo.Num_MaxBoneYaws();
    for (unsigned int i = 0; i < numBoneYaws; ++i)
    {
        const ePedestrianBoneAdjust boneIndex = PostAdjustAttribInfo.MaxBoneYaws(i).BoneIndex;
        BoneAdjustments[boneIndex].mBoneIndex = info.Hierarchy->GetBone(Util::FastString<30>(postAdjustBoneName[boneIndex]));
        BoneAdjustments[boneIndex].mBonePostAdjustQuat = identityQuatCompressed;
        // The limit is read from entry boneIndex rather than entry i (shipped; the same when the list is in bone order).
        MaxBoneYaws[boneIndex] = PostAdjustAttribInfo.MaxBoneYaws(boneIndex).MaxAngle * rw::math::fpu::DEGREES_TO_RADIANS;
    }

    HeadPitch = zero;
    HeadYaw = zero;

    // The head can turn as far as all its bones together.
    for (int i = 0; i < ePedestrianBoneAdjust_Count; ++i)
    {
        BoneYaws[i] = zero;
        MaxHeadYaw += MaxBoneYaws[i];
    }
}

#line 58
// 0x82ACBAA0
cLivingWorldPostAdjust::~cLivingWorldPostAdjust()
{
}

/**
  \brief Turns the head towards the target: the yaw is spread over the bones from the head down (each up to its limit),
         turning back from the spine up, at YawAdjustSpeed (YawAdjustSpeed_Reverse while the target is further round than
         the head can turn); the head pitch follows the target's pitch at PitchAdjustSpeed within the pitch limits. The
         result is packed into BoneAdjustments; with head tracking off every adjustment is the identity.
  \param dT          The frame time.
  \param transform   The pedestrian's world transform.
  \param poseBuffer  The pedestrian's current pose (bone matrices in model space).
  \param target      The world point to look at.
*/
#line 62
// 0x82AE6058
void cLivingWorldPostAdjust::Update(float dT, const rw::math::vpu::Matrix44Affine &transform, const rw::math::vpu::Matrix44Affine *poseBuffer, const rw::math::vpu::Vector3 &target)
{
    Debug::DebugOverlayScope scope(this, Debug::DebugOverlayScope::ET_Default);
    Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();

    if (kEnableHeadTracking)
    {
        const rw::math::vpu::VecFloat zero(0.0f);
        const rw::math::vpu::VecFloat one(1.0f);
        // Read and not used (kept: the binary makes the call).
        const float yawAdjustSpeed = PostAdjustAttribInfo.YawAdjustSpeed();

        const rw::math::vpu::Vector3 targetVector = target - transform.GetW();
        const rw::math::vpu::Vector3 targetVector2D(targetVector.GetX(), zero, targetVector.GetZ());

        if (rw::math::vpu::Magnitude(targetVector2D) > rw::math::vpu::VecFloat(0.1f))
        {
            // Yaw: the angles from the body's and from the head's forward direction to the target, on the ground plane.
            const rw::math::vpu::Vector3 bodyForward = transform.GetZ();
            const rw::math::vpu::Vector3 bodyForward2D(bodyForward.GetX(), zero, bodyForward.GetZ());
            const rw::math::vpu::Vector3 bodyTargetCross = rw::math::vpu::Cross(bodyForward2D, targetVector2D);
            const rw::math::vpu::VecFloat absBodyAngle = Math::AngleBetweenVectors(targetVector2D, bodyForward2D);

            const rw::math::vpu::Matrix44Affine headRotate = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(rw::math::vpu::GetVector3_YAxis(), HeadYaw);
            const rw::math::vpu::Vector3 headForward = rw::math::vpu::TransformVector(rw::math::vpu::TransformVector(poseBuffer[BoneAdjustments[0].mBoneIndex].GetY(), headRotate), transform);
            const rw::math::vpu::Vector3 headForward2D(headForward.GetX(), zero, headForward.GetZ());
            const rw::math::vpu::Vector3 headTargetCross = rw::math::vpu::Cross(headForward2D, targetVector2D);
            const rw::math::vpu::VecFloat absHeadAngle = Math::AngleBetweenVectors(targetVector2D, headForward2D);

            const rw::math::vpu::VecFloat yawSpeed = rw::math::vpu::VecFloat(PostAdjustAttribInfo.YawAdjustSpeed() * rw::math::fpu::DEGREES_TO_RADIANS) * dT;
            rw::math::vpu::VecFloat yawStep = rw::math::vpu::Min(absHeadAngle, yawSpeed) * Math::Fsel(headTargetCross.GetY(), one, -one);
            if (absBodyAngle > MaxHeadYaw)
            {
                // The target is further round than the head can turn: turn back the other way.
                rw::math::vpu::VecFloat reverseSpeed;
                reverseSpeed = PostAdjustAttribInfo.YawAdjustSpeed_Reverse() * rw::math::fpu::DEGREES_TO_RADIANS;
                yawStep = rw::math::vpu::Min(absHeadAngle, reverseSpeed * dT) * Math::Fsel(bodyTargetCross.GetY(), one, -one);
            }

            // Turning further, the head bone moves first and the spine bones follow; turning back, from the spine up
            // and only the bones still turned the other way.
            int firstBone = 0;
            int endBone = ePedestrianBoneAdjust_Count;
            int boneStep = 1;
            bool turningBack = false;
            if (zero > yawStep * HeadYaw)
            {
                firstBone = ePedestrianBoneAdjust_Count - 1;
                endBone = -1;
                boneStep = -1;
                turningBack = true;
            }

            rw::math::vpu::VecFloat remainingAngle = absHeadAngle;
            for (int i = firstBone; i != endBone; i += boneStep)
            {
                if (zero >= remainingAngle)
                {
                    break;
                }
                if (turningBack && yawStep * BoneYaws[i] >= zero)
                {
                    continue;
                }

                remainingAngle = remainingAngle - yawStep;
                BoneYaws[i] = rw::math::vpu::Clamp(BoneYaws[i] + yawStep, -MaxBoneYaws[i], MaxBoneYaws[i]);
                if (MaxBoneYaws[i] > rw::math::vpu::Abs(BoneYaws[i]))
                {
                    break;
                }
            }

            if (kDrawHeadYawTarget)
            {
                const rw::math::vpu::Vector3 offset(0.0f, 0.25f, 0.0f);
                const xcore::tRGBA colour = (headTargetCross.GetY() > zero) ? xcore::tRGBA::kRed : xcore::tRGBA::kGreen;
                debugOverlay.DrawLine3D(transform.GetW() + offset, transform.GetW() + headForward2D + offset, 1, colour, 1);
            }
        }

        // Pitch: the angle of the head's forward direction and of the target (seen from the head) above the ground plane.
        const rw::math::vpu::Matrix44Affine headRotate = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(rw::math::vpu::GetVector3_ZAxis(), HeadPitch);
        const rw::math::vpu::Vector3 currentHeadForward = rw::math::vpu::TransformVector(rw::math::vpu::TransformVector(headRotate.GetY(), poseBuffer[BoneAdjustments[0].mBoneIndex]), transform);
        const rw::math::vpu::Vector3 currentHeadForward2D(currentHeadForward.GetX(), zero, currentHeadForward.GetZ());
        const rw::math::vpu::VecFloat absCurrentHeadPitch = Math::AngleBetweenVectors(currentHeadForward, currentHeadForward2D);
        const float currentHeadPitch = Math::Fsel(currentHeadForward.GetY(), -absCurrentHeadPitch, absCurrentHeadPitch);

        const rw::math::vpu::Vector3 headRelTargetVector = targetVector - poseBuffer[BoneAdjustments[0].mBoneIndex].GetW();
        const rw::math::vpu::Vector3 headRelTargetVector2D(headRelTargetVector.GetX(), zero, headRelTargetVector.GetZ());
        const rw::math::vpu::VecFloat absTargetHeadPitch = Math::AngleBetweenVectors(headRelTargetVector2D, headRelTargetVector);
        const float targetHeadPitch = Math::Fsel(headRelTargetVector.GetY(), -absTargetHeadPitch, absTargetHeadPitch);

        const rw::math::vpu::VecFloat headPitchAngleDiff = rw::math::vpu::VecFloat(targetHeadPitch) - rw::math::vpu::VecFloat(currentHeadPitch);
        const rw::math::vpu::VecFloat pitchStep = rw::math::vpu::Min(rw::math::vpu::Abs(headPitchAngleDiff), rw::math::vpu::VecFloat(PostAdjustAttribInfo.PitchAdjustSpeed() * rw::math::fpu::DEGREES_TO_RADIANS) * dT);
        rw::math::vpu::VecFloat upFactor;
        upFactor = PostAdjustAttribInfo.MaxHeadPitch_UpFactor();
        rw::math::vpu::VecFloat downFactor;
        downFactor = PostAdjustAttribInfo.MaxHeadPitch_DownFactor();
        HeadPitch = rw::math::vpu::Clamp(HeadPitch + pitchStep * Math::Fsel(headPitchAngleDiff, one, -one), -one * upFactor * MaxHeadPitch, MaxHeadPitch * downFactor);

        // Pack each bone's rotation (the head also gets the pitch) and add the yaws up to the head yaw.
        HeadYaw = 0.0f;
        for (unsigned int i = 0; i < ePedestrianBoneAdjust_Count; ++i)
        {
            const rw::math::vpu::Quaternion bonePitchQuat = (i == 0) ? rw::math::vpu::QuaternionFromAxisRotationAngle(rw::math::vpu::GetVector3_ZAxis(), HeadPitch) : rw::math::vpu::GetQuaternion_Identity();
            const rw::math::vpu::Quaternion &boneYawQuat = rw::math::vpu::QuaternionFromAxisRotationAngle(rw::math::vpu::GetVector3_XAxis(), BoneYaws[i]);
            Anim::QuatCompressAxisAngle(bonePitchQuat * boneYawQuat, BoneAdjustments[i].mBonePostAdjustQuat);
            HeadYaw += BoneYaws[i];
        }

#line 206
        XCORE_ASSERT(!IsNaN( HeadYaw ));

        if (kDrawHeadPitchTarget)
        {
            debugOverlay.DrawAxes(rw::math::vpu::Mult(rw::math::vpu::Mult(headRotate, poseBuffer[BoneAdjustments[0].mBoneIndex]), transform), 1.0f, 1);
        }
    }
    else
    {
        Anim::tQuatAxisAngle identityQuatCompressed;
        Anim::QuatCompressAxisAngle(rw::math::vpu::GetQuaternion_Identity(), identityQuatCompressed);
        for (int i = 0; i != ePedestrianBoneAdjust_Count; ++i)
        {
            BoneAdjustments[i].mBonePostAdjustQuat = identityQuatCompressed;
        }
    }
}

} // namespace LivingWorld
} // namespace Sk8
