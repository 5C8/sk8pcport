// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics skateboard: construction and reload of the board body, the per-update force list,
/// the dynamic up vector, the physics error blend towards the animated board and the physics output.

#include "physicsskateboard.h"

#include "physicsskateboardbody.h"
#include "speedwobble.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics.h"
#include "generated/attribsys/classes/physics_airstates.h"
#include "generated/attribsys/classes/physics_animation.h"
#include "generated/attribsys/classes/physics_reckoning.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/physicsutility.h"
#include "physics/privatephysdata.h"
#include "physics/systems/physicspumping.h"
#include "physics/systems/physicsreckoning.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_platform_inline.h"
#include "rw/physics/assembly.h"
#include "rw/physics/part.h"
#include "rw/physics/rigidbodymethods.h"
#include "scaffold/core/math/math.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "util/globalattributecollection.h"
#include "util/synclog.h"

/// The attribute collection "debug" (Attrib::StringToKey("debug")).
#define PHYSICSDECK_COLLECTION_DEBUG 0x550740B00AA8D4ACull

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

enum
{
    /// The DeckForcesDebug entry that tunes the arrow of the summed deck force (DrawCumulativeForceArrow).
    kCumulativeForceTuning = kNumSkateBoardForceTypes + 1,
};

/**
  \brief Builds the board: no forces, identity transforms, the debug deck attributes, a speed wobble
         and the board body at mtx (kept over island resets).
  \param physical         The physical (not stored).
  \param owner            The entity that owns the board.
  \param processedPhysIn  The processed physics input the toolkit reads.
  \param reckoning        The reckoning system (ground transform, up vector).
  \param pumping          The pumping system.
  \param mtx              The board's starting transform.
*/
// 0x82D8AFB0
#line 100
Skateboard::Skateboard(IPhysical *physical, Sk8::Entity *owner, const ProcessedPhysIn *processedPhysIn, Reckoning *reckoning, Pumping *pumping, const rw::math::vpu::Matrix44Affine &mtx)
    : Sk8::ISkateboard(owner), mOwnerEntity(owner), mEffectiveTransform(rw::math::vpu::GetMatrix44Affine_Identity()), mExpectedDisplacement(0.0f, 0.0f, 0.0f), mUpVectorDynamic(0.0f, 1.0f, 0.0f), mUpVectorDynamicSpeed(0.0f, 1.0f, 0.0f), mContactAcceleration(0.0f, 0.0f, 0.0f), mAverageGroundNormal(0.0f, 0.0f, 0.0f), mJumpDV(0.0f, 0.0f, 0.0f), mJumpNormal(0.0f, 1.0f, 0.0f), mSkateboardErrorQuat(rw::math::vpu::GetQuaternion_Identity()), mDeckTilt(0.0f), mTargetSpeed(0.0f), mManualErrorIntegral(0.0f), mManualLastTargetAngle(0.0f), mManualLastActualAngle(0.0f), mManualTorque(0.0f), mManualUpdateTimeSinceReset(0.0f), mManualSpinAngle(0.0f), mEnableDeckTimer(0), mPhysicsErrorBlending(false), mWantsRespawn(false), mReckoning(reckoning), mPumping(pumping), mSpeedWobble(NULL), mProcessedPhysIn(processedPhysIn), mShouldResetSpeedModel(0), mDebugAttributes(PHYSICSDECK_COLLECTION_DEBUG, 0)
{
    mSpeedWobble = new (kMemCategory_Physics, "SpeedWobble", EA::Allocator::MEM_PERM) SpeedWobble();
    mSkateboardBody = new (kMemCategory_Physics, "SkateboardBody", EA::Allocator::MEM_PERM) SkateboardBody(this, owner, mtx);
    mSkateboardBody->PersistOnReset();
    mDeckRigidBody = mSkateboardBody->GetAssembly()->Part(SkateboardBody::DECK).GetBody();

    ResetForces();
}

/// Deletes the speed wobble and the board body.
// 0x82D88948
#line 116
Skateboard::~Skateboard()
{
    delete mSpeedWobble;
    delete mSkateboardBody;
}

/// The island that simulates the board.
// 0x82D6ED08
#line 124
Island *Skateboard::GetPhysicsIsland()
{
    return mSkateboardBody->GetPhysicsIsland();
}

/// The island that simulates the board.
// 0x82D6ED18
#line 128
const Island *Skateboard::GetPhysicsIsland() const
{
    return mSkateboardBody->GetPhysicsIsland();
}

/**
  \brief Debug draw: an arrow from the deck along the summed force displacement of the deck, when the
         deck forces are shown and the cumulative arrow is enabled.
*/
// 0x82D74B20
#line 136
void Skateboard::DrawCumulativeForceArrow()
{
    if (mDebugAttributes.deckshowforces())
    {
        const DeckForceTuning &tuning = mDebugAttributes.DeckForcesDebug(kCumulativeForceTuning);
        if (tuning.mDisplay)
        {
            const rw::math::vpu::Vector3 skateboardpos = mSkateboardBody->GetPosition(SkateboardBody::DECK).GetW();
            const rw::math::vpu::Vector3 forceDisplacement = mDeckRigidBody->GetForceDisplacement();
            const float displayScale = tuning.mForceDisplayScale * mDebugAttributes.GlobalForceDisplayMult();
            Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            overlay.DrawArrow(skateboardpos, skateboardpos + forceDisplacement * displayScale, xcore::tRGBA::kWhite, xcore::tRGBA(tuning.mForceColour.r, tuning.mForceColour.g, tuning.mForceColour.b, tuning.mForceColour.a), tuning.mLifeTime);
        }
    }
}

