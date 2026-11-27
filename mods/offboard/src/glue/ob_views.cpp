// glue/ob_views.cpp - the sk83 views (proxies) of Skate 1's Skeleton / SkeletonBody / SkeletonCollision / Skateboard /
// SkateboardBody / Wipeout: binding, the methods the decomp calls but did not decompile (forwarded to Skate 1, or
// written from the sk83 listing where Skate 1 lacks them), and the per-player lifetime (glue/ob_views.h).

#include "sk8pc/log.h"
#include <stdlib.h>
#include "glue/ob_views.h"

#include "glue/access.h"
#include "glue/worldquery.h"
#include "physics/physicalplayer.h"
#include "physics/skeleton/physicsskeletonstate.h"
#include "physics/skeleton/physicsskeletoncollision.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/states/iphysicsstate.h"
#include "util/globalattributecollection.h"
#include "generated/attribsys/classes/physics.h"
#include "generated/attribsys/classes/physics_wipeout.h"
#include "generated/attribsys/classes/offboard_ext_physics_wipeout.h"
#include "scaffold/util/singletonholder.h"
#include "scaffold/core/confman/consolevar.h"
#include "sk3_cvar.h"

#include <string.h>
#include <stdlib.h>

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollectionOB;

using rw::math::vpu::Matrix44Affine;
using rw::math::vpu::Vector3;

namespace {

/// Skate 1 SkeletonState's layout (physics/skeleton/physicsskeletonstate.h, private members, no friend line): the
/// proxies bind references to its anim record, physics centre of mass and anim centre of mass. Checked by size.
struct SkeletonStateLayout
{
    Attrib::Gen::physics mAttributes;
    Matrix44Affine mAnimPoseBuffer[24];                 // AnimRecord::mPoseBuffer
    Matrix44Affine mPhysTransform[24];                  // PhysRecord
    Vector3 mPhysPosition[24];
    Vector3 mPhysVelocity[24];
    Vector3 mPhysVelocityDelta[24];
    Vector3 mPhysCentreOfMass;
    Vector3 mCentreOfMassAnim;
    Vector3 mComToDeckWorldAnimDelta;
    Vector3 mComToDeckWorldAnim;
    float mPartMass[24];
    float mFractionalPartMass[24];
    Vector3 mLinearError[24];
    float mTotalMass;
    float mTimeDelta;
    float mResetScalar;
};
static_assert(sizeof(SkeletonStateLayout) == sizeof(::Sk8::Physics::SkeletonState),
              "glue/ob_views.cpp: Skate 1 SkeletonState layout changed (SkeletonStateLayout)");

SkeletonStateLayout &StateLayout(::Sk8::Physics::SkeletonState &s)
{
    return *reinterpret_cast<SkeletonStateLayout *>(&s);
}

/// Skate 1 SkeletonCollision's layout (private members, no friend line; DidHitVehicle is declared but has no body in
/// Skate 1): the proxy reads mHitVehicle. Checked by size.
struct SkeletonCollisionLayout
{
    ::Sk8::Physics::SkeletonCollision::NormalInfo mNormalInfo[20];
    float mTimeSinceCollision[24];
    float mPriority[24];
    float mContactStress[24];
    bool mJustCollided[24];
    bool mIsCompliant[24];
    float mContactForce[8];
    float mContactFrictionForce[8];
    float mSlideSpeed[8];
    pegasus::tAudioSurfaceType mAudioSurfaceType[8];
    Vector3 mContactNormal[8];
    Vector3 mMostVerticalContactNormal;
    Vector3 mMostVerticalToeContactNormal;
    ::Sk8::Physics::SkeletonData::PartIndex mContactBone[8];
    bool mIsBroken[8];
    ::Sk8::Physics::eSkeletonDamageLevel mDamageLevel[24];
    ::Sk8::Physics::SpecificBodyParts mSpecificBodyParts;
    ::Sk8::Physics::SkeletonState *mSkeletonState;   // a reference in Skate 1
    ::Sk8::Physics::SkeletonBody *mSkeletonBody;
    float mCollisionTimer;
    float mDriveStrength;
    float mCollisionPriority;
    float mContactForceTotalDuringWipeout;
    float mSlideForceTotalDuringWipeout;
    float mTimeInWipeout;
    float mSkaterContact;
    float mVehicleContact;
    float mPedestrianContact;
    bool mUnrideableContact;
    bool mNonCompliantJustCollided;
    bool mCompliantJustCollided;
    bool mCompliantActive;
    bool mHitVehicle;
    bool mIsWipingOut;
    bool mOpposingContacts;
    int mNumNormals;
};
static_assert(sizeof(SkeletonCollisionLayout) == sizeof(::Sk8::Physics::SkeletonCollision),
              "glue/ob_views.cpp: Skate 1 SkeletonCollision layout changed (SkeletonCollisionLayout)");

/// rw DriveDynamics::Params (private members: spring, damping, strength, type), the sk83 +0x3C0..+0x3CC block.
struct DriveParamsLayout
{
    float spring;
    float damping;
    float strength;
    int type;
};
static_assert(sizeof(DriveParamsLayout) == sizeof(rw::physics::DriveDynamics::Params), "DriveDynamics::Params layout");

DriveParamsLayout &LinearParams(::Sk8::Physics::SkateboardBody &b)
{
    return *reinterpret_cast<DriveParamsLayout *>(&Mods::OffBoard::Access::BoardDriveDynamics(b).LinearParams());
}

} // namespace

