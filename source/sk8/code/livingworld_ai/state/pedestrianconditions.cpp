// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph conditions of the pedestrians (and the security guards that share them): what the pedestrian
/// perceives of the skater, its timers, groups, plug-ins, gathering, crosswalks and pathing, registered with the
/// condition factory.
#include "pedestrianaistate.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "interfaces/ibehavioursink.h"
#include "interfaces/ibehavioursource.h"
#include "interfaces/ipedestrian.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/rain/intersection.h"
#include "livingworld/rain/irainitem.h"
#include "livingworld/rain/rainpednaviterator.h"
#include "livingworld/rainman.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/prop/actortracker.h"
#include "livingworld_ai/prop/gatheringarea.h"
#include "livingworld_ai/state/chasemanager.h"
#include "livingworld_ai/waypoint/waypoint.h"
#include "physics/collision/customcollision.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/physicsisland.h"
#include "physics/physicsworld.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/statecontext.h"
#include "state/stateexpressionoperator.h"
#include "state/statefactory.h"
#include "state/transferable/transferablebehaviour.h"

#include <xboxmath.h>

namespace Sk8 {
namespace Conditions {

/// The condition factory the conditions register with (registrations at the end of the file).
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > tDebugOverlaySingleton;

// 0x8416E3B0
#line 49
static cVarBoolRef kShowNearIntersection("AI_Conditions", "kShowNearIntersection", "Show Near Intersection tests", false, NULL);
static cVarBoolRef kShowInSkaterPath("AI_Conditions", "kShowInSkaterPath", "1. Debug PredictedToCrossSkaterPath", false, NULL); // 0x8416E410
static cVarBoolRef kShowInSkaterRadius("AI_Conditions", "kShowInSkaterRadius", "2. Debug InSkaterRadius", false, NULL); // 0x8416E470
static cVarBoolRef kDebugSkaterVelocityExceeds("AI_Conditions", "kDebugSkaterVelocityExceeds", "3. Debug SkaterVelocityExceeds", false, NULL); // 0x8416E4D0
static cVarFloatRef kInSkaterPathLookBehindDist("AI_Conditions", "kInSkaterPathLookBehindDist", "PredictedToCrossSkaterPath look behind distance", // 0x8416E530
                                                1.0, 0.0, 5.0, NULL);
static cVarBoolRef kShowCanSee("AI_Conditions", "kShowCanSee", "4.Show Vision Tests", false, NULL); // 0x8416E5A8
static cVarBoolRef kShowCanHear("AI_Conditions", "kShowCanHear", "5.Show Hearing Tests", false, NULL); // 0x8416E608
static cVarBoolRef kShowConeTest("AI_Conditions", "kShowConeTest", "6.Show Cone Tests", false, NULL); // 0x8416E668
static cVarBoolRef kShowIsFacingSkaker("AI_Conditions", "kShowIsFacingSkaker", "7.Show Is Facing Skater", false, NULL); // 0x8416E6C8
static cVarBoolRef kShowIsOnRoadTests("AI_Conditions", "kShowIsOnRoadTests", "8.Show Is OnRoadTests", false, NULL); // 0x8416E728

// The classes live only in this file; their members are defined in the class bodies (the linker map flags them
// inline; no header of the original declares them). The constructor reads the parameters from the IAttributeMap,
// ActivationFunc tests the condition for the context entity, a pedestrian (or security guard). "The skater" is the
// local player's actor.

/// Condition "IsStopped": the pedestrian has stopped moving.
class IsStopped : public StateGraph::Condition
{
public:
    // 0x82B770A0
#line 69
    IsStopped(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B77100
#line 73
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        return static_cast<const Pedestrian *>(context.GetEntity())->IsStopped();
    }
};

/// Condition "HasPlugin": a transferable behaviour (plug-in) is attached to the entity.
class HasPlugin : public StateGraph::Condition
{
public:
    // 0x82B77118
#line 88
    HasPlugin(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B89190
#line 92
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const LivingWorld::IBehaviourSink *sink;
        context.GetEntity()->QueryInterface(&sink);
        return sink != NULL && sink->GetBehaviourPlugin() != NULL;
    }
};

/// Condition "OutsideOfGroupRadius": the entity belongs to a pedestrian group and is farther than "radius" from it.
class OutsideOfGroupRadius : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mGroupRadius;

public:
    // 0x82B77170
#line 110
    OutsideOfGroupRadius(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr), mGroupRadius(attr.GetFloat("radius"))
    {
    }

    // 0x82B77210
#line 114
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ILivingEntity *entity = static_cast<const ILivingEntity *>(context.GetEntity());
        if (entity->GetParentPedGroup() == NULL)
            return false;

        return rw::math::vpu::Magnitude(entity->GetPosition() - entity->GetParentPedGroup()->GetPosition()) > mGroupRadius;
    }
};

/// Condition "MemberOfGroup": the entity belongs to a pedestrian group.
class MemberOfGroup : public StateGraph::Condition
{
public:
    // 0x82B77350
#line 140
    MemberOfGroup(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B773A0
#line 144
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        return static_cast<const ILivingEntity *>(context.GetEntity())->GetParentPedGroup() != NULL;
    }
};

/// Condition "SkaterVelocityExceeds": the skater's (damped) speed is above "velocity".
class SkaterVelocityExceeds : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mVelocity;

public:
    // 0x82B773F8
#line 161
    SkaterVelocityExceeds(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr), mVelocity(attr.GetFloat("velocity"))
    {
    }

    // 0x82B9DFF0
#line 165
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
        if (skater == NULL)
            return false;

        return rw::math::vpu::Magnitude(skater->GetPhysOut()->GetSystemReckoning()->GetDampedCentreOfMassVelocity()) > mVelocity;
    }
};

/// Condition "CanHearSkater": the pedestrian's perception holds a sound (audible) within "distance".
class CanHearSkater : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mDistance;

public:
    // 0x82B774A0
#line 189
    CanHearSkater(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr), mDistance(attr.GetFloat("distance"))
    {
    }

    // 0x82B9E140
#line 193
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;

        const bool hasAudible = pedestrian->GetPerception()->HasAudible();
        bool inRange = false;
        if (hasAudible)
        {
            const rw::math::vpu::Vector3 &audiblePosition = pedestrian->GetPerception()->GetLastAudible().mPosition;
            const rw::math::vpu::Vector3 toAudible = pedestrian->GetPosition() - audiblePosition;
            // The magnitude compare is computed and dropped (dead in the binary too); the squared test decides.
            const bool closerThanDistance = rw::math::vpu::Magnitude(toAudible) < mDistance;
            (void)closerThanDistance;

            rw::math::vpu::VecFloat distanceSquared = mDistance;
            distanceSquared = distanceSquared.GetFloat() * distanceSquared.GetFloat();
            inRange = (rw::math::vpu::MagnitudeSquared(pedestrian->GetPosition() - pedestrian->GetPerception()->GetLastAudible().mPosition)
                       - distanceSquared).GetFloat() <= 0.0f;
        }

        if (kShowCanHear && hasAudible)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            xcore::tRGBA sphereColour = xcore::tRGBA::kOrange;
            xcore::tRGBA lineColour = xcore::tRGBA::kBlack;
            if (!inRange)
            {
                sphereColour.Alpha() = 0.2f;
                lineColour = xcore::tRGBA::kRed;
                lineColour.Alpha() = 0.2f;
            }

            debugOverlay.DrawLine3D(pedestrian->GetPosition(), pedestrian->GetPerception()->GetLastAudible().mPosition, 1, lineColour, 12);
            debugOverlay.DrawSphere(pedestrian->GetPerception()->GetLastAudible().mPosition, 0.2f, lineColour, sphereColour, 12);
        }

        return hasAudible && inRange;
    }
};