/**
  \brief Debug draw of one collected force: an arrow from the point it acts on (deck space, through the
         effective transform) along the force, when the force is not zero and its type is enabled.
  \param forcetype        What the force is for (selects the colour, scale and life time).
  \param skateboardForce  The force and its deck-local point.
*/
// 0x82D74D00
#line 154
void Skateboard::DrawForceArrow(eSkateboardForceType forcetype, const Skateboard::SkateboardForce &skateboardForce)
{
    if (rw::math::vpu::Magnitude(skateboardForce.mWorldSpaceForce) > 0.00001f)
    {
        const DeckForceTuning &tuning = mDebugAttributes.DeckForcesDebug(forcetype);
        if (tuning.mDisplay)
        {
            const rw::math::vpu::Vector3 world_space_arrow_pos = GetEffectiveTransform().GetW() + rw::math::vpu::TransformVector(skateboardForce.mLocalSpacePos, GetEffectiveTransform());
            const float displayScale = mDebugAttributes.GlobalForceDisplayMult() * tuning.mForceDisplayScale;
            Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            overlay.DrawArrow(world_space_arrow_pos, world_space_arrow_pos + skateboardForce.mWorldSpaceForce * displayScale, xcore::tRGBA::kWhite, xcore::tRGBA(tuning.mForceColour.r, tuning.mForceColour.g, tuning.mForceColour.b, tuning.mForceColour.a), tuning.mLifeTime);
        }
    }
}

/**
  \brief Blends the stored physics error rotation towards none and applies what is left of it to the
         animated board transform. How much of the error remains comes from the error angle through
         the PhysToAnim graph (fast or slow); at 0.95 or more the blend is over.
  \param boardTransform  The animated board transform.
  \param bUseFastBlend   Use the fast blend graph.
  \return                boardTransform with the remaining error rotation applied before it.
*/
// 0x82D74FB8
#line 174
rw::math::vpu::Matrix44Affine Skateboard::BlendToAnimatedBoard(const rw::math::vpu::Matrix44Affine &boardTransform, bool bUseFastBlend)
{
    rw::math::vpu::Matrix44Affine newTransform;
    rw::math::vpu::Vector3 axis;
    rw::math::vpu::VecFloat angle;
    rw::math::vpu::AxisAngleFromQuaternion(mSkateboardErrorQuat, axis, angle);

    angle = rw::math::vpu::Abs(rw::math::vpu::NormalizeAngle(angle));

    if (TheGlobalAttributeCollection::Get().physics_airstates_default->DisplayPhysToAnimDebug())
    {
        TheDebugOverlay::Get().DrawText2D(500, 480, xcore::tRGBA::kWhite, true, "Angle %f", static_cast<float>(angle));
    }

    float blend;
    if (bUseFastBlend)
    {
        blend = TheGlobalAttributeCollection::Get().physics_airstates_default->PhysToAnimFast().Evaluate(angle);
    }
    else
    {
        blend = TheGlobalAttributeCollection::Get().physics_airstates_default->PhysToAnimSlow().Evaluate(angle);
    }

    if (blend >= 0.95f)
    {
        mPhysicsErrorBlending = false;
        newTransform = boardTransform;
    }
    else
    {
        if (TheGlobalAttributeCollection::Get().physics_airstates_default->DisplayPhysToAnimDebug())
        {
            TheDebugOverlay::Get().DrawText2D(500, 500, xcore::tRGBA::kWhite, true, "blend: %f ", blend);
        }

        const rw::math::vpu::Quaternion source = mSkateboardErrorQuat;
        const rw::math::vpu::Quaternion target = rw::math::vpu::GetQuaternion_Identity();
        mSkateboardErrorQuat = rw::math::vpu::SLerp(source, target, rw::math::vpu::VecFloat(blend));

        newTransform = rw::math::vpu::Mult(rw::math::vpu::Matrix44AffineFromQuaternion(mSkateboardErrorQuat), boardTransform);
    }

    return newTransform;
}

/**
  \brief The deck transform, turned half a turn about its y axis while the skateboard is flipped
         (x and z axes negated).
*/
// 0x82D71DD8
#line 233
rw::math::vpu::Matrix44Affine Skateboard::GetEffectiveTransform() const
{
    rw::math::vpu::Matrix44Affine effectiveTransform = mSkateboardBody->GetPosition(SkateboardBody::DECK);

    if (mProcessedPhysIn->mSkateboardFlipped)
    {
        effectiveTransform.xAxis = -effectiveTransform.xAxis;
        effectiveTransform.zAxis = -effectiveTransform.zAxis;
    }

    return effectiveTransform;
}

