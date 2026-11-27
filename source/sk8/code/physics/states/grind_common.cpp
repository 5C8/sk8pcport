// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Grind_Common: what every grind state shares: rail reckoning, the contact / involuntary-exit
/// substates, jumps off the rail, and the friction, alignment, pin, coping, exit and orientation forces.
#include "grind_common.h"

#include "debug/debugoverlay.h"
#include "entity/Entity.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/grindexits.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicswipeout.h"
#include "physics/systems/surfacephysics.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

static cVarBoolRef kDisplayPhysOutGrinds("Physics_Grinds", "kDisplayPhysOutGrinds", "Display PhysOut_Grinds", false, NULL);
static cVarFloatRef kAngularDamping("Physics_States_GrindCommon", "kAngularDamping", "Angular Damping", 0.06f, 0.0, 1.0, NULL);
static cVarIntRef kMaxInvExitFrames("Physics_States_GrindCommon", "kMaxInvExitFrames", "Max Inv. Exit Frames", 35, 0, 300, NULL);
static cVarFloatRef kGrindCrouchScalar("Physics_States_GrindCommon", "kGrindCrouchScalar", "Crouch Scalar", 0.4f, 0.0, 1.0, NULL);
static cVarFloatRef kAngularWheelDamping("Physics_States_GrindCommon", "kAngularWheelDamping", "Angular Wheel Damping", 0.5, 0.0, 1.0, NULL);
static cVarFloatRef kGrindReckoningSmoothnessOnExit("Physics_States_GrindCommon", "kGrindReckoningSmoothnessOnExit", "Reckoning Smoothness On Exit", 0.9f, 0.0, 1.0, NULL);
static cVarFloatRef kGrindReckoningSmoothnessInGrind("Physics_States_GrindCommon", "kGrindReckoningSmoothnessInGrind", "Reckoning Smoothness In Grind", 0.7f, 0.0, 1.0, NULL);
static cVarFloatRef kGrindCommonExitLift("Physics_States_GrindCommon", "kGrindCommonExitLift", "Exit Lift", 125.0, 0.0, 1500.0, NULL);
static cVarFloatRef kAlignmentForceDamping("Physics_States_GrindCommon", "kAlignmentForceDamping", "Alignment Force Damping", 0.133f, 0.0, 1.0, NULL);
static cVarFloatRef kGrindCommonFrictionScalar("Physics_States_GrindCommon", "kGrindCommonFrictionScalar", "General Friction Scalar", 0.48f, 0.0, 10.0, NULL);
static cVarFloatRef kCurbFrictionScalar("Physics_States_GrindCommon", "kCurbFrictionScalar", "Curb Friction Scalar", 1.9f, 0.0, 8.0, NULL);
static cVarFloatRef kGrindFriction_Smooth("Physics_States_GrindCommon", "kGrindFriction_Smooth", "Friction Smooth", 1.3f, 0.0, 10.0, NULL);
static cVarFloatRef kGrindFriction_Rough("Physics_States_GrindCommon", "kGrindFriction_Rough", "Friction Rough", 1.7f, 0.0, 10.0, NULL);
static cVarFloatRef kGrindFriction_Slow("Physics_States_GrindCommon", "kGrindFriction_Slow", "Friction Slow", 2.6f, 0.0, 10.0, NULL);
static cVarFloatRef kGrindFriction_Slippery("Physics_States_GrindCommon", "kGrindFriction_Slippery", "Friction Slippery", 0.6f, 0.0, 10.0, NULL);
static cVarFloatRef kGrindFriction_VerySlow("Physics_States_GrindCommon", "kGrindFriction_VerySlow", "Friction VerySlow", 4.0, 0.0, 10.0, NULL);
static cVarFloatRef kGrindFriction_Unrideable("Physics_States_GrindCommon", "kGrindFriction_Unrideable", "Friction Unrideable", 5.0, 0.0, 10.0, NULL);
static cVarEnumRef kForcedGrindSurface("Physics_Surfaces", "kForcedGrindSurface", "Grind Surface", 0, "as detected, smooth, rough, slow, slippery, very slow, unrideable, doNotAlign", NULL);
static cVarFloatRef kCopingSupportForce("Physics_States_GrindCommon", "kCopingSupportForce", "Coping Support Force", 120.0, 0.0, 300.0, NULL);
static cVarFloatRef kPinForce("Physics_States_GrindCommon", "kPinForce", "Pin Force", 40.0, 0.0, 100.0, NULL);
static cVarFloatRef kExitAssistForce("Physics_States_GrindCommon", "kExitAssistForce", "Exit Assist Force", 65.0, 0.0, 200.0, NULL);
static cVarFloatRef kTruckControlCompensationForce("Physics_States_GrindCommon", "kTruckControlCompensationForce", "Truck Control Compensation Force", 600.0, 0.0, 1000.0, NULL);
static cVarFloatRef kNoiseScalar("Physics_States_GrindCommon", "kNoiseScalar", "Noise Scalar", 0.06f, 0.0, 20.0, NULL);
static cVarFloatRef kNoiseFullSpeed("Physics_States_GrindCommon", "kNoiseFullSpeed", "Noise Full Speed", 2.0, 0.0, 20.0, NULL);
static cVarFloatRef kPrecontactPhysicsDriveStrength("Physics_States_GrindCommon", "kPrecontactPhysicsDriveStrength", "Precontact Physics Drive Strength", 0.005f, 0.0, 1.0, NULL);
static cVarFloatRef kGrindCommonJumpVert("Physics_Grinds_Jumping", "kGrindCommonJumpVert", "Jump Vertical", 2.5, 0.0, 6.0, NULL);
static cVarFloatRef kGrindCommonExitSpeed("Physics_States_GrindCommon", "kGrindCommonExitSpeed", "Exit Speed", 0.15f, 0.0, 0.5, NULL);
static cVarIntRef kMinGrindFrames("Physics_States_GrindCommon", "kMinGrindFrames", "Min Grind Frames", 60, 0, 180, NULL);

