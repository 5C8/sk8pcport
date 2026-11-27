// glue/skeleton_frame.cpp - HC1: the off-board version of Skate 1's Skeleton::UpdatePostPhysics(float) (sk83
// 0x82E8B340, reference decompile in src/skel/skeleton_frame_offboard.cpp, UpdatePostPhysics).
//
// Hook (caller): at the top of Skate 1's Skeleton::UpdatePostPhysics call site in PhysicalPlayerHiLOD (or the function
// itself): `if (Mods::OffBoard::SkeletonUpdatePostPhysics(*this)) <skip Skate 1's>`. For a player in a mod state
// (800..803) it runs Skate 1's body with sk83's off-board differences and returns true; otherwise false.
//
// What is sk83's and what is Skate 1's here:
//   * bad-data reset, skateboard error, physics records, system velocity, body post-physics, records: Skate 1's code
//     (same order as sk83 0x82E8B340);
//   * sk83 off board: the ground plane the skeleton collision measures against is the next step (PPI mOB_NextStepPos
//     +0x370 and the vector after it, +0x380) while walking (category OffBoard, not Biped_Air / LandingOnDeck) with a
//     valid next step (PPI word 3 bit 3);
//   * sk83's SkeletonCollision::Update off-board fragments (src/skel UpdateCollision_*) through H23 / H24 in Skate 1's
//     SkeletonCollision::Update, with the context this function sets around SkeletonBody::UpdatePostPhysics: the
//     off-board ground-plane test (kSCMaxDistOffBoard 0.3, signed distance, no normal test) and the off-board contact
//     part velocity (centre of mass velocity, y = 0). Not ported: the partial-ragdoll request (held board touching
//     something) and the hook-to-hips contact flag.
//   * mod: the proxy's mAnimToWorldPosVel (sk83 +0x3F50, read by the off-board wipeout checks) is the frame's
//     anim-to-world position change / dt (Skate 1 has no such member; the sk83 writer was not identified).

#include "sk8pc/log.h"
#include "physics/skeleton/physicsskeletondrives.h"
#include "physics/skeleton/physicsbonedrives.h"
#include "physics/skeleton/physicsskeletoncollision.h"
#include "generated/attribsys/classes/animation.h"
#include "scaffold/core/confman/consolevar.h"
#include "sk3_cvar.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollectionSF;
#include <stdlib.h>
#include "glue/ob_views.h"

#include "glue/access.h"
#include "glue/player.h"
#include "glue/proxy_collision.h"
#include "physics/physicalplayer.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/skeleton/physicsskeletonbody.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/iphysical.h"
#include "physics/skeleton/physicsskeletondrives.h"