/// The deck's linear velocity.
// 0x82D753E8
#line 250
rw::math::vpu::Vector3 Skateboard::GetDeckVelocity() const
{
    XCORE_ASSERT(mSkateboardBody);
    return mSkateboardBody->GetAssembly()->Part(SkateboardBody::DECK).GetBody()->GetVelocity();
}

/// Debug draw of the board body.
// 0x82D754B0
#line 262
void Skateboard::DebugDraw()
{
    mSkateboardBody->DebugDraw();
}

/// No debug output.
// 0x82D6ED28
#line 270
void Skateboard::DebugOutput()
{
}

/**
  \brief Rebuilds the board body at the current deck transform; a board lying upside down (deck
         y axis pointing down) is first turned half a turn about z and lifted 0.4.
*/
// 0x82D8B608
#line 282
void Skateboard::Reload()
{
    rw::math::vpu::Matrix44Affine mtx = mSkateboardBody->GetPosition(SkateboardBody::DECK);

    if (0.0f > mtx.GetY().GetY())
    {
        const rw::math::vpu::Matrix44Affine flipped = rw::math::vpu::Mult(rw::math::vpu::Matrix44AffineFromZRotationAngle(rw::math::vpu::VecFloat(rw::math::fpu::PI)), mtx);
        rw::math::vpu::Vector3 pos = flipped.wAxis;
        pos.mV.y += 0.4f;
        mtx = rw::math::vpu::Matrix44Affine(flipped.xAxis, flipped.yAxis, flipped.zAxis, pos);
    }

    Reload(mtx);
}

/**
  \brief Replaces the board body by a new one at a transform (kept over island resets).
  \param mtx  The transform.
*/
// 0x82D8B370
#line 305
void Skateboard::Reload(const rw::math::vpu::Matrix44Affine &mtx)
{
#line 315
    delete mSkateboardBody;

    mSkateboardBody = new (kMemCategory_Physics, "SkateboardBody", EA::Allocator::MEM_PERM) SkateboardBody(this, mOwnerEntity, mtx);
    mDeckRigidBody = mSkateboardBody->GetAssembly()->Part(SkateboardBody::DECK).GetBody();
    mSkateboardBody->PersistOnReset();
}

/**
  \brief Resets the board to the processed input's deck transform: no tilt, straight trucks, no
         forces, no physics error blend.
*/
// 0x82D8B458
#line 328
void Skateboard::ResetSkateboard()
{
    XCORE_PRINT("Physics", "ResetSkateboard called\n");
    mDeckTilt = 0.0f;
    mSkateboardBody->SetForceTurnAngle(0.0f);
    Reload(mProcessedPhysIn->mDeckTransform);
    ResetForces();
    mPhysicsErrorBlending = false;
}

/// The deck transform.
// 0x82D6ED30
#line 343
rw::math::vpu::Matrix44Affine Skateboard::GetTransform() const
{
    return mSkateboardBody->GetPosition(SkateboardBody::DECK);
}

/**
  \brief Stores the displacement the deck is expected to make this step: the displacement from the
         accumulated forces and torques plus the current displacement.
*/
// 0x82D71E78
#line 354
void Skateboard::StoreForceDisplacement()
{
#line 362
    mExpectedDisplacement = mDeckRigidBody->GetLocalForceDisplacement(rw::math::vpu::GetVector3_Zero());
    mExpectedDisplacement += mDeckRigidBody->GetDisplacement();
}

/// Before the physics step: the wheel line tests along the up vector, then the collected forces.
// 0x82D8A7B0
#line 370
void Skateboard::UpdatePrePhysics()
{
    PROFILE_FUNCTION();

    GetSkateboardBody()->DoWheelLineTest(mReckoning->GetUpVector());

    ApplyForces();

    DrawCumulativeForceArrow();
}

/**
  \brief After the physics step: a board with bad data (NaN) is reset to the deck transform and asks
         for a respawn; one that accelerated strangely is reset to the effective transform and
         stopped; otherwise the body and the dynamic up vector are updated. The forces are cleared.
  \return  What was found.
*/
// 0x82D8A878
#line 385
Skateboard::PostPhysicsResult Skateboard::UpdatePostPhysics()
{
#line 389
    PostPhysicsResult retValue = eSKATEBOARD_OK;

    if (mSkateboardBody->IsBadData())
    {
#line 394
        mWantsRespawn = true;
        mSkateboardBody->InitializeTransforms();
        TeleportReset(mProcessedPhysIn->mDeckTransform);

        retValue = eSKATEBOARD_QNAN;
    }
#line 401
    else if (HasAcceleratedStrangely() SK8_MOD_offboard(&& !::Mods::OffBoard::SkateboardAnimated(*this)))  // MOD(offboard) H25
    {
        mSkateboardBody->InitializeTransforms();

        TeleportReset(mProcessedPhysIn->mEffectiveTransform);
        const rw::math::vpu::Vector3 zeroVect(0.0f, 0.0f, 0.0f);
        mSkateboardBody->SetVelocity(zeroVect);
        mSkateboardBody->SetDeckAngularVelocity(zeroVect);
        retValue = eSKATEBOARD_BADACCELERATION;
    }
    else
    {
        GetSkateboardBody()->UpdatePostPhysics(mProcessedPhysIn->mTimeDelta, mReckoning->GetUpVector());
        UpdateUpVector();
    }

    ResetForces();

    return retValue;
}

