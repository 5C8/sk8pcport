// glue/ob_skeleton.h - the sk83 view of Skate 1's Skeleton / SkeletonBody / SkeletonCollision (proxies).
//
// The decomp's physicsskeleton.h (src/port/inc/obshared/physics/skeleton/, sk83 layout, not included) declares the
// members the OffBoard code uses. Here the same class names and member names live in Sk8::OB::Physics as PROXIES of
// the player's Skate 1 objects (MOD_DESIGN 1.7, PORTING.md "Binding"):
//   * members Skate 1 has are REFERENCES bound to the Skate 1 object's members (glue/ob_views.cpp, through Access);
//   * sk83-only members are plain members: the mod's per-player extension storage (persistent);
//   * pointers to other proxied classes point to the player's proxies;
//   * methods the decomp decompiled are defined by the port copies (physicsskeleton*.cpp ...); the others forward to
//     Skate 1 (glue/ob_views.cpp) or are written from the sk83 listing when Skate 1 lacks them.
// One set of proxies per player: Mods::OffBoard::CreatePhysicsViews (glue/ob_views.h).
#pragma once

#include "rw/math/vpu.h"
#include "rw/collision/volume.h"
#include "rw/physics/assembly.h"
#include "rw/physics/part.h"
#include "scaffold/util/FastString.h"
#include "generated/attribsys/classes/offboard_ext_physics_skeleton.h"

namespace rw { namespace physics { class RigidBody; } }
namespace Anim { struct HierarchyData; }
#include "glue/ob_andale.h"

namespace Sk8 {
class Actor;
namespace Input { class InputSK8; }
namespace Physics {
class Skeleton;
class SkeletonBody;
class SkeletonCollision;
class SkeletonState;
class SkeletonData;
class Reckoning;
struct AnimOutPhysIn;
struct AnimOut;
}
namespace OB {
namespace Physics {

struct ProcessedPhysIn;
class Skateboard;
class Reckoning;
class SkeletonIK;
class SkateboardWobble;
class IIsland;
class Skeleton;

/// sk83 SkeletonDataBase::PartIndex = Skate 1's SkeletonData::PartIndex (same values; sk83 adds the off-board proxy
/// parts 24 / 25, kept as plain ints by the decomp).
typedef ::Sk8::Physics::SkeletonData SkeletonDataBase;

/// sk83 rw::physics collision group numbers the OffBoard code writes -> Skate 1's CollisionGroup (physics/physdata.h).
/// PORT-FIX: Skate 1 has 14 groups (NB_COLLISION_GROUPS); sk83's off-board groups 17 (light DMO), 18 (core with the
/// living world) and 20 (proxy) do not exist there and would index past Skate 1's group pair table. 0..7 keep their
/// number (same meaning in both games: 3 world only, 4 skateboard, 6 skeleton, 7 ragdoll); 5 (sk83 off-board body,
/// Skate 1 GR_CAMERA) and 17 / 18 / 20 become GR_DEFAULT (collide with everything, like Skate 1's EnableCollision).
unsigned int MapCollisionGroup(int sk83Group);

/// sk83 Part::SetGroup / Assembly::SetGroup on Skate 1's rw (which keeps the group on the part's volume and on the
/// assembly). A view returned by value from SkeletonBody::GetAssembly(); binding only.
class PartView
{
public:
    PartView(rw::physics::Part *part, rw::collision::Volume *volume) : mPart(part), mVolume(volume) {}
    /// PORT-FIX: sk83 rw::physics::Part has its own collision group (+0x5C); Skate 1's rw has none (the filter is the
    /// assembly group plus the volume group, and Skate 1 keeps skeleton volumes in GR_DEFAULT / GR_SKATEBOARD through
    /// EnableCollision / DisableCollisionWithWorld). What the sk83 groups mean against the static world (sk83 group
    /// culling table, "culling%d" 21x21 at 0x82EC1318's caller): 17 (light DMO: legs, feet) and 18 (core with the
    /// living world: shoulders, spine, hips) are culled against group 0 (the world), 5 (arms, neck) and 20 (proxy)
    /// collide with it. Skate 1's collision job collides every enabled skeleton volume with the world unless the
    /// volume group is PRIMCOLL_NOTWORLD (= GR_SKATEBOARD, Skate 1's own DisableCollisionWithWorld), so 17 / 18 move
    /// the part's volume there; other groups keep the volume group the Skate 1 setup gave it (EnableCollision: 0).
    /// Lost: sk83's light-DMO / living-world collisions of those parts (Skate 1 has no such groups).
    void SetGroup(int group);
    rw::physics::RigidBody *GetBody() const;
    rw::physics::Part *Raw() const { return mPart; }
    rw::collision::Volume *Volume() const { return mVolume; }
private:
    rw::physics::Part *mPart;               // NULL for the off-board proxy parts (24 / 25): not in Skate 1's assembly
    rw::collision::Volume *mVolume;
};

class SkeletonBody;
class AssemblyView
{
public:
    explicit AssemblyView(SkeletonBody *body) : mBody(body) {}
    PartView Part(int index) const;
    void SetGroup(int group) const;
    unsigned int GetNumParts() const;
    rw::physics::Assembly *Raw() const;
    const AssemblyView *operator->() const { return this; }   // `GetAssembly()->Part(i)` as in the decomp
private:
    SkeletonBody *mBody;
};

/// sk83 SkeletonCollision: the two members the OffBoard wipeouts read (Skate 1 has both, private: public getters).
class SkeletonCollision
{
public:
    struct VehicleContactRef
    {
        const SkeletonCollision *c;
        operator float() const;
    };
    struct HitVehicleRef
    {
        const SkeletonCollision *c;
        operator bool() const;
    };