/// Condition "CanSeeSkater": the skater is inside the view cone ("FOVAngle", "distance") from the entity's eyes
/// ("EyeHeight" above its position, along its heading) and nothing blocks the line of sight.
class CanSeeSkater : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mDistance;
    rw::math::vpu::VecFloat mFOVAngle;
    rw::math::vpu::Vector3 mEyeHeight;

public:
    // 0x82B77548
#line 247
    CanSeeSkater(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr),
                                                                                      mDistance(attr.GetFloat("distance")),
                                                                                      mFOVAngle(attr.GetFloat("FOVAngle")),
                                                                                      mEyeHeight(0.0f, attr.GetFloat("EyeHeight"), 0.0f)
    {
    }

    // 0x82B9E5C8
#line 251
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ILivingEntity *entity = static_cast<const ILivingEntity *>(context.GetEntity());
        const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
        if (skater == NULL)
            return false;

        const bool inCone = geotest::PointInCone(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                 entity->GetPosition() + mEyeHeight,
                                                 rw::math::vpu::Normalize(entity->GetTargetHeading()), mFOVAngle, mDistance);
        if (kShowCanSee)
        {
            geotest::DebugDraw_PointInCone(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                           entity->GetPosition() + mEyeHeight,
                                           rw::math::vpu::Normalize(entity->GetTargetHeading()), mFOVAngle, mDistance);
        }

        if (!inCone)
            return false;

        // Line of sight: nothing in the world between the eyes and the skater.
        return TheSimulation::Get().GetPhysicsWorld().GetVisualIsland().LineCollisionTest(
                   entity->GetPosition() + mEyeHeight, skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), 0.0f) == NULL;
    }
};

/// Condition "IsFacingSkater": the skater is within "FOVAngle" (radians) of the pedestrian's heading, and within
/// "Distance" (on the ground plane) unless that is 0.
class IsFacingSkater : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mFOVAngle;
    rw::math::vpu::VecFloat mDistance;

public:
    // 0x82B77698
#line 304
    IsFacingSkater(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr),
                                                                                          mFOVAngle(attr.GetFloat("FOVAngle", 0.8f)),
                                                                                          mDistance(attr.GetFloat("Distance", 0.0f))
    {
    }

    // 0x82B9E9D0
#line 308
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        const Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());

        rw::math::vpu::Vector3 pedPosition = pedestrian->GetPosition();
        rw::math::vpu::Vector3 skaterPosition = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
        pedPosition.SetY(0.0f);
        skaterPosition.SetY(0.0f);
        rw::math::vpu::Vector3 pedToSkater = skaterPosition - pedPosition;

        // A zero distance means any range.
        if (!(mDistance == 0.0f) && !(rw::math::vpu::Magnitude(pedToSkater) < mDistance))
            return false;

        pedToSkater = Math::NormalizeSafe(pedToSkater);
        const rw::math::vpu::VecFloat facing = rw::math::vpu::Dot(pedestrian->GetTransform().GetZ(), pedToSkater);

        if (kShowIsFacingSkaker)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            // The edges of the view cone: the heading turned by +-FOVAngle about the up axis.
            const rw::math::vpu::Quaternion leftTurn = rw::math::vpu::QuaternionFromAxisRotationAngle(rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), mFOVAngle);
            const rw::math::vpu::Quaternion rightTurn = rw::math::vpu::QuaternionFromAxisRotationAngle(rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), -mFOVAngle);
            const rw::math::vpu::Vector3 leftEdge = rw::math::vpu::TransformVector(pedestrian->GetTransform().GetZ(), leftTurn);
            const rw::math::vpu::Vector3 rightEdge = rw::math::vpu::TransformVector(pedestrian->GetTransform().GetZ(), rightTurn);

            debugOverlay.DrawArrow(pedestrian->GetPosition(), pedestrian->GetPosition() + leftEdge * 4.0f, xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 12);
            debugOverlay.DrawArrow(pedestrian->GetPosition(), pedestrian->GetPosition() + rightEdge * 4.0f, xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 12);
            debugOverlay.DrawArrow(pedestrian->GetPosition(), pedestrian->GetPosition() + pedToSkater * 4.0f, xcore::tRGBA::kPurple, xcore::tRGBA::kTransparent, 12);
        }

        return facing.GetFloat() > rw::math::vpu::Cos(mFOVAngle);
    }
};

/// Condition "IsFacingInterimTarget": the pedestrian's interim path target is within "FOVAngle" (degrees, default
/// 22.5) of its heading on the ground plane.
class IsFacingInterimTarget : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mFOVAngle;

public:
    // 0x82B77790
#line 373
    IsFacingInterimTarget(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), mFOVAngle(attr.GetFloat("FOVAngle", 22.5f) * 0.017453292f) // degrees to radians
    {
    }

    // 0x82B9F260
#line 378
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        rw::math::vpu::Vector3 pedPosition = pedestrian->GetPosition();
        rw::math::vpu::Vector3 target = pedestrian->GetNavigation()->GetInterimPathTarget();
        target.SetY(0.0f);
        pedPosition.SetY(0.0f);
        const rw::math::vpu::Vector3 pedToTarget = Math::NormalizeSafe(target - pedPosition);

        return rw::math::vpu::Dot(pedestrian->GetTransform().GetZ(), pedToTarget).GetFloat() > rw::math::vpu::Cos(mFOVAngle);
    }
};

/// Condition "PredictedToCrossSkaterPath": the ground-plane paths of the entity and the skater cross within "time"
/// seconds of travel of both, less than 1 m apart, and not more than kInSkaterPathLookBehindDist behind either.
class PredictedToCrossSkaterPath : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mTime;

public:
    // 0x82B77850
#line 434
    PredictedToCrossSkaterPath(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr), mTime(attr.GetFloat("time"))
    {
    }

    // 0x82B9F460
