// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::Pumping: pumping through transitions. The deck's angular speed over the ground (how fast the ground
/// normal turns as the skater rolls) gives an ideal crouch and the pump potential; the change in the centre of mass's
/// height along the normal then turns that potential into a pump acceleration or deceleration.
#include "physicspumping.h"

#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_pumping.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skeleton.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"
#include "util/synclog.h"

#include <xboxmath.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

/// Below this angular speed of the ground normal the pumping radius is not computed.
static const float PumpingMinAngularSpeed = 9.99999994e-09f;

namespace Sk8 {
namespace Physics {

#line 31
static cVarBoolRef kDrawDeckAngleCompression("Physics_Pumping", "kDrawDeckAngleCompression", "Draw Deck Angle Compression", false, NULL);

/**
  \brief Constructor: no record yet, nothing pumped.
*/
// 0x82DD4EE8
#line 36
Pumping::Pumping()
{
    Reset();
}

/**
  \brief Forgets the last frame and clears every pumping value.
*/
// 0x82DD0230
#line 46
void Pumping::Reset()
{
    mRecordValid = false;
    mLastHeight = 0.0f;
    mPumping = 0.0f;
    mPumpAcceleration = 0.0f;
    mAngularSpeed = 0.0f;
    mIdealPumpDelta = 0.0f;
    mAbsorption = 0.0f;
    mGroundNormalAbsorption = 0.0f;
    mGroundNormalMinCrouch = 0.0f;
    mDeckAngleAbsorption = 0.0f;
    mLastdH = 0.0f;
    mLastPos = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    mLastNormal = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

/**
  \brief One frame: the centre of mass's height along the ground normal is compared with the last frame's (small
         changes ignored, big ones capped); with a record of the last frame, the pump potential (Calculate) times
         the smoothed height change gives the pump acceleration, capped, and none above the pumping speed.
  \param pos             The deck position.
  \param ZAxisVelocity   The velocity along the deck's z axis.
  \param normal          The ground normal.
  \param comToDeckWorld  The centre of mass to the deck, in world space.
  \param deckAngle       The deck's angle to the ground.
  \param timeDelta       The frame time.
*/
// 0x82DEB438
#line 78
void Pumping::Update(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &ZAxisVelocity, const rw::math::vpu::Vector3 &normal, const rw::math::vpu::Vector3 &comToDeckWorld, float deckAngle, float timeDelta)
{
    mPumpAcceleration = 0.0f;

    const float comHeight = rw::math::vpu::Dot(comToDeckWorld, normal);
    float dH = comHeight - mLastHeight;
    const Attrib::Gen::physics_pumping *pumpingAttribs = TheGlobalAttributeCollection::Get().physics_pumping_default;
    if (rw::math::fpu::Abs(dH) < pumpingAttribs->MinChangeInCOMBeforePumping())
    {
        dH = 0.0f;
    }
    const float maxDeltaHeight = pumpingAttribs->MaxDeltaHeightAllowedPerFrame();
    if (rw::math::fpu::Abs(dH) > maxDeltaHeight)
    {
        dH = static_cast<float>(rw::math::vpu::Sgn(rw::math::vpu::VecFloat(dH))) * maxDeltaHeight;
    }

    if (mRecordValid)
    {
        mPumping = Calculate(pos, normal, deckAngle, timeDelta);

        // Rising with potential pumps (PumpEffectFactor); the other way it absorbs (PumpEffectFactorAbsorption).
        pumpingAttribs = TheGlobalAttributeCollection::Get().physics_pumping_default;
        const float smoothedDH = (1.0f - pumpingAttribs->PumpEffectDamping()) * mLastdH + pumpingAttribs->PumpEffectDamping() * dH;
        const float effectFactor = (mPumping * smoothedDH > 0.0f) ? pumpingAttribs->PumpEffectFactor() : pumpingAttribs->PumpEffectFactorAbsorption();
        mPumpAcceleration = mPumping * effectFactor * smoothedDH;

        pumpingAttribs = TheGlobalAttributeCollection::Get().physics_pumping_default;
        mPumpAcceleration = rw::math::fpu::Clamp(mPumpAcceleration, -(pumpingAttribs->MaxDeceleration() * timeDelta), pumpingAttribs->MaxAcceleration() * timeDelta);

        // No pumping above PumpMaxVelocityForPumping.
        pumpingAttribs = TheGlobalAttributeCollection::Get().physics_pumping_default;
        const float maxSpeed = pumpingAttribs->PumpMaxVelocityForPumping();
        mPumpAcceleration = (static_cast<float>(rw::math::vpu::MagnitudeSquared(ZAxisVelocity) - maxSpeed * maxSpeed) < 0.0f) ? mPumpAcceleration : 0.0f;

        if (TheGlobalAttributeCollection::Get().physics_pumping_default->ShowDebug())
        {
            DebugDraw(pos, normal, comHeight);
        }
    }

    mLastPos = pos;
    mLastNormal = normal;
    mLastHeight = comHeight;
    mRecordValid = true;
    mLastdH = dH;
}

/**
  \brief The pump potential: the ground normal's angular speed about the direction of travel (damped) and the deck
         speed give the absorption and the radius of the curve the deck follows; the potential is the speed over that
         radius less the centre of mass height (0 outside 0.5 to 20). Also updates the ground normal and deck angle
         compressions and the ideal pump delta.
  \param pos        The deck position.
  \param normal     The ground normal.
  \param deckAngle  The deck's angle to the ground.
  \param timeDelta  The frame time.
  \return           The pump potential.
*/
// 0x82DE10A0
#line 166
float Pumping::Calculate(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 normal, float deckAngle, float timeDelta)
{
    const rw::math::vpu::Vector3 delta = pos - mLastPos;
    const float speed = rw::math::vpu::Magnitude(delta / timeDelta);
    // The direction of travel, normalized and never used (shipped code, kept).
    Math::NormalizeSafe(delta);
    const rw::math::vpu::Vector3 turnAxis = Math::NormalizeSafe(rw::math::vpu::Cross(delta, normal));
    // How fast the ground normal turns about the axis across the direction of travel.
    const float normalAngularSpeed = rw::math::vpu::Dot(rw::math::vpu::Cross(mLastNormal, normal) / timeDelta, turnAxis);

    mAngularSpeed = (1.0f - TheGlobalAttributeCollection::Get().physics_pumping_default->AngularSpeedDamping()) * mAngularSpeed;
    mAngularSpeed = TheGlobalAttributeCollection::Get().physics_pumping_default->AngularSpeedDamping() * normalAngularSpeed + mAngularSpeed;
    mAbsorption = -(speed * mAngularSpeed);

    // The ground's angle from flat, 0 to 1 (a right angle).
    const float groundAngle = rw::math::fpu::Clamp(static_cast<float>(0.63661975f * rw::math::vpu::ACos(rw::math::vpu::VecFloat(rw::math::fpu::Clamp(static_cast<float>(mLastNormal.GetY()), 0.0f, 1.0f)))), 0.0f, 1.0f);
    const Attrib::Gen::physics_pumping *pumpingAttribs = TheGlobalAttributeCollection::Get().physics_pumping_default;
    mGroundNormalAbsorption = pumpingAttribs->CompressionGroundScalar() * pumpingAttribs->CompressionVsGroundAngle().Evaluate(groundAngle);
    mGroundNormalMinCrouch = TheGlobalAttributeCollection::Get().physics_pumping_default->MinCrouchVsGroundAngle().Evaluate(groundAngle);
    mDeckAngleAbsorption = TheGlobalAttributeCollection::Get().physics_pumping_default->CompressionVsDeckAngle().Evaluate(deckAngle * 0.63661975f);

    if (kDrawDeckAngleCompression)
    {
        TheDebugOverlay::Get().DrawText2D(260, 400, xcore::tRGBA::kBlue, true, "DeckAngleCrouch(%f) input = %f)", mDeckAngleAbsorption, deckAngle * 0.63661975f);
        TheDebugOverlay::Get().DrawText2D(260, 412, xcore::tRGBA::kBlue, true, "mGroundNormalMinCrouch(%f) angle = %f)", mGroundNormalMinCrouch, groundAngle);
    }

    // The deck angle's compression wins where it is the bigger.
    pumpingAttribs = TheGlobalAttributeCollection::Get().physics_pumping_default;
    const float deckAngleAbsorption = pumpingAttribs->CompressionDeckScalar() * mDeckAngleAbsorption;
    if (deckAngleAbsorption * deckAngleAbsorption > mGroundNormalAbsorption * mGroundNormalAbsorption)
    {
        mGroundNormalAbsorption = pumpingAttribs->CompressionDeckScalar() * mDeckAngleAbsorption;
    }

    pumpingAttribs = TheGlobalAttributeCollection::Get().physics_pumping_default;
    float idealPumpDelta = mAngularSpeed / pumpingAttribs->PumpAngle();
    if (idealPumpDelta < pumpingAttribs->PumpMinFactor())
    {
        idealPumpDelta = 0.0f;
    }
    mIdealPumpDelta = idealPumpDelta;

    float radius = 0.0f;
    if (rw::math::fpu::Abs(normalAngularSpeed) > PumpingMinAngularSpeed)
    {
        radius = speed / normalAngularSpeed;
    }
    const float comRadius = radius - TheGlobalAttributeCollection::Get().physics_pumping_default->AverageHeightOfCentreOfMass();
    const float clampedComRadius = rw::math::fpu::Clamp(comRadius, 0.0f, 20.0f);

    float pumping = 0.0f;
    if (!(comRadius < 0.5f || comRadius > 20.0f))
    {
        pumping = speed / clampedComRadius;
    }
    return pumping;
}

/**
  \brief Debug draw: a sphere at the average centre of mass height (sized by the pump acceleration), a line up to the
         centre of mass, a sphere there and the pump acceleration per second.
  \param pos        The deck position.
  \param normal     The ground normal.
  \param comHeight  The centre of mass height along the normal.
*/
// 0x82DE17F8
#line 256
void Pumping::DebugDraw(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 normal, float comHeight)
{
    const Attrib::Gen::physics_pumping *pumpingAttribs = TheGlobalAttributeCollection::Get().physics_pumping_default;
    const rw::math::vpu::Vector3 averageComPos = normal * pumpingAttribs->AverageHeightOfCentreOfMass() + pos;
    const rw::math::vpu::Vector3 comPos = normal * comHeight + pos;

    const xcore::tRGBA *lineColour;
    if (mPumpAcceleration > 0.01f)
    {
        TheDebugOverlay::Get().DrawSphere(averageComPos, mPumpAcceleration * 0.2f + 0.01f, xcore::tRGBA::kWhite, xcore::tRGBA::kWhite, 120);
        lineColour = &xcore::tRGBA::kWhite;
    }
    else
    {
        TheDebugOverlay::Get().DrawSphere(averageComPos, 0.01f, xcore::tRGBA::kOrange, xcore::tRGBA::kOrange, 120);
        lineColour = &xcore::tRGBA::kGray;
    }

    TheDebugOverlay::Get().DrawLine3D(averageComPos, comPos, 1, *lineColour, 120);
    TheDebugOverlay::Get().DrawSphere(comPos, 0.04f, xcore::tRGBA::kBlue, xcore::tRGBA::kTransparent, 120);
    // Per second (about 60 frames).
    TheDebugOverlay::Get().DrawText2D(400, 400, xcore::tRGBA::kRed, true, "PumpAcceleration = %f ", mPumpAcceleration * 60.000237f);
}

/**
  \brief Writes the pumping compressions and the pump acceleration to the physics output.
  \param physOut_outArg  The physics output.
*/
// 0x82DD02D0
#line 283
void Pumping::FillPhysOut(PhysOut *physOut_outArg) const
{
    physOut_outArg->GetSkeleton()->SetPumpingCompression(mIdealPumpDelta);
    physOut_outArg->GetSkeleton()->SetAbsorptionCompression(mAbsorption);
    physOut_outArg->GetSkeleton()->SetGroundNormalCompression(mGroundNormalAbsorption);
    physOut_outArg->GetSkeleton()->SetGroundNormalMinCrouch(mGroundNormalMinCrouch);
    physOut_outArg->GetSkeleton()->SetDeckAngleCompression(mDeckAngleAbsorption);
    physOut_outArg->GetGround()->SetPumpingAcceleration(mPumpAcceleration);
}

#define PUMPING_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Adds the pumping state to the sync log (a "Pumping" table).
  \param log  The sync log.
*/
// 0x82DE1B90
#line 294
void Pumping::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "Pumping", TableSyncToken::PUSH));

    PUMPING_SYNC_VALUE(mLastPos);
    PUMPING_SYNC_VALUE(mLastNormal);
    PUMPING_SYNC_VALUE(mRecordValid);
    PUMPING_SYNC_VALUE(mPumping);
    PUMPING_SYNC_VALUE(mPumpAcceleration);
    PUMPING_SYNC_VALUE(mAngularSpeed);
    PUMPING_SYNC_VALUE(mAbsorption);

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef PUMPING_SYNC_VALUE

} // namespace Physics
} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (systems_lib.cpp).
/// Radius range of pumping (.rdata 0x82160058, 0x8216005C).
static const float PumpingMinRadius = 0.5f;
static const float PumpingMaxRadius = 20.0f;
