// glue/access.h - Mods::OffBoard::Access: the ONE definition of the struct that Skate 1's classes befriend through the
// friend lines F01..F09 (`SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)`, docs/MOD_DESIGN.md 2.2).
//
// It adds no member to any Skate 1 class and changes no layout: only static accessors, one per private member the
// ported sk83 code reads or drives. Each lane adds its own section below; keep every section self-contained (its own
// includes) so a TU only pays for what it uses through this one header.
#pragma once

// ---- includes: anim ----
#include "anim/animtree/clip.h"
#include "anim/channelanimatable.h"
#include "anim/skateranim.h"
// ---- includes: physics ----
#include "physics/physicalplayer.h"
#include "physics/systems/statechanger.h"
// ---- includes: physics views (proxies, glue/ob_views.cpp) ----
#include "physics/skeleton/physicsskeleton.h"
#include "physics/skeleton/physicsskeletonbody.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/systems/physicswipeout.h"
#include "physics/phystypes_trajectory.h"

namespace Mods {
namespace OffBoard {

struct Access
{
    // ---- anim (Clip, F09) ----------------------------------------------------------------------------------------
    // anim/animtree/clip.h. Used by src/anim/anim_hooks.cpp (H05: the port of sk83 Clip::SetPhase 0x826F9770).

    /// Clip::mClipHeader: the HT_ANIMATION item the clip plays (its AnimationData holds the phase-driven flag).
    static const ::Anim::DataHeaderSt *ClipHeader(const ::Anim::AnimTree::Clip &clip) { return clip.mClipHeader; }
    /// Clip::mTime: the play time in seconds (at the clip's speed).
    static float &ClipTime(::Anim::AnimTree::Clip &clip) { return clip.mTime; }
    /// Clip::mOldTime: where the next Eval starts fetching.
    static float &ClipOldTime(::Anim::AnimTree::Clip &clip) { return clip.mOldTime; }
    /// Clip::mNumLoops: loops since the last Eval (Eval fetches across the wrap when > 0).
    static int &ClipNumLoops(::Anim::AnimTree::Clip &clip) { return clip.mNumLoops; }

    // ---- anim (ChannelAnimatable) ----------------------------------------------------------------------------------
    // anim/channelanimatable.h. Used by graph/sk83_anim_iface.cpp (sk83 TransitionTo's third bool, TimeLeftInChannel).

    /// The blend node of a playing channel, NULL when the channel does not play.
    static ::Anim::AnimTree::ChannelBlend *ChannelNode(const ::Anim::ChannelAnimatable &a,
                                                      const Util::FastString<36> &channel)
    {
        ::Anim::ChannelAnimatable::ChannelDict::const_iterator it = a.mChannelDict->find(channel);
        return it != a.mChannelDict->end() ? &it->second->mNode : NULL;
    }

    /// sk83 SkaterAnim::FlipBoardBackwards 0x82E4DF30 (ISkaterAnim slot 9): toggles the backwards board (SkaterAnim
    /// +0xDC bit 31 = Skate 1's mIsAnimBoardBackwards, which Skate 1 toggles from the animboardbackward attribute).
    static void FlipBoardBackwards(::Sk8::Skater::SkaterAnim &a) { a.mIsAnimBoardBackwards = !a.mIsAnimBoardBackwards; }
    static bool IsAnimBoardBackwards(const ::Sk8::Skater::SkaterAnim &a) { return a.mIsAnimBoardBackwards != 0; }
    static void TestSetNaturalStance(::Sk8::Skater::SkaterAnim &a, ::Sk8::Skater::NaturalStance s) { a.mNaturalStance = s; a.ResetToRelativeStance(::Sk8::Skater::NATURAL); }