#line 438
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ILivingEntity *entity = static_cast<const ILivingEntity *>(context.GetEntity());
        // The entity's path is tested at hip height.
        rw::math::vpu::Vector3 adjustedPos = entity->GetNavigation()->GetPosition();
        adjustedPos.SetY(adjustedPos.GetY() + 0.8f);

        const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
        if (skater == NULL)
            return false;

        rw::math::vpu::Vector3 SkaterLineStart = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
        rw::math::vpu::Vector3 SkaterLineNormal = rw::math::vpu::Normalize(skater->GetPhysOut()->GetSystemReckoning()->GetDampedCentreOfMassVelocity());
        rw::math::vpu::Vector3 EntityLineStart = adjustedPos;
        rw::math::vpu::Vector3 EntityLineNormal = rw::math::vpu::Normalize(entity->GetVelocity());
        // How far each one gets in mTime.
        const rw::math::vpu::VecFloat entityTravel = rw::math::vpu::Magnitude(entity->GetVelocity()) * mTime;
        const rw::math::vpu::VecFloat skaterTravel = rw::math::vpu::Magnitude(skater->GetPhysOut()->GetSystemReckoning()->GetDampedCentreOfMassVelocity()) * mTime;

        SkaterLineNormal.SetY(0.0f);
        SkaterLineNormal = rw::math::vpu::Normalize(SkaterLineNormal);
        EntityLineNormal.SetY(0.0f);
        EntityLineNormal = rw::math::vpu::Normalize(EntityLineNormal);
        EntityLineStart.SetY(SkaterLineStart.GetY());

        Physics::LineIntersectInfo info;
        Physics::CustomCollision::Line_Line_Test(SkaterLineStart, SkaterLineNormal, EntityLineStart, EntityLineNormal, info);
        if (info.info == Physics::LineIntersectInfo::eIntersectInfo_Parallel)
            return false;

        const rw::math::vpu::Vector3 point1 = SkaterLineStart + SkaterLineNormal * info.distance1;
        const rw::math::vpu::Vector3 point2 = EntityLineStart + EntityLineNormal * info.distance2;
        Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
        if (!(rw::math::vpu::VecFloat(1.0f) > rw::math::vpu::Magnitude(point1 - point2)))
            return false;

        if (kShowInSkaterPath)
        {
            debugOverlay.DrawSphere(EntityLineStart + EntityLineNormal * entityTravel, 0.05f, xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 12);
            debugOverlay.DrawSphere(SkaterLineStart + SkaterLineNormal * skaterTravel, 0.05f, xcore::tRGBA::kGray, xcore::tRGBA::kGray, 12);
            debugOverlay.DrawLine3D(EntityLineStart - EntityLineNormal * kInSkaterPathLookBehindDist, EntityLineStart + EntityLineNormal * entityTravel,
                                    1, xcore::tRGBA::kYellow, 10);
            debugOverlay.DrawLine3D(SkaterLineStart - SkaterLineNormal * kInSkaterPathLookBehindDist, SkaterLineStart + SkaterLineNormal * skaterTravel,
                                    1, xcore::tRGBA::kYellow, 10);
            debugOverlay.DrawLine3D(point1, point2, 1, xcore::tRGBA::kOrange, 10);
        }

        // The crossing must be reachable in time by both.
        if (!(entityTravel > info.distance2) || !(skaterTravel > info.distance1))
        {
            if (kShowInSkaterPath)
                debugOverlay.DrawSphere(point2, 0.05f, xcore::tRGBA::kGreen, xcore::tRGBA::kBlue, 12);
            return false;
        }

        if (!(info.distance1 > kInSkaterPathLookBehindDist * -1.0f))
            return false;
        if (!(info.distance2 > kInSkaterPathLookBehindDist * -1.0f))
            return false;

        if (kShowInSkaterPath)
            debugOverlay.DrawSphere(point2, 0.1f, xcore::tRGBA::kRed, xcore::tRGBA::kOrange, 12);
        return true;
    }
};

/// Condition "SkaterVelocityMadeGoodExceeds": the rate at which the distance between the entity and the skater
/// changes is above "velocity".
class SkaterVelocityMadeGoodExceeds : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mVelocity;

public:
    // 0x82B778F8
#line 530
    SkaterVelocityMadeGoodExceeds(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr), mVelocity(attr.GetFloat("velocity"))
    {
    }

    // 0x82B9FF58
#line 535
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ILivingEntity *entity = static_cast<const ILivingEntity *>(context.GetEntity());
        rw::math::vpu::VecFloat speed = entity->GetPreCalculatedPlayerDistances().mMagnitudeDelta[0];
        const bool exceeds = speed > mVelocity;

        if (kDebugSkaterVelocityExceeds)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            xcore::tRGBA colour = xcore::tRGBA::kRed;
            if (exceeds)
                colour = xcore::tRGBA::kGreen;
            debugOverlay.DrawText3D(entity->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.2f, 0.0f), 20.0f, colour, "Diff: %f", speed.GetFloat());
        }

        return exceeds;
    }
};

/// Condition "InSkaterRadius": the skater is within "radius" of the entity's navigation position.
class InSkaterRadius : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mActivationRadius;

public:
    // 0x82B779A0
#line 571
    InSkaterRadius(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr), mActivationRadius(attr.GetFloat("radius"))
    {
    }

    // 0x82BA0118
#line 576
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
        if (skater == NULL)
            return false;

        const LivingWorld::Navigation *navigation = static_cast<const ILivingEntity *>(context.GetEntity())->GetNavigation();
        const Physics::PhysOut_SystemReckoning *skaterReckoning = skater->GetPhysOut()->GetSystemReckoning();
        if (!(rw::math::vpu::Magnitude(skaterReckoning->GetCentreOfMass() - navigation->GetPosition()) < mActivationRadius))
            return false;

        if (kShowInSkaterRadius)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            xcore::tRGBA colour = xcore::tRGBA::kBlue;
            colour.Alpha() = 0.1f;
            debugOverlay.DrawCircle(navigation->GetPosition() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), mActivationRadius.GetFloat(), 5, colour, colour, 3);
        }

        return true;
    }
};

/// Condition "InvestigateTimeExceeded": the pedestrian's investigate timer has run out.
class InvestigateTimeExceeded : public StateGraph::Condition
{
public:
    // 0x82B77A48
#line 614
    InvestigateTimeExceeded(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B89690
#line 618
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(context.GetEntity());
        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_InvestigateTimer) <= 0.0f;
    }
};

/// Condition "WarnCount": compares the number of warnings the pedestrian gave with "value" ("op": "gt", "eq",
/// anything else is less-than).
class WarnCount : public StateGraph::Condition
{
public:
    /// Comparison from the "op" attribute: "gt", "eq", anything else is less-than.
    enum eOp
    {
        eGreaterThan = 0,
        eLessThan = 1,
        eEquals = 2,
    };

private:
    unsigned int mNumWarnings;
    WarnCount::eOp mOp;

public:
    // 0x82B77AA0
#line 637
    WarnCount(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        mNumWarnings = static_cast<unsigned int>(attr.GetFloat("value"));
        mOp = eLessThan;
        const char *op = attr.GetString("op");
        if (xcore::stricmp(op, "gt") == 0)
            mOp = eGreaterThan;
        else if (xcore::stricmp(op, "eq") == 0)
            mOp = eEquals;
    }

    // 0x82B77BB0
#line 656
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(context.GetEntity());
        const unsigned int warningCount = pedestrian->GetAIStateStorage().mWarningCount;
        switch (mOp)
        {
        case eGreaterThan:
            return warningCount > mNumWarnings;
        case eLessThan:
            return warningCount < mNumWarnings;
        case eEquals:
            return warningCount == mNumWarnings;
        }

        return false;
    }
};

/// Condition "ShouldFlee": the pedestrian was hit at least "collisions" times (default 2).
class ShouldFlee : public StateGraph::Condition
{
    float mNumCollisions;

public:
    // 0x82B77C50
#line 696
    ShouldFlee(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        mNumCollisions = attr.GetFloat("collisions", 2.0f);
    }

    // 0x82BA03F8
#line 701
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return static_cast<float>(pedestrian->GetAIStateStorage().mCollisionCount) >= mNumCollisions;
    }
};

/// Condition "MinTimeAfterWarn": the time before the pedestrian may warn again has passed.
class MinTimeAfterWarn : public StateGraph::Condition
{
public:
    // 0x82B77CE8
#line 724
    MinTimeAfterWarn(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B89850
#line 728
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(context.GetEntity());
        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_NextWarnTimer) <= 0.0f;
    }
};

/// Condition "IsExhausted": the pedestrian's chase exhaustion timer has run out while the skater is more than
/// 5 m away on the ground plane.
class IsExhausted : public StateGraph::Condition
{
public:
    // 0x82B77D40
#line 749
    IsExhausted(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA04C0
#line 753
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(context.GetEntity());
        const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
        if (skater == NULL)
            return false;
        if (pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_ChaseExhaustionTimer) > 0.0f)
            return false;

        const rw::math::vpu::Vector3 pedPos = pedestrian->GetPosition();
        rw::math::vpu::Vector3 skaterPosition = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
        skaterPosition.SetY(pedPos.GetY());
        // Bug kept from the shipped code: the test is "closer than 5 m", so an exhausted chaser is one that caught up.
        return (rw::math::vpu::MagnitudeSquared(pedestrian->GetPosition() - skaterPosition) - 25.0f).GetFloat() < 0.0f;
    }
};

/// Condition "IsRested": the pedestrian's rest timer has run out.
class IsRested : public StateGraph::Condition
{
public:
    // 0x82B77D98
#line 785
    IsRested(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B899D8
#line 789
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(context.GetEntity());
        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_RestTimer) <= 0.0f;
    }
};

