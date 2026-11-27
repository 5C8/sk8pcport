// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Data the skateboard physics shares with animation, AI and collision: animation output, AI input,
/// contacts, grind descriptions and the physics state enums.

#ifndef PHYSICS_PHYSDATA_H
#define PHYSICS_PHYSDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "phystypes_trajectory.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#line 16
#include "anim/shared/names.h"
#include "entity/animoutphysinatts.h"
#include "entity/intents.h"
#include "ext-include/maths/matrix.h"
#include "rw/collision/volume.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/physics/contactmethods.h"
#include "rw/physics/contactspymethods.h"
#include "rw/physics/material.h"
#include "scaffold/core/memory/memcategories.h"
#include "pegasus/raindata.h"

#include <string.h>

namespace Sk8 {
namespace Physics {

/// A push the living world gives the skater: Actor::LivingWorldWipeOut stores the direction away
/// from the source in Actor::mLivingWorldImpulse, handed to the physics in AnimOutPhysIn.
struct ExternalPlayerImpulse
{
    rw::math::vpu::Vector3 mDirection;
};

/// A transform the skater is moved to from outside the physics: Actor::Teleport stores it in
/// Actor::mExternalPlayerReset, handed to the physics in AnimOutPhysIn.
struct ExternalPlayerReset
{
    rw::math::vpu::Matrix44Affine mTransform;
};

/// The animation data the skater physics is set up from (Anim::Animatable::GetPhysInitData): the
/// skeleton hierarchy, its physics parameters and a pose buffer holding the physics T-pose.
struct Init_AnimPhysicsData
{
    const Anim::HierarchyData *hierarchyHandle;
    const Anim::PhysicsParamData_ *physicsParamHandle;
    Anim::PoseBufferExt<rw::math::vpu::Matrix44Affine> pose;
};

} // namespace Physics
} // namespace Sk8
#line 29

namespace Anim {
namespace AnimTree {

class Attribute;

} // namespace AnimTree
} // namespace Anim

namespace Sk8 {
namespace Physics {

class Body;
class Island;
struct PhysOut;

} // namespace Physics
} // namespace Sk8

namespace rw {
namespace physics {

class Assembly;
class ContactSpy;
class World;

} // namespace physics
} // namespace rw

namespace xcore {

class MemCategoryID;

} // namespace xcore

namespace Sk8 {
namespace Physics {

/// What the AI asks of the skateboard physics: a deck transform and velocity to steer to, and the
/// trajectory it expects (the flags say which parts apply).
struct AIPhysicsInput
{
    rw::math::vpu::Matrix44Affine mDesiredDeckTransform;
    rw::math::vpu::Vector3 mDesiredDeckVelocity;
    tTrajectory mTrajectory;
    rw::math::vpu::Vector3 mTrajectoryOffset;
    unsigned int mDoAIAdjust : 1;
    unsigned int mDoDeckPosition : 1;
    unsigned int mDoDeckOrientation : 1;
    unsigned int mDoDeckVelocity : 1;
    unsigned int mTrajectoryEntersGrind : 1;
    unsigned int mValidTrajectory : 1;
    unsigned int mLocalWorldLoaded : 1;

    // 0x827FDF48 (mTrajectory's constructor clears the trajectory)
    AIPhysicsInput()
    {
        Reset();
    }

    /**
      \brief Clears all the flags (nothing of the input applies).
    */
    // 0x827EC1A8
    void Reset()
    {
        mDoAIAdjust = false;
        mDoDeckPosition = false;
        mDoDeckOrientation = false;
        mDoDeckVelocity = false;
        mTrajectoryEntersGrind = false;
        mValidTrajectory = false;
        mLocalWorldLoaded = false;
    }
};

/// Animation output the physics state machine reads each frame (grind animation name and flags).
struct AnimOut
{
    Util::FastString<30> mAnimGrindName;
    unsigned int mGrindFacingForwards : 1;
    unsigned int mNoInputAtt : 1;
    unsigned int mNewAutoPumpAtt : 1;
    unsigned int mIsKickturning : 1;
    unsigned int mIsAnticipating : 1;

    // 0x82D368E8 (Reset, physdata.cpp, inlined)
    AnimOut()
    {
        Reset();
    }

    void FillPhysOut(PhysOut *physOut) const;