namespace Sk8 {
namespace OB {
namespace Physics {

// ---- collision groups ----------------------------------------------------------------------------------------------

unsigned int MapCollisionGroup(int g)
{
    // Evidence (sk83 listing vs Skate 1 source): sk83 SkeletonBody::SetUpRagdoll 0x82E84260 writes 6 where Skate 1's
    // writes GR_SKELETON_RAGDOLL (7); sk83 SetUpAirCollision 0x82E846E0 / SetUpGroundCollision 0x82E84778 write 5 where
    // Skate 1's skeleton assembly is GR_SKELETON (6); 3 (world only) and 4 (skateboard) are used identically.
    switch (g)
    {
    case 0: return ::Sk8::Physics::GR_DEFAULT;
    case 1: return ::Sk8::Physics::GR_NO_COLLISION;
    case 2: return ::Sk8::Physics::GR_SKATEBOARD_COLLIDE_WITH_WORLD_ONLY;
    case 3: return ::Sk8::Physics::GR_SKELETON_COLLIDE_WITH_WORLD_ONLY;
    case 4: return ::Sk8::Physics::GR_SKATEBOARD;
    case 5: return ::Sk8::Physics::GR_SKELETON;               // sk83 skeleton / off-board body
    case 6: return ::Sk8::Physics::GR_SKELETON_RAGDOLL;       // sk83 ragdoll / off-board assembly
    // sk83 7 = the free (dropped / thrown) board (SkateboardBody::SetUpFreeCollision 0x82EA7818). Skate 1's loose board
    // (wipeouts) stays GR_SKATEBOARD: the world and other skaters, not its own skater (GR_SKATEBOARD x GR_SKELETON is
    // culled). Mapped to GR_SKELETON_RAGDOLL before, the free board collided with the walking skater's body and, as
    // nothing put it back, kept that group after a mount (the board hit the rider: mount launches / speed jumps).
    // Skate 3 measured (ob_boardwalk): walking and running past a dropped board at 0.3-0.5 m never moves it.
    case 7: return ::Sk8::Physics::GR_SKATEBOARD;
    default: return ::Sk8::Physics::GR_SKELETON;              // 17 light DMO, 18 core with living world, 20 proxy
    }
}

void PartView::SetGroup(int group)
{
    if (mVolume && (group == 17 || group == 18))
        mVolume->SetGroup(::Sk8::Physics::GR_SKATEBOARD);   // PRIMCOLL_NOTWORLD: no static-world contacts
}

rw::physics::RigidBody *PartView::GetBody() const
{
    return mPart ? mPart->GetBody() : NULL;
}

PartView AssemblyView::Part(int index) const
{
    rw::physics::Assembly *a = Raw();
    rw::physics::Part *part = (index >= 0 && (unsigned int)index < a->GetNumParts()) ? &a->Part(index) : NULL;
    return PartView(part, mBody->GetVolume(index));
}

void AssemblyView::SetGroup(int group) const
{
    Raw()->SetGroup(MapCollisionGroup(group));
}

unsigned int AssemblyView::GetNumParts() const
{
    return Raw()->GetNumParts();
}

rw::physics::Assembly *AssemblyView::Raw() const
{
    return mBody->mS1->GetAssembly();
}

// ---- SkeletonCollision -----------------------------------------------------------------------------------------------

SkeletonCollision::VehicleContactRef::operator float() const
{
    return c->mS1->GetVehicleContact();
}

SkeletonCollision::HitVehicleRef::operator bool() const
{
    return reinterpret_cast<const SkeletonCollisionLayout *>(c->mS1)->mHitVehicle;
}

// ---- SkeletonBody ----------------------------------------------------------------------------------------------------

SkeletonBody::SkeletonBody() : mS1(NULL), mSkeletonCollision(NULL), mVolumeDisableCountActive(false)
{
    memset(mVolumes, 0, sizeof(mVolumes));
    memset(mDisableSkeletonVolumeCount, 0, sizeof(mDisableSkeletonVolumeCount));
    mVolumes[24] = &mProxyVolumes[0];
    mVolumes[25] = &mProxyVolumes[1];
}

void SkeletonBody::SetDirty()
{
    // sk83 0x831F4B98 is empty; Skate 1's Body::SetDirty marks the body for the next collision update.
    mS1->SetDirty();
}

// 0x82E6EC60 (sk83_na_m): Skate 1 EnableCollision (enable + GR_DEFAULT) unless the part is disabled for frames.
void SkeletonBody::EnableCollision(int index)
{
    if (mDisableSkeletonVolumeCount[index] != 0)
        return;
    SetDirty();
    GetVolume(index)->SetEnabled(true);
    GetVolume(index)->SetGroup(::Sk8::Physics::GR_DEFAULT);
}

// 0x82E84260 (sk83_na_m) -> Skate 1 SkeletonBody::SetUpRagdoll. PORT-FIX: Skate 1 has no bouncy ragdoll variant (sk83's
// bool picks the bouncy material set); `bouncy` is not used.
void SkeletonBody::SetUpRagdoll(bool bouncy)
{
    (void)bouncy;
    mS1->SetUpRagdoll();
}

// 0x82E846E0 (sk83_na_m, listing): proxy volumes off, assembly (and part) group 5, parts 1..23 enabled.
void SkeletonBody::SetUpAirCollision()
{
    DisableProxyVolumes();
    GetAssembly().SetGroup(5);
    const unsigned int numParts = GetAssembly().GetNumParts();
    for (unsigned int part = 0; part != numParts; ++part)
        GetAssembly().Part((int)part).SetGroup(5);
    for (int part = 1; part != 24; ++part)
        EnableCollision(part);
}

// 0x82E84778 (sk83_na_m, listing): group 5; the skateboard root volume in group 4 and disabled (count 0); parts 1..23
// enabled in group 5.
void SkeletonBody::SetUpGroundCollision()
{
    GetAssembly().SetGroup(5);
    const unsigned int numParts = GetAssembly().GetNumParts();
    for (unsigned int part = 0; part != numParts; ++part)
        GetAssembly().Part((int)part).SetGroup(5);
    SetDirty();
    GetVolume(0)->SetGroup(::Sk8::Physics::GR_SKATEBOARD);
    GetVolume(0)->SetEnabled(false);
    mDisableSkeletonVolumeCount[0] = 0;
    for (int part = 1; part != 24; ++part)
    {
        EnableCollision(part);
        GetAssembly().Part(part).SetGroup(5);
    }
}

// 0x82E88D00 (sk83_na_m, listing): SetUpRagdoll(false), then parts 1..23 take the body's +0xC04 material.
// PORT-FIX: that sk83 material has no Skate 1 counterpart (Skate 1 has normal / ragdoll / ragdoll-head); the ragdoll
// materials SetUpRagdoll set stay.
void SkeletonBody::SetUpCollisionState9()
{
    SetUpRagdoll(false);
}

// 0x82E88D78 (sk83_na_m, listing): SetUpRagdoll(false), then assembly and every part in group 7.
void SkeletonBody::SetUpCollisionState10()
{
    SetUpRagdoll(false);
    GetAssembly().SetGroup(7);
    const unsigned int numParts = GetAssembly().GetNumParts();
    for (unsigned int part = 0; part != numParts; ++part)
        GetAssembly().Part((int)part).SetGroup(7);
}

// 0x82E83D08 (sk83_na_m) = Skate 1 SkeletonBody::CollideWithWorldOnly (externals_map: same).
void SkeletonBody::CollideWithWorldOnly()
{
    mS1->CollideWithWorldOnly();
}

// ---- SkeletonState / AnimOutPhysIn / attributes -------------------------------------------------------------------

Matrix44Affine SkeletonState::GetLastAnimVolumeTransform(SkeletonDataBase::PartIndex partIndex) const
{
    return mS1->GetLastAnimVolumeTransform(partIndex);
}

AnimOutPhysIn::AttsView::Iter::operator const ::Andale::Attribute *() const
{
    const ::Sk8::Physics::AnimOutPhysIn *s1 = o->mS1;
    if (s1 == NULL)
        return NULL;   // no animation output yet: an empty range (begin == end)
    const ::Anim::AnimTree::Attribute *p = end ? s1->attributes.end() : s1->attributes.begin();
    return static_cast<const ::Andale::Attribute *>(p);
}

AnimOutPhysIn::FlagsView::operator unsigned int() const
{
    const ::Mods::OffBoard::Player::AnimSideChannel &side =
        *static_cast<const ::Mods::OffBoard::Player::AnimSideChannel *>(o->mSideChannel);
    unsigned int flags = 0;
    if (side.airDismountRevert)
        flags |= kIsDoingAirDismountRevert;
    if (side.airBodyTweakAbort)
        flags |= kRequestWipeout;
    if (side.airBodyTweaking)
        flags |= kIsAirBodyTweaking;
    // kIsRunningOut (bit 25): sk83 SkaterAnim clears it every frame and no OffBoard writer was found; Skate 1 has
    // none. Left 0.
    return flags;
}

AnimOutPhysIn::AnimOutPhysIn(::Sk8::Physics::AnimOutPhysIn &s1, void *sideChannel, int &revertFrames)
    : mS1(&s1), mSideChannel(sideChannel), poseBuffer(s1.poseBuffer), localPoseBuffer(s1.localPoseBuffer),
      mNumFramesAirDismountRevert(revertFrames), mLivingWorldImpulseActive(s1.mLivingWorldImpulseActive)
{
    attributes.mBegin.o = this;
    attributes.mBegin.end = false;
    attributes.mEnd.o = this;
    attributes.mEnd.end = true;
    mFlags.o = this;
}

PhysicsSkeletonAttribsOB::PhysicsSkeletonAttribsOB()
    : mExt(0xD7EDBD362D7D2152ull, 0)   // Skate 1 SKELETON_COLLECTION_DEFAULT (physicsskeleton.cpp), the Skeleton's row
{
}

// ---- Skeleton ------------------------------------------------------------------------------------------------------

Skeleton::Skeleton(::Sk8::Physics::Skeleton &s1, ::Sk8::Physics::SkeletonState &s1State)
    : mS1(&s1),
      mProcessedPhysIn(NULL),
      mRightToeBaseBoneId(0),
      mHierarchy(NULL),
      mSkeletonBody(NULL),
      mAnimationRecordPoseBuffer(StateLayout(s1State).mAnimPoseBuffer),
      mOffBoardRootPos(StateLayout(s1State).mPhysCentreOfMass),
      mCentreOfMassAnim(StateLayout(s1State).mCentreOfMassAnim),
      mPhysical(NULL),
      mAnimOutPhysIn(NULL),
      mTimeDelta(::Mods::OffBoard::Access::SkelTimeDelta(s1)),
      mPhysicsIsland(NULL),
      mTrajNodeBoneId(::Mods::OffBoard::Access::TrajNodeBoneId(s1)),
      mAnimToWorldTransform(::Mods::OffBoard::Access::AnimToWorld(s1)),
      mWorldToAnimTransform(::Mods::OffBoard::Access::WorldToAnim(s1)),
      mTrajectoryTransform(::Mods::OffBoard::Access::TrajectoryTransform(s1)),
      mNextTrajectoryTransform(::Mods::OffBoard::Access::NextTrajectoryTransform(s1)),
      mPhysicsSkateboardMtx(::Mods::OffBoard::Access::PhysicsSkateboardMtx(s1)),
      mLandingDeckAxis(0.0f, 0.0f, 0.0f),
      mAnimLandingPoint(0.0f, 0.0f, 0.0f),
      mAnimSkateboardRootTransform(::Mods::OffBoard::Access::AnimVolumesPoseBuffer(s1)[0]),
      mSkateRootTransform(rw::math::vpu::GetMatrix44Affine_Identity()),
      mProxyTransform(rw::math::vpu::GetMatrix44Affine_Identity()),
      mProxyTransformInner(rw::math::vpu::GetMatrix44Affine_Identity()),
      mProxyHeight(0.0f),
      mSkateboardOrientation(rw::math::vpu::GetMatrix44Affine_Identity()),
      mPredictedBoardPos(::Mods::OffBoard::Access::PredictedBoardPos(s1)),
      mProxyCentre(0.0f, 0.0f, 0.0f),
      mCollisionDisplacement(::Mods::OffBoard::Access::HookToHips(s1)),
      mBipedJobInput0(0.0f, 0.0f, 0.0f),
      mBipedJobInput1(0.0f, 0.0f, 0.0f),
      mBipedJobInput2(0.0f, 0.0f, 0.0f),
      mAnimToWorldPosVel(0.0f, 0.0f, 0.0f),
      mLastAnimToWorldPos(0.0f, 0.0f, 0.0f),
      mPredictedBoardPosValid(::Mods::OffBoard::Access::PredictedBoardPosValid(s1)),
      mAnimToWorldTransformValid(false),
      mKnownAirRootOffset(rw::math::vpu::GetMatrix44Affine_Identity()),
      mReckoning(reinterpret_cast<Reckoning *>(::Mods::OffBoard::Access::SkelReckoning(s1))),
      mSkeletonIK(NULL),
      mSkateboardWobble(NULL),
      mJumpAdjustX(::Mods::OffBoard::Access::JumpAdjustX(s1)),
      mJumpAdjustZ(::Mods::OffBoard::Access::JumpAdjustZ(s1)),
      mJumpHeightOverride(0.0f),
      mSkeletonProxyVolumeEnabled(false),
      mJumpHeightOverrideSet(false),
      mOwner(NULL)
{
    mSkeletonStateView.mS1 = &s1State;
}

::Sk8::Input::InputSK8 *Skeleton::GetInput()
{
    return mS1->GetInput();
}

Matrix44Affine Skeleton::GetPrecalculatedVolumeMtx(SkeletonDataBase::PartIndex partIdx)
{
    return ::Mods::OffBoard::Access::GetPrecalculatedVolumeMtx(*mS1, partIdx);
}

void Skeleton::DisableIK() { mS1->DisableIK(); }
void Skeleton::EnableIK() { mS1->EnableIK(); }
// Called by the off-board root updates only (UpdateOffBoard / Air / LandingOnDeck / Pushing): Skate 1's GeneralUpdate with
// the OffBoardFeetIK targets of the mod's SkeletonIK applied (glue/skeleton_frame.cpp SkelGeneralUpdateOffBoard).
void Skeleton::GeneralUpdate()
{
    ::Mods::OffBoard::Access::FootIKTarget feet[2];
    for (int i = 0; i < 2; ++i)
    {
        ::Mods::OffBoard::Access::FootIKTarget &t = feet[i];
        t.set = false;
        t.world = false;
        t.pos = Vector3(0.0f, 0.0f, 0.0f);
        t.blend = 0.0f;
        if (mSkeletonIK == NULL)
            continue;
        SkeletonIK &ik = *mSkeletonIK;
        if (ik.mExternalTargetSet[i])
        {
            t.set = true;
            t.world = true;
            t.pos = ik.mExternalTargetPosWorld[i];
        }
        else if (ik.mLocalTargetSet[i])
        {
            t.set = true;
            t.pos = ik.mExternalTargetPosLocal[i];
        }
        t.blend = ik.mTargetBlend[i];
        ik.mExternalTargetSet[i] = false;
        ik.mLocalTargetSet[i] = false;
    }
    if (getenv("OFFBOARD_SKIP") && (atoi(getenv("OFFBOARD_SKIP")) & 0x100))   // bring-up: Skate 1's GeneralUpdate unchanged
        mS1->GeneralUpdate();
    else
        ::Mods::OffBoard::Access::SkelGeneralUpdateOffBoard(*mS1, feet, mSkeletonProxyVolumeEnabled);
}
void Skeleton::CollideWithWorldOnly() { mS1->CollideWithWorldOnly(); }
bool Skeleton::CheckForCollisionForceWipeout(float maxContactForce, float maxContactForceArms)
{
    return mS1->CheckForCollisionForceWipeout(maxContactForce, maxContactForceArms);
}
bool Skeleton::CheckForCollisionWipeout(float maxDisp) { return mS1->CheckForCollisionWipeout(maxDisp); }
bool Skeleton::CheckForSquashedWipeout(float maxDisplacement) { return mS1->CheckForSquashedWipeout(maxDisplacement); }
bool Skeleton::IsSkateboardAnimated() const { return mS1->IsSkateboardAnimated(); }
void Skeleton::ResetPushAbort() { mS1->ResetPushAbort(); }

// ---- Skateboard / SkateboardBody --------------------------------------------------------------------------------------

SkateboardBody::SkateboardBody(::Sk8::Physics::SkateboardBody &s1)
    : mS1(&s1),
      mCollisionState(0),
      mWheelHeightToGround(s1.mCollisionInfo.wheelHeightToGround),
      mNumWheelsInContact(s1.mCollisionInfo.numWheelsInContact),
      mStateFlags(0),
      mLinearDriveParam0(LinearParams(s1).spring),
      mLinearDriveParam1(LinearParams(s1).damping),
      mLinearDriveParam2(LinearParams(s1).strength),
      mLinearDriveMode(LinearParams(s1).type),
      mGripDirection(0.0f, 0.0f, 0.0f),
      mGripCosAngle(0.0f),
      mGripDirection2(0.0f, 0.0f, 0.0f),
      mGripMode(0),
      mTimeSinceWheelsTouching(::Mods::OffBoard::Access::TimeSinceWheelsTouching(s1)),
      mControlFlags(0)
{
}

void SkateboardBody::DisableCollisionVolumes() { mS1->DisableCollisionVolumes(); }
void SkateboardBody::EnableCollisionVolumes() { mS1->EnableCollisionVolumes(); }
void SkateboardBody::HookDisableLinearDrive() { mS1->HookDisableLinearDrive(); }
void SkateboardBody::SetVelocity(const Vector3 &velocity) { mS1->SetVelocity(velocity); }
rw::physics::Assembly *SkateboardBody::GetAssembly() const { return mS1->GetAssembly(); }

}}} // namespace Sk8::OB::Physics

