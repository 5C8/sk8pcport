// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The OffBoard parts of sk83_na_m's per-frame Skeleton / player update (lane "skeleton frame").
///
/// What this covers: the branches on the OffBoard category (500) / states 500..503 inside the
/// shared per-frame functions that the decomp's lane C did not decompile (lane C did the separate
/// OffBoard Skeleton methods only):
///   - PhysicalPlayerHiLOD::Update4_PostEngineAdjust          0x8309BB58 (H20 + the new bool arg)
///   - Skeleton::UpdatePostPhysics(float, bool)                 0x82E8B340 (HC1: collision info flags)
///   - SkeletonCollision::CalculateIsGroundPlane(.., bool)      0x82E71850 (off-board ground plane)
///   - SkeletonCollision::Update                                0x82E7F4D8 (OffBoard fragments only)
///   - Skeleton::UpdatePostPhysics_PostWipeoutCheck             0x82E8B640 (no post-physics foot IK off board)
///   - Skeleton::ProcessData                                    0x82E94200 (OffBoard fragment: the two
///     skateboard-offset producers below + the hook-to-hips copy)
///   - Skeleton::UpdateOffboardAdjust                           0x82E805D0 (held board follows the hand)
///   - SkeletonIK::GetIKBoneToTargetTransform (name chosen)     0x82E70400
///   - Skeleton::UpdateLandingOnSkateboardAdjust                0x82E747D8 (Biped_Air over the board)
///   - Skeleton::GeneralUpdate                                  0x82E90768 (proxy flag into the drives)
///   - SkeletonDrives::Update(Matrix44Affine *, bool)           0x82E8D9C8 (OffBoard fragment: the
///     partial-ragdoll part mask and kOffboardDriveScalar)
///
/// Not OffBoard (checked, no category / state 500..503 test, no OffBoard flag): Skeleton::FillPhysOut
/// 0x82E8BA08, GetEffectiveAnimToWorldTransform 0x82E6E188 (mirroring only), Skateboard::UpdatePrePhysics
/// 0x82EB7E80 / ApplyForces 0x82EB5630, UpdateSkateboardOffsetTransform 0x82E74C98 (same as Skate 1),
/// SkeletonBody::UpdateVolumesStates 0x82E7B988, EndSkeletonLineTests 0x83098CA8.
///
/// Style: decomp conventions (sk83 view of the classes, sk83 addresses, `// STATUS: draft`). The
/// functions are free functions of the mod (MOD_DESIGN 1.7: "Skeleton (and board) methods: free
/// functions + Access"). Members the decomp's physicsskeleton.h does not declare are reached through
/// the offset accessors of SkelFrame below; each one names its Skate 2 PDB member (Skate 1 has the
/// same member), so the port maps it to the Skate 1 member through Access.
#ifndef MODS_OFFBOARD_SKEL_SKELETON_FRAME_OFFBOARD_H
#define MODS_OFFBOARD_SKEL_SKELETON_FRAME_OFFBOARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "support/sk3_config.h"
#include "rw/math/vpu.h"
#include "physics/privatephysdata.h"                     // ProcessedPhysIn, ePPIFlag
#include "physics/skeleton/physicsskeleton.h"            // Skeleton / SkeletonBody / SkeletonCollision (sk83 view)
#include "physics/skeleton/skeletonik.h"
#include "physics/skateboard/physicsskateboard.h"

namespace rw { namespace physics { class Simulation; class RigidBody; } }

namespace Sk8 {
namespace Physics {
class PhysicalPlayerHiLOD;
class SkateboardController;
class Wipeout;
struct ContactInfo;
class SkeletonDrives;
} // namespace Physics
} // namespace Sk8