    // ---- physics (owner: integration lane; F01..F08) ---------------------------------------------------------------
    typedef ::Sk8::Physics::PhysicalPlayerHiLOD HiLOD;
    static ::Sk8::Actor *Owner(HiLOD &p) { return p.mOwner; }
    static ::Sk8::Physics::ProcessedPhysIn *PPI(HiLOD &p) { return p.mProcessedPhysIn; }
    static ::Sk8::Physics::PhysOut *PhysOutRW(HiLOD &p) { return p.mPhysOut; }
    static ::Sk8::Physics::AnimOutPhysIn *AnimOutPhysIn(HiLOD &p) { return p.mAnimOutPhysIn; }
    static ::Sk8::Physics::AnimOut *AnimOut(HiLOD &p) { return p.mAnimOut; }
    static ::Sk8::Physics::PhysicsState *&State(HiLOD &p) { return p.mPhysicsState; }
    static rw::math::vpu::Vector3 &GroundPosAllStates(HiLOD &p) { return p.mGroundPosAllStates; }
    static ::Sk8::Physics::Reckoning *Reckoning(HiLOD &p) { return p.mReckoning; }
    static ::Sk8::Physics::Wipeout *Wipeout(HiLOD &p) { return p.mWipeout; }
    static ::Sk8::Physics::TrajectorySelector *TrajectorySelector(HiLOD &p) { return p.mTrajectorySelector; }
    static ::Sk8::Physics::Pumping *Pumping(HiLOD &p) { return p.mPumping; }
    static ::Sk8::Physics::GrindAirAdjust *GrindAirAdjust(HiLOD &p) { return p.mGrindAirAdjust; }
    static int &StateCount(HiLOD &p) { return p.mStateCount; }
    static float &StateTimer(HiLOD &p) { return p.mStateTimer; }
    static int &FramesSinceJump(HiLOD &p) { return p.mFramesSinceJump; }
    static ::Sk8::Physics::PhysicalPlayerStateChanger *StateChanger(HiLOD &p) { return p.mStateChanger; }

    static float SkelMaxDisplacement(const ::Sk8::Physics::Skeleton &s) { return s.mMaxDisplacement; }
    static rw::math::vpu::Matrix44Affine SkelPartTransform(const ::Sk8::Physics::Skeleton &s, int part)
    {
        return s.GetPartTransform(static_cast< ::Sk8::Physics::SkeletonData::PartIndex>(part));
    }
    typedef ::Sk8::Physics::PhysicalPlayerStateChanger Changer;
    static const ::Sk8::Physics::ProcessedPhysIn *PPI(const Changer &c) { return c.mProcessedPhysIn; }
    static ::Sk8::Physics::ePhysicsState CheckForGrind(const Changer &c) { return c.CheckForGrind(); }

    // ---- physics views (owner: physics-systems lane; F03..F08) --------------------------------------------------------
    // glue/ob_views.cpp binds the sk83 proxies' reference members to these (glue/ob_skeleton.h ...).
    typedef ::Sk8::Physics::Skeleton Skel;
    /// One OffBoardFeetIK foot target (sk83 SkeletonIK external target) for SkelGeneralUpdateOffBoard.
    struct FootIKTarget
    {
        bool set;
        bool world;                    // pos is world space (SetFootIKTargetPosition), else anim space (...Local)
        rw::math::vpu::Vector3 pos;
        float blend;
    };
    /// Skate 1's Skeleton::GeneralUpdate plus the sk83 off-board foot IK (glue/skeleton_frame.cpp). Consumes the targets.
    static void SkelGeneralUpdateOffBoard(Skel &s, FootIKTarget *feet, bool proxyVolumeEnabled);
    /// sk83 SkeletonDrives::Update(volumes, proxyVolumeEnabled) 0x82E8D9C8 (glue/skeleton_frame.cpp).
    static void DrivesUpdateOffBoard(::Sk8::Physics::SkeletonDrives &d, rw::math::vpu::Matrix44Affine *volumeBuffer, bool proxyVolumeEnabled);
    static ::Sk8::Physics::SkeletonData &SkeletonData(Skel &s) { return s.mSkeletonData; }
    static ::Sk8::Physics::SkeletonState &SkeletonState(Skel &s) { return s.mSkeletonState; }
    static ::Sk8::Physics::SkeletonBody *SkeletonBody(Skel &s) { return s.mSkeletonBody; }
    static ::Sk8::Physics::AnimOutPhysIn *&SkelAnimOutPhysIn(Skel &s) { return s.mAnimOutPhysIn; }
    static float &SkelTimeDelta(Skel &s) { return s.mTimeDelta; }
    static int &TrajNodeBoneId(Skel &s) { return s.mTrajNodeBoneId; }
    static rw::math::vpu::Matrix44Affine &AnimToWorld(Skel &s) { return s.mAnimToWorldTransform; }
    static rw::math::vpu::Matrix44Affine &WorldToAnim(Skel &s) { return s.mWorldToAnimTransform; }
    static void SkelUpdateRootTransforms(Skel &s, float dt) { s.UpdateRootTransforms(dt); }   // H52 (Skate 1 private)
    static rw::math::vpu::Matrix44Affine &TrajectoryTransform(Skel &s) { return s.mTrajectoryTransform; }
    static rw::math::vpu::Matrix44Affine &NextTrajectoryTransform(Skel &s) { return s.mNextTrajectoryTransform; }
    static rw::math::vpu::Matrix44Affine &PhysicsSkateboardMtx(Skel &s) { return s.mPhysicsSkateboardMtx; }
    static rw::math::vpu::Matrix44Affine *AnimVolumesPoseBuffer(Skel &s) { return s.mAnimVolumesPoseBuffer; }
    static rw::math::vpu::Vector3 &PredictedBoardPos(Skel &s) { return s.mPredictedBoardPos; }
    static bool &PredictedBoardPosValid(Skel &s) { return s.mPredictedBoardPosValid; }
    static rw::math::vpu::Vector3 &HookToHips(Skel &s) { return s.mHookToHips; }
    static ::Sk8::Physics::Reckoning *SkelReckoning(Skel &s) { return s.mReckoning; }
    static float &JumpAdjustX(Skel &s) { return s.mJumpAdjustX; }
    static float &JumpAdjustZ(Skel &s) { return s.mJumpAdjustZ; }
    static ::Sk8::Actor *SkelOwner(Skel &s) { return s.mOwner; }
    static ::Sk8::Physics::IPhysical *SkelPhysical(Skel &s) { return s.mPhysical; }
    /// sk83 0x82E7A158 (decomp name GetPrecalculatedVolumeMtx) reads Skeleton +0x1F50 + part * 0x40: the physics record's
    /// part transforms (world; the PhysRecord arrays start there, see ob_skeleton.h mOffBoardRootPos), not Skate 1's
    /// GetPrecalculatedVolumeMtx (the animation volumes, anim space). Every OffBoard caller compares it with world
    /// positions (deck, centre of mass, foot surfaces).
    static rw::math::vpu::Matrix44Affine GetPrecalculatedVolumeMtx(Skel &s, ::Sk8::Physics::SkeletonData::PartIndex i) { return s.mSkeletonState.GetPartTransform(i); }