#line 420
static cVarFloatRef kMinBadVelY("Physics_ATEST", "kMinBadVelY", "Min y vel bad", 25.0, 0.0, 100.0, NULL);
static cVarFloatRef kMaxGoodVelY("Physics_ATEST", "kMaxGoodVelY", "Min y vel GOOD", 5.0, 0.0, 100.0, NULL);

/**
  \brief Whether the deck shot upwards (y velocity above kMinBadVelY) while the processed velocity
         was below kMaxGoodVelY.
*/
// 0x82D754C0
#line 423
bool Skateboard::HasAcceleratedStrangely() const
{
    const rw::math::vpu::Vector3 vel = GetDeckVelocity();
    const rw::math::vpu::Vector3 oldVel = mProcessedPhysIn->mVelocity;

#line 428
    if (vel.GetY() > kMinBadVelY && kMaxGoodVelY > oldVel.GetY())
    {
#line 432
        const rw::math::vpu::Vector3 pos = mSkateboardBody->GetPosition(SkateboardBody::DECK).GetW();

#line 437
        XCORE_SPAM("Deck Accelerated strangely\n vel(%f, %f, %f) old vel(%f, %f, %f) \n pos(%f, %f, %f)", static_cast<float>(vel.GetX()), static_cast<float>(vel.GetY()), static_cast<float>(vel.GetZ()), static_cast<float>(oldVel.GetX()), static_cast<float>(oldVel.GetY()), static_cast<float>(oldVel.GetZ()), static_cast<float>(pos.GetX()), static_cast<float>(pos.GetY()), static_cast<float>(pos.GetZ()));

#line 442
        return true;
    }

#line 445
    return false;
}

/**
  \brief Moves the dynamic up vector towards the direction of the wheels' contact accelerations less
         gravity: its speed is damped, then pushed along the remaining difference (damped, at most a
         speed dependent maximum). With no wheel on the ground the contact acceleration is cleared.
*/
// 0x82D756C8
#line 454
void Skateboard::UpdateUpVector()
{
#line 458
    if (GetSkateboardBody()->GetNumberOfWheelsColliding() == 0)
    {
#line 460
        mContactAcceleration = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    }
    else
    {
#line 467
        const SkateboardBody::CollisionInfo &collInfo = mSkateboardBody->GetCollisionInfo();
        rw::math::vpu::Vector3 acc(0.0f, 0.0f, 0.0f);
        const rw::math::vpu::Vector3 gravity = TheGlobalAttributeCollection::Get().physics_default->WorldGravity();

        // Only the first three wheels are summed (the fourth is left out in the binary).
        for (int wheel = 0; wheel < 3; ++wheel)
        {
            if (collInfo.inContact[wheel])
            {
                acc = acc + collInfo.acceleration[wheel] - gravity;
            }
        }

#line 479
        acc = Math::NormalizeSafe(acc);

#line 481
        mUpVectorDynamicSpeed *= TheGlobalAttributeCollection::Get().physics_reckoning_default->DynamicSpeedDamping();
        rw::math::vpu::Vector3 delta = acc - mUpVectorDynamic;

#line 485
        delta *= TheGlobalAttributeCollection::Get().physics_reckoning_default->DynamicUpVectorDamping();

#line 489
        const Attrib::Gen::physics_reckoning *reckoningAttribs = TheGlobalAttributeCollection::Get().physics_reckoning_default;
        const float maxDeltaScale = reckoningAttribs->DynamicSpeedMaxDeltaGraphZ().Evaluate(rw::math::fpu::Abs(mProcessedPhysIn->mSurfaceSpeed) / reckoningAttribs->DynamicSpeedMaxDeltaXScale());

#line 494
        const float maxDelta = reckoningAttribs->DynamicSpeedMaxDelta() * maxDeltaScale;

#line 496
        const float deltaLength = rw::math::fpu::Clamp(static_cast<float>(rw::math::vpu::Magnitude(delta)), 0.0f, maxDelta);
        mUpVectorDynamicSpeed += Math::NormalizeSafe(delta) * deltaLength;

#line 501
        mUpVectorDynamic += mUpVectorDynamicSpeed;
        mUpVectorDynamic = Math::NormalizeSafe(mUpVectorDynamic);

#line 503
        mAverageGroundNormal = GetSkateboardBody()->GetAverageGroundNormal();
    }
}