namespace Mods {
namespace OffBoard {

namespace {
/// sk83 SkeletonCollisionUpdateInfo off-board fields for the SkeletonCollision::Update running inside HC1.
struct SkelCollisionContext
{
    bool isOffboard;        // sk83 mIsOffboard: off-board category, not Biped_Air / LandingOnDeck
    bool isOffboardAir;     // sk83 mIsOffboardAir: Biped_Air / LandingOnDeck
    rw::math::vpu::Vector3 comVelocity;
};
SkelCollisionContext gSkelCollision = { false, false, rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f) };

/// sk83 0x833BED9C kSCMaxDistOffBoard (Physics_Skeleton_Collision "GroundPlane max OB", default 0.3).
const float kSCMaxDistOffBoard = 0.3f;
} // namespace

bool SkelCollisionWalking() { return gSkelCollision.isOffboard; }
bool SkelCollisionOffBoardAny() { return gSkelCollision.isOffboard || gSkelCollision.isOffboardAir; }

/// sk83 SkeletonCollision::CalculateIsGroundPlane 0x82E71850 with isOffboard: a thicker plane, a signed distance (contacts
/// below the plane always count) and no normal-angle test.
bool IsGroundPlaneOffBoard(const rw::math::vpu::Vector3 &contactPos, const rw::math::vpu::Vector3 &groundPos,
                           const rw::math::vpu::Vector3 &groundNormal)
{
    const float dist = rw::math::vpu::Dot(groundNormal, contactPos - groundPos);
    return dist < kSCMaxDistOffBoard;
}

/// sk83 0x82E7FF6C..0x82E7FFCC off board: the contact's part velocity is the centre of mass velocity with y = 0.
rw::math::vpu::Vector3 SkelCollisionPartVelocity()
{
    rw::math::vpu::Vector3 v = gSkelCollision.comVelocity;
    v.SetY(rw::math::vpu::VecFloat(0.0f));
    return v;
}

bool SkeletonUpdatePostPhysics(::Sk8::Physics::PhysicalPlayerHiLOD &hilod)
{
    Player *p = FindPlayer(&hilod);
    if (!p || !p->views)
        return false;
    ::Sk8::Physics::PhysicsState *state = Access::State(hilod);
    if (!state || !OBP::PhysicsState::IsOffBoardState(state->GetType()))
        return false;

    ::Sk8::Physics::Skeleton &s1 = *p->s1Skeleton;
    OBP::Skeleton &skel = *p->views->skeleton;
    const ::Sk8::Physics::ProcessedPhysIn &s1Ppi = *Access::SkelPPI(s1);
    const OBP::ProcessedPhysIn &ppi = p->ppi;
    const float dt = Access::PPI(hilod)->mTimeDelta;
    ::Sk8::Physics::SkeletonBody *body = Access::SkeletonBody(s1);

    // sk83 UpdatePostPhysics_PostWipeoutCheck (0x82E8B640, retail 0x82BD83E0) runs no post-physics foot IK in the
    // OffBoard category; H56 skips Skate 1's DoPostPhysicsFootIK there (session 36: its deck push-out kicked each foot
    // off the board as the air-mount animation put it on). Before H56 only the on-deck part was stopped, here: Skate 1's
    // DoPostPhysicsFootIK (later this update) moves a foot whose mIKPartOnDeck is set; the flag is only
    // recomputed while IK is enabled, so the value left from riding put both feet back on the dropped board in
    // the middle of a LandingOnDeck jump (lb30: physics toes 197.28 -> 196.55 in one frame).
    Access::IKPartOnDeck(s1)[::Sk8::Physics::Skeleton::IK_BONE_FOOT_LEFT] = 0;
    Access::IKPartOnDeck(s1)[::Sk8::Physics::Skeleton::IK_BONE_FOOT_RIGHT] = 0;

    // ---- Skate 1 Skeleton::UpdatePostPhysics (sk83 0x82E8B340 same steps) ----
    if (body->IsBadData())
    {
        XCORE_PRINT("Physics", "Requesting teleport because of bad data\n");
        s1.ResetSkeleton();
        for (int i = 0; i < ::Sk8::Physics::Skeleton::NUM_IK_PARTS; ++i)
        {
            Access::IKEnabled(s1)[i] = false;
            Access::IKBlendValue(s1)[i] = 0.0f;
        }
        Access::DoIK(s1) = true;
        Access::WantRespawn(s1) = true;
    }

    Access::SkateboardError(s1) = Access::SkelPhysical(s1)->GetSkateboard()->GetSkateboardBody()->GetPosition(
                                      ::Sk8::Physics::SkateboardBody::DECK).GetW() - Access::PredictedBoardPos(s1);

    Access::UpdatePhysicsRecords(s1);

    // In the air the body follows the hips; otherwise the skateboard (a mod state is never KNOWN_AIR).
    rw::math::vpu::Vector3 systemVelocity;
    if (s1Ppi.mPhysicsState == ::Sk8::Physics::PHYSICS_STATE_KNOWN_AIR)
        systemVelocity = Access::SkeletonState(s1).GetPartVelocity(::Sk8::Physics::SkeletonData::PART_HIPS);
    else
        systemVelocity = Access::SkateboardVelocity(s1);

    // sk83 off board: the ground plane is the next step while walking (0x82E8B340, info.mGroundPos / mGroundNormal).
    rw::math::vpu::Vector3 groundPos = s1Ppi.mGroundPosAllStates;
    rw::math::vpu::Vector3 groundNormal = Access::SkelReckoning(s1)->GetGroundNormal();
    const int stateType = state->GetType();
    const bool isOffboard = stateType != OBP::PHYSICS_STATE_BIPED_AIR && stateType != OBP::PHYSICS_STATE_LANDINGONDECK;
    if (isOffboard && ppi.GetFlag(OBP::kPPI_mOB_NextStepPosValid))
    {
        groundPos = ppi.mOB_NextStepPos;                                                          // PPI +0x370
        groundNormal = *reinterpret_cast<const rw::math::vpu::Vector3 *>(&ppi.mPad_380[0]);        // PPI +0x380 (unnamed)
    }

    // sk83 info.mIsOffboard / mIsOffboardAir / mCOMVelocity for H23 / H24 (Skate 1's SkeletonCollision::Update)
    gSkelCollision.isOffboard = isOffboard;
    gSkelCollision.isOffboardAir = !isOffboard;
    gSkelCollision.comVelocity = dt > 0.0f ? (Access::SkelCentreOfMass(s1) - Access::SkelCentreOfMassPrev(s1)) * rw::math::vpu::VecFloat(1.0f / dt)
                                           : rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    body->UpdatePostPhysics(dt, groundPos, groundNormal, systemVelocity, s1Ppi.mAnimationDangerZone, s1Ppi.mIsAIPathFollowing);
    gSkelCollision.isOffboard = false;
    gSkelCollision.isOffboardAir = false;

    Access::UpdateRecords(s1, dt);
    // sk83 Skeleton::UpdateRecords (0x82E884D0): with the off-board proxy volume on (Skeleton +0x3FF7) it does not run
    // CalculateHookToHips (0x82E79330) but 0x82E81C88: mHookToHips (+0x3F10) = the translation error of the proxy part
    // (part 24, SkeletonState error +0x2D50), mMaxDisplacement from the same eight parts as before (0x82E79170). The
    // limbs' and hips' collision displacement therefore never reaches the off-board displacement wipeout
    // (CheckForCollisionWipeout). The mod has no simulated proxy part (the Biped resolves the world): its error is 0.
    // sk83 measured (ob_wall: walking / running into walls, a running jump onto an obstacle, drive strength 0):
    // hook-to-hips = proxy error, at most 0.023 m.
    if (skel.mSkeletonProxyVolumeEnabled)
        Access::HookToHips(s1) = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    // sk83 0x82E81C88 / 0x82E79330: the proxy parts' errors (Biped collision push-out; glue/proxy_collision.cpp)
    UpdateProxyCollision(*p, skel, !isOffboard);

    // mod: the anim-to-world position velocity of the sk83 view (see the file comment)
    const rw::math::vpu::Vector3 pos = skel.mAnimToWorldTransform.wAxis;
    if (dt > 0.0f)
        skel.mAnimToWorldPosVel = (pos - skel.mLastAnimToWorldPos) * rw::math::vpu::VecFloat(1.0f / dt);   // last: SyncPhysicsViews (H09)
    return true;
}

// ---- Skeleton::GeneralUpdate off board (sk83 0x82E90768 with SkeletonIK's external foot targets) --------------------
// Skate 1's GeneralUpdate with one addition after its UpdateIK: the OffBoardFeetIK targets (sk83 SkeletonIK
// mExternalTargetPosWorld / Local + mTargetBlend, set by Skeleton::SetFootIKTarget*) move each foot's animation volume
// (and its toe) towards the target and bend the leg with Skate 1's own pre-physics two-bone IK, so the drives follow
// the planted foot. The targets are consumed (sk83 clears them per update).
void Access::SkelGeneralUpdateOffBoard(Skel &s, FootIKTarget *feet, bool proxyVolumeEnabled)
{
    using namespace rw::math::vpu;
    typedef ::Sk8::Physics::SkeletonData SD;
    if (!s.UpdateHookPositions())
        s.ResetSkeleton();

    if (s.mProcessedPhysIn->mCurrentPhysicsState != ::Sk8::Physics::PHYSICS_STATE_TELEPORTING)
    {
        Vector3 preIK[2] = { s.mAnimVolumesPoseBuffer[15].GetW(), s.mAnimVolumesPoseBuffer[19].GetW() };
        // The feet-on-deck IK only while it is switched on: sk83's SkeletonIK update (0x82E8DE68, status 0x82E70160) skips
        // a limb whose state DisableIK (0x82E7A5C0: SkeletonIK +0x1D0 mDoIK = 0, blends and limb states cleared) set to 0,
        // and OffBoardFeetIK::ConsiderReset disables it on every entry from an on-board state; LandingOnDeck switches it on
        // again (EnableIK 0x82E7A5B0). Skate 1's UpdateIK ignores mDoIK and re-enables both feet every frame, so off board
        // it kept pinning the feet to the deck pose on the physical board (in the hand, or dropped on the ground): with
        // the OffBoardFeetIK delta on top, the legs ended 0.5 m off the animation in the air (squash wipeout).
        if (s.mDoIK)
            s.UpdateIK();
        // OffBoardFeetIK kFootPart (15 / 19) is Skate 1's IK part of the foot limb (PART_*TOEBASE, mIKPartIdx[IK_BONE_FOOT_*]);
        // its parent (16 / 20, PART_*FOOT, mIKPartParentIdx) is the end of the two-bone chain (upper leg, leg, foot), as in
        // Skate 1's IKUpdateDriveFrames. Solving on the toe base bent the leg -> foot -> toe chain instead: the leg and
        // foot targets became unreachable for the jointed skeleton (legs 0.5 m off the animation in the air on a slope).
        static const int kFoot[2] = { 15, 19 };   // OffBoardFeetIK kFootPart (left, right): PART_*TOEBASE
        static const int kToe[2] = { 16, 20 };    // kToePart: PART_*FOOT (the toe base's parent)
        for (int i = 0; i < 2; ++i)
        {
            FootIKTarget &t = feet[i];
            if (!t.set || !(t.blend > 0.0f))
            {
                t.set = false;
                continue;
            }
            const SD::PartIndex foot = static_cast<SD::PartIndex>(kFoot[i]);
            const SD::PartIndex toe = static_cast<SD::PartIndex>(kToe[i]);
            const Vector3 target = t.world ? TransformPoint(t.pos, s.mWorldToAnimTransform) : t.pos;
            Matrix44Affine &footVolume = s.mAnimVolumesPoseBuffer[foot];
            const Vector3 delta = (target - footVolume.GetW()) * VecFloat(t.blend > 1.0f ? 1.0f : t.blend);
            footVolume.SetW(footVolume.GetW() + delta);
            Matrix44Affine &toeVolume = s.mAnimVolumesPoseBuffer[toe];
            toeVolume.SetW(toeVolume.GetW() + delta);
            if (getenv("OFFBOARD_TRACE_DISP") && s.mProcessedPhysIn->mCurrentPhysicsState == 801)
            {
                const Vector3 rec = s.mSkeletonState.GetLastAnimVolumeTransform(foot).GetW();
                const Vector3 cur = footVolume.GetW() - delta;
                sk8pc::Logf("[offboard] footik %d world=%d blend=%.2f delta=%.3f,%.3f,%.3f preIK=%.3f,%.3f,%.3f postIK=%.3f,%.3f,%.3f rec=%.3f,%.3f,%.3f tgt=%.3f,%.3f,%.3f ikOn=%d\n",
                            i, (int)t.world, t.blend, (float)delta.GetX(), (float)delta.GetY(), (float)delta.GetZ(),
                            (float)preIK[i].GetX(), (float)preIK[i].GetY(), (float)preIK[i].GetZ(),
                            (float)cur.GetX(), (float)cur.GetY(), (float)cur.GetZ(),
                            (float)rec.GetX(), (float)rec.GetY(), (float)rec.GetZ(),
                            (float)target.GetX(), (float)target.GetY(), (float)target.GetZ(), (int)s.mIKEnabled[i]);
            }
            s.DoTwoBoneIk_PrePhysics(toe, delta);   // the chain ends at the toe base's parent (Skate 1 IKUpdateDriveFrames)
            t.set = false;
        }
    }

    DrivesUpdateOffBoard(*s.mSkeletonDrives, s.mAnimVolumesPoseBuffer, proxyVolumeEnabled);

    if (s.mAnimAttribs.RemoveGravity())
        s.mSkeletonBody->AddDisplacement(Vector3(0.0f, -s.mProcessedPhysIn->mGravity, 0.0f) * VecFloat(s.mProcessedPhysIn->mTimeDelta));

    if (!s.mAnimAttribs.Use_Drives() && s.mAnimAttribs.Use_Physics())
        s.ResetSkeleton();
}

// ---- SkeletonDrives::Update off board (sk83 0x82E8D9C8, the bool = Skeleton +0x3FF7 mSkeletonProxyVolumeEnabled) ----
// sk83's drive update is Skate 1's (SkeletonDrives::Update 0x82DAE6D0: hard hips hook, NORMAL_ANIM_FOLLOW drives at the
// animation attribute strengths, PARTIAL_RAGDOLL drives blended towards the collision strengths while a collision
// weakens the drives) with one change while the off-board proxy volume is on: during the collision weakening only the
// hands, forearms, arms and the neck (parts 1-5, 7-9) go partial ragdoll, their strengths times kOffboardDriveScalar;
// shoulders, spine and legs keep following the animation. With the proxy off (BIPED_AIR, on board) it is Skate 1's.
SK3_CVAR_FLOAT(kOffboardDriveScalar, 0x833BEB70, "Animation_Locomotion_Collision", "kOffboardDriveScalar", "OB Drive Scalar", 2.0f, 1.0f, 10.0f);

void Access::DrivesUpdateOffBoard(::Sk8::Physics::SkeletonDrives &d, rw::math::vpu::Matrix44Affine *volumeBuffer, bool proxyVolumeEnabled)
{
    using namespace ::Sk8::Physics;
    typedef ::Sk8::Physics::SkeletonData SD;
    const Attrib::Gen::animation &animAttribs = *TheGlobalAttributeCollectionSF::Get().animation_default;
    if (!proxyVolumeEnabled || !animAttribs.Use_Physics())
    {
        d.Update(volumeBuffer);
        return;
    }
    const float generalDriveStrength = d.mSkeletonBody->GetCollisionInfo().GetGeneralDriveStrength();
    if (generalDriveStrength >= 1.0f)
    {
        d.Update(volumeBuffer);   // every part NORMAL_ANIM_FOLLOW: identical in both games
        return;
    }
    // sk83 0x82E8DAE0..: the off-board part mask (stack bytes v58: 1..5 and 7..9 set, 6 and 10..23 clear)
    static const bool kPartialRagdollPart[SD::NUM_PART_INDEX] = { true, true, true, true, true, true, false, true, true, true,
                                                                   false, false, false, false, false, false, false, false,
                                                                   false, false, false, false, false, false };
    rw::math::vpu::Matrix44Affine invPoseBuffer[SD::NUM_PART_INDEX];
    for (SD::PartIndex partIdx = SD::PART_LOOPSTART; partIdx != SD::NUM_PART_INDEX; ++partIdx)
        invPoseBuffer[partIdx] = rw::math::vpu::Inverse(volumeBuffer[partIdx]);

    const float activeStrengths[2] = { animAttribs.DriveStrengthLocal(), animAttribs.DriveStrengthRootLocal() };
    const float disabledStrengths[2] = { 0.0f, 0.0f };
    const float *driveStrengths = animAttribs.Use_Drives() ? activeStrengths : disabledStrengths;
    d.HookSetLinearHardHips(1.0f);
    const float scalar = kOffboardDriveScalar;
    for (SD::PartIndex partIdx = SD::PART_LOOPSTART; partIdx != SD::PART_HIPS; ++partIdx)
    {
        BoneDrives &boneDrives = d.mBoneDrives[partIdx];
        if (kPartialRagdollPart[partIdx])
        {
            boneDrives.SetDriveFlags(BoneDrives::PARTIAL_RAGDOLL);
            const SkeletonDriveData &driveData = d.mSkeletonBody->GetDriveData(partIdx);
            const float localStrength = ((1.0f - driveData.CollisionDriveStrength) * generalDriveStrength + driveData.CollisionDriveStrength) * scalar * activeStrengths[0];
            const float rootStrength = ((1.0f - driveData.CollisionDriveStrengthRoot) * generalDriveStrength + driveData.CollisionDriveStrengthRoot) * scalar * activeStrengths[1];
            boneDrives.UpdateDrives(volumeBuffer, invPoseBuffer, localStrength, rootStrength);
        }
        else
        {
            boneDrives.SetDriveFlags(BoneDrives::NORMAL_ANIM_FOLLOW);
            boneDrives.UpdateDrives(volumeBuffer, invPoseBuffer, driveStrengths[0], driveStrengths[1]);
        }
    }
}

} // namespace OffBoard
} // namespace Mods