/**
  \brief Starts a grind: physics truck tilt, no feet collision, deck volumes on and grind angular damping, the
         contact substate, and the jump and exit bookkeeping cleared.
*/
// 0x82DC1770
void PhysState_Grind_Common::Enter()
{
    GetSkeleton()->UsePhysicsTruckTilt();
    GetSkeleton()->DisableFeetCollision();
    GetSkateboard()->EnableDeckVolumes();
    GetSkateboard()->GetSkateboardBody()->SetAngularDamping(kAngularDamping);

    mGrindSubstate = GRIND_SUBSTATE_CONTACT;
    mLeavingGrind = false;
    mAlreadyJumped = false;
    mJumpedThisFrame = false;
    mPrecontactTargetOrientation = GetProcessedPhysIn()->mDeckTransform;
    mFramesInGrind = 0;
    mCrouch = 0.0f;
    mInvExitFrames = 0;
    mJumpVel = rw::math::vpu::GetVector3_Zero();
}

/**
  \brief Ends a grind: feet collision back on, standard angular damping, board animation off, wheels free.
*/
// 0x82DC1898
void PhysState_Grind_Common::Exit()
{
    mLeavingGrind = false;
    GetSkeleton()->EnableFeetCollision();
    GetSkateboard()->GetSkateboardBody()->SetStandardAngularDamping();
    GetSkateboard()->DisableBoardAnimation();
    ClearWheelSpin();
}

/**
  \brief One frame of grinding: rail reckoning, the substate and its update, the involuntary-exit timeout,
         the crouch, and the skater's head looking ahead along the rail.
*/
// 0x82DCD240
void PhysState_Grind_Common::Update()
{
    mJumpedThisFrame = false;

    UpdateGrindReckoning();
    ManageSubstate();
    UpdateSubstate();
    CheckForFailureToInvExit();
    UpdateCrouch();

    GetSkateboard()->UpdateSteeringTilt(0.0f);

    // Look ahead of the grind point by the velocity.
    const float lookAhead = TheGlobalAttributeCollection::Get().physics_grinds_default->GrindLookAheadScalar();
    GetSkeleton()->StateSetHeadTrackingTarget(GetProcessedPhysIn()->mGrindInvestigation.mPrimitiveLocation + GetProcessedPhysIn()->mVelocity * lookAhead);

    ++mFramesInGrind;
}

/**
  \brief Counts the frames spent in the involuntary exit and requests a wipeout when the board takes too long
         to leave the rail.
*/
// 0x82DC1910
void PhysState_Grind_Common::CheckForFailureToInvExit()
{
    mInvExitFrames = (mGrindSubstate == GRIND_SUBSTATE_INVOLUNTARY_EXIT) ? mInvExitFrames + 1 : 0;
    if (mInvExitFrames > kMaxInvExitFrames)
    {
        GetWipeout()->RegisterWipeoutRequest(Wipeout::kWipeoutFailureToInvExit);
    }
}

/**
  \brief The skater crouches more the more the deck points along the rail normal.
*/
// 0x82DC1970
void PhysState_Grind_Common::UpdateCrouch()
{
    const float alignment = rw::math::vpu::Abs(rw::math::vpu::Dot(GetProcessedPhysIn()->mDeckTransform.zAxis, mGrindNormal));
    mCrouch = kGrindCrouchScalar * alignment;
}