/**
  \brief Sets the hook drive's angular spring from a strength: spring 3600 * strength, damping
         2 * sqrt(3600) - 57.6, strength SkateboardHookStrength * strength.
  \param strength  The strength.
*/
// 0x82D75B18
#line 511
void Skateboard::SetHookDriveStrength(float strength)
{
    const Attrib::Gen::physics_animation *animationAttribs = TheGlobalAttributeCollection::Get().physics_animation_default;
    const float spring = 3600.0f;
    const float damping = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(spring)) * 2.0f - 57.600002f;   // 0x42666667 in the binary, one ulp above 57.6f
    mSkateboardBody->HookEnableAngularDrive(strength * spring, damping, animationAttribs->SkateboardHookStrength() * strength);
}

/**
  \brief The point on the ground under the board: the wheels' centres in ground space, averaged,
         with the height of the lowest wheel, rotated back to world space (the ground transform's
         translation is not applied either way).
*/
// 0x82D75CD0
#line 527
rw::math::vpu::Vector3 Skateboard::CalculateGroundPos()
{
#line 531
    rw::math::vpu::Vector3 groundPos(0.0f, 0.0f, 0.0f);
    const rw::math::vpu::Matrix44Affine groundMtx = mReckoning->GetGroundTransform();
    const rw::math::vpu::Matrix44Affine invGroundMtx = rw::math::vpu::Inverse(groundMtx);

#line 534
    const rw::physics::Assembly *assembly = GetSkateboardBody()->GetAssembly();

#line 537
    const rw::math::vpu::Vector3 v1 = rw::math::vpu::TransformVector(assembly->Part(SkateboardBody::WHEEL1).GetBody()->GetPosition(), invGroundMtx);
    const rw::math::vpu::Vector3 v2 = rw::math::vpu::TransformVector(assembly->Part(SkateboardBody::WHEEL2).GetBody()->GetPosition(), invGroundMtx);
    const rw::math::vpu::Vector3 v3 = rw::math::vpu::TransformVector(assembly->Part(SkateboardBody::WHEEL3).GetBody()->GetPosition(), invGroundMtx);
    const rw::math::vpu::Vector3 v4 = rw::math::vpu::TransformVector(assembly->Part(SkateboardBody::WHEEL4).GetBody()->GetPosition(), invGroundMtx);

#line 559
    groundPos = (v1 + v2 + v3 + v4) * 0.25f;
    groundPos.SetY(rw::math::fpu::Min(rw::math::fpu::Min(rw::math::fpu::Min(static_cast<float>(v1.GetY()), static_cast<float>(v2.GetY())), static_cast<float>(v3.GetY())), static_cast<float>(v4.GetY())));
    groundPos = rw::math::vpu::TransformVector(groundPos, groundMtx);

    return groundPos;
}