/// Condition "SkaterIsBeingChasedGeneral": some pedestrian is chasing the skater.
class SkaterIsBeingChasedGeneral : public StateGraph::Condition
{
public:
    // 0x82B77DF0
#line 805
    SkaterIsBeingChasedGeneral(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA06E8
#line 809
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        return TheSimulation::Get().GetLivingWorldManager().GetChaseManager().GetNumChasers() != 0;
    }
};

/// Condition "SkaterInFrontalCone": the skater is inside the cone ("angle", "distance") from "originheight" above
/// the entity along its heading.
class SkaterInFrontalCone : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mDistance;
    rw::math::vpu::VecFloat mAngle;
    rw::math::vpu::Vector3 mOriginHeight;

public:
    // 0x82B77E48
#line 829
    SkaterInFrontalCone(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr),
                                                                                               mDistance(attr.GetFloat("distance")),
                                                                                               mAngle(attr.GetFloat("angle")),
                                                                                               mOriginHeight(0.0f, attr.GetFloat("originheight"), 0.0f)
    {
    }

    // 0x82BA07B8
#line 833
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ILivingEntity *entity = static_cast<const ILivingEntity *>(context.GetEntity());
        const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
        if (skater == NULL)
            return false;

        const bool inCone = geotest::PointInCone(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                 entity->GetPosition() + mOriginHeight,
                                                 rw::math::vpu::Normalize(entity->GetTargetHeading()), mAngle, mDistance);
        if (kShowConeTest)
        {
            geotest::DebugDraw_PointInCone(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                           entity->GetPosition() + mOriginHeight,
                                           rw::math::vpu::Normalize(entity->GetTargetHeading()), mAngle, mDistance);
        }

        return inCone;
    }
};

/// Condition "DistanceFromProp": compares the distance from the entity to the behaviour source (the plug-in prop)
/// with "distance" ("op": "gt", "eq", anything else is less-than).
class DistanceFromProp : public StateGraph::Condition
{
public:
    /// Comparison from the "op" attribute: "gt", "eq", anything else is less-than.
    enum eOp
    {
        eGreaterThan = 0,
        eLessThan = 1,
        eEquals = 2,
    };

private:
    float mDistance;
    DistanceFromProp::eOp mOp;

public:
    // 0x82B77F98
#line 876
    DistanceFromProp(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        // The distance goes through an unsigned int: whole metres only.
        mDistance = static_cast<float>(static_cast<unsigned int>(attr.GetFloat("distance")));
        mOp = eLessThan;
        const char *op = attr.GetString("op");
        if (xcore::stricmp(op, "gt") == 0)
            mOp = eGreaterThan;
        else if (xcore::stricmp(op, "eq") == 0)
            mOp = eEquals;
    }

    // 0x82B89B98
#line 895
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ILivingEntity *entity = static_cast<const ILivingEntity *>(context.GetEntity());
        const rw::math::vpu::VecFloat distance = rw::math::vpu::Magnitude(entity->GetPosition() - context.GetBehaviourSource()->GetPosition());
        switch (mOp)
        {
        case eGreaterThan:
            return distance > mDistance;
        case eLessThan:
            return distance < mDistance;
        case eEquals:
            return distance == mDistance;
        }

        return false;
    }
};

/// Condition "LookAtTimeOut": the pedestrian's look-at timer has run out.
class LookAtTimeOut : public StateGraph::Condition
{
public:
    // 0x82B780C8
#line 941
    LookAtTimeOut(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA0AC0
#line 946
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_LookAtTimer) <= 0.0f;
    }
};

/// Condition "AlertComplete": the pedestrian's alert timer has run out.
class AlertComplete : public StateGraph::Condition
{
public:
    // 0x82B78120
#line 963
    AlertComplete(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA0BD8
#line 968
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_AlertTimer) <= 0.0f;
    }
};

/// Condition "CanAttemptTakeDown": there is a skater and a take down type has been chosen for him.
class CanAttemptTakeDown : public StateGraph::Condition
{
public:
    // 0x82B78178
#line 983
    CanAttemptTakeDown(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA0CF0
#line 988
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(context.GetEntity());
        const Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        return skater != NULL && pedestrian->GetAIStateStorage().mTakeDownType != Pedestrian::eTakeDownType_NOTAKEDOWN;
    }
};

/// Condition "DidCollideWithSkater": the last entity that hit the pedestrian was an actor.
class DidCollideWithSkater : public StateGraph::Condition
{
public:
    // 0x82B781D0
#line 1026
    DidCollideWithSkater(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA0E38
#line 1031
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian->GetAIStateStorage().mEntityCollisionData.mbColliderIsActor;
    }
};

/// Condition "ShouldWarn": the pedestrian has been flagged to warn the skater.
class ShouldWarn : public StateGraph::Condition
{
public:
    // 0x82B78228
#line 1050
    ShouldWarn(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA0ED8
#line 1055
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian->GetAIStateStorage().mShouldWarn;
    }
};

/// Condition "ShouldChaseSkaterAfterWarning": the offensive action time-out has run out, then a coin flip.
class ShouldChaseSkaterAfterWarning : public StateGraph::Condition
{
public:
    // 0x82B78280
#line 1072
    ShouldChaseSkaterAfterWarning(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA0F60
#line 1077
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        const float chance = TheSimulation::Get().GetRandom(0.0f, 1.0f);
        if (pedestrian->GetAIStateStorage().mWarnState.mOffensiveActionTimeOut > 0.0f)
            return false;

        return chance > 0.5f;
    }
};

/// Condition "SimpleRandom": true with the probability "percentage" (0 to 100).
class SimpleRandom : public StateGraph::Condition
{
    float percentage;

public:
    // 0x82B782D8
#line 1104
    SimpleRandom(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        const float percent = attr.GetFloat("percentage");
        percentage = (percent != 0.0f) ? percent * 0.01f : 0.0f;
    }

    // 0x82BA10A0
#line 1118
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        return percentage >= TheSimulation::Get().GetRandom(0.0f, 1.0f);
    }
};

/// Condition "SourceEntitySharesPlugin": the plug-in attached to the behaviour source's containing entity comes from
/// a source contained by this entity.
class SourceEntitySharesPlugin : public StateGraph::Condition
{
public:
    // 0x82B78388
#line 1140
    SourceEntitySharesPlugin(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B8A0C0
#line 1145
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const unsigned int entityID = static_cast<const ILivingEntity *>(context.GetEntity())->GetID();
        const BehaviourGraph::TransferableBehaviour *plugin = context.GetBehaviourSource()->GetContainingEntity()->GetBehaviourPlugin();
        if (plugin == NULL)
            return false;

        LivingWorld::IBehaviourSink *pluginOwner = const_cast<BehaviourGraph::TransferableBehaviour *>(plugin)->GetBehaviourSource()->GetContainingEntity();
        return pluginOwner != NULL && static_cast<ILivingEntity *>(pluginOwner)->GetID() == entityID;
    }
};

/// Condition "HasArrivedAtTarget": the pedestrian is within "arrivalradius" of its interim path target.
class HasArrivedAtTarget : public StateGraph::Condition
{
    rw::math::vpu::VecFloat arrivalradius;

public:
    // 0x82B783E0
#line 1184
    HasArrivedAtTarget(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        arrivalradius = attr.GetFloat("arrivalradius");
    }

    // 0x82BA1168
#line 1189
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        const rw::math::vpu::Vector3 target = pedestrian->GetNavigation()->GetInterimPathTarget();
        return rw::math::vpu::Magnitude(target - pedestrian->GetPosition()) < arrivalradius;
    }
};