/**
  \brief Brakes the wheels that touch the rail; the others spin freely.
*/
// 0x82DC19D0
void PhysState_Grind_Common::ManageWheelSpin()
{
    for (SkateboardBody::SkateboardPart part = SkateboardBody::WHEEL1; part <= SkateboardBody::WHEEL4; part = static_cast<SkateboardBody::SkateboardPart>(part + 1))
    {
        const float drag = GetSkateboard()->GetSkateboardBody()->IsPartColliding(part) ? kAngularWheelDamping : 0.0f;
        GetSkateboard()->GetSkateboardBody()->SetPartAngularDrag(part, drag);
    }
}

/**
  \brief Lets all four wheels spin freely.
*/
// 0x82DBE480
void PhysState_Grind_Common::ClearWheelSpin()
{
    for (SkateboardBody::SkateboardPart part = SkateboardBody::WHEEL1; part <= SkateboardBody::WHEEL4; part = static_cast<SkateboardBody::SkateboardPart>(part + 1))
    {
        GetSkateboard()->GetSkateboardBody()->SetPartAngularDrag(part, 0.0f);
    }
}

/**
  \brief Takes the rail direction and normal from the grind investigation, derives the skew across the rail,
         and updates the grind reckoning (smoother while the board leans off the rail to exit).
*/
// 0x82DC1A98
void PhysState_Grind_Common::UpdateGrindReckoning()
{
    const GrindInvestigation &grindInvestigation = GetProcessedPhysIn()->mGrindInvestigation;
    mGrindDir = grindInvestigation.mGrindDir;
    mGrindNormal = grindInvestigation.mGrindNormal;
    mGrindSkew = rw::math::vpu::Cross(mGrindDir, mGrindNormal);

    GetReckoning()->UpdateGrindStates(grindInvestigation.mTargetUpVector, GetProcessedPhysIn()->mDeckTransform.zAxis,
                                      (grindInvestigation.mExitTiltAngleDeg > 0.0f) ? kGrindReckoningSmoothnessOnExit : kGrindReckoningSmoothnessInGrind);
}

/**
  \brief Pushes the board off the rail while it moves away from it slower than a threshold: across the rail
         towards the deck's side (thin rails, or when asked), else down the ledge or fat rail's low side.
  \param strength       The push force.
  \param speedThresh    The speed off the rail below which the push applies.
  \param supportWeight  Also lift the board along the rail normal, as much as the normal points up.
  \param useDeckSide    Push towards the deck's side of the rail whatever the geometry.
*/
// 0x82DC1B50
void PhysState_Grind_Common::ApplyExitNudge(float strength, float speedThresh, bool supportWeight, bool useDeckSide)
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    const rw::math::vpu::Vector3 deckPos = processedPhysIn->mDeckTransform.wAxis;

    rw::math::vpu::Vector3 nudgeDir;
    if (useDeckSide || processedPhysIn->mGrindInvestigation.mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_THIN_RAIL)
    {
        const rw::math::vpu::Vector3 skew = rw::math::vpu::Cross(mGrindDir, mGrindNormal);
        nudgeDir = (rw::math::vpu::Dot(skew, deckPos - processedPhysIn->mGrindInvestigation.mPrimitiveLocation) > 0.0f) ? skew : -skew;
    }
    else
    {
        nudgeDir = -processedPhysIn->mGrindInvestigation.mGrindGeometry.mHighSideDir;
    }

    const float exitSpeed = rw::math::vpu::Dot(GetProcessedPhysIn()->mVelocity, nudgeDir);
    if (exitSpeed < speedThresh)
    {
        rw::math::vpu::Vector3 force = nudgeDir * strength;
        if (supportWeight)
        {
            const float upness = rw::math::vpu::Dot(mGrindNormal, rw::math::vpu::GetVector3_YAxis());
            force += mGrindNormal * (kGrindCommonExitLift * rw::math::fpu::Max(0.0f, upness));
        }
        GetSkateboard()->ApplyWorldSpaceForceToDeck(force, deckPos);
    }
}

