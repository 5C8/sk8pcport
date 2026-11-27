// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The OffBoard parts of sk83_na_m's per-frame Skeleton / player update (see skeleton_frame_offboard.h).
///
/// Sources: the recompiled listing (the sk83_na_m recompilation's generated code, `// insn` comments), Hex-Rays for
/// 0x82E8B640, the Skate 2 PDB (SkeletonCollisionUpdateInfo, SkeletonIK, Skeleton layouts) and the
/// Skate 1 decomp (Skeleton::UpdatePostPhysics 0x82DA9440, UpdatePostPhysics_PostWipeoutCheck 0x82DAEBD8,
/// SkeletonCollision::Update 0x82D9F258 / CalculateIsGroundPlane, SkeletonDrives::Update 0x82DAE6D0,
/// ProcessData 0x82DB3370, PhysicalPlayerHiLOD::Update4_PostEngineAdjust 0x82D38180).
///
/// HOW THE MOD USES THIS (port plan, not compiled yet):
///  - HC1 (one hook line, Update4 of physicalplayer.cpp, the blank line before
///    `GetSkeleton()->UpdatePostPhysics(...)`): in a mod state the mod runs its UpdatePostPhysics (below,
///    on Skate 1's Skeleton through Access) and skips Skate 1's. That one call also clears the feet's
///    on-deck flags; the rest of the post-physics foot IK (the deck push-out) is H56 in Skate 1's
///    PostWipeoutCheck (see UpdatePostPhysics_PostWipeoutCheck).
///  - The two skateboard-offset producers of ProcessData (UpdateOffboardAdjust,
///    UpdateLandingOnSkateboardAdjust) run at the end of H09 (before Skate 1's ProcessData): they only set
///    mSkateboardOffsetTransform + its JustSet / ActiveCount fields, which Skate 1's own
///    UpdateSkateboardOffsetTransform (inside ProcessData) then applies exactly as sk83 does.
///  - GeneralUpdate's drives difference goes into the mod's GeneralUpdate (lane C's OffBoard root updates
///    call GeneralUpdate; Skate 1's own states never run in a mod state).
///  - H20 condition: PPI category == OffBoard, not IsDeckInHand (see Update4_PostEngineAdjust).
#include "skel/skeleton_frame_offboard.h"

#include "physics/physicsutility.h"          // PhysicsUtility::InterpolateMatrix44Affine 0x83100108
#include "util/pointgraph.h"                 // Sk8::PointGraphEval::Evaluate 0x825E0A88

