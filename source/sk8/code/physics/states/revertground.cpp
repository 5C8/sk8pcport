// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_RevertGround: the revert (a 180 spin of the board on the ground): spin direction, revert torque
/// towards the wanted rotation speed, pumping and the end of the revert.
#include "revertground.h"

#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/physicspumping.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicswipeout.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"

/// Attribute collection key of the default physics collections.
#define PHYSICS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

namespace Sk8 {
namespace Physics {

static cVarBoolRef kDebugDisplay("Physics_States_Revert", "kDebugDisplay", "Show Debug Display", false, NULL);

/**
  \brief Creates the state with the default revert attributes.
  \param input               The processed physics input.
  \param reckoning           The reckoning.
  \param skateboard          The skateboard.
  \param skeleton            The skeleton.
  \param wipeout             The wipeout detection.
  \param trajectorySelector  The trajectory selector.
  \param pumping             The pumping.
*/
// 0x82DC2E48
PhysState_RevertGround::PhysState_RevertGround(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector, Pumping *pumping)
    : PhysicsState(input, reckoning, skateboard, skeleton, wipeout, trajectorySelector)
    , mAttribs(PHYSICS_COLLECTION_DEFAULT, 0)
    , mPumping(pumping)
    , mRevertDirection(0.0f)
    , mDirectionScalar(1.0f)
    , mTimeInState(0.0f)
    , mIsReverting(false)
{
}

/**
  \brief Starts a revert in the direction the input asks for (it begins after the start delay).
*/
// 0x82DC2FF0
void PhysState_RevertGround::Enter()
{
    GetSkeleton()->UsePhysicsTruckTilt();
    GetSkateboard()->EnableDeckVolumes();
    mIsReverting = true;
    mTimeInState = 0.0f;
    mHasStarted = false;
    mRevertDirection = GetProcessedPhysIn()->mStartRevert;
    mVelStart = rw::math::vpu::GetVector3_Zero();
    GetWipeout()->SetState(Wipeout::WIPEOUT_GROUND);
}

/**
  \brief One frame of the revert: once the start delay is over, the spin direction from whether the board
         rolls forwards; ground reckoning, skeleton, pumping (only while balanced, more the more the deck
         stands across the up vector), the board's torques, and the end of the revert after its maximum time.
*/
// 0x82DCF678
#line 50
void PhysState_RevertGround::Update()
{
    PROFILE_FUNCTION();

    if (!mHasStarted)
    {
        mHasStarted = mTimeInState >= mAttribs.StartDelay();
        if (mHasStarted)
        {
            const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
            const float forwardSpeed = rw::math::vpu::Dot(processedPhysIn->mVelocity, processedPhysIn->mDeckTransform.zAxis);
            mDirectionScalar = (forwardSpeed > 0.0f) ? -1.0f : 1.0f;
            mVelStart = processedPhysIn->mVelocity;
        }
    }

    GetReckoning()->UpdateGroundStates(GetProcessedPhysIn()->mGroundNormal, GetProcessedPhysIn()->mDynamicUpVector, GetProcessedPhysIn()->mDeckTransform.zAxis);
    GetSkeleton()->UpdateGroundSkateboard(GetProcessedPhysIn());

    const float deckToUpAngle = Math::AngleBetweenVectors(GetProcessedPhysIn()->mDeckTransform.zAxis, GetReckoning()->GetUpVector());
    const ProcessedPhysIn *processedPhysIn = GetProcessedPhysIn();
    float deckAngle = fabsf(fabsf(deckToUpAngle) - rw::math::fpu::HALF_PI);
    if (processedPhysIn->mBalance != 0.0f)
    {
        deckAngle = 0.0f;
    }
    mPumping->Update(processedPhysIn->mDeckTransform.wAxis, processedPhysIn->mZAxisVelocity, GetReckoning()->GetGroundNormal(), GetSkeleton()->GetCOMToDeckWorld(), deckAngle, processedPhysIn->mTimeDelta);

    UpdateSkateboard();

    mTimeInState += GetProcessedPhysIn()->mTimeDelta;
    if (mTimeInState > mAttribs.MaxTimeInState())
    {
        mIsReverting = false;
    }
}

/**
  \brief Moves the board: the revert torque once the revert has started, the anti-flip torque, the manual
         effect and the pump force.
*/
// 0x82DCE0A8
void PhysState_RevertGround::UpdateSkateboard()
{
    GetSkateboard()->UpdatePhysicsError();

    rw::math::vpu::Vector3 revertTorque = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    if (mHasStarted)
    {
        revertTorque = CalcRevertTorque();
    }

    GetSkateboard()->UpdateSteeringTilt(0.0f);
    const rw::math::vpu::Vector3 antiFlipTorque = GetSkateboard()->ToolKit_AntiFlipTorque();
    const Skateboard::SkateboardForce pumpForce = GetSkateboard()->Toolkit_CalcPumpForce();
    const Skateboard::SkateboardManualEffect manualEffect = GetSkateboard()->CalcManualEffect(false);

    GetSkateboard()->ApplyAngularDisplacementToDeck(revertTorque);
    GetSkateboard()->ApplyAngularDisplacementToDeck(manualEffect.mAngularDisplacement);
    GetSkateboard()->ApplyAngularDisplacementToDeck(antiFlipTorque);
    GetSkateboard()->AddSkateboardForce(kPumpForce, pumpForce);
}

/**
  \brief The torque about the ground normal that spins the board around: the angle between the start
         velocity and the deck (both flattened onto the ground) sets the rotation speed wanted, in the revert
         direction; the torque drives the deck's rotation speed towards it. Ends the revert near the end
         angle (which depends on the ground slope) or past it.
  \return The torque.
*/
// 0x82DCAEC0
rw::math::vpu::Vector3 PhysState_RevertGround::CalcRevertTorque()
{
    rw::math::vpu::Vector3 torque(0.0f, 0.0f, 0.0f);

    const rw::math::vpu::Vector3 groundNormal = GetProcessedPhysIn()->mGroundNormal;
    rw::math::vpu::Vector3 deckZ = GetProcessedPhysIn()->mDeckTransform.zAxis * mDirectionScalar;
    rw::math::vpu::Vector3 velDir = mVelStart;

    // Flatten both onto the ground (the binary scales each by its own normal component instead of removing
    // it; kept).
    deckZ = deckZ - deckZ * rw::math::vpu::Dot(deckZ, groundNormal);
    velDir = velDir - velDir * rw::math::vpu::Dot(velDir, groundNormal);

    const float lengthsSquared = rw::math::vpu::Dot(deckZ, deckZ) * rw::math::vpu::Dot(velDir, velDir);
    if (lengthsSquared > rw::math::fpu::SMALL_FLOAT)
    {
        deckZ = Math::NormalizeSafe(deckZ);
        velDir = Math::NormalizeSafe(velDir);

        // The angle still to turn: once past the start direction, measured the long way round.
        const float angle = Math::Angle::Normalize(Math::AngleBetweenVectors(velDir, deckZ, groundNormal));
        float angleToTurn = angle;
        if (mRevertDirection * angle > 0.0f)
        {
            angleToTurn = angle - mRevertDirection * (2.0f * rw::math::fpu::PI);
        }

        const float desiredRotSpeed = mAttribs.RotSpeedVsAngle().Evaluate(fabsf(angleToTurn)) * mRevertDirection;
        const float angleToEndVertDegs = mAttribs.AngleToEndRevertVGroundY().Evaluate(groundNormal.GetY());
        const float endAngle = rw::math::vpu::VecFloat(angleToEndVertDegs) * rw::math::fpu::DEGREES_TO_RADIANS;
        if (fabsf(angleToTurn) < endAngle || fabsf(angleToTurn) > 4.5f)
        {
            mIsReverting = false;
        }

        const float rotSpeed = rw::math::vpu::Dot(GetProcessedPhysIn()->mDeckAngularVelocity, groundNormal);
        float torqueMag = (desiredRotSpeed - rotSpeed) * mAttribs.TorqueScalar();
        // Never brake a spin that already goes faster in the wanted direction.
        if (rotSpeed * desiredRotSpeed > 0.0f && fabsf(rotSpeed) > fabsf(desiredRotSpeed))
        {
            torqueMag = 0.0f;
        }
        torque = groundNormal * torqueMag;

        if (kDebugDisplay)
        {
            const rw::math::vpu::Vector3 pos = GetProcessedPhysIn()->mDeckTransform.wAxis;
            Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

            // Each text twice: a black shadow, then the text one pixel up and left.
            overlay.DrawText2D(300, 380, xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f), false, "angle=%f revdirection=%f torqueMag=%f", angleToTurn, mRevertDirection, torqueMag);
            overlay.DrawText2D(299, 379, xcore::tRGBA(0.5f, 1.0f, 0.5f, 1.0f), false, "angle=%f revdirection=%f torqueMag=%f", angleToTurn, mRevertDirection, torqueMag);
            overlay.DrawText2D(300, 400, xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f), false, "rotSpeed=%f  desiredRotSpeed=%f", rotSpeed, desiredRotSpeed);
            overlay.DrawText2D(299, 399, xcore::tRGBA(0.5f, 1.0f, 0.5f, 1.0f), false, "rotSpeed=%f  desiredRotSpeed=%f", rotSpeed, desiredRotSpeed);
            overlay.DrawText2D(299, 420, xcore::tRGBA(0.5f, 1.0f, 0.5f, 1.0f), false, "angleToEndVertDegs=%f  groundNormY=%f", angleToEndVertDegs, static_cast<float>(groundNormal.GetY()));

            overlay.DrawArrow(pos, pos + velDir, xcore::tRGBA(1.0f, 1.0f, 1.0f, 1.0f), xcore::tRGBA(1.0f, 0.8f, 0.5f, 1.0f), 1);
            overlay.DrawArrow(pos, pos + deckZ, xcore::tRGBA(1.0f, 1.0f, 1.0f, 1.0f), xcore::tRGBA(0.3f, 0.8f, 1.0f, 1.0f), 1);
        }
    }

    return torque;
}

/**
  \brief Nothing to tear down when the state ends.
*/
// 0x82DBE9C0
void PhysState_RevertGround::Exit()
{
}

/**
  \brief The state logs nothing for network synchronization checks.
*/
// 0x82DBE9C8
void PhysState_RevertGround::GetSyncLog(Sk8::SyncLog &) const
{
}

/**
  \brief Checks for a ground wipeout after the physics step.
*/
// 0x82DBE9D0
void PhysState_RevertGround::UpdatePostPhysics()
{
    GetWipeout()->CheckForGroundWipeout();
}

/**
  \brief Reports whether the board is still reverting.
  \param physOut_outArg  The output to fill.
*/
// 0x82DBE9E0
void PhysState_RevertGround::FillPhysOut(PhysOut *physOut_outArg) const
{
    physOut_outArg->GetState()->SetIsReverting(mIsReverting);
}

} // namespace Physics
} // namespace Sk8