/**
  \brief Pulls the grind point of the board (along the deck from its centre, and below it) onto the rail,
         across the rail only, damped by the board's speed in that direction; while the board is not relieved
         of gravity the pull depends on the slope of the grind surface.
  \param strength      The pull per metre off the rail.
  \param deckDirDist   How far along the deck, towards the grinding truck, the grind point is.
  \param deckDownDist  How far below the deck the grind point is.
*/
// 0x82DC8D78
void PhysState_Grind_Common::ApplyAlignmentForce(float strength, float deckDirDist, float deckDownDist)
{
    const rw::math::vpu::Matrix44Affine deckTransform = GetProcessedPhysIn()->mDeckTransform;
    const rw::math::vpu::Vector3 deckPos = deckTransform.wAxis;
    const rw::math::vpu::Vector3 deckDir = GetProcessedPhysIn()->mGrindInvestigation.mGrindOnFront ? deckTransform.zAxis : -deckTransform.zAxis;

    const rw::math::vpu::Vector3 grindPoint = deckPos + deckDir * deckDirDist - deckTransform.yAxis * deckDownDist;
    const rw::math::vpu::Vector3 alignForce = mGrindSkew * (rw::math::vpu::Dot(GetProcessedPhysIn()->mGrindInvestigation.mPrimitiveLocation - grindPoint, mGrindSkew) * strength);

    const float alignMagnitude = rw::math::vpu::Magnitude(alignForce);
    if (alignMagnitude > 0.0f)
    {
        const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
        const float damping = kAlignmentForceDamping * strength;
        const rw::math::vpu::Vector3 alignDir = alignForce / alignMagnitude;
        const float alignSpeed = rw::math::vpu::Dot(processedPhysIn->mVelocity, alignDir);
        const rw::math::vpu::Vector3 dampingForce = alignDir * (damping * alignSpeed);

        const float slopeScalar = (processedPhysIn->mGrindInvestigation.mGravityReliefTimer > 0.0f)
                                      ? 1.0f
                                      : TheGlobalAttributeCollection::Get().physics_grinds_default->GrabVsSlope().Evaluate(rw::math::vpu::Dot(mGrindNormal, processedPhysIn->mGrindInvestigation.mGrindGeometry.mUpmostNormal));

        const rw::math::vpu::Vector3 totalForce = (alignForce - dampingForce) * slopeScalar;
        GetSkateboard()->ApplyWorldSpaceForceToDeck(totalForce, deckPos);
    }
}

/**
  \brief Moves the board across the rail as the right stick steers.
  \param strength  The force at full stick.
*/
// 0x82DC1DA8
void PhysState_Grind_Common::ApplyTranslationControl(float strength)
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    const rw::math::vpu::Vector3 force = mGrindSkew * (processedPhysIn->mRightAnalogLR * strength);
    GetSkateboard()->ApplyWorldSpaceForceToDeck(force, processedPhysIn->mDeckTransform.wAxis);
}

/**
  \brief Slows the board along the rail: the friction of the geometry (thin rail, fat rail or ledge), of the
         grind surface type (or the forced one) and of curbs, scaled by the grind's friction time scalar and
         by how much the rail faces up.
  \param thinRail  The friction on a thin rail.
  \param fatRail   The friction on a fat rail.
  \param ledge     The friction on a ledge.
*/
// 0x82DC9138
void PhysState_Grind_Common::ApplyFriction(float thinRail, float fatRail, float ledge)
{
    static const char *surfaceTypeNames[pegasus::kPhysicsSurfaceTypeCount] =
    {
        "undefined", "smooth", "rough", "slow", "slippery", "very slow", "unrideable", "do not align", "Stairs"
    };

    const GrindInvestigation &grindInvestigation = GetProcessedPhysIn()->mGrindInvestigation;

    float geometryFriction;
    if (grindInvestigation.mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_THIN_RAIL)
    {
        geometryFriction = thinRail;
    }
    else if (grindInvestigation.mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_FAT_RAIL)
    {
        geometryFriction = fatRail;
    }
    else
    {
        geometryFriction = ledge;
    }

    // A surface type forced from the console wins over the detected one.
    pegasus::tPhysicsSurfaceType surfaceType = static_cast<pegasus::tPhysicsSurfaceType>(static_cast<int>(kForcedGrindSurface));
    if (surfaceType == pegasus::ePhysicsSurfaceType_Undefined)
    {
        surfaceType = grindInvestigation.mGrindGeometry.mGrindSurfaceInfo.mPhysicsSurfaceType;
    }

    // The binary draws the problem text whenever the surface display is off too (kept).
    if (SurfacePhysics::ShowSurfaceType() && static_cast<unsigned int>(surfaceType) <= pegasus::ePhysicsSurfaceType_Stair)
    {
        TheDebugOverlay::Get().DrawText2D(40, 340, xcore::tRGBA(0.5f, 1.0f, 0.7f, 1.0f), true, "Grind Surface Type : %s", surfaceTypeNames[surfaceType]);
    }
    else
    {
        TheDebugOverlay::Get().DrawText2D(40, 340, xcore::tRGBA(0.5f, 1.0f, 0.7f, 1.0f), true, "Grind Surface Type Problem : %d", surfaceType);
    }

    float surfaceFriction = kGrindFriction_Smooth;
    switch (surfaceType)
    {
    case pegasus::ePhysicsSurfaceType_Rough:
        surfaceFriction = kGrindFriction_Rough;
        break;
    case pegasus::ePhysicsSurfaceType_Slow:
        surfaceFriction = kGrindFriction_Slow;
        break;
    case pegasus::ePhysicsSurfaceType_Slippery:
        surfaceFriction = kGrindFriction_Slippery;
        break;
    case pegasus::ePhysicsSurfaceType_VerySlow:
        surfaceFriction = kGrindFriction_VerySlow;
        break;
    case pegasus::ePhysicsSurfaceType_Unrideable:
        surfaceFriction = kGrindFriction_Unrideable;
        break;
    default:
        break;
    }

    const float curbScalar = grindInvestigation.mGrindGeometry.mIsCurb ? kCurbFrictionScalar : 1.0f;

    // Friction acts against the velocity along the rail plane (the part along the rail normal removed).
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    const rw::math::vpu::Vector3 slideVelocity = processedPhysIn->mVelocity - mGrindNormal * rw::math::vpu::Dot(processedPhysIn->mVelocity, mGrindNormal);
    const float slideSpeed = rw::math::vpu::Magnitude(slideVelocity);
    if (slideSpeed > 0.001f)
    {
        const float upness = rw::math::vpu::Dot(grindInvestigation.mGrindGeometry.mUpmostNormal, rw::math::vpu::GetVector3_YAxis());
        const rw::math::vpu::Vector3 friction = slideVelocity * (rw::math::fpu::Max(0.0f, upness) * (-1.0f / slideSpeed) * kGrindCommonFrictionScalar * grindInvestigation.mFrictionTimeScalar
                                                                 * curbScalar * surfaceFriction * geometryFriction);
        GetSkateboard()->ApplyWorldSpaceForceToDeck(friction, processedPhysIn->mDeckTransform.wAxis);
    }
}