namespace Sk8 {
namespace Physics {

// ---- externals (sk83 addresses; Skate 1 has every one of them except where noted) ---------------
class IPhysical
{
public:
    SK3_VIRTUAL(24) Skateboard *GetSkateboard();
    SK3_VIRTUAL(26) Skeleton *GetSkeleton();
};
class IIsland
{
public:
    SK3_VIRTUAL(15) rw::physics::Simulation *GetSimulation();                 // +0x3C
    SK3_VIRTUAL(24) void *GetCollisions(SkeletonBody *body);                  // +0x60 (eastl::fixed_vector<ContactInfo,16> &)
};
class PhysicsStateBase
{
public:
    SK3_VIRTUAL(10) void UpdatePostPhysics();                                 // +0x28
};
class Wipeout
{
public:
    enum eWipeoutType { kWipeoutBadSkateboard };   // index as in Skate 1; sk83 writes the inline request at +0x2A
    void RegisterWipeoutRequest(eWipeoutType type); // inline in sk83: byte +0x2A = 1, float +0x90 = 0, int +0xC4 += 1
};
class SkateboardController
{
public:
    bool IsDeckInHand() const;                                                // 0x83050820 (state == ANIMATED)
};
class SkeletonDrives;
struct ContactInfo
{
    unsigned char mPad_00[0x10];
    SK3_F(rw::math::vpu::Vector3) normal;                                     // +0x10
    SK3_F(rw::math::vpu::Vector3) pos;                                        // +0x20
};

bool SkeletonBody_IsBadData(SkeletonBody *body);                              // 0x82E7B520 (Skate 1 SkeletonBody::IsBadData)
void SkeletonBody_UpdateVolumesStates(SkeletonBody *body);                    // 0x82E7B988
rw::math::vpu::Matrix44Affine SkateboardBody_GetPosition(SkateboardBody *body, int part);   // 0x8307D170 Body::GetPosition (6 = DECK)
void Skeleton_ResetSkeleton(Skeleton *s);                                     // 0x82E79790
void Skeleton_UpdatePhysicsRecords(Skeleton *s);                              // 0x82E80CE8
void Skeleton_UpdateRecords(Skeleton *s, float dt);                           // 0x82E884D0
void Skeleton_UseSkateboardError(Skeleton *s);                                // 0x82E81D40 (Skate 1 same)
void Skeleton_UpdatePoseBuffer(Skeleton *s);                                  // 0x82E81DC8
void Skeleton_UpdateIKData(Skeleton *s);                                      // 0x82E744E8
bool Skeleton_UpdateHookPositions(Skeleton *s);                               // 0x82E81910
void SkeletonCollision_Update(SkeletonCollision *c, Mods::OffBoard::Skel::SkeletonCollisionUpdateInfo &info);  // 0x82E7F4D8
void SkeletonIK_Update(SkeletonIK *ik);                                       // 0x82E8DE68
void SkeletonIK_DoPostPhysicsFootIK(SkeletonIK *ik, bool wipeOutStarting, const rw::math::vpu::Matrix44Affine &deck);  // 0x82E89A48
void SkeletonIK_DoPostPhysicsHandIK(SkeletonIK *ik, const rw::math::vpu::Matrix44Affine &deck);                      // 0x82E8A0B8
void SkeletonIK_UpdatePostPhysics(SkeletonIK *ik);                            // 0x82E893D8 (head tracking etc.)
void SkeletonDrives_Update(SkeletonDrives *d, rw::math::vpu::Matrix44Affine *volumeBuffer, bool proxyVolumeEnabled);   // 0x82E8D9C8
void SkeletonBody_AddDisplacement(SkeletonBody *b, rw::math::vpu::Vector3 d); // 0x82E8D3C8
/// 0x82E7EB68 SkateboardWobble::Update(SkateboardWobbleAdjust &) + 0x82E6CE48: the deck wobble applied to
/// the deck transform the post-physics IK uses (and Skeleton +0x3F94 / +0x3F98). On-board feature, not
/// decompiled here (no OffBoard test in it); the port keeps Skate 1's equivalent.
void Skeleton_ApplyDeckWobble(Skeleton *s, rw::math::vpu::Matrix44Affine &deck);

extern cVarBoolRef  kDrawSkateboardError;          // 0x833BEB28 Physics_Skeleton
extern cVarBoolRef  kShowGroundPlane;              // 0x833BF880 Physics_Skeleton_Collision
extern cVarFloatRef kSCMaxDistOffBoard;            // 0x833BED9C Physics_Skeleton_Collision "GroundPlane max OB" (0.3, 0, 1)
extern cVarFloatRef kOffboardDriveScalar;          // 0x833BEB70 Animation_Locomotion_Collision "OB Drive Scalar" (2.0, 1, 10)
extern cVarFloatRef kLandingAdjustFramesToBlendAwayOffset;   // 0x833BF1F4 Physics_Skeleton (15, 1, 30); Skate 1 has it
extern cVarBoolRef  kbLOD_ShowLandingAdjust;       // 0x833BEA64 Physics_States_LandingOnDeck
extern cVarBoolRef  kbLOD_NegateY;                 // 0x833BF2B8 Physics_States_LandingOnDeck "NegateY" (default 1)
extern cVarBoolRef  kUpdatePoseBuffer;             // 0x833BED98 (name by Skate 1 role; not in census/sk83_cvars.tsv)
extern cVarBoolRef  kUpdatePoseBufferOff_833BEAF8; // 0x833BEAF8 (unnamed; UpdatePoseBuffer runs only while it is false)

} // namespace Physics
} // namespace Sk8