    // HC1 (glue/skeleton_frame.cpp: the off-board Skeleton::UpdatePostPhysics)
    static bool *IKEnabled(Skel &s) { return s.mIKEnabled; }
    static float *IKBlendValue(Skel &s) { return s.mIKBlendValue; }
    static unsigned int *IKPartOnDeck(Skel &s) { return s.mIKPartOnDeck; }
    static bool &DoIK(Skel &s) { return s.mDoIK; }
    static bool &WantRespawn(Skel &s) { return s.mWantRespawn; }
    static rw::math::vpu::Vector3 &SkateboardError(Skel &s) { return s.mSkateboardError; }
    static rw::math::vpu::Vector3 &SkateboardVelocity(Skel &s) { return s.mSkateboardVelocity; }
    static const ::Sk8::Physics::ProcessedPhysIn *SkelPPI(Skel &s) { return s.mProcessedPhysIn; }
    /// Skeleton::mCentreOfMass / mCentreOfMassPrev (UpdateRecords: the previous frame's and this frame's).
    static rw::math::vpu::Vector3 SkelCentreOfMass(Skel &s) { return s.mCentreOfMass; }
    static rw::math::vpu::Vector3 SkelCentreOfMassPrev(Skel &s) { return s.mCentreOfMassPrev; }
    // sk83 ProcessData's skateboard-offset producers (Skeleton::UpdateLandingOnSkateboardAdjust 0x82E747D8), at H09
    static const rw::math::vpu::Matrix44Affine &SkelWorldToAnim(Skel &s) { return s.mWorldToAnimTransform; }
    /// The animated board's volume this frame, as ProcessData will compute it (mAnimVolumesPoseBuffer[PART_SKATEBOARD_ROOT]).
    static rw::math::vpu::Matrix44Affine SkelAnimBoardVolume(Skel &s)
    {
        const ::Sk8::Physics::SkeletonData::PartIndex root = ::Sk8::Physics::SkeletonData::PART_SKATEBOARD_ROOT;
        return rw::math::vpu::Mult(s.mSkeletonData.GetBoneToVolumeTransform(root), s.mAnimOutPhysIn->poseBuffer[s.mSkeletonData.GetBoneId(root)]);
    }
    static void SkelSetSkateboardOffset(Skel &s, const rw::math::vpu::Matrix44Affine &adjust, float y, float frames)
    {
        s.SetSkateboardOffsetTransform(adjust);
        s.mSkateboardOffsetTransformActiveCount = frames;
        s.SetSkateboardOffsetY(y, frames);
    }
    /// RETAIL SkeletonIK 0x82BF1A78 (sk83 0x82E70400): the animated hand bone relative to its "_Reparented" IK target,
    /// Mult(InverseOfMatrixWithOrthonormal3x3(pose[target]), pose[hand]); left (IK_BONE_HAND_LEFT) or right. H09 (session 38).
    static rw::math::vpu::Matrix44Affine SkelHandToIKTarget(Skel &s, bool leftHand)
    {
        const int i = leftHand ? Skel::IK_BONE_HAND_LEFT : Skel::IK_BONE_HAND_RIGHT;
        const rw::math::vpu::Matrix44Affine *pose = s.mAnimOutPhysIn->poseBuffer;
        return rw::math::vpu::Mult(rw::math::vpu::InverseOfMatrixWithOrthonormal3x3(pose[s.mIKTargetBoneIds[i]]), pose[s.mIKBoneIds[i]]);
    }
    /// The animated hand bone (Skate 1 mIKBoneIds[IK_BONE_HAND_LEFT / RIGHT], the body hierarchy) (session 38c).
    static int SkelIKHandBone(Skel &s, bool leftHand) { return s.mIKBoneIds[leftHand ? Skel::IK_BONE_HAND_LEFT : Skel::IK_BONE_HAND_RIGHT]; }
    static const rw::math::vpu::Matrix44Affine &SkelIKTargetPose(Skel &s, bool leftHand)   // H09 (session 38c); test trace (session 38)
    {
        return s.mAnimOutPhysIn->poseBuffer[s.mIKTargetBoneIds[leftHand ? Skel::IK_BONE_HAND_LEFT : Skel::IK_BONE_HAND_RIGHT]];
    }
    static void UpdatePhysicsRecords(Skel &s) { s.UpdatePhysicsRecords(); }
    static void UpdateRecords(Skel &s, float dt) { s.UpdateRecords(dt); }