/**
  \brief Writes the board's state to the physics output: transforms, deck and wheel velocities,
         speeds, wheel and part contacts with their surfaces, the surface velocity and its angle to
         the deck, the up vectors, contact forces and a requested teleport.
  \param physOut_outArg  The physics output.
*/
// 0x82D80CB0
#line 565
void Skateboard::FillPhysOut(PhysOut *physOut_outArg)
{
#line 567
    const rw::physics::Assembly *boardAssembly = GetSkateboardBody()->GetAssembly();
    const rw::physics::RigidBody *deckBody = boardAssembly->Part(SkateboardBody::DECK).GetBody();

#line 570
    physOut_outArg->GetSkateboardReckoning()->SetTransform(mSkateboardBody->GetPosition(SkateboardBody::DECK));
    physOut_outArg->GetSkateboardReckoning()->SetEffectiveTransform(GetEffectiveTransform());
    physOut_outArg->GetSkateboardReckoning()->SetDeckNoseDir(GetEffectiveTransform().GetZ());

#line 574
    physOut_outArg->GetSkateboardMotion()->SetDeckAngularVelocity(deckBody->GetAngularVelocity());
    physOut_outArg->GetSkateboardMotion()->SetDeckVelocity(deckBody->GetVelocity());

#line 581
    physOut_outArg->GetSkateboardMotion()->SetDeckSpeed(rw::math::vpu::Magnitude(deckBody->GetVelocity()));
    physOut_outArg->GetSkateboardMotion()->SetPumpPotential(mPumping->GetPumpPotential());
    physOut_outArg->GetSkeleton()->SetAbortPush(mAbortPush != 0);
    physOut_outArg->GetSkateboardReckoning()->SetDeckPosition(deckBody->GetPosition());
    physOut_outArg->GetSkateboardReckoning()->SetIsTransformFlipped(mProcessedPhysIn->mSkateboardFlipped != 0);
    physOut_outArg->GetAir()->SetJumpDV(mProcessedPhysIn->mStartJump ? mJumpDV : rw::math::vpu::GetVector3_Zero());

#line 591
    const SkateboardBody::CollisionInfo &skateboarCollInfo = GetSkateboardBody()->GetCollisionInfo();

    for (int wheel = SkateboardBody::WHEEL1; wheel <= SkateboardBody::WHEEL4; ++wheel)
    {
        const eWheelIndex wheelIndex = static_cast<eWheelIndex>(wheel);
        const bool inContact = skateboarCollInfo.inContact[wheel];

#line 601
        physOut_outArg->GetSkateboardMotion()->SetWheelLinearVelocity(wheelIndex, boardAssembly->Part(wheel).GetBody()->GetVelocity());
        physOut_outArg->GetCollision()->SetIsWheelInContact(wheelIndex, inContact);
        physOut_outArg->GetCollision()->SetWheelContactPos(wheelIndex, inContact ? skateboarCollInfo.contactPos[wheel] : rw::math::vpu::GetVector3_Zero());
        physOut_outArg->GetCollision()->SetWheelContactNormal(wheelIndex, inContact ? skateboarCollInfo.contactNormal[wheel] : rw::math::vpu::GetVector3_Zero());
        physOut_outArg->GetCollision()->SetWheelAudioSurfaceType(wheelIndex, skateboarCollInfo.audioSurfaceType[wheel]);
        physOut_outArg->GetCollision()->SetWheelSurfacePattern(wheelIndex, skateboarCollInfo.surfacePatternType[wheel]);
    }

#line 607
    physOut_outArg->GetCollision()->SetIsFrontTruckInContact(skateboarCollInfo.inContact[SkateboardBody::TRUCK_FRONT]);
    physOut_outArg->GetCollision()->SetIsBackTruckInContact(skateboarCollInfo.inContact[SkateboardBody::TRUCK_BACK]);
    physOut_outArg->GetCollision()->SetFrontTruckAudioSurfaceType(skateboarCollInfo.audioSurfaceType[SkateboardBody::TRUCK_FRONT]);
    physOut_outArg->GetCollision()->SetBackTruckAudioSurfaceType(skateboarCollInfo.audioSurfaceType[SkateboardBody::TRUCK_BACK]);
    physOut_outArg->GetCollision()->SetDeckAudioSurfaceType(skateboarCollInfo.audioSurfaceType[SkateboardBody::DECK]);
    physOut_outArg->GetCollision()->SetPhysicsSurfaceType(skateboarCollInfo.overallPhysicsSurfaceType);

#line 614
    if (!rw::math::vpu::IsValid(GetPhysOutVar(physOut_outArg, SkateboardReckoning, DeckPosition).GetX()))
    {
#line 616
        XCORE_PRINT("Physics", "Skateboard is NAN\n");
        physOut_outArg->GetSkateboardReckoning()->SetDeckPosition(rw::math::vpu::GetVector3_Zero());
    }

#line 621
    physOut_outArg->GetSkateboardMotion()->SetDeckAcceleration(skateboarCollInfo.acceleration[SkateboardBody::DECK]);

#line 624
    const rw::math::vpu::Matrix44Affine groundtransform = mReckoning->GetGroundTransform();
    // Computed and never used (the binary still calls Inverse).
    const rw::math::vpu::Matrix44Affine invGroundTransform = rw::math::vpu::Inverse(groundtransform);

#line 627
    const rw::math::vpu::Vector3 deckVelocity = GetPhysOutVar(physOut_outArg, SkateboardMotion, DeckVelocity);
#line 632
    const rw::math::vpu::Vector3 deckZ = mProcessedPhysIn->mDeckTransform.GetZ();
#line 635
    const rw::math::vpu::Vector3 groundNormal = mReckoning->GetGroundNormal();
    const rw::math::vpu::Vector3 surfaceVel = deckVelocity - groundNormal * rw::math::vpu::Dot(deckVelocity, groundNormal);
    rw::math::vpu::Vector3 surfaceDeckZ = deckZ - groundNormal * rw::math::vpu::Dot(deckZ, groundNormal);
    // The result is discarded, so surfaceDeckZ is used unnormalized (shipped bug, kept).
    Math::NormalizeSafe(surfaceDeckZ);

#line 637
    surfaceDeckZ = rw::math::vpu::Dot(surfaceDeckZ, surfaceVel) > 0.0f ? surfaceDeckZ : -surfaceDeckZ;

#line 639
    const float surfaceVelAngle = Math::AngleBetweenVectors(surfaceDeckZ, surfaceVel, mReckoning->GetGroundTransform().GetY());

#line 651
    physOut_outArg->GetSkateboardMotion()->SetSkateboardSurfaceVelocity(surfaceVel);
    physOut_outArg->GetSkateboardMotion()->SetSkateboardSurfaceVelAngle(rw::math::vpu::NormalizeAngle(rw::math::vpu::VecFloat(surfaceVelAngle)));
    physOut_outArg->GetSkateboardMotion()->SetSkateboardSurfaceSpeed(rw::math::vpu::Magnitude(surfaceVel));
    physOut_outArg->GetSkateboardMotion()->SetSpeedWobbleEffect(mSpeedWobble->GetSpeedWobble());
    physOut_outArg->GetSkateboardMotion()->SetSpeedWobbleTilt(mSpeedWobble->GetSpeedWobbleTilt());
    physOut_outArg->GetSkateboardMotion()->SetDeckTilt(mDeckTilt);

    rw::math::vpu::Matrix44Affine deckTransform = mSkateboardBody->GetPosition(SkateboardBody::DECK);
    if (mProcessedPhysIn->mSkateboardFlipped)
    {
        deckTransform.xAxis = -deckTransform.xAxis;
        deckTransform.zAxis = -deckTransform.zAxis;
    }

#line 653
    physOut_outArg->GetSkateboardMotion()->SetSkateboardZSpeed(rw::math::vpu::Dot(GetPhysOutVar(physOut_outArg, SkateboardMotion, DeckVelocity), deckTransform.GetZ()));
    physOut_outArg->GetSkateboardReckoning()->SetWheelPos(WHEEL_FRONT_LEFT, boardAssembly->Part(SkateboardBody::WHEEL1).GetBody()->GetPosition());
    physOut_outArg->GetSkateboardReckoning()->SetWheelPos(WHEEL_FRONT_RIGHT, boardAssembly->Part(SkateboardBody::WHEEL2).GetBody()->GetPosition());
    physOut_outArg->GetSkateboardReckoning()->SetWheelPos(WHEEL_REAR_LEFT, boardAssembly->Part(SkateboardBody::WHEEL3).GetBody()->GetPosition());
#line 656
    physOut_outArg->GetSkateboardReckoning()->SetWheelPos(WHEEL_REAR_RIGHT, boardAssembly->Part(SkateboardBody::WHEEL4).GetBody()->GetPosition());

#line 660
    physOut_outArg->GetAir()->SetTimeSinceWheelsTouching(GetSkateboardBody()->GetTimeSinceWheelsTouching());

#line 663
    physOut_outArg->GetGround()->SetDynamicUpVector(mUpVectorDynamic);
    physOut_outArg->GetGround()->SetGroundUpVector(GetSkateboardBody()->GetLastValidGroundNormal());
    physOut_outArg->GetGround()->SetLastValidGroundUpVector(GetSkateboardBody()->GetLastValidGroundNormal());
#line 667
    physOut_outArg->GetGround()->SetGroundForce(rw::math::vpu::Dot(mContactAcceleration, GetPhysOutVar(physOut_outArg, Ground, GroundUpVector)));
    physOut_outArg->GetCollision()->SetAverageGroundNormal(GetSkateboardBody()->GetAverageGroundNormal());
    physOut_outArg->GetCollision()->SetNumWheelsInContact(GetSkateboardBody()->GetNumberOfWheelsColliding());
    physOut_outArg->GetCollision()->SetIsATruckInContact(GetSkateboardBody()->GetCollisionInfo().inContact[SkateboardBody::TRUCK_BACK] || GetSkateboardBody()->GetCollisionInfo().inContact[SkateboardBody::TRUCK_FRONT]);
    physOut_outArg->GetCollision()->SetIsDeckInContact(GetSkateboardBody()->GetCollisionInfo().inContact[SkateboardBody::DECK]);

#line 674
    physOut_outArg->GetCollision()->SetIsAnythingInContact(GetPhysOutVar(physOut_outArg, Collision, NumWheelsInContact) > 0 || GetPhysOutVar(physOut_outArg, Collision, IsATruckInContact) || GetPhysOutVar(physOut_outArg, Collision, IsDeckInContact));

#line 676
    // The deck contact force: the deck's acceleration along its contact normal, scaled to [0, 1].
    SkateboardBody *skateboardBody = GetSkateboardBody();
    const float deckContactForce = skateboardBody->GetCollisionInfo().inContact[SkateboardBody::DECK] ? rw::math::fpu::Clamp(static_cast<float>(rw::math::vpu::Abs(rw::math::vpu::Dot(skateboardBody->GetCollisionInfo().acceleration[SkateboardBody::DECK], skateboardBody->GetCollisionInfo().contactNormal[SkateboardBody::DECK]))) * 0.00125f, 0.0f, 1.0f) : 0.0f;
    physOut_outArg->GetCollision()->SetDeckContactForce(deckContactForce);
    physOut_outArg->GetCollision()->SetDeckSlideSpeed(GetSkateboardBody()->GetPartSlideSpeed(SkateboardBody::DECK));

#line 679
    physOut_outArg->GetSkateboardReckoning()->SetDeckToWheelBase(GetSkateboardBody()->GetDeckToWheelBase());

#line 682
    physOut_outArg->GetSkateboardMotion()->SetWheelHardness(mProcessedPhysIn->mWheelHardness);
    if (mWantsRespawn)
    {
#line 684
        physOut_outArg->GetState()->SetPhysicsRequestedTeleport(true);
        mWantsRespawn = false;
    }
}