    void Reset();
};

/// The trick the animation is playing: its names and gesture, tweak amounts and state bits.
struct AnimOutTrickData
{
    /// What the skater is doing (powerslide, revert, manual, grab, trick, wipeout, ...).
    struct AnimTrickBits
    {
        unsigned int mIsFSPowerslide : 1;
        unsigned int mIsBSPowerslide : 1;
        unsigned int mIsFSRevert : 1;
        unsigned int mIsBSRevert : 1;
        unsigned int mIsNoseManual : 1;
        unsigned int mIsTailManual : 1;
        unsigned int mIsGrabbing : 1;
        unsigned int mIsTrick : 1;
        unsigned int mIsWipeout : 1;
        unsigned int mIsRideIdle : 1;
        unsigned int mIsLanding : 1;
        unsigned int mIsSwitching : 1;

        // 0x82A3A7D8: clears the whole word, not only the 12 bits.
        void Reset()
        {
            memset(this, 0, sizeof(*this));
        }
    };

    static const Util::FastString<36> kInvalidTrick;
    Util::FastString<36> mName;
    Util::FastString<36> mName2;
    Util::FastString<36> mTrickGesture;
    AnimOutTrickData::AnimTrickBits mAnimTrickBits;
    float mTweakX;
    float mTweakY;

    // 0x82A4D510
    AnimOutTrickData()
    {
        Reset();
    }

    /**
      \brief No trick: invalid names, no tweak, no bits.
    */
    // 0x82A4BB68
    void Reset()
    {
        mName = kInvalidTrick;
        mName2 = kInvalidTrick;
        mTrickGesture = kInvalidTrick;
        mTweakX = 0.0f;
        mTweakY = 0.0f;
        mAnimTrickBits.Reset();
    }
};

/// Everything the animation hands to the physics each frame: the skeleton pose (world and local,
/// mSize bones), motion graph intents and attributes, stance flags, the trick being played, and
/// impulses, AI input and resets requested from outside.
struct AnimOutPhysIn
{
    rw::math::vpu::Matrix44Affine *poseBuffer;
    rw::math::vpu::Matrix44Affine *localPoseBuffer;
    Sk8::Intents motionGraphIntents;
    Sk8::Skater::AnimOutPhysInAtts attributes;
    bool mBoardIsFlipped;
    bool mIsRidingSwitch;
    bool mIsRidingFakie;
    bool mIsWeightForwards;
    bool mIsRegularStance;
    int mSize;
    float mTimeDelta;
    float mCompression;
    AnimOutTrickData mTrickData;
    ExternalPlayerImpulse mLivingWorldImpulse;
    bool mLivingWorldImpulseActive;
    AIPhysicsInput mAIPhysicsInput;
    bool mAIPhysicsInputActive;
    ExternalPlayerReset mExternalPlayerReset;
    bool mExternalPlayerResetActive;
    bool mPreventManualRespawn;
    float mTruckTightness;
    float mWheelHardness;
    bool mIsForceBraking;

    /**
      \brief Allocates the two pose buffers (identity bones) and sets the defaults.
      \param size  Number of bones.
    */
    // 0x82A5A7F0
    AnimOutPhysIn(int size)
    {
        mSize = size;
        localPoseBuffer = new (kMemCategory_Physics, "LocalPoseBuffer", EA::Allocator::MEM_PERM) rw::math::vpu::Matrix44Affine[size];
        poseBuffer = new (kMemCategory_Physics, "PoseBuffer", EA::Allocator::MEM_PERM) rw::math::vpu::Matrix44Affine[size];
        mTimeDelta = 1.0f / 60.0f;
        mLivingWorldImpulseActive = false;
        mAIPhysicsInputActive = false;
        mIsRidingSwitch = false;
        mIsRidingFakie = false;
        mCompression = 0.5f;
        mIsWeightForwards = false;
        mIsRegularStance = false;
        mPreventManualRespawn = false;
        mIsForceBraking = false;
        mTruckTightness = 0.0f;
        mWheelHardness = 0.0f;
        // mBoardIsFlipped and mExternalPlayerResetActive are left as they are.

        for (int bone = 0; bone < size; ++bone)
        {
            localPoseBuffer[bone] = rw::math::vpu::GetMatrix44Affine_Identity();
            poseBuffer[bone] = rw::math::vpu::GetMatrix44Affine_Identity();
        }
    }