    ::Sk8::Physics::SkeletonCollision *mS1;
    VehicleContactRef mVehicleContact;      // Skate 1 GetVehicleContact()
    HitVehicleRef mHitVehicle;              // Skate 1 DidHitVehicle()

    SkeletonCollision() : mS1(NULL) { mVehicleContact.c = this; mHitVehicle.c = this; }
};

/// sk83 SkeletonBody (proxy of Skate 1's SkeletonBody).
class SkeletonBody
{
public:
    enum { kNumVolumesSk83 = 26, kNumVolumesS1 = 24 };

    ::Sk8::Physics::SkeletonBody *mS1;
    SkeletonCollision *mSkeletonCollision;                 // the player's SkeletonCollision proxy
    /// Skate 1's 24 part volumes (pointers copied at Sync) + the two off-board proxy volumes. PORT-FIX: Skate 1's
    /// SkeletonBody has no proxy volumes: [24] / [25] are mod-owned volumes outside Skate 1's simulation (they take
    /// the enable / group writes of the decomp and collide with nothing).
    rw::collision::Volume *mVolumes[kNumVolumesSk83];
    rw::collision::Volume mProxyVolumes[2];
    /// sk83 SkeletonBody +0x1FC0 / +0x2020 (Skate 1 lacks them): frames a part's volume stays disabled. Counted down
    /// by Mods::OffBoard::TickPhysicsViews (sk83 SkeletonBody::UpdateVolumesStates 0x82E7B988's count part).
    int mDisableSkeletonVolumeCount[24];
    bool mVolumeDisableCountActive;

    SkeletonBody();

    /// sk83 0x831F4B98 (empty in sk83_na_m); Skate 1 Body::SetDirty marks the body for the collision update.
    void SetDirty();
    AssemblyView GetAssembly() { return AssemblyView(this); }
    rw::collision::Volume *GetVolume(int index) const { return mVolumes[index]; }   // assert index < 26 (physicsskeletonbody.h:90)
    /// inline in sk83 (DisableHandCollisions / DisableLowerLegCollisions, Skate 2 the same):
    /// the part's volume stays disabled for `frames` frames.
    void DisableVolumeForFrames(int index, int frames)
    {
        mVolumeDisableCountActive = true;
        mDisableSkeletonVolumeCount[index] = frames;
        SetDirty();
        GetVolume(index)->SetEnabled(false);
    }
    void EnableCollision(int index);                 // 0x82E6EC60
    void SetUpRagdoll(bool bouncy);                  // 0x82E84260
    void SetUpAirCollision();                        // 0x82E846E0
    void SetUpGroundCollision();                     // 0x82E84778
    void SetUpCollisionState9();                     // 0x82E88D00
    void SetUpCollisionState10();                    // 0x82E88D78