/**
  \brief While the board is relieved of gravity (on a coping) and moves into the grind surface, holds it up.
*/
// 0x82DC1E40
void PhysState_Grind_Common::ApplyCopingAssistance()
{
    if (GetProcessedPhysIn()->mGrindInvestigation.mGravityReliefTimer > 0.0f)
    {
        const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
        if (rw::math::vpu::Dot(processedPhysIn->mGrindInvestigation.mGrindGeometry.mUpmostNormal, processedPhysIn->mVelocity) < 0.0f)
        {
            const rw::math::vpu::Vector3 supportForce(0.0f, kCopingSupportForce, 0.0f);
            GetSkateboard()->ApplyWorldSpaceForceToDeck(supportForce, processedPhysIn->mDeckTransform.wAxis);
        }
    }
}

/**
  \brief While the board is relieved of gravity, pins it onto the rail (horizontally only).
*/
// 0x82DC1F40
void PhysState_Grind_Common::ApplyPinForce()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    if (processedPhysIn->mGrindInvestigation.mGravityReliefTimer > 0.0f)
    {
        rw::math::vpu::Vector3 force = mGrindNormal * -kPinForce;
        force.SetY(0.0f);
        GetSkateboard()->ApplyWorldSpaceForceToDeck(force, processedPhysIn->mDeckTransform.wAxis);
    }
}

/**
  \brief While the board leans off the rail to exit, helps it towards the low side.
*/
// 0x82DC9580
void PhysState_Grind_Common::AssistExitLean()
{
    const float exitTiltAngleDeg = GetProcessedPhysIn()->mGrindInvestigation.mExitTiltAngleDeg;
    if (exitTiltAngleDeg > 0.0f)
    {
        const float assist = TheGlobalAttributeCollection::Get().physics_grinds_default->ExitAssistVsLeanAngle().Evaluate(exitTiltAngleDeg);
        const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
        const rw::math::vpu::Vector3 force = processedPhysIn->mGrindInvestigation.mGrindGeometry.mHighSideDir * -(kExitAssistForce * assist);
        GetSkateboard()->ApplyWorldSpaceForceToDeck(force, processedPhysIn->mDeckTransform.wAxis);
    }
}

/**
  \brief Pushes the board into the rail as hard as the player pitches the trucks, so the pitch does not lift
         it off.
*/
// 0x82DC2018
void PhysState_Grind_Common::ApplyTruckControlCompensationForce()
{
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    const rw::math::vpu::Vector3 force = mGrindNormal * -(fabsf(processedPhysIn->mGrindInvestigation.mTruckGrindControlUD) * kTruckControlCompensationForce);
    GetSkateboard()->ApplyWorldSpaceForceToDeck(force, processedPhysIn->mDeckTransform.wAxis);
}

