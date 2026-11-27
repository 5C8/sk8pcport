// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::VehicleAvoidanceNavModifier: the navigation modifier that makes a pedestrian get out of the
/// way of a vehicle whose nav rig spheres lie on its path.
// The assert in Init and PROFILE_FUNCTION keep the binary's __LINE__ through #line directives.

#include "vehicleavoidancenavmodifier.h"

#include "navigation.h"
#include "debug/debugoverlay.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/intent/intentgen.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/profiling/Profile.h"
#include "scaffold/util/singletonholder.h"

namespace
{
    typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;
}

namespace Sk8 {
namespace LivingWorld {

using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

static cVarBoolRef kDebugVehicleNavModifier("AI_Navigation_Modifier_Vehicle", "kDebugVehicleNavModifier", "Debug Vehicle Modifier", false, NULL);
static cVarFloatRef kVehicleJumpBackDistance("AI_Navigation_Modifier_Vehicle", "kVehicleJumpBackDistance", "JumpBack Distance", 0.4f, 0.1f, 10.0, NULL);
static cVarFloatRef kVehicleVelocityJumpBackMinSpeed("AI_Navigation_Modifier_Vehicle", "kVehicleVelocityJumpBackMinSpeed", "JumpBack Vehicle Min Velocity", 0.3f, 0.1f, 10.0, NULL);

// 0x82BD2120
VehicleAvoidanceNavModifier::VehicleAvoidanceNavModifier()
    : mTarget(0.0f, 0.0f, 0.0f)
    , mIntentPacket(false)
    , mTurnMask(IntentGen::eTurnBits_All)
    , mpMyNavigation(NULL)
    , mpTargetEntity(NULL)
    , mbIsActive(false)
    , mbIsEnabled(true)
{
}

// 0x82B8EBA0
VehicleAvoidanceNavModifier::~VehicleAvoidanceNavModifier()
{
}

// 0x82B7BFF8
void VehicleAvoidanceNavModifier::Init(const Navigation *pMyNavigation)
{
#line 47
    XCORE_ASSERT(pMyNavigation);
    mpMyNavigation = pMyNavigation;
}

/**
  \brief Sets the tuning of the modifier.
  \param predictTime    How far ahead (seconds) the two paths are predicted.
  \param minDistance    Minimum distance kept to the other entity.
  \param stopDistance   Distance below which the pedestrian stops.
  \param dodgeDistance  Distance below which the other entity is dodged.
*/
// 0x82B7C068
void VehicleAvoidanceNavModifier::SetParamData(const rw::math::vpu::VecFloat &predictTime, rw::math::vpu::VecFloat minDistance, rw::math::vpu::VecFloat stopDistance, rw::math::vpu::VecFloat dodgeDistance)
{
    mPredictTime = predictTime;
    mMinInterEntityDistance = minDistance;
    mDodgeDistance = dodgeDistance;
    mStopDistance = stopDistance;
}

// 0x82B7C0B0
unsigned int VehicleAvoidanceNavModifier::GetTurnMask() const
{
    return mTurnMask;
}

/**
  \brief Casts a line from the pedestrian's chest along its path against the vehicle's four nav rig spheres.
         For each sphere the line hits ahead (closer than four times mDistance from the pedestrian), the
         pedestrian is sent to the nearest of the vehicle's line starts, and also jumps back when the hit is
         closer than kVehicleJumpBackDistance and the vehicle moves faster than kVehicleVelocityJumpBackMinSpeed.
  \param pEntity  The vehicle.
  \param pNavRig  The pedestrian's nav rig (unused).
*/
// 0x82BD2228
void VehicleAvoidanceNavModifier::RecommendTarget(const Sk8::Entity *pEntity, Pathogen::NavRig *pNavRig)
{
#line 70
    PROFILE_FUNCTION();

    mpTargetEntity = pEntity;
    mbIsActive = false;
    mbHasTargetRecommendation = false;
    mbHasSpeedRecommendation = false;
    mbHasIntentRecommendation = false;
    mMaxTurnAngleDegrees = 30.0f;

    if (!mbIsEnabled)
    {
        return;
    }

    // The direction the pedestrian walks: towards its interim path target, else along its velocity.
    Vector3 myPosition = mpMyNavigation->GetEntity()->GetPosition();
    const Vector3 interimPathTarget = mpMyNavigation->GetInterimPathTarget();
    const Vector3 seekDir = interimPathTarget - myPosition;
    Vector3 heading = Math::NormalizeXZ(seekDir);
    if (IsZero(seekDir, VecFloat(rw::math::fpu::EPSILON)))
    {
        heading = Math::NormalizeXZ(mpMyNavigation->GetEntity()->GetVelocity());
    }

    // The line starts at chest height.
    myPosition.SetY(myPosition.GetY() + 1.5f);

    const Sk8::Vehicle::tVehicleNavRigValidator &validator = static_cast<const Sk8::Vehicle *>(pEntity)->GetNavRigValidator();
    for (unsigned int sphere = 0; sphere < Sk8::Vehicle::tVehicleNavRigValidator::eNumSpheres; ++sphere)
    {
        // The sphere, moved to the line's height.
        Vector3 spherePos = validator.spherePos[sphere];
        spherePos.SetY(myPosition.GetY());

        VecFloat output_intersectDistance(1000.0f);
        const VecFloat radius(validator.sphereRadii[sphere].GetFloat());
        // Hits farther than this are ignored (as shipped, four times the distance between mDistance taken as
        // a point and the pedestrian; this modifier never sets mDistance).
        const float maxDistance = Magnitude(mDistance - myPosition) * 4.0f;
        bool inPath = Sk8::geotest::LineSphereIntersection(myPosition, heading, spherePos, radius, output_intersectDistance)
                      && maxDistance > output_intersectDistance && output_intersectDistance >= 0.0f;

        if (inPath)
        {
            if (kVehicleJumpBackDistance > output_intersectDistance)
            {
                if (Math::CompareMagnitude(pEntity->GetVelocity(), kVehicleVelocityJumpBackMinSpeed) > 0.0f)
                {
                    mbIsActive = true;
                    mbHasIntentRecommendation = true;
                    cIntentGenPacketStage packetStage("Avoid");
                    packetStage.AddAnimIntent("JumpBack");
                    packetStage.SetRotateToTarget(false);
                    mIntentPacket.SetPacketStage(packetStage);
                }
            }

            // Head for the nearest of the vehicle's line starts.
            unsigned int nearest = 0;
            float nearestDistance = Magnitude(myPosition - validator.lineStarts[0]);
            for (int line = 1; line < Sk8::Vehicle::tVehicleNavRigValidator::eNumLines; ++line)
            {
                if (Math::CompareDistance(myPosition, validator.lineStarts[line], nearestDistance) <= 0.0f)
                {
                    nearest = line;
                    nearestDistance = Magnitude(myPosition - validator.lineStarts[line]);
                }
            }

            const Vector3 cornerPosition = validator.lineStarts[nearest];
            mbHasTargetRecommendation = true;
            mbIsActive = true;
            mTarget = cornerPosition;

            if (kDebugVehicleNavModifier)
            {
                Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                debugOverlay.DrawArrow(myPosition, cornerPosition, xcore::tRGBA::kPurple, xcore::tRGBA::kGreen, 12);
            }
        }

        if (kDebugVehicleNavModifier)
        {
            Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            debugOverlay.DrawLine3D(myPosition, myPosition + heading * 5.0f, 1, xcore::tRGBA::kGreen, 12);
            debugOverlay.DrawCircle(spherePos, 0.5f, 5, xcore::tRGBA::kOrange, xcore::tRGBA::kTransparent, 12);
            debugOverlay.DrawLine3D(spherePos, myPosition, 1, xcore::tRGBA::kOrange, 12);
        }
    }
}

// 0x82B7C0C0
void VehicleAvoidanceNavModifier::Reset()
{
    mbHasTargetRecommendation = false;
    mTurnMask = IntentGen::eTurnBits_All;
    mbHasSpeedRecommendation = false;
    mbHasIntentRecommendation = false;
    mbIsActive = false;
}

} // namespace LivingWorld
} // namespace Sk8