    // decompiled (physicsskeletonbody.cpp)
    void SetUpNoCollision(int collisionGroup);       // 0x82E7B790
    void SetUpRagdollCollision();                    // 0x82E7B8F0
    void DisableProxyVolumes();                      // 0x82E7B838
    void CollideWithWorldOnly();                     // 0x82E83D08
    void ApplyOffBoardCollisionGroups(bool enable);  // 0x82E84628
    void SetUpOffBoardCollision();                   // 0x82E88960
};

/// sk83 SkeletonState: the one method the decomp calls.
class SkeletonState
{
public:
    ::Sk8::Physics::SkeletonState *mS1;
    rw::math::vpu::Matrix44Affine GetLastAnimVolumeTransform(SkeletonDataBase::PartIndex partIndex) const;   // 0x82E6FA48
};

/// sk83 IPhysical as the Skeleton calls it (vslot 24 GetSkateboard): the player's Skateboard proxy.
class PhysicalView
{
public:
    Skateboard *mSkateboard;
    Skateboard *GetSkateboard() { return mSkateboard; }
};

/// sk83 AnimOut (decomp phystypes animoutphysin.h, value): the animation output ProcessAnimAttributes fills. Skate 1's
/// AnimOut keeps the five Skate 2 bits as bitfields; the mod's sk83 copy is per player (glue/ob_views.h).
struct AnimOut
{
    Util::FastString<30> mAnimGrindName;            // +0x00
    unsigned int mFlags;                            // +0x14 (eAnimOutFlag)
    float mAudibleFootStepStrength;                 // +0x18 sk83
    enum eAnimOutFlag
    {
        kGrindFacingForwards    = 1u << 31,
        kNoInputAtt             = 1u << 30,
        kNewAutoPumpAtt         = 1u << 29,
        kIsKickturning          = 1u << 28,
        kIsAnticipating         = 1u << 27,
        kUnderflipBoardContact  = 1u << 26,
        kIsTakeDownByBoard      = 1u << 25,
        kDropInLock             = 1u << 24,
        kDropInRelease          = 1u << 23,
        kOB_DropIn              = 1u << 22
    };
};

/// sk83 AnimOutPhysIn as the OffBoard skeleton code reads it: Skate 1's AnimOutPhysIn (pose buffers, attributes,
/// living-world impulse) plus the sk83-only flag word +0x2AB4, rebuilt from the player's anim side channel
/// (glue/player.h AnimSideChannel, written by the graph's AirDismounting / OffboardBodyTweakBlend).
struct AnimOutPhysIn
{
    enum eAnimOutPhysInFlag
    {
        kIsDoingAirDismountRevert = 1u << 28,
        kRequestWipeout           = 1u << 27,
        kIsRunningOut             = 1u << 25,
        kIsAirBodyTweaking        = 1u << 23
    };
    /// Skate 1 AnimOutPhysInAtts (xfixed_vector of Anim::AnimTree::Attribute, the sk83 Andale::Attribute layout).
    struct AttsView
    {
        struct Iter
        {
            const AnimOutPhysIn *o;
            bool end;
            operator const ::Andale::Attribute *() const;
        };
        Iter mBegin;
        Iter mEnd;
    };
    struct FlagsView
    {
        const AnimOutPhysIn *o;
        operator unsigned int() const;
    };

    ::Sk8::Physics::AnimOutPhysIn *mS1;
    void *mSideChannel;                                       // Mods::OffBoard::Player::AnimSideChannel
    rw::math::vpu::Matrix44Affine *&poseBuffer;               // & Skate 1 AnimOutPhysIn::poseBuffer
    rw::math::vpu::Matrix44Affine *&localPoseBuffer;          // & Skate 1 AnimOutPhysIn::localPoseBuffer
    int &mNumFramesAirDismountRevert;                         // sk83 +0x2A30: side channel airDismountRevertFrames
    bool &mLivingWorldImpulseActive;                          // & Skate 1
    AttsView attributes;
    FlagsView mFlags;                                         // sk83 +0x2AB4

    AnimOutPhysIn(::Sk8::Physics::AnimOutPhysIn &s1, void *sideChannel, int &revertFrames);
    bool IsDoingAirDismountRevert() const { return (mFlags & kIsDoingAirDismountRevert) != 0; }
};

/// physics_skeleton fields sk83 added (decomp names by use -> the vault names, tools/data/vault_spec.py NAMED_BY_USE):
/// the mod's ext class offboard_ext_physics_skeleton, same collection as Skate 1's Skeleton::mPhysicsSkeletonAttribs.
class PhysicsSkeletonAttribsOB
{
public:
    Attrib::Gen::offboard_ext_physics_skeleton mExt;
    PhysicsSkeletonAttribsOB();
    float OffBoardRootHeight() const { return mExt.SkateRootYOffset(); }       // +0x90
    float OffBoardStepHeightA() const { return mExt.SkateRootCapsuleRadius(); } // +0x98
    float OffBoardStepHeightB() const { return mExt.SkateRootCapsuleLength(); } // +0x9C
};

/// sk83 Skeleton (proxy of Skate 1's Skeleton).
class Skeleton
{
public:
    Skeleton(::Sk8::Physics::Skeleton &s1, ::Sk8::Physics::SkeletonState &s1State);