    // 0x82A4D6D8
    ~AnimOutPhysIn()
    {
        delete[] poseBuffer;
        delete[] localPoseBuffer;
    }
};

/// Collision groups of the physics parts (skateboard, skeleton, camera, phantoms, living world).
enum CollisionGroup
{
    GR_DEFAULT = 0,
    GR_NO_COLLISION = 1,
    GR_SKATEBOARD_COLLIDE_WITH_WORLD_ONLY = 2,
    GR_SKELETON_COLLIDE_WITH_WORLD_ONLY = 3,
    GR_SKATEBOARD = 4,
    GR_CAMERA = 5,
    GR_SKELETON = 6,
    GR_SKELETON_RAGDOLL = 7,
    GR_PHANTOM = 8,
    GR_PHANTOM_COLLIDE = 9,
    GR_LW_VEHICLE_WORLD = 10,
    GR_LW_VEHICLE_SKATER = 11,
    GR_LW_PED_WORLD = 12,
    GR_LW_PED_SKATER = 13,
    NB_COLLISION_GROUPS = 14,
};

/// Working data of the optimized collision job: per assembly, the parts that can touch the ground,
/// the world triangles ripped around them and the contacts found (one set per assembly).
struct CollisionJobAssemblyData
{
    static const unsigned int MAX_GROUND_COLLIDING_PARTS = 25;
    unsigned int numTriangleInstances;
    bool spew;
    rw::collision::GPInstance partInstances[MAX_GROUND_COLLIDING_PARTS];
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> partInstanceBBoxes[MAX_GROUND_COLLIDING_PARTS];
    rw::physics::Material partInstanceMaterial[MAX_GROUND_COLLIDING_PARTS];
    unsigned int partInstanceSurfaceIDs[MAX_GROUND_COLLIDING_PARTS];
    float partInstancePadding[MAX_GROUND_COLLIDING_PARTS];
    unsigned int numPartInstances;
    unsigned int partInstanceToPartMap[MAX_GROUND_COLLIDING_PARTS];
    bool isOnGround;
    bool isSkateboard;
};

struct ContactCache
{
    typedef char compileTimeAssert125[1];
    static const unsigned int MAX_CONTACTS = 80;
    unsigned int numContacts;
    bool tooManyContacts;
    __declspec(align(256)) rw::physics::Contact contacts[MAX_CONTACTS];  // at 256 in the PDB layout
};

struct TriangleCache
{
    static const unsigned int MAX_TRIANGLE_INSTANCES = 500;
    rw::collision::GPTriangle triangleInstances[MAX_TRIANGLE_INSTANCES];
};

struct CollisionJobData
{
    rw::physics::World *world;
    static const unsigned int MAX_STATIC_MESHES = 256;
    rw::physics::Assembly *activeAssemblies[14];
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> activeAssemblyBBoxes[14];
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> partBBoxes[14][CollisionJobAssemblyData::MAX_GROUND_COLLIDING_PARTS];
    unsigned int numActiveAssemblies;
    const rw::physics::Assembly *staticMeshes[MAX_STATIC_MESHES];
    unsigned int numStaticMeshes;
    rw::physics::Material meshMaterial;
    __declspec(align(128)) CollisionJobAssemblyData assemblyData[15];  // aligned as the PDB offsets show (12800, 106240)
    __declspec(align(128)) TriangleCache triangleCache[15];
    ContactCache contactCache[15];
};

/// A contact of a physics body as the game handles it: the rw::physics contact, its normal (scaled),
/// position, relative velocity and the two bodies.
struct ContactInfo
{
    rw::physics::ContactSpy *pContactSpy;
    rw::math::vpu::Vector3 normal;
    rw::math::vpu::Vector3 pos;
    rw::math::vpu::Vector3 relativeVel;
    unsigned int tag;
    unsigned int surfaceID;
    Body *pBodyThis;
    Body *pBodyOther;
    bool selfColliding;
    bool isThisBodyA;