/// Condition "BothEntitiesInConversePosition": the pedestrian and its conversation partner (the behaviour source's
/// containing entity) are both in position (ready, or talking already).
class BothEntitiesInConversePosition : public StateGraph::Condition
{
public:
    // 0x82B784A0
#line 1214
    BothEntitiesInConversePosition(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA12E8
#line 1219
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const LivingWorld::IBehaviourSource *source = context.GetBehaviourSource();
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        const Pedestrian *partner = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(source->GetContainingEntity()));

        const LivingWorld::tPedestrianStateStorage::eConversationRole partnerRole = partner->GetAIStateStorage().GetConversationRole();
        const LivingWorld::tPedestrianStateStorage::eConversationRole role = pedestrian->GetAIStateStorage().GetConversationRole();
        return (partnerRole == LivingWorld::tPedestrianStateStorage::eConversationRole_ReadyInPosition
                || partnerRole == LivingWorld::tPedestrianStateStorage::eConversationRole_AudioTriggeredConversation)
            && (role == LivingWorld::tPedestrianStateStorage::eConversationRole_ReadyInPosition
                || role == LivingWorld::tPedestrianStateStorage::eConversationRole_AudioTriggeredConversation);
    }
};

/// Condition "TimedRangeRandom": the pedestrian's random range timer has run out.
class TimedRangeRandom : public StateGraph::Condition
{
public:
    // 0x82B784F8
#line 1247
    TimedRangeRandom(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA1458
#line 1252
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_TimedRangeRandom) <= 0.0f;
    }
};

/// Condition "IsOnIntersection": the pedestrian is on a road network intersection.
class IsOnIntersection : public StateGraph::Condition
{
public:
    // 0x82B78550
#line 1276
    IsOnIntersection(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA1560
#line 1281
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        const bool onIntersection = pedestrian->IsOnIntersection();
        if (kShowIsOnRoadTests)
        {
            // A stack of rings above the head, red on an intersection.
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            xcore::tRGBA colour = xcore::tRGBA::kWhite;
            if (onIntersection)
                colour = xcore::tRGBA::kRed;
            colour.Alpha() = 0.5f;
            debugOverlay.DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 2.8f, 0.0f), 0.1f, 5, colour, colour, 6);
            debugOverlay.DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 2.85f, 0.0f), 0.2f, 5, colour, colour, 5);
            debugOverlay.DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 2.9f, 0.0f), 0.3f, 5, colour, colour, 4);
            debugOverlay.DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 2.95f, 0.0f), 0.4f, 5, colour, colour, 3);
            debugOverlay.DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 3.0f, 0.0f), 0.5f, 5, colour, colour, 3);
        }

        return onIntersection;
    }
};

/// Condition "IsOnRoad": the pedestrian is on the road network.
class IsOnRoad : public StateGraph::Condition
{
public:
    // 0x82B785A8
#line 1321
    IsOnRoad(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA1A08
#line 1326
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        const bool onRoad = pedestrian->IsOnRoadNetwork();
        if (kShowIsOnRoadTests)
        {
            // A stack of rings above the head, green on the road network.
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            xcore::tRGBA colour = xcore::tRGBA::kGray;
            if (onRoad)
                colour = xcore::tRGBA::kGreen;
            colour.Alpha() = 0.5f;
            debugOverlay.DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.8f, 0.0f), 0.1f, 5, colour, colour, 6);
            debugOverlay.DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.85f, 0.0f), 0.2f, 5, colour, colour, 5);
            debugOverlay.DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.9f, 0.0f), 0.3f, 5, colour, colour, 4);
            debugOverlay.DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.95f, 0.0f), 0.4f, 5, colour, colour, 3);
            debugOverlay.DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), 0.5f, 5, colour, colour, 3);
        }

        return onRoad;
    }
};

/// Condition "EntityTypesAreSame": the pedestrian and the behaviour source's containing entity have the same entity
/// key (type).
class EntityTypesAreSame : public StateGraph::Condition
{
public:
    // 0x82B78600
#line 1370
    EntityTypesAreSame(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA1EB0
#line 1374
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return context.GetBehaviourSource()->GetContainingEntity()->GetEntityKey() == pedestrian->GetEntityKey();
    }
};

/// Condition "ShouldSyncExitConverse": the conversation partner (the behaviour source's containing entity) is
/// leaving the conversation.
class ShouldSyncExitConverse : public StateGraph::Condition
{
public:
    // 0x82B78658
#line 1400
    ShouldSyncExitConverse(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA1FB8
#line 1405
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *partner = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetBehaviourSource()->GetContainingEntity()));
        return partner->GetAIStateStorage().GetConversationRole() == LivingWorld::tPedestrianStateStorage::eConversationRole_ExitConversation;
    }
};

/// Condition "IsAtWaypoint": the pedestrian is within "radius" (default 3) of its current waypoint on the ground plane.
class IsAtWaypoint : public StateGraph::Condition
{
    float mArrivalRadius;

public:
    // 0x82B786B0
#line 1426
    IsAtWaypoint(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        mArrivalRadius = 3.0f;
        if (attr.HasAttribute("radius"))
            mArrivalRadius = attr.GetFloat("radius");
    }

    // 0x82BA2090
#line 1435
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian->GetCurrentWaypoint() == NULL)
            return false;

        rw::math::vpu::Vector3 waypointPos = pedestrian->GetCurrentWaypoint()->GetLocation();
        waypointPos.SetY(0.0f);
        rw::math::vpu::Vector3 posxz = pedestrian->GetPosition();
        posxz.SetY(0.0f);
        return mArrivalRadius > rw::math::vpu::Magnitude(waypointPos - posxz);
    }
};

/// Condition "HasWaypointLocked": the pedestrian's current waypoint is locked.
class HasWaypointLocked : public StateGraph::Condition
{
public:
    // 0x82B78760
#line 1460
    HasWaypointLocked(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA2280
#line 1465
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian->GetCurrentWaypoint()->IsLocked();
    }
};

/// Condition "IsTargetingWaypoint": the pedestrian has a current waypoint.
class IsTargetingWaypoint : public StateGraph::Condition
{
public:
    // 0x82B787B8
#line 1479
    IsTargetingWaypoint(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA2318
#line 1484
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian->GetCurrentWaypoint() != NULL;
    }
};

/// Condition "SpectatorIsBored": the spectating pedestrian's boredom timer has run out.
class SpectatorIsBored : public StateGraph::Condition
{
public:
    // 0x82B78810
#line 1498
    SpectatorIsBored(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA23A8
#line 1503
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_SpectatorBoredomTimer) <= 0.0f;
    }
};

/// Condition "TakedownAnimComplete": the take down intent packet the pedestrian monitors is gone or complete.
class TakedownAnimComplete : public StateGraph::Condition
{
public:
    // 0x82B78868
#line 1519
    TakedownAnimComplete(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BB84B8
#line 1523
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        const LivingWorld::cIntentGenPacket *packet =
            pedestrian->GetAIStateStorage().GetMonitoredIntent(LivingWorld::tPedestrianStateStorage::kTakedownRegistrationName);
        return packet == NULL || pedestrian->IsPacketComplete(*packet);
    }
};

/// Condition "TakeDownAttemptSuccessful": the pedestrian's take down succeeded.
class TakeDownAttemptSuccessful : public StateGraph::Condition
{
public:
    // 0x82B788C0
#line 1551
    TakeDownAttemptSuccessful(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA24C0
#line 1555
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian != NULL && pedestrian->GetTakedownStatus() == LivingWorld::eTakedownStatus_Success;
    }
};

/// Condition "TakeDownAttemptFailed": the pedestrian's take down failed.
class TakeDownAttemptFailed : public StateGraph::Condition
{
public:
    // 0x82B78918
#line 1572
    TakeDownAttemptFailed(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA2580
#line 1576
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian != NULL && pedestrian->GetTakedownStatus() == LivingWorld::eTakedownStatus_Fail;
    }
};