/**
  \brief The orientation the player's truck control steers the board to: the deck's Z axis turned about the
         rail normal by the heading input, then pitched about its side axis by the pitch input (reversed when
         the board is flipped).
  \param fromOrientation    The deck orientation to steer from.
  \param headingInput       The heading input.
  \param headingAdjustRate  The heading turn per unit of input (radians).
  \param pitchInput         The pitch input.
  \param pitchAdjustRate    The pitch turn per unit of input (radians).
  \return                   The steered orientation; fromOrientation when the deck points along the rail
                            normal. Its translation row is left unset otherwise (callers use the rotation only).
*/
// 0x82DC96C8
rw::math::vpu::Matrix44Affine PhysState_Grind_Common::CalcOrientationControlResult(const rw::math::vpu::Matrix44Affine &fromOrientation, float headingInput, float headingAdjustRate, float pitchInput, float pitchAdjustRate) const
{
    const float theta = -(headingInput * headingAdjustRate);

    rw::math::vpu::Vector3 zAxis = fromOrientation.zAxis;
    if (fabsf(theta) > 0.0f)
    {
        zAxis = rw::math::vpu::TransformVector(fromOrientation.zAxis, rw::math::vpu::QuaternionFromAxisRotationAngle(mGrindNormal, rw::math::vpu::VecFloat(theta)));
    }

    const rw::math::vpu::Vector3 side = rw::math::vpu::Cross(mGrindNormal, zAxis);
    const float sideMagnitude = rw::math::vpu::Magnitude(side);

    if (sideMagnitude > 0.001f)
    {
        rw::math::vpu::Matrix44Affine result;
        const rw::math::vpu::Vector3 pitchAxis = side / sideMagnitude;
        result.xAxis = pitchAxis;
        result.zAxis = zAxis;
        result.yAxis = rw::math::vpu::Cross(zAxis, pitchAxis);

        const float phi = (GetProcessedPhysIn()->mSkateboardFlipped ? -pitchInput : pitchInput) * pitchAdjustRate;
        if (fabsf(phi) > 0.0f)
        {
            result.zAxis = rw::math::vpu::TransformVector(zAxis, rw::math::vpu::QuaternionFromAxisRotationAngle(pitchAxis, rw::math::vpu::VecFloat(phi)));
            result.yAxis = rw::math::vpu::Cross(result.zAxis, pitchAxis);
        }
        return result;
    }

    return fromOrientation;
}

/**
  \brief Shakes a transform by a random rotation, more the faster the deck moves (full at kNoiseFullSpeed).
  \param transform  The transform to shake.
  \param amount     The noise amount (0 to 1).
  \return           The shaken transform.
*/
// 0x82DC9A90
rw::math::vpu::Matrix44Affine PhysState_Grind_Common::ApplyNoise(const rw::math::vpu::Matrix44Affine &transform, float amount)
{
    Sk8::Entity *owner = GetSkateboard()->GetOwner();
    const unsigned int randomX = owner->GetRandomInt();
    const unsigned int randomY = owner->GetRandomInt();
    const unsigned int randomZ = owner->GetRandomInt();

    const float angleRange = rw::math::fpu::Min(1.0f, GetProcessedPhysIn()->mDeckSpeed / kNoiseFullSpeed) * kNoiseScalar * amount;

    // Each angle uniform in [-angleRange, angleRange), in steps of 1/100000 of the range.
    const rw::math::vpu::Vector3 euler(static_cast<float>(randomX % 100000) * 0.00001f * (angleRange * 2.0f) - angleRange,
                                       static_cast<float>(randomY % 100000) * 0.00001f * (angleRange * 2.0f) - angleRange,
                                       static_cast<float>(randomZ % 100000) * 0.00001f * (angleRange * 2.0f) - angleRange);
    const rw::math::vpu::Matrix44Affine rotationMatrix = rw::math::vpu::Matrix44AffineFromEulerXYZ(euler);
    return rw::math::vpu::Mult(rotationMatrix, transform);
}

/**
  \brief Turns the board part of the way from its current orientation to the target one (both
         orthonormalized; the target keeps the deck's position), with some noise, as the board's target.
  \param target            The orientation to turn towards.
  \param fractionToTarget  How far to turn (0 to 1).
  \param noise             The noise amount (0 to 1).
*/
// 0x82DCD400
#line 577
void PhysState_Grind_Common::ReorientSkateboard(const rw::math::vpu::Matrix44Affine &target, float fractionToTarget, float noise)
{
    const rw::math::vpu::Matrix44Affine deckTransform = GetProcessedPhysIn()->mDeckTransform;
    const rw::math::vpu::Matrix44Affine rawFinal(target.xAxis, target.yAxis, target.zAxis, deckTransform.wAxis);
    const rw::math::vpu::Matrix44Affine final = rw::math::vpu::OrthoNormalize(rawFinal);
    const rw::math::vpu::Matrix44Affine current = rw::math::vpu::OrthoNormalize(deckTransform);

    rw::math::vpu::VecFloat angleResult;
    rw::math::vpu::Matrix44Affine blendedTarget = rw::math::vpu::SLerp(current, final, rw::math::vpu::VecFloat(fractionToTarget), angleResult);

    if (noise > 0.0f)
    {
        XCORE_ASSERT(!(noise > 1.f));
        blendedTarget = ApplyNoise(blendedTarget, noise);
    }

    GetSkateboard()->SetTargetOrientation(blendedTarget, 1.0f);
}