    /**
      \brief Takes the contact's frame from the contact spy: normal = frame x axis * normalMultiplier,
             position = frame origin.
    */
    // 0x82D110D0
    ContactInfo(rw::physics::ContactSpy *c, unsigned int t, unsigned int sID, Body *pBodyThis, Body *pBodyOther, const rw::math::vpu::Vector3 &relativeVel, float normalMultiplier, bool selfColliding, bool isThisBodyA)
        : pContactSpy(c),
          normal(c->GetFrame().xAxis * normalMultiplier),
          pos(c->GetFrame().wAxis),
          relativeVel(relativeVel),
          tag(t),
          surfaceID(sID),
          pBodyThis(pBodyThis),
          pBodyOther(pBodyOther),
          selfColliding(selfColliding),
          isThisBodyA(isThisBodyA)
    {
    }
};

/// Debug display of one skateboard force (eSkateboardForceType): colour, scale, life time.
class DeckForceTuning
{
public:
    Attrib::Types::FloatColour mForceColour;
    float mForceDisplayScale;
    unsigned char mLifeTime;
    bool mDisplay;
    const char *mForceType;
};

/// Air-to-grind adjustment: the board point that should meet the grind and its target angles.
enum eGrindAirAdjust_Contact
{
    GRIND_AIR_CONTACT_DECK = 0,
    GRIND_AIR_CONTACT_NOSE = 1,
    GRIND_AIR_CONTACT_FRONT_TRUCK = 2,
    GRIND_AIR_CONTACT_BACK_TRUCK = 3,
    GRIND_AIR_CONTACT_TAIL = 4,
    NUM_GRIND_AIR_CONTACTS = 5,
};

struct GrindAirAdjustTargets
{
    float mAngle;
    float mAngleRange;
    float mMaxDistance;
    float mAngleAssistFactor;
    eGrindAirAdjust_Contact mContact;
};

/// A grind as the physics describes it (GrindChromosome): approach side, board location on the
/// rail, twist, tilt, orientation and the resulting grind type.
enum eGrindApproach
{
    GRIND_APPROACH_FRONTSIDE = 0,
    GRIND_APPROACH_BACKSIDE = 1,
    GRIND_APPROACH_NUM = 2,
};

enum eGrindLocation
{
    GRIND_LOCATION_NOSE = 0,
    GRIND_LOCATION_TAIL = 1,
    GRIND_LOCATION_NUM = 2,
};

enum eGrindOrientation
{
    GRIND_ORIENTATION_FORWARDS = 0,
    GRIND_ORIENTATION_BACKWARDS = 1,
    GRIND_ORIENTATION_NUM = 2,
};

enum eGrindTilt
{
    GRIND_TILT_ABOVE = 0,
    GRIND_TILT_BELOW = 1,
    GRIND_TILT_NUM = 2,
};

enum eGrindTwist
{
    GRIND_TWIST_YES = 0,
    GRIND_TWIST_NO = 1,
    GRIND_TWIST_NUM = 2,
};

enum eGrindType
{
    GRIND_TYPE_NONE = -1,
    GRIND_TYPE_5050 = 0,
    GRIND_TYPE_BOARDSLIDE = 1,
    GRIND_TYPE_TIPSLIDE = 2,
    GRIND_TYPE_5_O = 3,
    GRIND_TYPE_BACKSLASH = 4,
    GRIND_TYPE_NUM = 5,
};

struct GrindChromosome
{
    eGrindApproach mGrindApproach;
    eGrindLocation mGrindLocation;
    eGrindTwist mGrindTwist;
    eGrindTilt mGrindTilt;
    eGrindOrientation mGrindOrientation;
    eGrindType mGrindType;

    // 0x82D50D10
    GrindChromosome()
    {
        Reset();
    }

    void Reset();

    bool operator==(const GrindChromosome &gc) const;
};

/// The rail, ledge or coping being ground: surface types, geometry and the primitive (spline
/// segment) it lies on.
struct GrindSurfaceInfo
{
    pegasus::tAudioSurfaceType mAudioSurfaceType;
    pegasus::tPhysicsSurfaceType mPhysicsSurfaceType;
};

enum eGrindGeometryType
{
    GRIND_GEOMETRY_TYPE_THIN_RAIL = 0,
    GRIND_GEOMETRY_TYPE_FAT_RAIL = 1,
    GRIND_GEOMETRY_TYPE_LEDGE = 2,
    GRIND_GEOMETRY_TYPE_NUM = 3,
};

struct GrindGeometry
{
    rw::math::vpu::Vector3 mLine1HitPos;
    rw::math::vpu::Vector3 mLine2HitPos;
    rw::math::vpu::Vector3 mUpmostNormal;
    rw::math::vpu::Vector3 mPrimitiveDir;
    rw::math::vpu::Vector3 mHighSideDir;
    float mLoNormalLimitAngle;
    float mHiNormalLimitAngle;
    eGrindGeometryType mGrindGeometryType;
    GrindSurfaceInfo mGrindSurfaceInfo;
    unsigned int mUncertain : 1;
    unsigned int mIsCurb : 1;
    unsigned int mIsApex : 1;
    unsigned int mIsStair : 1;