namespace Mods {
namespace OffBoard {
namespace Skel {

/// sk83 ePhysicsState / ePhysicsCategory values these functions test (the mod's states are 800..803:
/// the port maps kState_* below to the mod's numbers, 500 -> 800 ... 503 -> 803, category 500 -> 800).
enum
{
    kState_PhysicsAir         = 200,
    kState_KnownAir           = 201,
    kState_BipedGround        = 500,
    kState_BipedAir           = 501,
    kState_OffBoardPushing    = 502,
    kState_LandingOnDeck      = 503,
    kState_FootPlant          = 601,    // the two states whose ground position is PPI +0x1E0 (Skate 2 order)
    kState_Boneless           = 602,
    kState_Teleporting        = 702,
    kCategory_OffBoard        = 500,
    kCategory_GroundTrick     = 600
};

/// ProcessedPhysIn flag bits these functions read that ePPIFlag (privatephysdata.h) does not name.
/// Names: the Skate 1 PPI member the same sk83 code feeds (role match), "sk83" when new.
static const Sk8::Physics::ePPIFlag kPPI_W1_AnimationDangerZone = static_cast<Sk8::Physics::ePPIFlag>((1 << 8) | 15);  // Skate 1 mAnimationDangerZone (SkeletonBody::UpdatePostPhysics arg)
static const Sk8::Physics::ePPIFlag kPPI_W1_IsAIPathFollowing   = static_cast<Sk8::Physics::ePPIFlag>((1 << 8) | 29);  // Skate 1 mIsAIPathFollowing (same)
static const Sk8::Physics::ePPIFlag kPPI_W3_LandOnSkateboardFlipBoard = static_cast<Sk8::Physics::ePPIFlag>((3 << 8) | 4);  // lane B2: OffBoard.mLandingFacingBackwards

/// Skate 2 PDB Sk8::Physics::SkeletonCollisionUpdateInfo (size 0x60). sk83 keeps the layout:
/// Skeleton::UpdatePostPhysics 0x82E8B340 fills every slot at the PDB offsets (stack +0x50 = this).
/// Skate 1 has no such struct (SkeletonCollision::Update takes the fields as arguments and has no
/// mIsOffboard / mIsOffboardAir / mIsDoingGroundTrick / mRequestPartialRagdoll).
struct SkeletonCollisionUpdateInfo
{
    SK3_F(rw::physics::Simulation *) mSim;                        // +0x00 island vslot 15
    SK3_F(void *) mContactSpyList;                                // +0x04 island vslot 24 (eastl::fixed_vector<ContactInfo,16> *)
    SK3_F(const rw::physics::RigidBody *) mIgnoreRigidBody;       // +0x08 the grabbed object's body (PPI +0x818 when PPI +0x808 & 0x40)
    unsigned char mPad_0C[0x10 - 0x0C];
    SK3_F(rw::math::vpu::Vector3) mGroundPos;                     // +0x10
    SK3_F(rw::math::vpu::Vector3) mGroundNormal;                  // +0x20
    SK3_F(rw::math::vpu::Vector3) mSystemVelocity;                // +0x30
    SK3_F(rw::math::vpu::Vector3) mCOMVelocity;                   // +0x40 Skeleton mCentreOfMassVel
    SK3_F(float) mTime;                                           // +0x50
    SK3_F(bool) mIsRagDoll;                                       // +0x54
    SK3_F(bool) mIsDangerZone;                                    // +0x55
    SK3_F(bool) mIsAISkater;                                      // +0x56
    SK3_F(bool) mIsOffboard;                                      // +0x57 category 500, not 501 / 503 (= Biped_Ground, Pushing)
    SK3_F(bool) mIsOffboardAir;                                   // +0x58 state 501 or 503 (Biped_Air, LandingOnDeck)
    SK3_F(bool) mIsDoingGroundTrick;                              // +0x59 category 600
    SK3_F(bool) mRequestPartialRagdoll;                           // +0x5A Update4's "held board touches something"

    SkeletonCollisionUpdateInfo();                                // 0x82E6CD68 (external: zero / identity init)
};
SK3_CHECK_OFFSET(SkeletonCollisionUpdateInfo, mGroundPos, 0x10);
SK3_CHECK_OFFSET(SkeletonCollisionUpdateInfo, mCOMVelocity, 0x40);
SK3_CHECK_OFFSET(SkeletonCollisionUpdateInfo, mTime, 0x50);
SK3_CHECK_OFFSET(SkeletonCollisionUpdateInfo, mRequestPartialRagdoll, 0x5A);

/// sk83 members used here that the decomp's headers do not declare (offset accessors).
/// Evidence: the sk83 function named per line; "S2 + n" = the Skate 2 PDB offset moved by n
/// (Skeleton: +0x110 up to mSkateboardOffsetTransform, +0x190 for mComToDeckWorld..mHookToHips, +0x1B0
/// from mAnimToWorldPosVel on; lane C's header uses the same rule).
struct SkelFrame
{
    template <typename T> static T &At(void *base, unsigned int offset)
    {
        return *reinterpret_cast<T *>(static_cast<unsigned char *>(base) + offset);
    }