    ::Sk8::Physics::Skeleton *mS1;

    // ---- members (decomp names; & = Skate 1's member) ---------------------------------------------------------------
    /// PORT-FIX: the player's sk83 PPI view (Skate 1's Skeleton points at Skate 1's PPI; the OffBoard code reads the
    /// sk83 flags and writes mSkateboardOrientation through it).
    const ProcessedPhysIn *mProcessedPhysIn;
    PhysicsSkeletonAttribsOB mPhysicsSkeletonAttribs;                   // sk83 fields only (ext class)
    int mRightToeBaseBoneId;                                            // Skate 1 mSkeletonData.GetBoneId(PART_RIGHTTOEBASE) (Sync)
    const ::Anim::HierarchyData *mHierarchy;                            // Skate 1 mSkeletonData.GetHierarchy() (Sync)
    SkeletonBody *mSkeletonBody;                                        // the player's SkeletonBody proxy
    rw::math::vpu::Matrix44Affine (&mAnimationRecordPoseBuffer)[24];    // & Skate 1 mSkeletonState.mAnimationRecord.mPoseBuffer
    /// & Skate 1 mSkeletonState.mPhysRecord.mCentreOfMass: sk83 +0x2AB0 sits right after the 26-part PhysRecord
    /// arrays that start at +0x1F50 (0x1F50 + 26 * (0x40 + 3 * 0x10) = 0x2AB0), i.e. the physics centre of mass.
    rw::math::vpu::Vector3 &mOffBoardRootPos;
    rw::math::vpu::Vector3 &mCentreOfMassAnim;                          // & Skate 1 mSkeletonState.mCentreOfMassAnim
    PhysicalView *mPhysical;
    AnimOutPhysIn *mAnimOutPhysIn;
    float &mTimeDelta;                                                  // & Skate 1 mTimeDelta
    IIsland *mPhysicsIsland;                                            // the player's world query adapter (glue/worldquery.h)
    int &mTrajNodeBoneId;                                               // & Skate 1 mTrajNodeBoneId
    rw::math::vpu::Matrix44Affine &mAnimToWorldTransform;               // & Skate 1
    rw::math::vpu::Matrix44Affine &mWorldToAnimTransform;               // & Skate 1
    rw::math::vpu::Matrix44Affine &mTrajectoryTransform;                // & Skate 1
    rw::math::vpu::Matrix44Affine &mNextTrajectoryTransform;            // & Skate 1
    rw::math::vpu::Matrix44Affine &mPhysicsSkateboardMtx;               // & Skate 1
    rw::math::vpu::Vector3 mLandingDeckAxis;
    rw::math::vpu::Vector3 mAnimLandingPoint;
    rw::math::vpu::Matrix44Affine &mAnimSkateboardRootTransform;        // & Skate 1 mAnimVolumesPoseBuffer[0]
    rw::math::vpu::Matrix44Affine mSkateRootTransform;
    rw::math::vpu::Matrix44Affine mProxyTransform;
    /// RETAIL (default.xex TU +0x3E10 / +0x401C, UpdateProxyTransform 0x82BDE310): the inner proxy part's (24) transform,
    /// mProxyTransform raised along its up by mProxyHeight + 0.3, and that height (slews by at most 0.04 per update towards
    /// the caller's target: 0.24 walking, 0 elsewhere). The outer part (25) stays at mProxyTransform.
    rw::math::vpu::Matrix44Affine mProxyTransformInner;
    float mProxyHeight;
    rw::math::vpu::Matrix44Affine mSkateboardOrientation;
    rw::math::vpu::Vector3 &mPredictedBoardPos;                         // & Skate 1
    rw::math::vpu::Vector3 mProxyCentre;
    /// & Skate 1 mHookToHips: the skeleton lane showed sk83 +0x3F10 is Skate 2 / Skate 1 mHookToHips (ProcessData copies
    /// it to PPI mCollisionHookToHips where Skate 1 copies mHookToHips).
    rw::math::vpu::Vector3 &mCollisionDisplacement;
    rw::math::vpu::Vector3 mBipedJobInput0;
    rw::math::vpu::Vector3 mBipedJobInput1;
    rw::math::vpu::Vector3 mBipedJobInput2;
    /// sk83 +0x3F50 (Skate 2 0x3DA0): the anim-to-world position velocity. Skate 1 has no such member; the mod writes it
    /// in HC1 (glue/skeleton_frame.cpp) from the frame's anim-to-world move.
    rw::math::vpu::Vector3 mAnimToWorldPosVel;
    rw::math::vpu::Vector3 mLastAnimToWorldPos;                         // mod: the previous position for the above
    bool &mPredictedBoardPosValid;                                      // & Skate 1
    bool mAnimToWorldTransformValid;
    /// sk83 +0x3090 (retail +0x3114): the known air's root offset K = anim-to-world * inverse(reckoning transform), taken
    /// on the first known-air update after an off-board root update (mAnimToWorldTransformValid); the known air then
    /// places the root at K * reckoning transform (UpdateRootTransformsKnownAir 0x82E752F0).
    rw::math::vpu::Matrix44Affine mKnownAirRootOffset;
    Reckoning *mReckoning;                                              // Skate 1's Reckoning seen as the decomp's class
    SkeletonIK *mSkeletonIK;                                            // the player's (mod-owned)
    SkateboardWobble *mSkateboardWobble;                                // the player's (mod-owned)
    float &mJumpAdjustX;                                                // & Skate 1
    float &mJumpAdjustZ;                                                // & Skate 1
    float mJumpHeightOverride;
    bool mSkeletonProxyVolumeEnabled;
    bool mJumpHeightOverrideSet;
    ::Sk8::Actor *mOwner;                                               // Skate 1 mOwner (Sync)
    SkeletonState mSkeletonStateView;