    GrindGeometry();
};

struct GrindPrimitive
{
    rw::math::vpu::Vector3 mStartPoint;
    rw::math::vpu::Vector3 mEndPoint;
    pegasus::tSplineHeader *mpSplineHeader;

    GrindPrimitive(const pegasus::tSplineSegment *segment);

    // 0x82972570
    GrindPrimitive()
    {
    }
};

/// Result of looking for a grind: where the grind is, how it is entered and its parameters.
enum eGrindEntryType
{
    GRIND_ENTRY_RIDE_FROM_ABOVE = 0,
    GRIND_ENTRY_RIDE_FROM_BELOW = 1,
    GRIND_ENTRY_RIDE_INTO_COPING = 2,
    GRIND_ENTRY_STAY_IN_GRIND = 3,
    GRIND_ENTRY_GRIND_TO_GRIND = 4,
    GRIND_ENTRY_AIR_TO_GRIND = 5,
    GRIND_ENTRY_DROP_IN = 6,
    GRIND_ENTRY_NUM = 7,
};

struct GrindInvestigation
{
    rw::math::vpu::Vector3 mPrimitiveTangent;
    rw::math::vpu::Vector3 mPrimitiveLocation;
    rw::math::vpu::Vector3 mGrindDir;
    rw::math::vpu::Vector3 mGrindNormal;
    rw::math::vpu::Vector3 mTargetUpVector;
    rw::math::vpu::Vector3 mEngagementVelocity;
    rw::math::vpu::Vector3 mFrontPrimitiveLocation;
    rw::math::vpu::Vector3 mRearPrimitiveLocation;
    rw::math::vpu::Vector3 mHangPrimitiveLocation;
    eGrindType mGrindType;
    eGrindEntryType mGrindEntryType;
    GrindPrimitive mGrindPrimitive;
    GrindPrimitive mHangPrimitive;
    GrindGeometry mGrindGeometry;
    bool mIsGrindPossible;
    float mGrindImpactSpeed;
    float mFrictionTimeScalar;
    float mExitTiltAngleDeg;
    float mTruckGrindControlLR;
    float mTruckGrindControlUD;
    float mGravityReliefTimer;
    unsigned int mBalanceRequestsAutoExit : 1;
    unsigned int mShouldGrindStateEngage : 1;
    unsigned int mGrindOnFront : 1;
    unsigned int mLooseEndMustRise : 1;
    unsigned int mHangPrimitiveExists : 1;
    unsigned int mHangPrimitiveIsBoardslide : 1;
    unsigned int mGrabTipslide : 1;

    // 0x82D11170 (Reset, physdata.cpp: memset of the whole investigation, inlined)
    GrindInvestigation()
    {
        Reset();
    }

    void Reset();
};

/// Small physics helper types: skateboard init data, island context, PID controller state.
struct Init_SkateboardData
{
    int dummy;
};

/// Initialisation data for an IPhysical: its animation physics data and skateboard data.
struct Init_IPhysical
{
    Init_AnimPhysicsData animPhysicsData;
    Init_SkateboardData skateboardData;
};

struct IslandContext
{
    Island *island;
    float dt;
};

class PhysicsControllerData
{
public:
    float mPVal;
    float mIVal;
    float mDVal;
    float mIntegralVal;
};

/// Collision groups of the collision primitives.
enum PrimitiveCollisionGroup
{
    PRIMCOLL_WORLD = 0,
    PRIMCOLL_UNUSED = 1,
    PRIMCOLL_TEMPORARY_PIPELINE_INVALID_SURFACE = 2,
    PRIMCOLL_WORLDONLY = 3,
    PRIMCOLL_NOTWORLD = 4,
    PRIMCOLL_SKATEBOARD_WHEELS = 5,
    NUM_PRIMCOLL_GROUPS = 6,
};

/// A jump the skateboard should do: its new velocity and centre of mass height.
struct SkateboardJumpInfo
{
    rw::math::vpu::Vector3 mNewVelocity;
    float mCentreOfMassHeight;
    bool mDoJump;