    // ---- Skeleton (sk83 0x4030) ----
    static rw::math::vpu::Matrix44Affine &SkateboardOffsetTransform(Sk8::Physics::Skeleton &s) { return At<rw::math::vpu::Matrix44Affine>(&s, 0x3D50); }  // S2 0x3C40 + 0x110 (UpdateSkateboardOffsetTransform 0x82E74C98)
    static bool  &SkateboardOffsetTransformJustSet(Sk8::Physics::Skeleton &s)         { return At<bool>(&s, 0x3F85); }   // S2 0x3DD5 + 0x1B0
    static float &SkateboardOffsetTransformActiveCount(Sk8::Physics::Skeleton &s)     { return At<float>(&s, 0x3F88); }  // S2 0x3DD8 + 0x1B0
    static bool  &SkateboardOffsetTransformYPosJustSet(Sk8::Physics::Skeleton &s)     { return At<bool>(&s, 0x3F8C); }   // S2 0x3DDC + 0x1B0
    static float &SkateboardOffsetTransformYPosActiveCount(Sk8::Physics::Skeleton &s) { return At<float>(&s, 0x3F90); }  // S2 0x3DE0 + 0x1B0
    static rw::math::vpu::Vector3 &SkateboardVelocity(Sk8::Physics::Skeleton &s)      { return At<rw::math::vpu::Vector3>(&s, 0x3E80); }  // S2 0x3CF0 + 0x190 (Update... system velocity)
    static rw::math::vpu::Vector3 &CentreOfMassVel(Sk8::Physics::Skeleton &s)         { return At<rw::math::vpu::Vector3>(&s, 0x3EB0); }  // S2 0x3D20 + 0x190 (info mCOMVelocity)
    static rw::math::vpu::Vector3 &SkateboardError(Sk8::Physics::Skeleton &s)         { return At<rw::math::vpu::Vector3>(&s, 0x3EE0); }  // S2 0x3D50 + 0x190 ("skateboard pos error")
    /// S2 0x3D80 + 0x190 = mHookToHips. The decomp's physicsskeleton.h calls this member
    /// mCollisionDisplacement (+0x3F10, "name by behaviour"): it is Skate 1's mHookToHips (sk83 ProcessData
    /// copies it to PPI mCollisionHookToHips exactly where Skate 1 copies mHookToHips). Port: map it to
    /// Skate 1 Skeleton::mHookToHips, not to a new SkeletonExt member.
    static rw::math::vpu::Vector3 &HookToHips(Sk8::Physics::Skeleton &s)              { return At<rw::math::vpu::Vector3>(&s, 0x3F10); }
    static rw::math::vpu::Vector3 &HipsVelocity(Sk8::Physics::Skeleton &s)            { return At<rw::math::vpu::Vector3>(&s, 0x28E0); }  // mSkeletonState (+0x1940) phys record, hips velocity (Skate 1 GetPartVelocity(PART_HIPS))
    static bool  &WantRespawn(Sk8::Physics::Skeleton &s)                              { return At<bool>(&s, 0x3FF6); }   // Skate 1 mWantRespawn (UpdatePostPhysics bad data; GeneralUpdate hook failure)
    static const void *PhysicsAnimAttribsLayout(Sk8::Physics::Skeleton &s)            { return At<const void *>(&s, 0x18); }  // mPhysicsAnimAttribs (+0x14) layout pointer
    static Sk8::Physics::SkeletonDrives *Drives(Sk8::Physics::Skeleton &s)            { return At<Sk8::Physics::SkeletonDrives *>(&s, 0x1934); }  // S2 0x1934 mSkeletonDrives