    // ---- decompiled (physicsskeleton.cpp) -------------------------------------------------------------------------
    void SetFootIKTargetPosition(bool isLeft, const rw::math::vpu::Vector3 &pos, float blend);       // 0x82E74290
    void SetFootIKTargetNormal(bool isLeft, const rw::math::vpu::Vector3 &normal);                  // 0x82E74310
    void SetFootIKTargetPositionLocal(bool isLeft, const rw::math::vpu::Vector3 &pos, float blend);  // 0x82E74328
    void StartDeckTakeOffWobble(float strength);                                                   // 0x82E75078
    void UpdateSkateRootTransform();                                                               // 0x82E75780
    void UpdateRootTransformsOffBoardAir(rw::math::vpu::Vector3 comPos, float angle, bool reorient); // 0x82E77478
    void UpdateRootTransformsOffBoard(float angle, const rw::math::vpu::Matrix44Affine &delta, float groundDelta,
                                      const rw::math::vpu::Vector3 &offset, const rw::math::vpu::Vector3 &velocity,
                                      bool reorient);                                              // 0x82E782E0
    void ReorientSkaterUpright();                                                                  // 0x82E6DDD0
    void SetOffBoardSkateRootTransform();                                                          // 0x82E81500
    void DisableProxyVolume();                                                                     // 0x82E81608
    void SetOffBoardAirCollision();                                                                // 0x82E83390
    void CollideWithWorldOnlyOffboard();                                                           // 0x82E8CE90
    void SetOffBoardCollision();                                                                   // 0x82E8CF18
    void UpdateOffBoardAir(ProcessedPhysIn *processedPhysIn, const rw::math::vpu::Matrix44Affine &rootTransform,
                           const rw::math::vpu::Vector3 &comPos, const rw::math::vpu::Vector3 &proxyCentre); // 0x82E91108
    void UpdateOffBoard(ProcessedPhysIn *processedPhysIn, const rw::math::vpu::Matrix44Affine &rootTransform,
                        const rw::math::vpu::Vector3 &proxyCentre);                             // 0x82E91700
    void UpdateLandingOnDeck(ProcessedPhysIn *processedPhysIn, const rw::math::vpu::Vector3 &comPos,
                             float angle, bool reorient);                                          // 0x82E91AD8
    void UpdateOffBoardPushing(ProcessedPhysIn *processedPhysIn, rw::math::vpu::Vector3 worldDelta, float angle,
                               const rw::math::vpu::Vector3 &proxyCentre);                     // 0x82E92B50
    void UpdateRootTransformsKnownAir(const rw::math::vpu::Vector3 &comPos);                     // 0x82E752F0
    void UpdateKnownAir(ProcessedPhysIn *processedPhysIn, const rw::math::vpu::Vector3 &comPos);  // 0x82E91FD8