/// Stops the speed wobble.
// 0x82D71F00
#line 689
void Skateboard::ResetSpeedWobble()
{
    mSpeedWobble->Reset();
}

/**
  \brief Updates the speed wobble from the processed input's speed, truck tightness and time step.
  \param tilt       The steering tilt.
  \param comToDeck  The distance of the centre of mass from the deck.
  \return           The tilt with the wobble.
*/
// 0x82D819C0
#line 694
float Skateboard::UpdateSpeedWobble(float tilt, float comToDeck)
{
    return mSpeedWobble->CalculateSpeedWobble(tilt, mProcessedPhysIn->mZSpeed, comToDeck, mProcessedPhysIn->mTruckTightness, mProcessedPhysIn->mTimeDelta);
}

/// The sum of the forces collected this update.
// 0x82D71F40
#line 699
rw::math::vpu::Vector3 Skateboard::GetCombinedForces()
{
#line 703
    rw::math::vpu::Vector3 combinedForce(0.0f, 0.0f, 0.0f);

#line 708
    for (AppliedSkateboardForceContainer_t::const_iterator it = mSkateBoardForcesAdded.begin(), itEnd = mSkateBoardForcesAdded.end(); it != itEnd; ++it)
    {
#line 710
        combinedForce += it->mForce.mWorldSpaceForce;
    }

#line 714
    return combinedForce;
}