    // ---- SkeletonBody ----
    static bool &IsRagDoll(Sk8::Physics::SkeletonBody &b)                            { return At<bool>(&b, 0x2021); }   // S2 mIsRagDoll (UpdatePostPhysics info +0x54)

    // ---- SkeletonCollision (sk83 0x1000?) ----
    static float &CollisionTimer(Sk8::Physics::SkeletonCollision &c)                  { return At<float>(&c, 0xFB8); }   // Skate 1 mCollisionTimer (Update: -= time, = CollisionEffectTime)
    static bool  &NonCompliantJustCollided(Sk8::Physics::SkeletonCollision &c)        { return At<bool>(&c, 0xFE5); }
    static bool  &CompliantJustCollided(Sk8::Physics::SkeletonCollision &c)           { return At<bool>(&c, 0xFE6); }   // Skate 1 IsSkeletonInCollision() (PPI word 1 bit 17)
    /// sk83 new (name chosen): "a counted contact this frame and (compliant contact or off board)".
    /// Cleared at the top of Update, rewritten per counted contact; ProcessData copies mHookToHips
    /// into PPI mCollisionHookToHips while it is set (Skate 1: while IsSkeletonInCollision()).
    static bool  &HookToHipsContact(Sk8::Physics::SkeletonCollision &c)               { return At<bool>(&c, 0xFED); }

    // ---- SkeletonIK (Skate 2 PDB layout, unchanged up to +0x34C in sk83) ----
    static bool  &DoIK(Sk8::Physics::SkeletonIK &ik)                                  { return At<bool>(&ik, 0x1D0); }
    static float *IKBlendValue(Sk8::Physics::SkeletonIK &ik)                          { return &At<float>(&ik, 0x1D4); }
    static float *IKExternalBlendValue(Sk8::Physics::SkeletonIK &ik)                  { return &At<float>(&ik, 0x1E4); }
    static int   *IKMode(Sk8::Physics::SkeletonIK &ik)                                { return &At<int>(&ik, 0x1F4); }
    static int   *IKBoneIds(Sk8::Physics::SkeletonIK &ik)                             { return &At<int>(&ik, 0x204); }   // Skate 1 Skeleton::mIKBoneIds
    static int   *IKTargetBoneIds(Sk8::Physics::SkeletonIK &ik)                       { return &At<int>(&ik, 0x34C); }   // Skate 1 Skeleton::mIKTargetBoneIds ("*_Reparented")

    // ---- SkateboardBody ----
    /// Skate 1 CollisionInfo::numPartsInContact (GetNumberOfPartsColliding): SkateboardBody::UpdatePostPhysics
    /// 0x82EB6D38 counts inContact[0..6] (+0x34C..+0x352) into this byte (stb +0x364); +0x365 = wheels.
    static unsigned char &NumPartsInContact(Sk8::Physics::SkateboardBody &b)          { return At<unsigned char>(&b, 0x364); }