namespace Sk8 {
namespace OB {
namespace Physics {

// ---- board soft drives (sk83 cvars, Physics_Skateboard_Drives; not in Skate 1) -----------------------------------------
SK3_CVAR_FLOAT(kSkateboardSoftDriveDisp,    0x833C007C, "Physics_Skateboard_Drives", "kSkateboardSoftDriveDisp", "SoftDrive Disp", 20000.0f, 0.0f, 100000.0f);
SK3_CVAR_FLOAT(kSkateboardSoftDriveStr,     0x833C0204, "Physics_Skateboard_Drives", "kSkateboardSoftDriveStr", "SoftDrive Str", 10.0f, 0.0f, 100.0f);
SK3_CVAR_FLOAT(kSkateboardLinSoftDriveDisp, 0x833C0304, "Physics_Skateboard_Drives", "kSkateboardLinSoftDriveDisp", "Linear Soft Disp", 5000.0f, 0.0f, 100000.0f);
SK3_CVAR_FLOAT(kSkateboardLinSoftDriveStr,  0x833C0650, "Physics_Skateboard_Drives", "kSkateboardLinSoftDriveStr", "Linear Soft Str", 0.5f, 0.0f, 100.0f);

namespace {
/// 2 * Magnitude(splat(spring)) as the listing computes it (vrsqrtefp + 2 Newton steps, * v, zero select), times 2.
inline float CriticalDamping(float spring)
{
    const rw::math::vpu::VecFloat v(spring);
    return (rw::math::vpu::Sqrt(v) * rw::math::vpu::VecFloat(2.0f)).GetFloat();
}
} // namespace

// 0x82EA7910 (sk83_na_m, listing): soft angular hook drive: spring = kSkateboardSoftDriveDisp * strength, damping =
// 2 sqrt(spring), strength = kSkateboardSoftDriveStr * 3600, type SOFT (1).
void SkateboardBody::HookEnableAngularDriveSoft(float strength)
{
    const float spring = (float)kSkateboardSoftDriveDisp * strength;
    const float maxStrength = (float)kSkateboardSoftDriveStr * 3600.0f;
    ::Mods::OffBoard::Access::BoardDriveDynamics(*mS1).AngularParams().SetSoft(spring, CriticalDamping(spring), maxStrength);
}

// 0x82EA79F0 (sk83_na_m, listing): the linear twin (kSkateboardLinSoftDriveDisp / kSkateboardLinSoftDriveStr).
void SkateboardBody::HookEnableLinearDriveSoft(float strength)
{
    const float spring = (float)kSkateboardLinSoftDriveDisp * strength;
    const float maxStrength = (float)kSkateboardLinSoftDriveStr * 3600.0f;
    ::Mods::OffBoard::Access::BoardDriveDynamics(*mS1).LinearParams().SetSoft(spring, CriticalDamping(spring), maxStrength);
}

// 0x82EA7818 (sk83_na_m, listing): assembly and every part in group 7, then the body's free material (+0x2078) on the
// seven board parts. PORT-FIX: Skate 1's board has no "free" material: its wipeout material (the loose-board friction /
// restitution SetWipeout uses) stands in; the group goes through MapCollisionGroup like the skeleton's.
void SkateboardBody::SetUpFreeCollision()
{
    rw::physics::Assembly *assembly = GetAssembly();
    assembly->SetGroup(MapCollisionGroup(7));
    rw::physics::Material *material = &::Mods::OffBoard::Access::WipeoutMaterial(*mS1);
    for (int part = 0; part != ::Sk8::Physics::SkateboardBody::NUM_SKATEBOARD_PARTS; ++part)
        assembly->Part(part).SetMaterial(material);
}

// 0x82EB6808 (sk83_na_m, 163 insns): adds an angular velocity change to the deck body (+0xA0..+0xAC of the deck
// RigidBody) from the torque, through the deck's world inverse inertia. PORT-FIX (approximation, not a line-by-line
// port): Skate 1's rw RigidBody does the inertia-weighted angular velocity change in AddAngularImpulse; Skate 1's
// SkateboardBody::ApplyAngularImpulseToDeck (world space) is used.
void SkateboardBody::ApplyRightingTorque(const Vector3 &torque)
{
    mS1->ApplyAngularImpulseToDeck(torque);
}

Skateboard::Skateboard(::Sk8::Physics::Skateboard &s1)
    : mS1(&s1), mSkateboardBody(NULL), mSkateboardAnimated(false), mProcessedPhysIn(NULL)
{
}

void Skateboard::ResetPushAbort() { mS1->ResetPushAbort(); }
Matrix44Affine Skateboard::GetTransform() const { return mS1->GetTransform(); }
Vector3 Skateboard::GetDeckVelocity() const { return mS1->GetDeckVelocity(); }
rw::physics::RigidBody *Skateboard::GetDeckRigidBody() { return ::Mods::OffBoard::Access::DeckRigidBody(*mS1); }
void Skateboard::UpdateSteeringTilt(float tilt) { mS1->UpdateSteeringTilt(tilt); }
void Skateboard::DisableBoardAnimation() { mSkateboardAnimated = false; mS1->DisableBoardAnimation(); }   // sk83 0x82EABCF0 clears +0x102
// sk83 0x82EB5850: clears the free flag (body +0x2098 bit 0x80), standard angular damping, SetUpStandardCollision
// 0x82EA7778 (group 4, the deck / wheel / truck materials) and the collision volumes on. Skate 1's SetStandard is the
// damping and the materials; the group and the volumes are set here (a free board's group came from SetUpFreeCollision).
void Skateboard::SetStandard()
{
    mS1->SetStandard();
    if (mSkateboardBody != NULL)
    {
        mSkateboardBody->mControlFlags = mSkateboardBody->mControlFlags & 0x7F;
        mSkateboardBody->GetAssembly()->SetGroup(MapCollisionGroup(4));
        mSkateboardBody->EnableCollisionVolumes();
    }
}
void Skateboard::SetPosition(const Vector3 &position) { mS1->SetPosition(position); }
void Skateboard::SetVelocity(const Vector3 &velocity) { mS1->SetVelocity(velocity); }
void Skateboard::UpdatePrePhysics() { mS1->UpdatePrePhysics(); }
void Skateboard::StoreForceDisplacement() { mS1->StoreForceDisplacement(); }

// 0x82EB30F8 (sk83_na_m, listing): asserts the hook assembly (line 2521) and sets its part 0 transform = Skate 1's
// SkateboardBody::HookSetDriveTransform (Skate 1's SetTargetOrientation(m, strength) also enables the drive: not used).
void Skateboard::SetTargetOrientation(const Matrix44Affine &orientation)
{
    mSkateboardBody->mS1->HookSetDriveTransform(orientation);
}

// 0x82EB5AC0 = Skate 1 Skateboard::ApplyBoardAnimation (externals_map: same). PORT-FIX: Skate 1's reads the board
// orientation from Skate 1's PPI; off board the sk83 skeleton updates write it into the mod's PPI view
// (StoreSkateboardOrientation), so it is copied across first (sk83 has one PPI).
Matrix44Affine Skateboard::ApplyBoardAnimation(bool held)
{
    ::Sk8::Physics::ProcessedPhysIn *s1Ppi = S1Of(const_cast<ProcessedPhysIn *>(mProcessedPhysIn));
    if (s1Ppi && mProcessedPhysIn->GetFlag(kPPI_mSkateboardOrientationValid))
    {
        s1Ppi->mSkateboardOrientation = mProcessedPhysIn->mSkateboardOrientation;
        s1Ppi->mSkateboardOrientationValid = true;
    }
    // sk83's ApplyBoardAnimation only moves the hook target (Part::SetTransform after the error blend) and leaves the hook
    // drives as EnableBoardAnimation(Soft) set them. Skate 1's goes through SetTargetOrientation(m, 1), which re-enables
    // its own angular drive and switches the LINEAR drive off every frame: the held board's position was then kept by
    // the hand drive alone and hung 4-5 cm off the animated grip (Skate 3 measured: 0.0 cm, ob_hand; mod hb1: 0.112,
    // -0.011,0.091 vs anim 0.094,-0.053,0.078 in the hand frame). The drive parameters are put back after the call.
    rw::physics::DriveDynamics &drive = ::Mods::OffBoard::Access::BoardDriveDynamics(*mSkateboardBody->mS1);
    const rw::physics::DriveDynamics::Params linear = drive.LinearParams();
    const rw::physics::DriveDynamics::Params angular = drive.AngularParams();
    const Matrix44Affine transform = mS1->ApplyBoardAnimation(held);
    drive.LinearParams() = linear;
    drive.AngularParams() = angular;
    return transform;
}

// ---- Wipeout -------------------------------------------------------------------------------------------------------

Wipeout::Wipeout(::Sk8::Physics::Wipeout &s1)
    : mS1(&s1),
      mTrajectorySelector(::Mods::OffBoard::Access::WipeoutTrajectorySelector(s1)),
      mSkateboard(NULL),
      mSkeleton(NULL),
      mReckoning(reinterpret_cast<Reckoning *>(::Mods::OffBoard::Access::WipeoutReckoning(s1))),
      mProcessedPhysIn(NULL),
      mInvincibleTimer(::Mods::OffBoard::Access::InvincibleTimer(s1)),
      mDeckInContactCounter(::Mods::OffBoard::Access::DeckInContactCounter(s1)),
      mWipeoutRequestCounter(0),
      mOffBalanceTotal(::Mods::OffBoard::Access::OffBalanceTotal(s1)),
      mWipeoutState(WIPEOUT_NOSTATE)
{
    ClearRequestsOB();
}

int Wipeout::MapToSkate1(int t)
{
    switch (t)
    {
    case kWipeoutOB_NotUpright:
    case kWipeoutOB_BadGround:
        return ::Sk8::Physics::Wipeout::kWipeoutOffBalance;
    case kWipeoutOB_DeathLeap:
    case kWipeoutOB_LandingTooFast:
        return ::Sk8::Physics::Wipeout::kWipeoutHeavyLanding;
    case kWipeoutOB_LandedOnDeck:
        return ::Sk8::Physics::Wipeout::kWipeoutBadAngleLanding;
    case kWipeoutTooFastOffBoard:
    case kWipeoutFailureToGoOffboard:
    case kWipeoutOB_30:
    case kWipeoutOB_31:
    case kWipeoutOB_32:
        return ::Sk8::Physics::Wipeout::kWipeoutOffBalance;
    default:
        return t;   // 0..22: the same numbers in both games
    }
}

void Wipeout::RegisterOnSkate1(int sk83Type)
{
    if (getenv("OFFBOARD_TRACE")) sk8pc::Logf("[offboard] wipeout request sk83 type %d -> Skate 1 %d\n", sk83Type, MapToSkate1(sk83Type));
    mS1->RegisterWipeoutRequest(static_cast< ::Sk8::Physics::Wipeout::WipeoutType>(MapToSkate1(sk83Type)));
}

void Wipeout::ClearRequestsOB()
{
    memset(mWipeoutRequest, 0, sizeof(mWipeoutRequest));
    memset(mWipeoutRequestValues, 0, sizeof(mWipeoutRequestValues));
}

WipeoutAttribsOB GetWipeoutAttribsOB()
{
    const Attrib::Gen::physics_wipeout &s1 = *TheGlobalAttributeCollectionOB::Get().physics_wipeout_default;
    // the ext class: the same "default" collection as Skate 1's physics_wipeout_default (key "default")
    static const Attrib::Gen::offboard_ext_physics_wipeout ext(0xD7EDBD362D7D2152ull, 0);   // Skate 1 COLLECTION_KEY_DEFAULT
    WipeoutAttribsOB a;
    a.Wipeout_OffBoardVehicleScalar = ext.Wipeout_OB_VehicleScalar();
    a.Wipeout_OffBoardVehicleContact = ext.Wipeout_OB_VehicleContact();
    a.Wipeout_OffBoardSkeletonMaxDisp = ext.Wipeout_OB_SkeletonMaxDisp();
    a.Wipeout_OffBoardSkeletonMaxContactArms = ext.Wipeout_OB_SkeletonMaxContactArms();
    a.Wipeout_OffBoardSkeletonMaxContact = ext.Wipeout_OB_SkeletonMaxContact();
    a.Wipeout_OffBoardMinSpeed = ext.Wipeout_OB_MinSpeed();
    a.Wipeout_OffBoardMaxSquash = ext.Wipeout_OB_MaxSquash();
    a.Wipeout_OffBoardAirSkeletonMaxDisp = ext.Wipeout_OB_Air_SkelMaxDisp();
    a.Wipeout_OffBoardAirSkeletonMaxContact = ext.Wipeout_OB_Air_SkelMaxContact();
    a.Wipeout_OffBoardAirMinSpeed = ext.Wipeout_OB_Air_MinSpeed();
    a.Wipeout_AirSkeletonMaxDisp = s1.Wipeout_AirSkeletonMaxDisp();
    a.Wipeout_AirSkeletonMaxContactArms = s1.Wipeout_AirSkeletonMaxContactArms();
    a.Wipeout_AirSkeletonMaxContact = s1.Wipeout_AirSkeletonMaxContact();
    a.Wipeout_AirMaxSquash = s1.Wipeout_AirMaxSquash();
    a.Wipeout_OffBoardLandingMaxFallSpeed = ext.MaxSpeedLandingOnBoard();
    return a;
}

// ---- Reckoning (the decomp's class = Skate 1's object) -------------------------------------------------------------

// 0x8306F6D0 (sk83_na_m) = Skate 1 Reckoning::UpdateGrindStates(grindNormal, heading, smoothing) (externals_map:
// "differs / same": the bool is not read by the callee).
void Reckoning::UpdateGrindStates(const Vector3 &up, const Vector3 &forward, float blend, bool flag)
{
    (void)flag;
    reinterpret_cast< ::Sk8::Physics::Reckoning *>(this)->UpdateGrindStates(up, forward, blend);
}

// sk83 Reckoning +0x330 (retail the same), read by Skeleton::UpdateRootTransformsKnownAir: the reckoning transform that
// Reckoning::CalculateTransform (0x8305EA90) builds from the up vector (+0x480) and heading (+0x4B0), flip applied =
// Skate 1 Reckoning::mTransform (same member order: ground, transform, no-flip, inverse, flip).
Matrix44Affine Reckoning::GetTransform() const
{
    return reinterpret_cast<const ::Sk8::Physics::Reckoning *>(this)->GetTransform();
}

// ---- the Skate 1 objects behind the views (glue/ob_physicsstate.h) ----------------------------------------------------

::Sk8::Physics::ProcessedPhysIn *S1Of(ProcessedPhysIn *ppi)
{
    ::Mods::OffBoard::Player *players = ::Mods::OffBoard::Players();
    for (int i = 0; i < ::Mods::OffBoard::kMaxPlayers; ++i)
        if (players[i].used && &players[i].ppi == ppi)
            return players[i].s1Ppi;
    return NULL;
}

::Sk8::Physics::Skateboard *S1Of(Skateboard *board) { return board ? board->mS1 : NULL; }
::Sk8::Physics::Skeleton *S1Of(Skeleton *skeleton) { return skeleton ? skeleton->mS1 : NULL; }
::Sk8::Physics::Wipeout *S1Of(Wipeout *wipeout) { return wipeout ? wipeout->mS1 : NULL; }

}}} // namespace Sk8::OB::Physics