/// Condition "IsEntityCategory": the pedestrian's category is the attribute key of "category".
class IsEntityCategory : public StateGraph::Condition
{
    unsigned __int64 mEntityCategory;

public:
    // 0x82B78970
#line 1594
    IsEntityCategory(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        mEntityCategory = Attrib::StringToKey(attr.GetString("category"));
    }

    // 0x82BA2640
#line 1599
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian != NULL && pedestrian->GetPedCategory() == mEntityCategory;
    }
};

/// Condition "ColliderNearby": something collided near the pedestrian.
class ColliderNearby : public StateGraph::Condition
{
public:
    // 0x82B78A08
#line 1619
    ColliderNearby(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA2710
#line 1623
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian != NULL && pedestrian->GetAIStateStorage().mColliderNearby != -1;
    }
};

/// Condition "IsPatrolling": the pedestrian patrols and has a waypoint.
class IsPatrolling : public StateGraph::Condition
{
public:
    // 0x82B78A60
#line 1643
    IsPatrolling(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA27C8
#line 1647
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL || !pedestrian->GetAIStateStorage().mbPatrolling)
            return false;

        return pedestrian->GetCurrentWaypoint() != NULL;
    }
};

/// Condition "InGatherArea": never true (the shipped test was stubbed out after the pedestrian lookup).
class InGatherArea : public StateGraph::Condition
{
public:
    // 0x82B78AB8
#line 1666
    InGatherArea(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA2898
#line 1670
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        (void)pedestrian;
        return false;
    }
};

/// Condition "GatherTimedOut": the pedestrian's gather timer has run out.
class GatherTimedOut : public StateGraph::Condition
{
public:
    // 0x82B78B10
#line 1699
    GatherTimedOut(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA28F0
#line 1703
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;

        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_GatherTimer) <= 0.0f;
    }
};

/// Condition "IsGathering": the pedestrian's gather timer is running.
class IsGathering : public StateGraph::Condition
{
public:
    // 0x82B78B68
#line 1722
    IsGathering(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA2A28
#line 1726
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;

        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_GatherTimer) > 0.0f;
    }
};

/// Condition "AtGatherDistance": the pedestrian stands on the rim of its waypoint's gathering area (its distance
/// from the centre is the radius, within "allowance", default 1); without a waypoint, while gathering.
class AtGatherDistance : public StateGraph::Condition
{
    float mDistanceAllowance;

public:
    // 0x82B78BC0
#line 1746
    AtGatherDistance(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        mDistanceAllowance = 1.0f;
        if (attr.HasAttribute("allowance"))
            mDistanceAllowance = attr.GetFloat("allowance");
    }

    // 0x82BA2B40
#line 1755
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;

        Waypoint *waypoint = pedestrian->GetCurrentWaypoint();
        if (waypoint != NULL)
        {
            const LivingWorld::GatheringArea *gatheringArea = static_cast<const LivingWorld::GatheringArea *>(waypoint->GetWaypointGroup());
            const float radius = gatheringArea->GetRadius();
            const rw::math::vpu::VecFloat distance = rw::math::vpu::Magnitude(gatheringArea->GetPosition() - pedestrian->GetPosition());
            return mDistanceAllowance > rw::math::vpu::Abs(rw::math::vpu::VecFloat(radius - distance.GetFloat()));
        }

        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_GatherTimer) > 0.0f;
    }
};

/// Condition "IsBeingHonkedAt": a vehicle is honking at the pedestrian.
class IsBeingHonkedAt : public StateGraph::Condition
{
public:
    // 0x82B78C70
#line 1787
    IsBeingHonkedAt(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA2DA8
#line 1791
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian != NULL && pedestrian->GetAIStateStorage().mHonkingVehicleId != -1;
    }
};

/// Condition "CanRecognizePlayer": the pedestrian may recognize the player.
class CanRecognizePlayer : public StateGraph::Condition
{
public:
    // 0x82B78CC8
#line 1811
    CanRecognizePlayer(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA2E60
#line 1815
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian != NULL && pedestrian->CanRecognizePlayer();
    }
};

/// Condition "WanderWaitTimer": the pedestrian's wander wait timer is running.
class WanderWaitTimer : public StateGraph::Condition
{
public:
    // 0x82B78D20
#line 1835
    WanderWaitTimer(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA2F00
#line 1839
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;

        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_WanderWaitTimer) > 0.0f;
    }
};

/// Condition "HasLeadPedestrian": the pedestrian follows a lead pedestrian.
class HasLeadPedestrian : public StateGraph::Condition
{
public:
    // 0x82B78D78
#line 1858
    HasLeadPedestrian(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA3018
#line 1862
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian != NULL && pedestrian->GetAIStateStorage().mLeadPedestrianId != 0;
    }
};

/// Condition "MaxRecognizersExceeded": the pedestrian could recognize the player but more than "maxrecognizers"
/// (default 5) pedestrians already do.
class MaxRecognizersExceeded : public StateGraph::Condition
{
    unsigned int maxRecognizers;

public:
    // 0x82B78DD0
#line 1881
    MaxRecognizersExceeded(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        maxRecognizers = 5;
        if (attr.HasAttribute("maxrecognizers"))
            maxRecognizers = static_cast<unsigned int>(attr.GetFloat("maxrecognizers"));
    }

    // 0x82BA30C8
#line 1890
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        ActorTracker *actorTracker = TheSimulation::Get().GetLivingWorldManager().GetActorTracker();
        if (pedestrian == NULL || actorTracker == NULL)
            return false;

        const bool exceeded = actorTracker->GetNumRecognizers() > maxRecognizers;
        return pedestrian->CanRecognizePlayer() && exceeded;
    }
};

/// Condition "TargetConverseTimeout": the pedestrian's conversation target timer has run out.
class TargetConverseTimeout : public StateGraph::Condition
{
public:
    // 0x82B78E88
#line 1917
    TargetConverseTimeout(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA3230
#line 1921
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;

        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_TargetConverse) <= 0.0f;
    }
};

/// Condition "WalkSignSaysGo": the pedestrian's road network target lets it proceed (the walk sign).
class WalkSignSaysGo : public StateGraph::Condition
{
public:
    // 0x82B78EE0
#line 1944
    WalkSignSaysGo(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA3368
#line 1948
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian != NULL && pedestrian->GetRoadNetworkTargetIterator().IsTargetProceedable();
    }
};

/// Condition "IsNearCrossWalk": the pedestrian stands on an intersection, within "distance" of one of its outer
/// corners.
class IsNearCrossWalk : public StateGraph::Condition
{
    float mDistance;

public:
    // 0x82B78F48
#line 1968
    IsNearCrossWalk(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        // Bug kept from the shipped code: without the attribute mDistance stays uninitialized.
        if (attr.HasAttribute("distance"))
            mDistance = attr.GetFloat("distance");
    }

    // 0x82BA3408
#line 1976
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;

        const LivingWorld::tRAINItemData *intersectionData =
            TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersectionData(pedestrian->GetPositionXZ());
        if (intersectionData == NULL || intersectionData->mpRAINItem == NULL)
            return false;

        const LivingWorld::RAIN::Intersection *intersection = static_cast<const LivingWorld::RAIN::Intersection *>(intersectionData->mpRAINItem);
        unsigned int corner;
        for (corner = 0; corner < 4; ++corner)
        {
            if ((rw::math::vpu::MagnitudeSquared(pedestrian->GetPosition() - intersection->GetOuterCornerPos(corner)) - mDistance * mDistance).GetFloat() <= 0.0f)
                break;
        }
        if (corner == 4)
            return false;