    // ---- lane B2: physicsskeleton_animattributes_b2.cpp ------------------------------------------------------------
    void ProcessAnimAttributes(ProcessedPhysIn *processedPhysIn, AnimOut *animOut);   // 0x82E8DFF8
    ::Sk8::Input::InputSK8 *GetInput();

    const SkeletonState &GetSkeletonState() const { return mSkeletonStateView; }
    const rw::math::vpu::Matrix44Affine *AnimVolumesPoseBuffer() const { return &mAnimSkateboardRootTransform; }

    // ---- physicsskeleton_b2.cpp -----------------------------------------------------------------------------------
    rw::math::vpu::Vector3 GetTrajectoryWorld();                                        // 0x82E6DD90
    rw::math::vpu::Vector3 GetAnimCentreOfMassAnimSpace();                              // 0x82E6E0A8
    rw::math::vpu::Matrix44Affine GetEffectiveAnimToWorldTransform();                   // 0x82E6E188
    rw::math::vpu::Matrix44Affine GetAnimPartTransformWorldRaw(SkeletonDataBase::PartIndex partIndex); // 0x82E7A198
    rw::math::vpu::Matrix44Affine GetAnimPartTransformRaw(SkeletonDataBase::PartIndex partIndex);  // 0x82E7A280
    void StartDeckLandingWobble(float strength);                                       // 0x82E750A0
    void UpdateProxyTransform(const rw::math::vpu::Vector3 &proxyCentre, float proxyHeight = 0.0f); // 0x82E750C8 (retail 0x82BDE310)
    void SetUpRagdoll(bool bouncy);                                                    // 0x82E885C8
    void SetAirCollision();                                                            // 0x82E886F0
    void SetGroundCollision();                                                         // 0x82E88770
    void SetCollisionState9();                                                         // 0x82E8CE48
    void SetCollisionState10();                                                        // 0x82E8CE50
    void DisableHandCollisions(int hand);                                              // 0x82E832B8
    void DisableLowerLegCollisions(int leg);                                           // 0x82E834F0
    rw::math::vpu::Matrix44Affine GetAnimPartTransformWorld(int part) const;           // 0x82E6DFB8
    rw::math::vpu::Matrix44Affine GetAnimPartTransform(int part) const;                // 0x82E6E068
    rw::physics::RigidBody *GetPartRigidBody(int part);                                // 0x82E6E238

    // ---- forwarded to Skate 1 (glue/ob_views.cpp) ------------------------------------------------------------------
    rw::math::vpu::Matrix44Affine GetPrecalculatedVolumeMtx(SkeletonDataBase::PartIndex partIdx);  // 0x82E7A158
    void DisableIK();                                                                  // 0x82E7A5C0
    void EnableIK();                                                                   // 0x82E7A5B0
    void GeneralUpdate();                                                              // 0x82E90768
    void CollideWithWorldOnly();                                                       // 0x82E88730
    bool CheckForCollisionForceWipeout(float maxContactForce, float maxContactForceArms); // 0x82E72E80
    bool CheckForCollisionWipeout(float maxDisp);                                     // 0x82E73010
    bool CheckForSquashedWipeout(float maxDisplacement);                              // 0x82E73230
    bool IsSkateboardAnimated() const;                                                 // 0x82E80DF0
    void ResetPushAbort();                                                             // 0x82E6E2C0
    void SetLeftHandIKTargetPosition(const rw::math::vpu::Vector3 &pos, float maxArmLength, float blend);    // 0x82E74100
    void SetRightHandIKTargetPosition(const rw::math::vpu::Vector3 &pos, float maxArmLength, float blend);   // 0x82E741A8
    /// inline in sk83: +0x3E70 = pos, +0x3F9C = true
    void SetPredictedSkateboardPos(const rw::math::vpu::Vector3 &pos)
    {
        mPredictedBoardPos = pos;
        mPredictedBoardPosValid = true;
    }
};

} // namespace Physics
} // namespace OB
} // namespace Sk8