// ---- lifetime ------------------------------------------------------------------------------------------------------

namespace Mods {
namespace OffBoard {

void CreatePhysicsViews(Player &p)
{
    if (p.views || !p.s1Skeleton || !p.s1Skateboard || !p.hilod)
        return;
    ::Sk8::Physics::Skeleton &s1Skel = *p.s1Skeleton;
    ::Sk8::Physics::SkateboardBody *s1BoardBody = Access::BoardBody(*p.s1Skateboard);

    PhysicsViews *v = new PhysicsViews();
    p.views = v;
    memset(&v->skeletonIK, 0, sizeof(v->skeletonIK));
    memset(&v->skateboardWobble, 0, sizeof(v->skateboardWobble));
    memset(&v->animOut, 0, sizeof(v->animOut));

    // the Skate 1 AnimOutPhysIn reaches the skeleton with the first SetPhysUpdateData (NULL here at H07): the view
    // is built by SyncPhysicsViews once it exists (and rebuilt if it ever changes)
    v->animOutPhysIn = NULL;
    if (::Sk8::Physics::AnimOutPhysIn *a = Access::SkelAnimOutPhysIn(s1Skel))
        v->animOutPhysIn = new OBP::AnimOutPhysIn(*a, &p.anim, p.anim.airDismountRevertFrames);

    v->skeletonCollision.mS1 = Access::SkeletonCollision(*Access::SkeletonBody(s1Skel));
    v->skeletonBody.mS1 = Access::SkeletonBody(s1Skel);
    v->skeletonBody.mSkeletonCollision = &v->skeletonCollision;

    v->skeleton = new OBP::Skeleton(s1Skel, Access::SkeletonState(s1Skel));
    v->skateboardBody = new OBP::SkateboardBody(*s1BoardBody);
    v->skateboard = new OBP::Skateboard(*p.s1Skateboard);
    v->wipeout = new OBP::Wipeout(*Access::Wipeout(*p.hilod));
    v->world = CreateWorldQuery(p);

    OBP::Skeleton &sk = *v->skeleton;
    sk.mProcessedPhysIn = &p.ppi;
    sk.mSkeletonBody = &v->skeletonBody;
    sk.mPhysical = &v->physical;
    sk.mAnimOutPhysIn = v->animOutPhysIn;
    sk.mPhysicsIsland = IslandOf(p);
    sk.mSkeletonIK = &v->skeletonIK;
    sk.mSkateboardWobble = &v->skateboardWobble;

    v->physical.mSkateboard = v->skateboard;
    v->skateboard->mSkateboardBody = v->skateboardBody;
    v->skateboard->mProcessedPhysIn = &p.ppi;

    v->wipeout->mSkateboard = v->skateboard;
    v->wipeout->mSkeleton = v->skeleton;
    v->wipeout->mProcessedPhysIn = &p.ppi;

    SyncPhysicsViews(p);
}

void DestroyPhysicsViews(Player &p)
{
    PhysicsViews *v = p.views;
    if (!v)
        return;
    DestroyWorldQuery(v->world);
    delete v->wipeout;
    delete v->skateboard;
    delete v->skateboardBody;
    delete v->skeleton;
    delete v->animOutPhysIn;
    delete v;
    p.views = NULL;
}

void SyncPhysicsViews(Player &p)
{
    PhysicsViews *v = p.views;
    if (!v)
        return;
    ::Sk8::Physics::Skeleton &s1Skel = *p.s1Skeleton;
    OBP::Skeleton &sk = *v->skeleton;
    ::Sk8::Physics::SkeletonData &data = Access::SkeletonData(s1Skel);
    sk.mRightToeBaseBoneId = data.GetHierarchy() ? data.GetBoneId(::Sk8::Physics::SkeletonData::PART_RIGHTTOEBASE) : 0;
    sk.mHierarchy = data.GetHierarchy();
    sk.mOwner = Access::SkelOwner(s1Skel);
    sk.mLastAnimToWorldPos = sk.mAnimToWorldTransform.wAxis;   // HC1 measures this frame's move from here
    // the Skate 1 AnimOutPhysIn is handed to the skeleton by SetPhysUpdateData (NULL at H07)
    if (::Sk8::Physics::AnimOutPhysIn *a = Access::SkelAnimOutPhysIn(s1Skel))
    {
        if (v->animOutPhysIn == NULL || v->animOutPhysIn->mS1 != a)
        {
            delete v->animOutPhysIn;
            v->animOutPhysIn = new OBP::AnimOutPhysIn(*a, &p.anim, p.anim.airDismountRevertFrames);
            sk.mAnimOutPhysIn = v->animOutPhysIn;
        }
    }

    OBP::SkeletonBody &body = v->skeletonBody;
    for (int i = 0; i < OBP::SkeletonBody::kNumVolumesS1; ++i)
        body.mVolumes[i] = Access::Volume(*body.mS1, i);

    // sk83 SkeletonBody::UpdateVolumesStates 0x82E7B988 (listing; Skate 1 has no counts): every counting part
    // counts down; at 0 its volume is enabled again, else it is kept disabled; the active flag stays while any counts.
    if (body.mVolumeDisableCountActive)
    {
        bool any = false;
        for (int i = 0; i < 24; ++i)
        {
            if (body.mDisableSkeletonVolumeCount[i] > 0)
            {
                --body.mDisableSkeletonVolumeCount[i];
                body.SetDirty();
                if (body.mDisableSkeletonVolumeCount[i] == 0)
                    body.GetVolume(i)->SetEnabled(true);    // 0x82E6EB80
                else
                {
                    body.GetVolume(i)->SetEnabled(false);   // 0x82E6EBF0
                    any = true;
                }
            }
        }
        body.mVolumeDisableCountActive = any;
    }
}

} // namespace OffBoard
} // namespace Mods