    typedef ::Sk8::Physics::SkeletonBody SkelBody;
    static ::Sk8::Physics::SkeletonCollision *SkeletonCollision(SkelBody &b) { return b.mSkeletonCollision; }
    static rw::collision::Volume *Volume(SkelBody &b, int i) { return b.mVolumes[i]; }
    static void SetRagdollJointLimits(SkelBody &b) { b.SetRagdollJointLimits(); }

    typedef ::Sk8::Physics::Skateboard Board;
    static ::Sk8::Physics::SkateboardBody *BoardBody(Board &b) { return b.mSkateboardBody; }
    static rw::physics::RigidBody *DeckRigidBody(Board &b) { return b.mDeckRigidBody; }
    static ::Sk8::Physics::Reckoning *BoardReckoning(Board &b) { return b.mReckoning; }

    typedef ::Sk8::Physics::SkateboardBody BoardBodyT;
    static rw::physics::DriveDynamics &BoardDriveDynamics(BoardBodyT &b) { return b.mDriveDynamics; }
    static float &TimeSinceWheelsTouching(BoardBodyT &b) { return b.mTimeSinceWheelsTouching; }
    static rw::physics::Assembly *HookAssembly(BoardBodyT &b) { return b.mHookAssembly; }
    static rw::physics::Material &WipeoutMaterial(BoardBodyT &b) { return b.mWipeoutMaterial; }
    static ::Sk8::Physics::Island *BoardIsland(BoardBodyT &b) { return b.mPhysicsIsland; }

    typedef ::Sk8::Physics::Wipeout WipeoutT;
    static ::Sk8::Physics::TrajectorySelector *&WipeoutTrajectorySelector(WipeoutT &w) { return w.mTrajectorySelector; }
    static ::Sk8::Physics::Skateboard *WipeoutSkateboard(WipeoutT &w) { return w.mSkateboard; }
    static ::Sk8::Physics::Skeleton *WipeoutSkeleton(WipeoutT &w) { return w.mSkeleton; }
    static ::Sk8::Physics::Reckoning *WipeoutReckoning(WipeoutT &w) { return w.mReckoning; }
    static float &InvincibleTimer(WipeoutT &w) { return w.mInvincibleTimer; }
    static int &DeckInContactCounter(WipeoutT &w) { return w.mDeckInContactCounter; }
    static float &OffBalanceTotal(WipeoutT &w) { return w.mOffBalanceTotal; }

    typedef ::Sk8::Physics::tTrajectory Traj;
    static rw::math::vpu::Vector3 &TrajP0(Traj &t) { return t.m_p0; }
    static rw::math::vpu::Vector3 &TrajV0(Traj &t) { return t.m_v0; }
    static rw::math::vpu::Vector3 &TrajG(Traj &t) { return t.m_g; }
    static rw::math::vpu::VecFloat &TrajT(Traj &t) { return t.m_T; }
};

} // namespace OffBoard
} // namespace Mods