/**
  \brief Applies the forces collected this update to the deck, each at its deck-local point raised by
         DeckForceYOffset; then draws them when the deck forces are shown.
*/
// 0x82D819E8
#line 718
void Skateboard::ApplyForces()
{
#line 726
    if (!mSkateBoardForcesAdded.empty())
    {
        const rw::math::vpu::Vector3 forceOffset(0.0f, mDebugAttributes.DeckForceYOffset(), 0.0f);

        for (AppliedSkateboardForceContainer_t::const_iterator it = mSkateBoardForcesAdded.begin(), itEnd = mSkateBoardForcesAdded.end(); it != itEnd; ++it)
        {
#line 732
            const rw::math::vpu::Vector3 pos = it->mForce.mLocalSpacePos + forceOffset;
            mDeckRigidBody->AddLocalForce(it->mForce.mWorldSpaceForce, rw::physics::WORLD_SPACE, pos, rw::physics::BODY_SPACE);
        }

#line 736
        if (mDebugAttributes.deckshowforces())
        {
#line 740
            for (AppliedSkateboardForceContainer_t::const_iterator it = mSkateBoardForcesAdded.begin(); it != mSkateBoardForcesAdded.end(); ++it)
            {
                DrawForceArrow(it->mForceType, it->mForce);
            }
        }
    }
}

/// Empties the list of collected forces.
// 0x82D71FC8
#line 749
void Skateboard::ResetForces()
{
    mSkateBoardForcesAdded.reset();
}

/**
  \brief Removes the component of a part's velocity along a unit vector.
  \param part  The board part.
  \param v     The unit vector.
*/
// 0x82D75FB8
#line 754
void Skateboard::RemovePartVelAlongNormalVector(int part, const rw::math::vpu::Vector3 &v)
{
    XCORE_ASSERT((Math::Magnitude(v) > 0.99f)&&(Math::Magnitude(v) < 1.01f));

    rw::math::vpu::Vector3 partVel = mSkateboardBody->GetVelocityOfPart(part);
#line 759
    partVel -= v * rw::math::vpu::Dot(v, partVel);
    mSkateboardBody->SetVelocityOfPart(part, partVel);
}

/// Standard angular damping and materials.
// 0x82D88A40
#line 764
void Skateboard::SetStandard()
{
    mSkateboardBody->SetStandard();
}

/// Wipeout damping and materials.
// 0x82D81E38
#line 769
void Skateboard::SetWipeout()
{
    mSkateboardBody->SetWipeout();
}

/// Whether the skater is in a ground or wipeout physics category.
// 0x82D6ED78
#line 774
bool Skateboard::IsOnGround() const
{
    return mProcessedPhysIn->mPhysicsCategory == PHYSICS_CATEGORY_GROUND || mProcessedPhysIn->mPhysicsCategory == PHYSICS_CATEGORY_WIPEOUT;
}

/// The board collides with the world only (not with skaters).
// 0x82D76190
#line 779
void Skateboard::CollideWithWorldOnly()
{
    mSkateboardBody->CollideWithWorldOnly();
}

/// The board collides with everything again.
// 0x82D761B0
#line 784
void Skateboard::CollideNormally()
{
    mSkateboardBody->CollideNormally();
}

/// Debug draw of the board's first two joints (the trucks).
// 0x82D6EDB0
#line 789
void Skateboard::DebugDrawJoints()
{
#line 792
    rw::physics::Assembly *assembly = GetSkateboardBody()->GetAssembly();

#line 794
    for (int i = 0; i < 2; ++i)
    {
        PhysicsUtility::DrawJoint(assembly, i, 0.1f);
    }
}

#define SKATEBOARD_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Logs the board's state for network synchronization checks, then the body's.
  \param log  The sync log.
*/
// 0x82D88A88
#line 801
void Skateboard::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "SkateBoard", TableSyncToken::PUSH));

    SKATEBOARD_SYNC_VALUE(mEffectiveTransform);
    SKATEBOARD_SYNC_VALUE(mExpectedDisplacement);
    SKATEBOARD_SYNC_VALUE(mUpVectorDynamic);
    SKATEBOARD_SYNC_VALUE(mUpVectorDynamicSpeed);
    SKATEBOARD_SYNC_VALUE(mContactAcceleration);
    SKATEBOARD_SYNC_VALUE(mAverageGroundNormal);

    mSkateboardBody->GetSyncLog(log);

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef SKATEBOARD_SYNC_VALUE

} // namespace Physics
} // namespace Sk8