        if (kShowNearIntersection)
        {
            tDebugOverlaySingleton::Get().DrawCircle(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), 0.5f, 5,
                                                     xcore::tRGBA::kOrange, xcore::tRGBA::kYellow, 12);
        }

        return true;
    }
};

/// Condition "IsEnteringCrossWalk": the pedestrian is crossing the street.
class IsEnteringCrossWalk : public StateGraph::Condition
{
public:
    // 0x82B78FE8
#line 2018
    IsEnteringCrossWalk(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA3710
#line 2022
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian != NULL && pedestrian->GetRoadNetworkTargetIterator().IsCrossingStreet();
    }
};

/// Condition "HasCrossedCrossWalk": the pedestrian is not (any more) crossing the street.
class HasCrossedCrossWalk : public StateGraph::Condition
{
public:
    // 0x82B79040
#line 2042
    HasCrossedCrossWalk(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA37B0
#line 2046
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return pedestrian == NULL || !pedestrian->GetRoadNetworkTargetIterator().IsCrossingStreet();
    }
};

/// Condition "AlternatePathingTimedOut": the pedestrian's alternate pathing timer has run out.
class AlternatePathingTimedOut : public StateGraph::Condition
{
public:
    // 0x82B79098
#line 2068
    AlternatePathingTimedOut(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA3860
#line 2072
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;

        return pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_AlternatePathingTimer) <= 0.0f;
    }
};

/// Condition "AStarTargetUnreachable": the pedestrian navigates on the nav mesh, the skater is within "distance"
/// (default 30), and the seek destination is neither in a zero cost cell nor on the solved path.
class AStarTargetUnreachable : public StateGraph::Condition
{
    float mDistance;

public:
    // 0x82B790F0
#line 2091
    AStarTargetUnreachable(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        mDistance = 30.0f;
        if (attr.HasAttribute("distance"))
            mDistance = attr.GetFloat("distance");
    }

    // 0x82BE4468
#line 2100
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;
        if (pedestrian->GetNavigation() != &pedestrian->GetMeshNavigation())
            return false;

        const rw::math::vpu::Vector3 target = pedestrian->GetMeshNavigation().GetSeekDestination();
        if (pedestrian->GetPreCalculatedPlayerDistances().mMagnitude[0].GetFloat() > mDistance)
            return false;
        if (pedestrian->GetMeshNavigation().PointIsInZeroCostCell(target))
            return false;

        return !pedestrian->GetMeshNavigation().PointIsInPath(target);
    }
};

/// Condition "SkaterIsOnNonZeroMeshCell": the skater stands on a nav mesh cell of non-zero cost.
class SkaterIsOnNonZeroMeshCell : public StateGraph::Condition
{
public:
    // 0x82B791A0
#line 2138
    SkaterIsOnNonZeroMeshCell(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BE45B0
#line 2142
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;

        const Pathogen::EntityNavigation &meshNavigation = pedestrian->GetMeshNavigation();
        const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
        if (skater == NULL)
            return false;

        const rw::math::vpu::Vector3 target = skater->GetPosition();
        return !meshNavigation.PointIsInZeroCostCell(target);
    }
};

/// Condition "PathingFailureLastSeek": the pedestrian's last nav mesh seek failed to find a path.
class PathingFailureLastSeek : public StateGraph::Condition
{
public:
    // 0x82B791F8
#line 2170
    PathingFailureLastSeek(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA3998
#line 2174
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return false;

        return pedestrian->GetMeshNavigation().PathingFailureLastSeek();
    }
};

// 0x8416E788
#line 2188
static bool RegisteredPathingFailureLastSeek = tConditionFactorySingleton::Instance().RegisterNewClass<PathingFailureLastSeek>("PathingFailureLastSeek");
static bool RegisteredSkaterIsOnNonZeroMeshCell = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterIsOnNonZeroMeshCell>("SkaterIsOnNonZeroMeshCell"); // 0x8416E7D8
static bool RegisteredIsFacingInterimTarget = tConditionFactorySingleton::Instance().RegisterNewClass<IsFacingInterimTarget>("IsFacingInterimTarget"); // 0x8416E828
static bool RegisteredAStarTargetUnreachable = tConditionFactorySingleton::Instance().RegisterNewClass<AStarTargetUnreachable>("AStarTargetUnreachable"); // 0x8416E878
static bool RegisteredAlternatePathingTimedOut = tConditionFactorySingleton::Instance().RegisterNewClass<AlternatePathingTimedOut>("AlternatePathingTimedOut"); // 0x8416E8C8
static bool RegisteredIsNearCrossWalk = tConditionFactorySingleton::Instance().RegisterNewClass<IsNearCrossWalk>("IsNearCrossWalk"); // 0x8416E918
static bool RegisteredIsEnteringCrossWalk = tConditionFactorySingleton::Instance().RegisterNewClass<IsEnteringCrossWalk>("IsEnteringCrossWalk"); // 0x8416E968
static bool RegisteredHasCrossedCrossWalk = tConditionFactorySingleton::Instance().RegisterNewClass<HasCrossedCrossWalk>("HasCrossedCrossWalk"); // 0x8416E9B8
static bool RegisteredWalkSignSaysGo = tConditionFactorySingleton::Instance().RegisterNewClass<WalkSignSaysGo>("WalkSignSaysGo"); // 0x8416EA08
static bool RegisteredMaxRecognizersExceeded = tConditionFactorySingleton::Instance().RegisterNewClass<MaxRecognizersExceeded>("MaxRecognizersExceeded"); // 0x8416EA58
static bool RegisteredHasLeadPedestrian = tConditionFactorySingleton::Instance().RegisterNewClass<HasLeadPedestrian>("HasLeadPedestrian"); // 0x8416EAA8
static bool RegisteredWanderWaitTimer = tConditionFactorySingleton::Instance().RegisterNewClass<WanderWaitTimer>("WanderWaitTimer"); // 0x8416EAF8
static bool RegisteredCanRecognizePlayer = tConditionFactorySingleton::Instance().RegisterNewClass<CanRecognizePlayer>("CanRecognizePlayer"); // 0x8416EB48
static bool RegisteredIsBeingHonkedAt = tConditionFactorySingleton::Instance().RegisterNewClass<IsBeingHonkedAt>("IsBeingHonkedAt"); // 0x8416EB98
static bool RegisteredAtGatherDistance = tConditionFactorySingleton::Instance().RegisterNewClass<AtGatherDistance>("AtGatherDistance"); // 0x8416EBE8
static bool RegisteredGatherTimedOut = tConditionFactorySingleton::Instance().RegisterNewClass<GatherTimedOut>("GatherTimedOut"); // 0x8416EC38
static bool RegisteredIsGathering = tConditionFactorySingleton::Instance().RegisterNewClass<IsGathering>("IsGathering"); // 0x8416EC88
static bool RegisteredInGatherArea = tConditionFactorySingleton::Instance().RegisterNewClass<InGatherArea>("InGatherArea"); // 0x8416ECD8
static bool RegisteredIsPatrolling = tConditionFactorySingleton::Instance().RegisterNewClass<IsPatrolling>("IsPatrolling"); // 0x8416ED28
static bool RegisteredColliderNearby = tConditionFactorySingleton::Instance().RegisterNewClass<ColliderNearby>("ColliderNearby"); // 0x8416ED78
static bool RegisteredIsEntityCategory = tConditionFactorySingleton::Instance().RegisterNewClass<IsEntityCategory>("IsEntityCategory"); // 0x8416EDC8
static bool RegisteredTakeDownAttemptSuccessful = tConditionFactorySingleton::Instance().RegisterNewClass<TakeDownAttemptSuccessful>("TakeDownAttemptSuccessful"); // 0x8416EE18
static bool RegisteredTakeDownAttemptFailed = tConditionFactorySingleton::Instance().RegisterNewClass<TakeDownAttemptFailed>("TakeDownAttemptFailed"); // 0x8416EE68
static bool RegisteredTakedownAnimComplete = tConditionFactorySingleton::Instance().RegisterNewClass<TakedownAnimComplete>("TakedownAnimComplete"); // 0x8416EEB8
static bool RegisteredCanAttemptTakeDown = tConditionFactorySingleton::Instance().RegisterNewClass<CanAttemptTakeDown>("CanAttemptTakeDown"); // 0x8416EF08
static bool RegisteredSpectatorIsBored = tConditionFactorySingleton::Instance().RegisterNewClass<SpectatorIsBored>("SpectatorIsBored"); // 0x8416EF58