/**
  \brief Moves from contact to the involuntary exit when the grind should end.
*/
// 0x82DC9CF8
#line 599
void PhysState_Grind_Common::ManageSubstate()
{
    switch (mGrindSubstate)
    {
    case GRIND_SUBSTATE_CONTACT:
        // On the rail: the grind ends when the balance asks for it, the player does, or the board has
        // slowed down after the minimum grind time.
        if (ShouldExit())
        {
            mGrindSubstate = GRIND_SUBSTATE_INVOLUNTARY_EXIT;
        }
        break;

    case GRIND_SUBSTATE_INVOLUNTARY_EXIT:
        // Leaving the rail: the substate holds until the state changer takes the skater out of the grind
        // (CheckForFailureToInvExit requests a wipeout when that takes too long).
        break;

    default:
        // There is no other substate (the grind states only ever set these two).
        // Unreachable.
        XCORE_ASSERT(0);
        break;
    }
}

/**
  \brief Moves the board for this frame: a collision response if the board hits something, else a jump off
         the rail, else (before any jump) the engagement velocity or the substate's own update. Predicts the
         board's position from the velocity it was given, and updates the skeleton and skateboard.
*/
// 0x82DC9DA0
#line 633
void PhysState_Grind_Common::UpdateSubstate()
{
    Skateboard *skateboard = GetSkateboard();
    Skeleton *skeleton = GetSkeleton();

    bool jumped = false;
    bool predictBoardPos = false;
    rw::math::vpu::Vector3 newVelocity = rw::math::vpu::GetVector3_Zero();

    Skateboard::SkateboardForce collisionForce;
    rw::math::vpu::Vector3 collisionTorque;
    rw::math::vpu::Vector3 collisionNewVel;
    // A collision comes first: respond to it and carry on with the velocity it leaves.
    if (skateboard->Toolkit_CalcCollisionForce(&collisionForce, &collisionTorque, &collisionNewVel))
    {
        skateboard->AddSkateboardForce(kCollisionResponseForce, collisionForce);
        predictBoardPos = true;
        newVelocity = collisionNewVel;
    }
    else if (GetProcessedPhysIn()->mStartJump)
    {
        // Jump off the rail: the grind jumper launches the board.
        newVelocity = ApplyJump();
        mAlreadyJumped = true;
        predictBoardPos = true;
        mJumpedThisFrame = true;
        jumped = true;
        mJumpVel = newVelocity;
    }
    else if (!mAlreadyJumped)
    {
        if (GetProcessedPhysIn()->mGrindInvestigation.mShouldGrindStateEngage)
        {
            // Just engaged: the board takes the engagement velocity.
            newVelocity = GetProcessedPhysIn()->mGrindInvestigation.mEngagementVelocity;
            skateboard->SetVelocity(newVelocity);
            predictBoardPos = true;
        }
        else
        {
            // On the rail: the grind's own contact or exit update.
            switch (mGrindSubstate)
            {
            case GRIND_SUBSTATE_CONTACT:
                Update_Contact();
                break;
            case GRIND_SUBSTATE_INVOLUNTARY_EXIT:
                Update_InvoluntaryExit();
                break;
            default:
                XCORE_ASSERT(0);
                break;
            }
        }
    }

    if (predictBoardPos)
    {
        skeleton->SetPredictedSkateboardPos(GetProcessedPhysIn()->mDeckTransform.wAxis + newVelocity * GetProcessedPhysIn()->mTimeDelta);
    }

    if (jumped)
    {
        skeleton->UpdateAnimatedSkateboard(GetProcessedPhysIn(), false);
    }
    else
    {
        skeleton->UpdateGroundSkateboard(GetProcessedPhysIn());
        skateboard->UpdatePhysicsError();
    }
}

/**
  \brief The vertical speed of a jump out of a grind.
  \return The jump speed.
*/
// 0x82DC20C8
float PhysState_Grind_Common::GetCommonVerticalJump()
{
    return kGrindCommonJumpVert;
}

/**
  \brief The vertical speed of a jump out of this grind (the common one unless a grind overrides it).
  \return The jump speed.
*/
// 0x82DC20E8
float PhysState_Grind_Common::GetVerticalJump() const
{
    return kGrindCommonJumpVert;
}

/**
  \brief Launches the board off the rail.
  \return The board's launch velocity.
*/
// 0x82DBE510
rw::math::vpu::Vector3 PhysState_Grind_Common::ApplyJump()
{
    return mGrindJumper->LaunchSkateboard(GetGeometrySideJumpScalar(), GetVerticalJump());
}

/**
  \brief Whether the player asked to leave the grind.
  \return True when the input asks to exit.
*/
// 0x82DBE5B0
bool PhysState_Grind_Common::UserTriggeredExit() const
{
    return GetProcessedPhysIn()->mExitIfInGrind;
}