    // ---- ProcessedPhysIn members not in privatephysdata.h ----
    static rw::math::vpu::Vector3 &GroundPos(Sk8::Physics::ProcessedPhysIn &p)           { return At<rw::math::vpu::Vector3>(&p, 0x1E0); }  // Skate 2 order: mGroundPos (states 601 / 602 use it)
    static rw::math::vpu::Vector3 &OB_DeckOffset(Sk8::Physics::ProcessedPhysIn &p)       { return At<rw::math::vpu::Vector3>(&p, 0x360); }  // lane B2: LandingOnDeckManager::GetDeckOffset -> PPI +0x360
    static rw::math::vpu::Vector3 &OB_NextStepNormal(Sk8::Physics::ProcessedPhysIn &p)   { return At<rw::math::vpu::Vector3>(&p, 0x380); }  // next to mOB_NextStepPos (lane B2 "next-step vectors <- AOPI+0x2A40..")
    static float &OB_TimeToLand(Sk8::Physics::ProcessedPhysIn &p)                        { return At<float>(&p, 0xAE0); }
};

// ---- the functions (skeleton_frame_offboard.cpp) ----------------------------------------------

/// Update4's new Skeleton::UpdatePostPhysics argument (sk83 0x8309BBCC..0x8309BC04).
bool RequestPartialRagdoll(Sk8::Physics::SkateboardController &controller, Sk8::Physics::Skateboard &skateboard);

/// 0x82E8B340 Skeleton::UpdatePostPhysics(float, bool) (Skate 1: UpdatePostPhysics(float)).
void UpdatePostPhysics(Sk8::Physics::Skeleton &skeleton, float dt, bool requestPartialRagdoll);

/// 0x82E71850 SkeletonCollision::CalculateIsGroundPlane(ContactInfo &, const Vector3 &, const Vector3 &, bool)
bool CalculateIsGroundPlane(const Sk8::Physics::ContactInfo &contactInfo, const rw::math::vpu::Vector3 &groundPos,
                            const rw::math::vpu::Vector3 &groundNormal, bool isOffboard);

/// SkeletonCollision::Update 0x82E7F4D8: the OffBoard fragments, as helpers for the mod's copy of
/// Skate 1's SkeletonCollision::Update (see the .cpp for where each one goes).
void UpdateCollision_StartOfFrame(Sk8::Physics::SkeletonCollision &collision, const SkeletonCollisionUpdateInfo &info,
                                  float collisionEffectTime);
bool UpdateCollision_IsGroundPlane(const Sk8::Physics::ContactInfo &contactInfo, const SkeletonCollisionUpdateInfo &info);
rw::math::vpu::Vector3 UpdateCollision_PartVelocity(const rw::math::vpu::Vector3 &partVelocity,
                                                    const rw::math::vpu::Vector3 &systemVelDir, float systemSpeed,
                                                    const SkeletonCollisionUpdateInfo &info);
void UpdateCollision_EndOfContact(Sk8::Physics::SkeletonCollision &collision, const SkeletonCollisionUpdateInfo &info);

/// 0x82E8B640 Skeleton::UpdatePostPhysics_PostWipeoutCheck (OffBoard test: no post-physics foot IK).
void UpdatePostPhysics_PostWipeoutCheck(Sk8::Physics::Skeleton &skeleton, float dt, bool wipeOutStarting);

/// 0x82E70400 SkeletonIK, name chosen: Mult(InverseOrthonormal(pose[mIKTargetBoneIds[i]]), pose[mIKBoneIds[i]]),
/// i = IK_BONE_HAND_LEFT (2) when leftHand else IK_BONE_HAND_RIGHT (3).
rw::math::vpu::Matrix44Affine GetIKBoneToTargetTransform(Sk8::Physics::SkeletonIK &ik,
                                                         const rw::math::vpu::Matrix44Affine *poseBuffer, bool leftHand);

/// 0x82E805D0 Skeleton::UpdateOffboardAdjust.
void UpdateOffboardAdjust(Sk8::Physics::Skeleton &skeleton);

/// 0x82E747D8 Skeleton::UpdateLandingOnSkateboardAdjust.
void UpdateLandingOnSkateboardAdjust(Sk8::Physics::Skeleton &skeleton);

/// 0x82E94200 Skeleton::ProcessData, OffBoard fragment (the adjust selection, 0x82E946D8..0x82E94718).
void ProcessData_SkateboardOffsetProducers(Sk8::Physics::Skeleton &skeleton, Sk8::Physics::ProcessedPhysIn *processedPhysIn);
/// 0x82E94200 Skeleton::ProcessData, OffBoard fragment (0x82E94804..0x82E94824).
void ProcessData_CollisionHookToHips(Sk8::Physics::Skeleton &skeleton, Sk8::Physics::ProcessedPhysIn *processedPhysIn);

/// 0x82E8D9C8 SkeletonDrives::Update(Matrix44Affine *volumeBuffer, bool proxyVolumeEnabled), the
/// OffBoard fragment: which parts take the post-collision (PARTIAL_RAGDOLL) drive strength, and its scale.
bool  DrivesPartTakesCollisionStrength(int partIdx, bool proxyVolumeEnabled);
float DrivesCollisionStrengthScale(bool proxyVolumeEnabled);

} // namespace Skel
} // namespace OffBoard
} // namespace Mods

#endif // MODS_OFFBOARD_SKEL_SKELETON_FRAME_OFFBOARD_H