static bool RegisteredHasWaypointLocked = tConditionFactorySingleton::Instance().RegisterNewClass<HasWaypointLocked>("HasWaypointLocked"); // 0x8416EFA8
static bool RegisteredShouldSyncExitConverse = tConditionFactorySingleton::Instance().RegisterNewClass<ShouldSyncExitConverse>("ShouldSyncExitConverse"); // 0x8416EFF8
static bool RegisteredEntityTypesAreSame = tConditionFactorySingleton::Instance().RegisterNewClass<EntityTypesAreSame>("EntityTypesAreSame"); // 0x8416F048
static bool RegisteredIsOnRoad = tConditionFactorySingleton::Instance().RegisterNewClass<IsOnRoad>("IsOnRoad"); // 0x8416F098
static bool RegisteredIsOnIntersection = tConditionFactorySingleton::Instance().RegisterNewClass<IsOnIntersection>("IsOnIntersection"); // 0x8416F0E8
static bool RegisteredTimedRangeRandom = tConditionFactorySingleton::Instance().RegisterNewClass<TimedRangeRandom>("TimedRangeRandom"); // 0x8416F138
static bool RegisteredBothEntitiesInConversePosition = tConditionFactorySingleton::Instance().RegisterNewClass<BothEntitiesInConversePosition>("BothEntitiesInConversePosition"); // 0x8416F188
static bool RegisteredSourceEntitySharesPlugin = tConditionFactorySingleton::Instance().RegisterNewClass<SourceEntitySharesPlugin>("SourceEntitySharesPlugin"); // 0x8416F1D8
static bool RegisteredSimpleRandom = tConditionFactorySingleton::Instance().RegisterNewClass<SimpleRandom>("SimpleRandom"); // 0x8416F228
static bool RegisteredShouldChaseSkaterAfterWarning = tConditionFactorySingleton::Instance().RegisterNewClass<ShouldChaseSkaterAfterWarning>("ShouldChaseSkaterAfterWarning"); // 0x8416F278
static bool RegisteredShouldWarn = tConditionFactorySingleton::Instance().RegisterNewClass<ShouldWarn>("ShouldWarn"); // 0x8416F2C8
static bool RegisteredDidCollideWithSkater = tConditionFactorySingleton::Instance().RegisterNewClass<DidCollideWithSkater>("DidCollideWithSkater"); // 0x8416F318
static bool RegisteredAlertComplete = tConditionFactorySingleton::Instance().RegisterNewClass<AlertComplete>("AlertComplete"); // 0x8416F368
static bool RegisteredDistanceFromProp = tConditionFactorySingleton::Instance().RegisterNewClass<DistanceFromProp>("DistanceFromProp"); // 0x8416F3B8
static bool RegisteredLookAtTimeOut = tConditionFactorySingleton::Instance().RegisterNewClass<LookAtTimeOut>("LookAtTimeOut"); // 0x8416F408
static bool RegisteredSkaterInFrontalCone = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterInFrontalCone>("SkaterInFrontalCone"); // 0x8416F458
static bool RegisteredSkaterIsBeingChasedGeneral = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterIsBeingChasedGeneral>("SkaterIsBeingChasedGeneral"); // 0x8416F4A8
static bool RegisteredIsExhausted = tConditionFactorySingleton::Instance().RegisterNewClass<IsExhausted>("IsExhausted"); // 0x8416F4F8
static bool RegisteredIsRested = tConditionFactorySingleton::Instance().RegisterNewClass<IsRested>("IsRested"); // 0x8416F548
static bool RegisteredMinTimeAfterWarn = tConditionFactorySingleton::Instance().RegisterNewClass<MinTimeAfterWarn>("MinTimeAfterWarn"); // 0x8416F598
static bool RegisteredInvestigateTimeExceeded = tConditionFactorySingleton::Instance().RegisterNewClass<InvestigateTimeExceeded>("InvestigateTimeExceeded"); // 0x8416F5E8
static bool RegisteredWarnCount = tConditionFactorySingleton::Instance().RegisterNewClass<WarnCount>("WarnCount"); // 0x8416F638
static bool RegisteredShouldFlee = tConditionFactorySingleton::Instance().RegisterNewClass<ShouldFlee>("ShouldFlee"); // 0x8416F688
static bool RegisteredIsStopped = tConditionFactorySingleton::Instance().RegisterNewClass<IsStopped>("IsStopped"); // 0x8416F6D8

static bool RegisteredIsAtWaypoint = tConditionFactorySingleton::Instance().RegisterNewClass<IsAtWaypoint>("IsAtWaypoint"); // 0x8416F728
static bool RegisteredIsTargetingWaypoint = tConditionFactorySingleton::Instance().RegisterNewClass<IsTargetingWaypoint>("IsTargetingWaypoint"); // 0x8416F778
static bool RegisteredHasArrivedAtTarget = tConditionFactorySingleton::Instance().RegisterNewClass<HasArrivedAtTarget>("HasArrivedAtTarget"); // 0x8416F7C8
static bool RegisteredOutsideOfGroupRadius = tConditionFactorySingleton::Instance().RegisterNewClass<OutsideOfGroupRadius>("OutsideOfGroupRadius"); // 0x8416F818
static bool RegisteredInSkaterRadius = tConditionFactorySingleton::Instance().RegisterNewClass<InSkaterRadius>("InSkaterRadius"); // 0x8416F868
static bool RegisteredPredictedToCrossSkaterPath = tConditionFactorySingleton::Instance().RegisterNewClass<PredictedToCrossSkaterPath>("PredictedToCrossSkaterPath"); // 0x8416F8B8
static bool RegisteredMemberOfGroup = tConditionFactorySingleton::Instance().RegisterNewClass<MemberOfGroup>("MemberOfGroup"); // 0x8416F908
static bool RegisteredHasPlugin = tConditionFactorySingleton::Instance().RegisterNewClass<HasPlugin>("HasPlugin"); // 0x8416F958
static bool RegisteredSkaterVelocityMadeGoodExceeds = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterVelocityMadeGoodExceeds>("SkaterVelocityMadeGoodExceeds"); // 0x8416F9A8
static bool RegisteredCanSeeSkater = tConditionFactorySingleton::Instance().RegisterNewClass<CanSeeSkater>("CanSeeSkater"); // 0x8416F9F8
static bool RegisteredCanHearSkater = tConditionFactorySingleton::Instance().RegisterNewClass<CanHearSkater>("CanHearSkater"); // 0x8416FA48
static bool RegisteredSkaterVelocityExceeds = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterVelocityExceeds>("SkaterVelocityExceeds"); // 0x8416FA98
static bool RegisteredIsFacingSkater = tConditionFactorySingleton::Instance().RegisterNewClass<IsFacingSkater>("IsFacingSkater"); // 0x8416FAE8
static bool RegisteredTargetConverseTimeout = tConditionFactorySingleton::Instance().RegisterNewClass<TargetConverseTimeout>("TargetConverseTimeout"); // 0x8416FB38

} // namespace Conditions
} // namespace Sk8