    // 0x82D71500
    SkateboardJumpInfo()
        : mNewVelocity(0.0f, 0.0f, 0.0f), mCentreOfMassHeight(0.0f), mDoJump(false)
    {
    }
};

/// Skeleton parts, collision parts and damage levels.
enum SkeletonBodyParts
{
    SPECIFIC_BODY_PART_GROIN = 0,
    SPECIFIC_BODY_PART_FACE = 1,
    NUM_SPECIFIC_BODY_PARTS = 2,
};

enum SkeletonCollisionPart
{
    SKELETON_COLLISION_HEAD = 0,
    SKELETON_COLLISION_START = 0,
    SKELETON_COLLISION_TORSO = 1,
    SKELETON_COLLISION_LEFTARM = 2,
    SKELETON_COLLISION_RIGHTARM = 3,
    SKELETON_COLLISION_LEFTLEG = 4,
    SKELETON_COLLISION_RIGHTLEG = 5,
    SKELETON_COLLISION_LEFTFOOT = 6,
    SKELETON_COLLISION_RIGHTFOOT = 7,
    NUM_SKELETON_COLLISION_PARTS = 8,
};

/// Physics states, categories, substates and the other skateboard enums below.
struct StatsKeeperData
{
};

enum eFilteredPhysicsState
{
    FILTERED_PHYSICS_STATE_INVALID = 0,
    FILTERED_PHYSICS_STATE_GROUND = 1,
    FILTERED_PHYSICS_STATE_AIR = 2,
    FILTERED_PHYSICS_STATE_GRIND = 3,
    FILTERED_PHYSICS_STATE_WIPEOUT = 4,
    FILTERED_PHYSICS_STATE_TELEPORT = 5,
    FILTERED_PHYSICS_STATE_NUM = 6,
};

enum eGrindAirAdjust_List
{
    GRIND_AIR_BOARDSLIDE_DECK = 0,
    GRIND_AIR_BOARDSLIDE_DECK_FLIPPED = 1,
    GRIND_AIR_NOSESLIDE_1_NOSE = 2,
    GRIND_AIR_NOSESLIDE_2_NOSE = 3,
    GRIND_AIR_NOSESLIDE_1_TAIL = 4,
    GRIND_AIR_NOSESLIDE_2_TAIL = 5,
    GRIND_AIR_5050_DECK = 6,
    GRIND_AIR_5_0_FRONT_TRUCK = 7,
    GRIND_AIR_5_0_BACK_TRUCK = 8,
    GRIND_AIR_LIST_SIZE = 9,
};

enum eGrindAirAdjust_Type
{
    GRIND_AIR_TIPSLIDE_NOSE = 0,
    GRIND_AIR_TIPSLIDE_TAIL = 1,
    GRIND_AIR_BOARDSLIDE = 2,
    GRIND_AIR_5050 = 3,
    GRIND_AIR_5_0_FRONT = 4,
    GRIND_AIR_5_0_BACK = 5,
    NUM_GRIND_AIR_TYPES = 6,
};

enum eGrindSubstate
{
    GRIND_SUBSTATE_INVALID = 0,
    GRIND_SUBSTATE_CONTACT = 1,
    GRIND_SUBSTATE_INVOLUNTARY_EXIT = 2,
    GRIND_SUBSTATE_NUM = 3,
};

enum ePhysicsCategory
{
    PHYSICS_CATEGORY_INVALID = 0,
    PHYSICS_CATEGORY_GROUND = 100,
    PHYSICS_CATEGORY_AIR = 200,
    PHYSICS_CATEGORY_WIPEOUT = 300,
    PHYSICS_CATEGORY_GRIND = 400,
    PHYSICS_CATEGORY_OTHER = 500,
};

enum ePhysicsState
{
    PHYSICS_STATE_INVALID = 0,
    PHYSICS_STATE_PHYSICS_GROUND = 100,
    PHYSICS_STATE_SLIDE_GROUND = 101,
    PHYSICS_STATE_REVERT_GROUND = 102,
    PHYSICS_STATE_GROUND_ANIMATION = 103,
    PHYSICS_STATE_FOLLOW_PATH = 104,
    PHYSICS_STATE_PHYSICS_AIR = 200,
    PHYSICS_STATE_KNOWN_AIR = 201,
    PHYSICS_STATE_WIPEOUT_GROUND = 300,
    PHYSICS_STATE_GRIND_BOARDSLIDE = 400,
    PHYSICS_STATE_GRIND_5050 = 401,
    PHYSICS_STATE_GRIND_TIPSLIDE = 402,
    PHYSICS_STATE_GRIND_5_O = 403,
    PHYSICS_STATE_GRIND_BACKSLASH = 404,
    PHYSICS_STATE_SLEEPING = 500,
    PHYSICS_STATE_NONSPECIFIC = 501,
    PHYSICS_STATE_TELEPORTING = 502,
    PHYSICS_STATE_UPPER_LIMIT = 503,
};

enum eSkateboardForceType
{
    kFrictionForce = 0,
    kSlideFrictionForce = 1,
    kBrakeForce = 2,
    kPushForce = 3,
    kFrontFootForce = 4,
    kRearFootForce = 5,
    kSpeedConservationForce = 6,
    kManualCorrectiveForce = 7,
    kPumpForce = 8,
    kPowerSlideForce = 9,
    kGrindBalanceForce = 10,
    kGrindAlignForce = 11,
    kBoardslideAlignForce1 = 12,
    kBoardslideAlignForce2 = 13,
    kBoardslideLevelForce = 14,
    kCollisionResponseForce = 15,
    kWallForce = 16,
    kAntiTorqueNudge = 17,
    kUnknownTemporaryForce = 18,
    kNumSkateBoardForceTypes = 19,
};

enum eSkatingGrindType
{
    INVALID = 0,
    FS_LIP = 1,
    FS_BOARD = 2,
    FS_50_50 = 3,
    FS_NOSESLIDE = 4,
    FS_TAILSLIDE = 5,
    FS_NOSEGRIND = 6,
    FS_5_O = 7,
    FS_SALAD = 8,
    FS_SMITH = 9,
    FS_FEEBLE = 10,
    FS_WILLY = 11,
    FS_OVERWILLY = 12,
    FS_NOSEBLUNT = 13,
    FS_BLUNT = 14,
    FS_CROOK = 15,
    FS_OVERCROOK = 16,
    BS_LIP = 17,
    BS_BOARD = 18,
    BS_50_50 = 19,
    BS_NOSESLIDE = 20,
    BS_TAILSLIDE = 21,
    BS_NOSEGRIND = 22,
    BS_5_O = 23,
    BS_SALAD = 24,
    BS_SMITH = 25,
    BS_FEEBLE = 26,
    BS_WILLY = 27,
    BS_OVERWILLY = 28,
    BS_NOSEBLUNT = 29,
    BS_BLUNT = 30,
    BS_CROOK = 31,
    BS_OVERCROOK = 32,
    NUM_SKATING_GRIND_TYPES = 33,
};

enum eSkeletonDamageLevel
{
    eDAMAGELEVEL_FINE = 0,
    eDAMAGELEVEL_BRUISED = 1,
    eDAMAGELEVEL_SPRAINED = 2,
    eDAMAGELEVEL_BROKEN = 3,
};

enum eSketchyAnimResult
{
    SKETCHY_ANIM_STRAIGHT = 0,
    SKETCHY_ANIM_SKETCHY = 1,
    SKETCHY_ANIM_SPIN = 2,
    SKETCHY_ANIM_NUM = 3,
};

enum eWheelIndex
{
    WHEEL_FRONT_LEFT = 0,
    WHEEL_FRONT_RIGHT = 1,
    WHEEL_REAR_LEFT = 2,
    WHEEL_REAR_RIGHT = 3,
    WHEEL_NUM = 4,
};

/// Animation and score names the physics compares against.
extern Util::FastString<30> NULL_SKATINGGRINDNAME;
extern Util::FastString<36> ANIM_NAME_IDLE;
extern Util::FastString<36> ANIM_NAME_WIPEOUT;
extern Util::FastString<36> ANIM_NAME_LAND;
extern Util::FastString<36> ANIM_NAME_SWITCHING;
extern Util::FastString<36> ANIM_NAME_UP;
extern Util::FastString<36> ANIM_NAME_DOWN;
extern Util::FastString<36> ANIM_NAME_LEFT;
extern Util::FastString<36> ANIM_NAME_RIGHT;
extern Util::FastString<36> ScoreFSPowerslide;
extern Util::FastString<36> ScoreBSPowerslide;
extern Util::FastString<36> ScoreNosemanual;
extern Util::FastString<36> ScoreTailmanual;
extern Util::FastString<36> ScoreWipeout;
extern Util::FastString<36> ScoreLand;
extern Util::FastString<36> ScoreRidingidle;
extern Util::FastString<36> ScoreSwitching;

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_PHYSDATA_H