/**
  \brief Whether the grind should end: the balance asks for it, the player does, or the board has slowed
         down after the minimum grind time.
  \return True to leave the rail.
*/
// 0x82DC2108
bool PhysState_Grind_Common::ShouldExit() const
{
    if (GetProcessedPhysIn()->mGrindInvestigation.mBalanceRequestsAutoExit || UserTriggeredExit())
    {
        return true;
    }

    if (mFramesInGrind > kMinGrindFrames)
    {
        return GetProcessedPhysIn()->mDeckSpeed < kGrindCommonExitSpeed;
    }
    return false;
}

/**
  \brief Fills the grind output: crouch, rail geometry, impact speed, surface, substate, ledge and curb, the
         jump of this frame and a ledge's high side.
  \param physOut_outArg  The output to fill.
*/
// 0x82DCA060
void PhysState_Grind_Common::FillPhysOut(PhysOut *physOut_outArg) const
{
    const pegasus::tAudioSurfaceType grindAudioSurfaceType = GetProcessedPhysIn()->mGrindInvestigation.mGrindGeometry.mGrindSurfaceInfo.mAudioSurfaceType;
    const bool isGrindingLedge = GetProcessedPhysIn()->mGrindInvestigation.mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_LEDGE;

    physOut_outArg->GetGrinds()->SetGrindCrouch(mCrouch);
    physOut_outArg->GetGrinds()->SetIsLeavingGrind(mLeavingGrind);
    physOut_outArg->GetGrinds()->SetGrindPrimitiveDir(mGrindDir);
    physOut_outArg->GetGrinds()->SetGrindNormal(mGrindNormal);
    physOut_outArg->GetGrinds()->SetGrindSkew(mGrindSkew);
    physOut_outArg->GetGrinds()->SetGrindPosition(GetProcessedPhysIn()->mGrindInvestigation.mPrimitiveLocation);
    physOut_outArg->GetGrinds()->SetPrimitiveStartPos(GetProcessedPhysIn()->mGrindInvestigation.mGrindPrimitive.mStartPoint);
    physOut_outArg->GetGrinds()->SetPrimitiveEndPos(GetProcessedPhysIn()->mGrindInvestigation.mGrindPrimitive.mEndPoint);
    physOut_outArg->GetGrinds()->SetGrindImpactSpeed(GetProcessedPhysIn()->mGrindInvestigation.mGrindImpactSpeed);
    physOut_outArg->GetGrinds()->SetGrindAudioSurfaceType(grindAudioSurfaceType);
    physOut_outArg->GetGrinds()->SetGrindSubstate(mGrindSubstate);
    physOut_outArg->GetGrinds()->SetIsGrindingLedge(isGrindingLedge);
    physOut_outArg->GetGrinds()->SetIsGrindingCurb(GetProcessedPhysIn()->mGrindInvestigation.mGrindGeometry.mIsCurb);

    if (mJumpedThisFrame)
    {
        physOut_outArg->GetAir()->SetStateTriggeredJump(true);
        physOut_outArg->GetAir()->SetStateIntendedJumpVel(mJumpVel);
    }

    if (isGrindingLedge)
    {
        physOut_outArg->GetGrinds()->SetLedgeHighDir(GetProcessedPhysIn()->mGrindInvestigation.mGrindGeometry.mHighSideDir);
    }

    if (kDisplayPhysOutGrinds)
    {
        TheDebugOverlay::Get().DrawText2D(300, 440, xcore::tRGBA::kWhite, true, "GrindAudioSurfaceType = %d", grindAudioSurfaceType);
    }
}

/**
  \brief Names the state by its current substate.
  \return The substate's name.
*/
// 0x82DBE5C8
const char *PhysState_Grind_Common::GetTypeString() const
{
    return GetTypeString(mGrindSubstate);
}

/**
  \brief Checks for a grind wipeout after the physics step.
*/
// 0x82DBE5E8
void PhysState_Grind_Common::UpdatePostPhysics()
{
    GetWipeout()->CheckForGrindWipeout();
}

/// Checksums one value of the state and logs it under its name.
#define GRIND_SYNC_VALUE(name, value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, name, value))

/**
  \brief Logs the state for network synchronization checks.
  \param log  The sync log.
*/
// 0x82DCA290
void PhysState_Grind_Common::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "PhysState_Grind_Common", TableSyncToken::PUSH));

    GRIND_SYNC_VALUE("mGrindDir", mGrindDir);
    GRIND_SYNC_VALUE("mGrindNormal", mGrindNormal);
    GRIND_SYNC_VALUE("mLeavingGrind", mLeavingGrind);
    GRIND_SYNC_VALUE("mGrindSubstate", static_cast<int>(mGrindSubstate));

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef GRIND_SYNC_VALUE

} // namespace Physics
} // namespace Sk8