namespace Mods {
namespace OffBoard {
namespace Skel {

using namespace Sk8::Physics;
using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;
using rw::math::vpu::Matrix44Affine;

// =================================================================================================
// PhysicalPlayerHiLOD::Update4_PostEngineAdjust (reference; the mod does not replace it)
// =================================================================================================

/// 0x8309BB58 (sk83_na_m)   sk82: 0x82E01C78   Skate 1: 0x82D38180
/// STATUS: draft (reference only: written to settle H20 and HC1; the port keeps Skate 1's function)
///
///   EndSkeletonLineTests();                                              // 0x83098CA8 (lane B2 / H09 scope)
///   if (GetSkateboard()->UpdatePostPhysics() == eSKATEBOARD_BADACCELERATION   // 0x82EB7EE0, returns 1
///       && mProcessedPhysIn->mPhysicsCategory != PHYSICS_CATEGORY_OFFBOARD)    // PPI +0x9B0 != 500  <-- H20
///       mWipeout->RegisterWipeoutRequest(kWipeoutBadSkateboard);         // inline: +0x2A = 1, +0x90 = 0, ++(+0xC4)
///   bool requestPartialRagdoll = false;                                  // <-- new Skeleton argument (HC1)
///   if (mSkateboardController->IsDeckInHand()                            // +0x728, 0x83050820
///       && mSkateboard->GetSkateboardBody()->numPartsInContact != 0)     // +0x748 vslot 1, byte +0x364
///       requestPartialRagdoll = true;
///   GetSkeleton()->UpdatePostPhysics(mProcessedPhysIn->mTimeDelta, requestPartialRagdoll);   // 0x82E8B340
///   mPhysicsState->UpdatePostPhysics();                                   // +0x6F8 vslot 10
///   const bool wipeout = IsWipeoutRequested();                            // 0x8309AF68
///   GetSkeleton()->UpdatePostPhysics_PostWipeoutCheck(mProcessedPhysIn->mTimeDelta, wipeout);  // 0x82E8B640
///
/// No Make*Bad test cvars in sk83 (compiled out). Skate 1's Update4 is otherwise the same sequence.
/// Note: Skateboard::UpdatePostPhysics itself (0x82EB7EE0) still resets the board (TeleportReset to
/// PPI mEffectiveTransform + zero velocity) on a bad acceleration off board; it skips the whole
/// HasAcceleratedStrangely test only while Skateboard +0x102 ("board animation enabled": set by
/// EnableBoardAnimation 0x82EABD30 / EnableBoardAnimationSoft, cleared by DisableBoardAnimation and
/// TeleportReset) is set. Skate 1 has no such flag (its EnableBoardAnimation does not exist).

/// sk83 0x8309BBCC..0x8309BC04 (inside Update4): the new second argument of Skeleton::UpdatePostPhysics.
/// STATUS: draft
bool RequestPartialRagdoll(SkateboardController &controller, Skateboard &skateboard)
{
    if (!controller.IsDeckInHand())
        return false;
    return SkelFrame::NumPartsInContact(*skateboard.GetSkateboardBody()) != 0;
}

// =================================================================================================
// Skeleton::UpdatePostPhysics
// =================================================================================================

/// 0x82E8B340 (sk83_na_m)   sk82: 0x82B575D0   Skate 1: 0x82DA9440 (UpdatePostPhysics(float))
/// STATUS: draft
///
/// Skate 1 does the collision part through SkeletonBody::UpdatePostPhysics(time, groundPos, groundNormal,
/// systemVelocity, isDangerZone, isAISkater) -> SkeletonCollision::Update(9 arguments). sk83 (and Skate 2)
/// fill a SkeletonCollisionUpdateInfo instead, with four more fields; three of them are OffBoard:
/// mIsOffboard, mIsOffboardAir, mRequestPartialRagdoll. Off board the ground position / normal also come
/// from the next-step data of the PPI (when valid), not from the board's ground.
void UpdatePostPhysics(Skeleton &skeleton, float dt, bool requestPartialRagdoll)
{
    SkeletonBody *body = skeleton.mSkeletonBody;

    if (SkeletonBody_IsBadData(body))
    {
        Skeleton_ResetSkeleton(&skeleton);
        SkeletonIK &ik = *skeleton.mSkeletonIK;
        for (int i = 0; i < 4; ++i)
        {
            SkelFrame::IKBlendValue(ik)[i] = 0.0f;
            SkelFrame::IKMode(ik)[i] = 0;
            SkelFrame::IKExternalBlendValue(ik)[i] = 0.0f;
        }
        SkelFrame::DoIK(ik) = false;    // binary quirk, kept: stores false, reloads the pointer, stores true
        SkelFrame::DoIK(ik) = true;
        SkelFrame::WantRespawn(skeleton) = true;
    }

    // The skateboard's position error against the prediction (Skate 1 same).
    const Matrix44Affine deck = SkateboardBody_GetPosition(skeleton.mPhysical->GetSkateboard()->GetSkateboardBody(), 6);
    SkelFrame::SkateboardError(skeleton) = deck.GetW() - skeleton.mPredictedBoardPos;
    if (kDrawSkateboardError)
    {
        // PhysicsUtility::DebugDrawVector("skateboard pos error", error, 700, 600, 1): empty in sk83_na_m (0x831F4B98)
    }

    Skeleton_UpdatePhysicsRecords(&skeleton);

    const ProcessedPhysIn *ppi = skeleton.mProcessedPhysIn;

    // In the air the body follows the hips; otherwise the skateboard (Skate 1 same; off board this is the
    // velocity of the held / dropped / thrown board, used only by the on-board relative-velocity branch).
    const Vector3 systemVelocity = (ppi->mPhysicsState == kState_KnownAir) ? SkelFrame::HipsVelocity(skeleton)
                                                                          : SkelFrame::SkateboardVelocity(skeleton);

    IIsland *island = skeleton.mPhysicsIsland;
    void *contacts = island->GetCollisions(body);
    rw::physics::Simulation *sim = island->GetSimulation();

    SkeletonCollisionUpdateInfo info;
    info.mSim = sim;
    info.mContactSpyList = contacts;
    // sk83 (pushing, phase 2): the grabbed object's rigid body is ignored. PPI +0x808 bit 0x40 / +0x818 lie in
    // mGrabSpline (+0x740); names not identified.
    {
        const unsigned char grabFlags = SkelFrame::At<unsigned char>(const_cast<ProcessedPhysIn *>(ppi), 0x808);
        const rw::physics::RigidBody *grabBody = SkelFrame::At<const rw::physics::RigidBody *>(const_cast<ProcessedPhysIn *>(ppi), 0x818);
        if ((grabFlags & 0x40) && grabBody != NULL)
            info.mIgnoreRigidBody = grabBody;
    }

    const int state = ppi->mPhysicsState;
    const int category = ppi->mPhysicsCategory;
    info.mGroundPos = (state == kState_Boneless || state == kState_FootPlant) ? SkelFrame::GroundPos(*const_cast<ProcessedPhysIn *>(ppi))
                                                                              : ppi->mGroundPosAllStates;
    info.mGroundNormal = SkelFrame::At<Vector3>(skeleton.mReckoning, 0x4C0);      // Reckoning ground normal (Skate 1 mReckoning->GetGroundNormal())
    info.mSystemVelocity = systemVelocity;
    info.mCOMVelocity = SkelFrame::CentreOfMassVel(skeleton);
    info.mTime = dt;
    info.mIsRagDoll = SkelFrame::IsRagDoll(*body);
    info.mIsDangerZone = ppi->GetFlag(kPPI_W1_AnimationDangerZone);
    info.mIsAISkater = ppi->GetFlag(kPPI_W1_IsAIPathFollowing);

    // ---- OffBoard ----
    info.mIsOffboard = (category == kCategory_OffBoard) && state != kState_BipedAir && state != kState_LandingOnDeck;
    info.mIsOffboardAir = (state == kState_BipedAir) || (state == kState_LandingOnDeck);
    info.mIsDoingGroundTrick = (category == kCategory_GroundTrick);
    info.mRequestPartialRagdoll = requestPartialRagdoll;
    if (info.mIsOffboard && ppi->GetFlag(kPPI_mOB_NextStepPosValid))
    {
        // walking: the ground plane is the next step (Biped / OffboardGroundAnalyzer data, H09 step 7)
        info.mGroundPos = ppi->mOB_NextStepPos;                                            // PPI +0x370
        info.mGroundNormal = SkelFrame::OB_NextStepNormal(*const_cast<ProcessedPhysIn *>(ppi));   // PPI +0x380
    }

    SkeletonCollision_Update(body->mSkeletonCollision, info);
    SkeletonBody_UpdateVolumesStates(body);     // Skate 1: the hat-collision toggle in SkeletonBody::UpdatePostPhysics
    Skeleton_UpdateRecords(&skeleton, dt);
}

// =================================================================================================
// SkeletonCollision
// =================================================================================================

/// 0x82E71850 (sk83_na_m)   Skate 1: CalculateIsGroundPlane(ContactInfo &, const Vector3 &, const Vector3 &)
/// STATUS: draft
///
/// sk83 adds `isOffboard`: off board the plane is thicker (kSCMaxDistOffBoard, 0.3) and the normal-angle
/// test is skipped, so the walking feet's contacts with steps / slopes are not collisions.
/// The distance is signed in sk83 (vmsum3fp, no vandc on it; only the normal dot is made absolute), so
/// contacts below the plane always count as ground. Skate 1's decomp takes Abs of both: check the Skate 1
/// binary before porting this detail; for the off-board branch use the sk83 form.
bool CalculateIsGroundPlane(const ContactInfo &contactInfo, const Vector3 &groundPos, const Vector3 &groundNormal, bool isOffboard)
{
    const Attrib::Gen::physics_collision &attribs = *TheGlobalAttributeCollection::Get().physics_collision_default;   // +0x108

    const float maxDist = isOffboard ? static_cast<float>(kSCMaxDistOffBoard) : attribs.GroundPlaneMaxDist();
    const float cn = rw::math::vpu::Abs(rw::math::vpu::Dot(contactInfo.normal, groundNormal));
    const float dist = rw::math::vpu::Dot(groundNormal, contactInfo.pos - groundPos);

    bool isGroundPlane = false;
    if (dist < maxDist)
    {
        if (isOffboard || cn > attribs.GroundPlaneMaxAngle())
            isGroundPlane = true;
    }

    if (kShowGroundPlane)
    {
        // debug draw + prints (empty in sk83_na_m, the TheDebugOverlay::Get() asserts remain)
    }
    return isGroundPlane;
}

/// SkeletonCollision::Update 0x82E7F4D8 (1020 insns; sk82 0x82B4B8F0; Skate 1 0x82D9F258), OffBoard
/// fragments. The rest of sk83's Update is reworked on-board code (ragdoll relative velocity, mass
/// terms, fence impalement) that the port does not take: the mod copies Skate 1's Update and inserts
/// these four pieces.
/// STATUS: draft

/// Insert after UpdateSpecificBodyParts(), before the contact loop (sk83 0x82E7F840..0x82E7F858).
/// A held board touching something restarts the collision timer, so the drive strength fades this frame
/// and the arm goes partial ragdoll (SkeletonDrives::Update).
void UpdateCollision_StartOfFrame(SkeletonCollision &collision, const SkeletonCollisionUpdateInfo &info, float collisionEffectTime)
{
    SkelFrame::HookToHipsContact(collision) = false;      // 0x82E7F6D8 (with the other per-frame clears)
    if (info.mRequestPartialRagdoll)
        SkelFrame::CollisionTimer(collision) = collisionEffectTime;   // physics_skeleton_default CollisionEffectTime
}

/// Replaces Skate 1's `if (!isDangerZone) isGroundPlane = CalculateIsGroundPlane(c, groundPos, groundNormal);`
/// inside `if (!isRagDoll)` (sk83 0x82E7FA7C..0x82E7FAC4).
bool UpdateCollision_IsGroundPlane(const ContactInfo &contactInfo, const SkeletonCollisionUpdateInfo &info)
{
    if (info.mIsDangerZone && !info.mIsDoingGroundTrick)
        return false;
    return CalculateIsGroundPlane(contactInfo, info.mGroundPos, info.mGroundNormal, info.mIsOffboard);
}

/// Replaces Skate 1's part velocity used for the contact's relative velocity (non-ragdoll branch,
/// sk83 0x82E7FF6C..0x82E7FFCC):
///   Skate 1 / sk83 on board: the part velocity along the system's direction, no faster than the system;
///   sk83 off board (walking or in the air): the centre of mass velocity with y = 0.
/// Without this, a dropped / free board (system velocity ~0) clamps every part velocity to 0 off board,
/// so contact speeds come out as the other body's speed only (no wipeout on running into a wall).
Vector3 UpdateCollision_PartVelocity(const Vector3 &partVelocity, const Vector3 &systemVelDir, float systemSpeed,
                                     const SkeletonCollisionUpdateInfo &info)
{
    if (info.mIsOffboard || info.mIsOffboardAir)
    {
        Vector3 v = info.mCOMVelocity;
        v.Y() = 0.0f;
        return v;
    }
    const Vector3 along = systemVelDir * rw::math::vpu::Dot(partVelocity, systemVelDir);
    return PhysicsUtility::ClampVectorWithinMaxLength(along, systemSpeed);    // 0x82E6CF88
}

/// Append at the end of each counted contact, after mCompliant / mNonCompliantJustCollided are set
/// (sk83 0x82E803C0..0x82E803E0).
void UpdateCollision_EndOfContact(SkeletonCollision &collision, const SkeletonCollisionUpdateInfo &info)
{
    SkelFrame::HookToHipsContact(collision) = SkelFrame::CompliantJustCollided(collision) || info.mIsOffboard;
}

// =================================================================================================
// Skeleton::UpdatePostPhysics_PostWipeoutCheck
// =================================================================================================

/// 0x82E8B640 (sk83_na_m)   sk82: 0x82B578B8   Skate 1: 0x82DAEBD8
/// STATUS: draft (the deck wobble block is an external, see Skeleton_ApplyDeckWobble)
///
/// The OffBoard difference: no post-physics foot IK in the OffBoard category (Skate 1 runs it whenever
/// the skater is not in the air, which a mod state never is, so it would pull the walking feet onto the
/// physics deck wherever the board is). Port without a second hook: the mod's UpdatePostPhysics (HC1,
/// earlier in the same Update4) clears Skate 1's mIKPartOnDeck[IK_BONE_FOOT_LEFT / RIGHT]; Skate 1's
/// DoPostPhysicsFootIK only moves a foot whose mIKPartOnDeck is set, mIKPartOnDeck has no other reader
/// (DoPostPhysicsHandIK reads the hand entries only, in the air), and IKCalculateInitialPartTransforms
/// recomputes it every frame.
void UpdatePostPhysics_PostWipeoutCheck(Skeleton &skeleton, float dt, bool wipeOutStarting)
{
    const ProcessedPhysIn *ppi = skeleton.mProcessedPhysIn;
    (void)dt;

    if (!wipeOutStarting && !ppi->GetFlag(kPPI_mIsWipingOut))
        Skeleton_UseSkateboardError(&skeleton);

    const int state = ppi->mPhysicsState;
    const bool inAir = (state == kState_KnownAir) || (state == kState_PhysicsAir);
    const bool isOffboard = (ppi->mPhysicsCategory == kCategory_OffBoard);
    SkateboardBody *board = skeleton.mPhysical->GetSkateboard()->GetSkateboardBody();
    const bool skateboardColliding = SkelFrame::NumPartsInContact(*board) != 0;
    const bool teleporting = (state == kState_Teleporting);

    Matrix44Affine deck = SkateboardBody_GetPosition(board, 6);
    Skeleton_ApplyDeckWobble(&skeleton, deck);      // 0x82E7EB68 + 0x82E6CE48 (on board feature)

    if (!teleporting)
    {
        if ((!inAir || skateboardColliding) && !isOffboard)
            SkeletonIK_DoPostPhysicsFootIK(skeleton.mSkeletonIK, wipeOutStarting, deck);
        if (inAir && skateboardColliding)
            SkeletonIK_DoPostPhysicsHandIK(skeleton.mSkeletonIK, deck);
    }

    SkeletonIK_UpdatePostPhysics(skeleton.mSkeletonIK);   // Skate 1: the head tracking block

    if (kUpdatePoseBuffer && !kUpdatePoseBufferOff_833BEAF8)
        Skeleton_UpdatePoseBuffer(&skeleton);
}

// =================================================================================================
// Skeleton::ProcessData: the OffBoard producers of the skateboard offset
// =================================================================================================

/// 0x82E70400 (sk83_na_m) SkeletonIK, name chosen (called only by UpdateOffboardAdjust)
/// STATUS: draft
///
/// The animated hand bone relative to its "_Reparented" IK target bone (the hand as parented to the
/// board in the animation). Applied to the animated board root it moves the board so that its hand
/// point sits on the real animated hand.
Matrix44Affine GetIKBoneToTargetTransform(SkeletonIK &ik, const Matrix44Affine *poseBuffer, bool leftHand)
{
    const int i = leftHand ? 2 : 3;     // IK_BONE_HAND_LEFT / IK_BONE_HAND_RIGHT (cntlzw form: (flag == 0) + 2)
    const Matrix44Affine &target = poseBuffer[SkelFrame::IKTargetBoneIds(ik)[i]];
    const Matrix44Affine &bone = poseBuffer[SkelFrame::IKBoneIds(ik)[i]];
    // vmrghw / vmrglw transpose of target's 3x3 and -target.w: InverseOfMatrixWithOrthonormal3x3, then the
    // row-vector product (separate vmulfp + vmaddfp: not fused across the first term).
    return rw::math::vpu::Mult(rw::math::vpu::InverseOfMatrixWithOrthonormal3x3(target), bone);
}

/// 0x82E805D0 (sk83_na_m)   no Skate 1 / Skate 2 counterpart (sk83 new; toml name)
/// STATUS: draft
///
/// Off board (category 500, not LandingOnDeck) the animated board follows the animated hand that holds
/// it: hand = left when the animation is mirrored (SkateboardController::HoldSkateboard uses the same
/// rule). Same pattern as Skate 1's UpdateGrindAirAdjust: SetSkateboardOffsetTransform(adjust) +
/// SetSkateboardOffsetY(adjust.w.y, kLandingAdjustFramesToBlendAwayOffset), both inline.
/// Runs every frame, so JustSet keeps the offset at full strength (no blend-out) while off board.
void UpdateOffboardAdjust(Skeleton &skeleton)
{
    const ProcessedPhysIn *ppi = skeleton.mProcessedPhysIn;
    if (ppi->mPhysicsCategory != kCategory_OffBoard || ppi->mPhysicsState == kState_LandingOnDeck)
        return;

    const Matrix44Affine *poseBuffer = *reinterpret_cast<Matrix44Affine *const *>(skeleton.mAnimOutPhysIn);   // AnimOutPhysIn::poseBuffer (+0)
    const Matrix44Affine adjust = GetIKBoneToTargetTransform(*skeleton.mSkeletonIK, poseBuffer, ppi->GetFlag(kPPI_mAnimIsMirrored));

    // SetSkateboardOffsetTransform(adjust)
    SkelFrame::SkateboardOffsetTransform(skeleton) = adjust;
    SkelFrame::SkateboardOffsetTransformJustSet(skeleton) = true;
    SkelFrame::SkateboardOffsetTransformActiveCount(skeleton) = kLandingAdjustFramesToBlendAwayOffset;
    // SetSkateboardOffsetY(adjust.GetW().GetY(), kLandingAdjustFramesToBlendAwayOffset)
    SkelFrame::SkateboardOffsetTransform(skeleton).GetW().SetY(adjust.GetW().GetY());
    SkelFrame::SkateboardOffsetTransformYPosJustSet(skeleton) = true;
    SkelFrame::SkateboardOffsetTransformYPosActiveCount(skeleton) = kLandingAdjustFramesToBlendAwayOffset;
}

/// 0x82E747D8 (sk83_na_m)   no Skate 1 / Skate 2 counterpart (sk83 new; toml name)
/// STATUS: draft
///
/// While the skater falls (centre of mass moving down) towards the board he can land on (ProcessData
/// calls it while kPPI_mOB_CanLandOnSkateboard and not yet kPPI_mOB_OnDeck), the animated board blends
/// towards the physics deck: the target is the deck's rotation in animation space with the position
/// "anim board + deck offset (xz)", lifted to the deck when the deck is higher; the blend comes from
/// physics_animation LandingOnDeckBLendVsTime (layout +0x60, graph8) of the time to land. The offset
/// is skipped for a landing facing backwards (kPPI_W3_LandOnSkateboardFlipBoard).
void UpdateLandingOnSkateboardAdjust(Skeleton &skeleton)
{
    const VecFloat zero(0.0f);
    if (!(zero > VecFloat(SkelFrame::CentreOfMassVel(skeleton).GetY())))     // vcmpgtfp. 0 > com vel y (all lanes)
        return;

    ProcessedPhysIn &ppi = *const_cast<ProcessedPhysIn *>(skeleton.mProcessedPhysIn);
    if (ppi.GetFlag(kPPI_W3_LandOnSkateboardFlipBoard))
        return;

    const float timeToLand = SkelFrame::OB_TimeToLand(ppi);
    const Matrix44Affine animBoard = skeleton.AnimVolumesPoseBuffer()[0];     // mAnimVolumesPoseBuffer[PART_SKATEBOARD_ROOT] (+0x3150)

    // the physics deck in animation space (rows combined with separate vmulfp then vmaddfp)
    Matrix44Affine target = rw::math::vpu::Mult(ppi.mDeckTransform, skeleton.mWorldToAnimTransform);

    // the deck offset in animation space, horizontal only; lifted to the deck when the deck is above the anim board
    Vector3 offset = rw::math::vpu::TransformVector(SkelFrame::OB_DeckOffset(ppi), skeleton.mWorldToAnimTransform);
    offset.Y() = 0.0f;
    const VecFloat animBoardY = animBoard.GetW().GetY();
    const VecFloat deckY = target.GetW().GetY();
    if (deckY > animBoardY)                                                    // vcmpgtfp. on the splats
        offset.Y() = deckY - animBoardY;
    target.SetW(animBoard.GetW() + offset);

    const Sk8::PointGraphData8 &blendGraph = SkelFrame::At<Sk8::PointGraphData8>(const_cast<void *>(SkelFrame::PhysicsAnimAttribsLayout(skeleton)), 0x60);
    const float blend = Sk8::PointGraphEval::Evaluate(8, blendGraph.x, blendGraph.y, timeToLand);   // 0x825E0A88 (x at +0x10, y at +0x30 of the graph8)

    const Matrix44Affine blended = PhysicsUtility::InterpolateMatrix44Affine(animBoard, target, VecFloat(blend));
    Matrix44Affine adjust = rw::math::vpu::Mult(rw::math::vpu::InverseOfMatrixWithOrthonormal3x3(animBoard), blended);

    if (kbLOD_ShowLandingAdjust)
    {
        // debug prints "blend=%f" at (600, 300) / (700, 300): empty in sk83_na_m
    }

    const float adjustY = adjust.GetW().GetY();
    // VECFLOAT_MINUSONE 0x8337D590 or splat(1.0f) 0x8337D410 (runtime init 0x8324F5E0), times the height
    const float sign = kbLOD_NegateY ? -1.0f : 1.0f;

    Vector3 w = adjust.GetW();
    w.Y() = 0.0f;
    adjust.SetW(w);
    // SetSkateboardOffsetTransform(adjust with w.y = 0)
    SkelFrame::SkateboardOffsetTransform(skeleton) = adjust;
    SkelFrame::SkateboardOffsetTransformJustSet(skeleton) = true;
    SkelFrame::SkateboardOffsetTransformActiveCount(skeleton) = kLandingAdjustFramesToBlendAwayOffset;
    // SetSkateboardOffsetY(sign * adjust.w.y, kLandingAdjustFramesToBlendAwayOffset)
    SkelFrame::SkateboardOffsetTransform(skeleton).GetW().SetY(sign * adjustY);
    SkelFrame::SkateboardOffsetTransformYPosJustSet(skeleton) = true;
    SkelFrame::SkateboardOffsetTransformYPosActiveCount(skeleton) = kLandingAdjustFramesToBlendAwayOffset;
}

/// 0x82E94200 Skeleton::ProcessData (sk83_na_m 427 insns; sk82 0x82B5ECC8; Skate 1 0x82DB3370), the
/// OffBoard fragment that replaces Skate 1's `UpdateGrindAirAdjust();` (0x82E946D8..0x82E94718):
///     SkeletonIK::CalculateTargetTransforms(poseBuffer);        // Skate 1 CalculateIKTargetTransforms
///     UpdateOffboardAdjust();
///     if (ppi.mOB_CanLandOnSkateboard) { if (!ppi.mOB_OnDeck) UpdateLandingOnSkateboardAdjust(); }
///     else UpdateGrindAirAdjust(processedPhysIn);
///     UpdateLandingAdjust(); UpdateSkateboardOffsetTransform();  // as Skate 1
/// STATUS: draft
///
/// Port (no ProcessData hook): call this at the end of H09. Both producers read only data that is
/// already this frame's at H09 (the AnimOutPhysIn pose buffer, the PPI OffBoard block written by H09,
/// mWorldToAnimTransform, last frame's mCentreOfMassVel). UpdateLandingOnSkateboardAdjust's anim board
/// (mAnimVolumesPoseBuffer[0], filled by ProcessData later) is computed the same way ProcessData will:
/// Mult(GetBoneToVolumeTransform(PART_SKATEBOARD_ROOT), poseBuffer[GetBoneId(PART_SKATEBOARD_ROOT)]).
/// Residual difference: Skate 1's UpdateGrindAirAdjust still runs while mOB_CanLandOnSkateboard (sk83
/// skips it); it only overrides the offset while a grind air adjustment is active, which a mod state does
/// not start.
void ProcessData_SkateboardOffsetProducers(Skeleton &skeleton, ProcessedPhysIn *processedPhysIn)
{
    UpdateOffboardAdjust(skeleton);
    if (processedPhysIn->GetFlag(kPPI_mOB_CanLandOnSkateboard))
    {
        if (!processedPhysIn->GetFlag(kPPI_mOB_OnDeck))
            UpdateLandingOnSkateboardAdjust(skeleton);
    }
}

/// 0x82E94200 Skeleton::ProcessData, fragment 0x82E947F8..0x82E94824 (Skate 1:
/// `mIsSkeletonInCollision = IsSkeletonInCollision(); if (IsSkeletonInCollision()) mCollisionHookToHips = mHookToHips;`)
/// sk83 sets the PPI flag from mCompliantJustCollided as Skate 1 does, but copies the hook-to-hips offset
/// whenever HookToHipsContact is set, i.e. off board on any counted contact.
/// STATUS: draft
///
/// Port: the only reader of PPI mCollisionHookToHips off board is OffBoardPushing (phase 2, lane D,
/// offboard_pushing.cpp:549); lane C's root updates read the Skeleton member (mCollisionDisplacement =
/// mHookToHips) directly. So phase 1 needs nothing; phase 2 makes the Pushing port read
/// `HookToHipsContact ? mHookToHips : <PPI value>` or calls this from its Update.
void ProcessData_CollisionHookToHips(Skeleton &skeleton, ProcessedPhysIn *processedPhysIn)
{
    SkeletonCollision &collision = *skeleton.mSkeletonBody->mSkeletonCollision;
    processedPhysIn->PutFlag(kPPI_mIsSkeletonInCollision, SkelFrame::CompliantJustCollided(collision));
    if (SkelFrame::HookToHipsContact(collision))
        processedPhysIn->mCollisionHookToHips = SkelFrame::HookToHips(skeleton);
}

// =================================================================================================
// Skeleton::GeneralUpdate / SkeletonDrives::Update
// =================================================================================================

/// 0x82E90768 Skeleton::GeneralUpdate (sk83_na_m 114 insns; sk82 0x82B5BA88; Skate 1 0x82DAEEC0)
/// STATUS: draft (reference; the OffBoard difference is the drives' proxy argument)
///
///   if (!UpdateHookPositions()) { ResetSkeleton(); if (state != 0 && state != 702) mWantRespawn = true; }
///   if (state != 702) { UpdateIKData(); mSkeletonIK->Update(); }
///   mSkeletonDrives->Update(mAnimVolumesPoseBuffer, mSkeletonProxyVolumeEnabled);   // <-- OffBoard
///   mSkeletonBody->AddDisplacement((0, -PPI +0xA34, 0) * 0.5 * (1/60) * (1/60));   // gravity removal (on board too;
///                                                                                    // the code before UpdateHookPositions not read here)
///
/// Port: lane C's OffBoard root updates (UpdateOffBoard / UpdateOffBoardAir / UpdateLandingOnDeck /
/// UpdateOffBoardPushing) call GeneralUpdate. The mod's GeneralUpdate = Skate 1's GeneralUpdate with
/// Skate 1's SkeletonDrives::Update loop changed by the two functions below while
/// SkeletonExt::mSkeletonProxyVolumeEnabled is set (Skate 1 has no such member; set by lane C's SetOffBoardCollision /
/// CollideWithWorldOnlyOffboard, i.e. walking / pushing; cleared by SetOffBoardAirCollision, DisableProxyVolume
/// and lane B2's collision setters, so in the air and on board the drives behave as in Skate 1).

/// 0x82E8D9C8 SkeletonDrives::Update(Matrix44Affine *, bool proxyVolumeEnabled), fragment 0x82E8DB34..0x82E8DC48.
/// STATUS: draft
///
/// Skate 1's loop: while the collision drive strength fades (generalDriveStrength < 1) every part
/// 1..22 takes the PARTIAL_RAGDOLL strength. sk83 builds a per-part mask on the stack: with the proxy
/// volume on, only parts 1..5 and 7..9 (neck1, neck, both hands / forearms / arms; not the shoulders, spine
/// or legs) do; the others stay NORMAL_ANIM_FOLLOW with the normal strengths. Without the proxy every
/// part does (Skate 1 behaviour).
bool DrivesPartTakesCollisionStrength(int partIdx, bool proxyVolumeEnabled)
{
    // stack masks: +0x50..+0x67 (proxy) = 1,1,1,1,1,1,0,1,1,1, then 0 x14; +0x70..+0x87 = 1 x24
    static const unsigned char kProxyMask[24] = { 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    return proxyVolumeEnabled ? (kProxyMask[partIdx] != 0) : true;
}

/// The PARTIAL_RAGDOLL strengths (Skate 1: ((1 - c) * g + c) * DriveStrength*) are multiplied by
/// kOffboardDriveScalar (2.0) with the proxy on, by 1.0f otherwise (fmadds, then fmuls by the scalar,
/// then fmuls by the attribute strength: the scalar is applied before the attribute).
float DrivesCollisionStrengthScale(bool proxyVolumeEnabled)
{
    return proxyVolumeEnabled ? static_cast<float>(kOffboardDriveScalar) : 1.0f;
}

} // namespace Skel
} // namespace OffBoard
} // namespace Mods
