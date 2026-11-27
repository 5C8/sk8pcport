// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph conditions of the security guard AI (chase distances and timeouts, the skater in or out of the
/// guard's area and buffer, alert and intent packets), registered with the condition factory.

#include "pedestrianaistate.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "interfaces/ipedestrian.h"
#include "interfaces/isecurityguard.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/entity/pedestrian/securityguard.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/intent/intentgenpacket.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/statecontext.h"
#include "state/stateexpressionoperator.h"
#include "state/statefactory.h"
#include "util/hashname.h"
#include "util/WorldPainter/layerman.h"

#include <string.h>

// 0x84170588
#line 16
static cVarBoolRef kDistanceFromChaseStartExceeds("AI_SecurityGuard_Conditions", "kDistanceFromChaseStartExceeds", "Debug DistanceFromChaseStartExceeds", false, NULL);
static cVarBoolRef kDebugGuardeeClosingVelocity("AI_SecurityGuard_Conditions", "kDebugGuardeeClosingVelocity", "Debug Guardee Closing Velocity", false, NULL); // 0x841705E8

namespace Sk8 {
namespace Conditions {

// The members are defined in the classes (the linker map flags them inline). The context entity is a security
// guard: some conditions cast it directly, the others query its ISecurityGuard or IPedestrian interface without a
// null check.

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > tDebugOverlaySingleton;

/// Condition "DistanceFromChaseStart": compares the guard's ground-plane distance from the start of its guard area
/// with the "distance" attribute ("op": "gt", "eq", else less-than).
class DistanceFromChaseStart : public StateGraph::Condition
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
    rw::math::vpu::VecFloat mDistance;
    DistanceFromChaseStart::eOp mOp;

public:
    // 0x82B7A0B8
#line 29
    DistanceFromChaseStart(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
    : StateGraph::Condition(parent, attr)
    {
        mDistance = attr.GetFloat("distance");
        mOp = eLessThan;
        const char *op = attr.GetString("op");
        if (xcore::stricmp(op, "gt") == 0)
            mOp = eGreaterThan;
        else if (xcore::stricmp(op, "eq") == 0)
            mOp = eEquals;
    }

    // 0x82BA72B8
#line 46
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const SecurityGuard *guard = static_cast<const SecurityGuard *>(context.GetEntity());

        rw::math::vpu::Vector3 fromStart = guard->GetPosition() - guard->GetGuardAreaStart();
        fromStart.SetY(0.0f);
        rw::math::vpu::VecFloat distance = rw::math::vpu::Magnitude(fromStart);

        bool result = distance > mDistance;
        if (mOp == eLessThan)
            result = distance < mDistance;
        else if (mOp == eEquals)
            result = distance == mDistance;

        if (kDistanceFromChaseStartExceeds)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            xcore::tRGBA textColour = xcore::tRGBA::kPurple;
            debugOverlay.DrawLine3D(guard->GetPosition() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), guard->GetGuardAreaStart(), 1,
                                    xcore::tRGBA::kRed, 12);
            if (result)
            {
                textColour = xcore::tRGBA::kGreen;
                debugOverlay.DrawCircle(guard->GetGuardAreaStart() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), mDistance.GetFloat(), 5,
                                        xcore::tRGBA::kWhite, xcore::tRGBA::kOrange, 12);
            }
            debugOverlay.DrawText3D(guard->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.3f, 0.0f), 100.0f, textColour, "dist %f",
                                    distance.GetFloat());
            debugOverlay.DrawText3D(guard->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.2f, 0.0f), 100.0f, textColour, "mdist %f",
                                    mDistance.GetFloat());
        }

        return result;
    }
};

/// Condition "IsReturningToGuardArea": the guard is on its way back to the start of its guard area.
class IsReturningToGuardArea : public StateGraph::Condition
{
public:
    // 0x82B7A1E0
#line 104
    IsReturningToGuardArea(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B7A240
#line 108
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        return static_cast<const SecurityGuard *>(context.GetEntity())->IsReturningToStart();
    }
};

/// Condition "IsHighAlert": the guard is on high alert.
class IsHighAlert : public StateGraph::Condition
{
public:
    // 0x82B7A260
#line 123
    IsHighAlert(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B7A2C0
#line 127
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        return static_cast<const SecurityGuard *>(context.GetEntity())->IsHighAlert();
    }
};

/// Condition "SkaterIsOutsideGuardAreaAndBuffer": the local skater is in neither the "<region>Area" nor the
/// "<region>Buffer" region of the guard's region on the security guard areas layer.
class SkaterIsOutsideGuardAreaAndBuffer : public StateGraph::Condition
{
public:
    // 0x82B7A2E0
#line 144
    SkaterIsOutsideGuardAreaAndBuffer(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA7768
#line 147
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater == NULL)
            return false;

        const SecurityGuard *guard = static_cast<const SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        const char *pRegionName = TheSimulation::Get().GetWorldPainter().GetRegionName(WorldPainter::eSecurityGuardAreas,
            rw::math::vpu::Vector2(skater->GetPosition().GetX(), skater->GetPosition().GetZ()), NULL);
        if (pRegionName == NULL)
            return true;

        char guardRegionName[256];
        strcpy(guardRegionName, guard->GetGuardRegionName());
        strcat(guardRegionName, "Area");
        bool inArea = strncmp(pRegionName, guardRegionName, sizeof(guardRegionName)) == 0;

        strcpy(guardRegionName, guard->GetGuardRegionName());
        strcat(guardRegionName, "Buffer");
        bool inBuffer = strncmp(pRegionName, guardRegionName, sizeof(guardRegionName)) == 0;

        return !inBuffer && !inArea;
    }
};

/// Condition "SkaterInGuardArea": the local skater is in the "<region>Area" region of the guard's region on the
/// security guard areas layer.
class SkaterInGuardArea : public StateGraph::Condition
{
public:
    // 0x82B7A338
#line 195
    SkaterInGuardArea(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA7B08
#line 198
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater == NULL)
            return false;

        const SecurityGuard *guard = static_cast<const SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        const char *pRegionName = TheSimulation::Get().GetWorldPainter().GetRegionName(WorldPainter::eSecurityGuardAreas,
            rw::math::vpu::Vector2(skater->GetPosition().GetX(), skater->GetPosition().GetZ()), NULL);
        if (pRegionName == NULL)
            return false;

        char areaName[256];
        strcpy(areaName, guard->GetGuardRegionName());
        strcat(areaName, "Area");
        return strncmp(pRegionName, areaName, sizeof(areaName)) == 0;
    }
};

/// Condition "SkaterIsInGuardsGuardBuffer": the local skater is in the guard's buffer region.
class SkaterIsInGuardsGuardBuffer : public StateGraph::Condition
{
public:
    // 0x82B7A390
#line 242
    SkaterIsInGuardsGuardBuffer(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA7DF0
#line 245
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater == NULL)
            return false;

        const SecurityGuard *guard = static_cast<const SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        return guard->PositionIsInGuardBuffer(skater->GetPosition());
    }
};

/// Condition "GuardIsInOwnGuardArea": the guard stands in the "<region>Area" region of its own region on the
/// security guard areas layer.
class GuardIsInOwnGuardArea : public StateGraph::Condition
{
public:
    // 0x82B7A3E8
#line 273
    GuardIsInOwnGuardArea(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA7F90
#line 276
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const SecurityGuard *guard = static_cast<const SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        const char *pRegionName = TheSimulation::Get().GetWorldPainter().GetRegionName(WorldPainter::eSecurityGuardAreas,
                                                                                        guard->GetPositionXZ(), NULL);
        if (pRegionName == NULL)
            return false;

        char areaName[256];
        strcpy(areaName, guard->GetGuardRegionName());
        strcat(areaName, "Area");
        return strncmp(pRegionName, areaName, sizeof(areaName)) == 0;
    }
};

/// Condition "SkaterToGuardClosingVelocity": compares the speed at which the guardee closes in on the guard with the
/// "velocity" attribute ("op": "gt", "eq", else less-than).
class SkaterToGuardClosingVelocity : public StateGraph::Condition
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
    rw::math::vpu::VecFloat mVelocity;
    SkaterToGuardClosingVelocity::eOp mOp;

public:
    // 0x82B7A440
#line 310
    SkaterToGuardClosingVelocity(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
    : StateGraph::Condition(parent, attr)
    {
        mVelocity = attr.GetFloat("velocity");
        mOp = eLessThan;
        const char *op = attr.GetString("op");
        if (xcore::stricmp(op, "gt") == 0)
            mOp = eGreaterThan;
        else if (xcore::stricmp(op, "eq") == 0)
            mOp = eEquals;
    }

    // 0x82BA8130
#line 327
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const SecurityGuard *guard = static_cast<const SecurityGuard *>(context.GetEntity());
        rw::math::vpu::VecFloat velocity = guard->GetGuardeeClosingVelocity();

        bool result = velocity > mVelocity;
        if (mOp == eLessThan)
            result = velocity < mVelocity;
        else if (mOp == eEquals)
            result = velocity == mVelocity;

        if (kDebugGuardeeClosingVelocity)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            xcore::tRGBA textColour = xcore::tRGBA::kRed;
            debugOverlay.DrawLine3D(guard->GetPosition() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), guard->GetGuardAreaStart(), 1,
                                    xcore::tRGBA::kRed, 12);
            if (result)
                textColour = xcore::tRGBA::kGreen;
            // Binary bug, kept: the text is placed at the closing velocity (splatted into a vector) raised by 1.3,
            // not at the guard.
            debugOverlay.DrawText3D(rw::math::vpu::Vector3(0.0f, 1.3f, 0.0f) + guard->GetGuardeeClosingVelocity(), 100.0f, textColour,
                                    "closing velocity %f", velocity.GetFloat());
        }

        return result;
    }
};

/// Condition "SkaterIsOutOfViewTimeout": restarts the guard's out of view timer ("time") while the local skater is
/// in its view cone ("distance" long, "angle" wide, from "originheight" above the guard along its heading), and
/// holds once the timer has run out.
class SkaterIsOutOfViewTimeout : public StateGraph::Condition
{
    rw::math::vpu::VecFloat mTimeOut;
    rw::math::vpu::VecFloat mDistance;
    rw::math::vpu::VecFloat mAngle;
    rw::math::vpu::Vector3 mOriginHeight;

public:
    // 0x82B7A588
#line 382
    SkaterIsOutOfViewTimeout(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
        mTimeOut = rw::math::vpu::VecFloat(attr.GetFloat("time"));
        mDistance = rw::math::vpu::VecFloat(attr.GetFloat("distance"));
        mAngle = rw::math::vpu::VecFloat(attr.GetFloat("angle"));
        mOriginHeight = rw::math::vpu::Vector3(0.0f, attr.GetFloat("originheight"), 0.0f);
    }

    // 0x82BA83A8
#line 387
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater == NULL)
            return false;

        const SecurityGuard *guard = static_cast<const SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        const rw::math::vpu::VecFloat coneLength = mDistance;
        const rw::math::vpu::VecFloat coneAngle = mAngle;
        if (geotest::PointInCone(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), guard->GetPosition() + mOriginHeight,
                                 rw::math::vpu::Normalize(guard->GetTargetHeading()), coneAngle, coneLength))
        {
            guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_OutOfViewTimer, mTimeOut.GetFloat());
        }

        return guard->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_OutOfViewTimer) <= 0.0f;
    }
};

/// Condition "SGAlertComplete": the alert intent packet the guard monitors is done (completed or cleared), or there
/// is none.
class SGAlertComplete : public StateGraph::Condition
{
public:
    // 0x82B7A718
#line 442
    SGAlertComplete(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BB87A0
#line 445
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        const LivingWorld::cIntentGenPacket *pPacket =
            pedestrian->GetAIStateStorage().GetMonitoredIntent(LivingWorld::tPedestrianStateStorage::kSGAlertRegistrationName);
        if (pPacket != NULL)
        {
            switch (pPacket->GetPacketState())
            {
            case LivingWorld::cIntentGenPacket::ePacketState_CompleteNormal:
            case LivingWorld::cIntentGenPacket::ePacketState_ClearedByHighPriority:
            case LivingWorld::cIntentGenPacket::ePacketState_ClearedByCall:
                return true;
            default:
                return false;
            }
        }

        return true;
    }
};

/// Condition "HasCollideWithSkater": the guard has collided with the skater.
class HasCollideWithSkater : public StateGraph::Condition
{
public:
    // 0x82B7A770
#line 470
    HasCollideWithSkater(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA86E8
#line 473
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        return static_cast<const SecurityGuard *>(pedestrian)->GetHasCollidedWithSkater();
    }
};

/// Condition "IsBreakOffChaseForced": the guard was told to break off its chase.
class IsBreakOffChaseForced : public StateGraph::Condition
{
public:
    // 0x82B7A7D8
#line 488
    IsBreakOffChaseForced(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B7A828
#line 492
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        return static_cast<const ILivingEntity *>(context.GetEntity())->IsBreakOffChaseForced();
    }
};

/// Condition "LeaveNoSkaterBufferTimeout": the guard's no skate buffer timer has run out.
class LeaveNoSkaterBufferTimeout : public StateGraph::Condition
{
public:
    // 0x82B7A850
#line 506
    LeaveNoSkaterBufferTimeout(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA8788
#line 510
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const SecurityGuard *guard = static_cast<const SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        return guard->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_NoSkateBuffer) <= 0.0f;
    }
};

/// Condition "AttemptTakeDownTimeout": the guard's attempt take down timer has run out.
class AttemptTakeDownTimeout : public StateGraph::Condition
{
public:
    // 0x82B7A8A8
#line 526
    AttemptTakeDownTimeout(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA8890
#line 530
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const SecurityGuard *guard = static_cast<const SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        if (guard->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_AttemptTakeDownTimeout) <= 0.0f)
            return true;
        return false;
    }
};

/// Condition "TakeDownSuccessTimeout": the guard's take down success timer has run out.
class TakeDownSuccessTimeout : public StateGraph::Condition
{
public:
    // 0x82B7A900
#line 557
    TakeDownSuccessTimeout(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA8988
#line 561
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const SecurityGuard *guard = static_cast<const SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        return guard->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_TakeDownSuccessTimeout) <= 0.0f;
    }
};

/// Condition "ReturnToGuardAreaIgnoreTimeout": the guard's return to guard area ignore timer has run out.
class ReturnToGuardAreaIgnoreTimeout : public StateGraph::Condition
{
public:
    // 0x82B7A958
#line 577
    ReturnToGuardAreaIgnoreTimeout(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA8A90
#line 581
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const SecurityGuard *guard = static_cast<const SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        return guard->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_ReturnToGuardAreaIgnoreTimeout) <= 0.0f;
    }
};

/// Condition "SGIntentPacketComplete": the intent packet the guard monitors is done (completed or cleared), or there
/// is none.
class SGIntentPacketComplete : public StateGraph::Condition
{
public:
    // 0x82B7A9B0
#line 596
    SGIntentPacketComplete(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BB88B8
#line 599
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        const LivingWorld::cIntentGenPacket *pPacket =
            pedestrian->GetAIStateStorage().GetMonitoredIntent(LivingWorld::tPedestrianStateStorage::kSGIntentRegistrationName);
        if (pPacket != NULL)
        {
            switch (pPacket->GetPacketState())
            {
            case LivingWorld::cIntentGenPacket::ePacketState_CompleteNormal:
            case LivingWorld::cIntentGenPacket::ePacketState_ClearedByHighPriority:
            case LivingWorld::cIntentGenPacket::ePacketState_ClearedByCall:
                return true;
            default:
                return false;
            }
        }

        return true;
    }
};

/// Condition "DistanceFromSkater": compares the distance from the pedestrian to the local skater's centre of mass
/// (CompareCondition attributes).
class DistanceFromSkater : public StateGraph::CompareCondition
{
public:
    // 0x82B7AA08
#line 622
    DistanceFromSkater(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::CompareCondition(parent, attr) {}

    // 0x82BA8B98
#line 624
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        // No null check on the skater.
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        rw::math::vpu::VecFloat distance = rw::math::vpu::Magnitude(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass()
                                                                    - pedestrian->GetPosition());
        return EvalCompare(distance.GetFloat());
    }
};

/// Condition "YDistanceFromSkater": compares the height difference between the pedestrian and the local skater's
/// centre of mass (CompareCondition attributes).
class YDistanceFromSkater : public StateGraph::CompareCondition
{
public:
    // 0x82B7AA60
#line 641
    YDistanceFromSkater(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::CompareCondition(parent, attr) {}

    // 0x82BA8DD8
#line 643
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        // No null check on the skater.
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        rw::math::vpu::VecFloat yDistance = rw::math::vpu::Abs(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass().GetY()
                                                               - pedestrian->GetPosition().GetY());
        return EvalCompare(yDistance.GetFloat());
    }
};

/// Condition "StartChaseTimerExpired": the pedestrian's start chase timer is running and has run out.
class StartChaseTimerExpired : public StateGraph::CompareCondition
{
public:
    // 0x82B7AAB8
#line 661
    StartChaseTimerExpired(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::CompareCondition(parent, attr) {}

    // 0x82BA8FD8
#line 663
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        LivingWorld::tPedestrianStateStorage &stateStorage = pedestrian->GetAIStateStorage();
        return stateStorage.mbStartChaseTimer && stateStorage.GetTimer(LivingWorld::eTimerType_StartChase) <= 0.0f;
    }
};

/// Condition "ForceFirstWarningHasExpired": the start chase timer is not running and the pedestrian's force warn
/// timer has run out.
class ForceFirstWarningHasExpired : public StateGraph::CompareCondition
{
public:
    // 0x82B7AB10
#line 680
    ForceFirstWarningHasExpired(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::CompareCondition(parent, attr) {}

    // 0x82BA9100
#line 682
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        LivingWorld::tPedestrianStateStorage &stateStorage = pedestrian->GetAIStateStorage();
        return !stateStorage.mbStartChaseTimer && stateStorage.GetTimer(LivingWorld::eTimerType_ForceWarnTimer) <= 0.0f;
    }
};

/// Condition "IsChasingSkater": the pedestrian is chasing the skater.
class IsChasingSkater : public StateGraph::CompareCondition
{
public:
    // 0x82B7AB68
#line 699
    IsChasingSkater(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::CompareCondition(parent, attr) {}

    // 0x82BA9228
#line 701
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        return static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()))->IsChasingSkater();
    }
};

/// Condition "SkaterIsWipedOut": the local skater is wiping out.
class SkaterIsWipedOut : public StateGraph::CompareCondition
{
public:
    // 0x82B7ABC0
#line 716
    SkaterIsWipedOut(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::CompareCondition(parent, attr) {}

    // 0x82BA92B8
#line 718
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        // No null check on the skater.
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        return skater->GetPhysOut()->GetFiltered()->GetFilteredPhysicsState() == Physics::FILTERED_PHYSICS_STATE_WIPEOUT;
    }
};

/// The condition factory the conditions register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// 0x84170648
#line 728
static bool RegisteredReturnToGuardAreaIgnoreTimeout = tConditionFactorySingleton::Instance().RegisterNewClass<ReturnToGuardAreaIgnoreTimeout>("ReturnToGuardAreaIgnoreTimeout");

#line 731
static bool RegisteredTakeDownSuccessTimeout = tConditionFactorySingleton::Instance().RegisterNewClass<TakeDownSuccessTimeout>("TakeDownSuccessTimeout"); // 0x84170698

static bool RegisteredAttemptTakeDownTimeout = tConditionFactorySingleton::Instance().RegisterNewClass<AttemptTakeDownTimeout>("AttemptTakeDownTimeout"); // 0x841706E8
static bool RegisteredLeaveNoSkaterBufferTimeout = tConditionFactorySingleton::Instance().RegisterNewClass<LeaveNoSkaterBufferTimeout>("LeaveNoSkaterBufferTimeout"); // 0x84170738

static bool RegisteredIsBreakOffChaseForced = tConditionFactorySingleton::Instance().RegisterNewClass<IsBreakOffChaseForced>("IsBreakOffChaseForced"); // 0x84170788
static bool RegisteredHasCollideWithSkater = tConditionFactorySingleton::Instance().RegisterNewClass<HasCollideWithSkater>("HasCollideWithSkater"); // 0x841707D8

static bool RegisteredSkaterIsOutOfViewTimeout = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterIsOutOfViewTimeout>("SkaterIsOutOfViewTimeout"); // 0x84170828
static bool RegisteredSkaterToGuardClosingVelocity = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterToGuardClosingVelocity>("SkaterToGuardClosingVelocity"); // 0x84170878

static bool RegisteredSkaterIsInGuardsGuardBuffer = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterIsInGuardsGuardBuffer>("SkaterIsInGuardsGuardBuffer"); // 0x841708C8
static bool RegisteredGuardIsInOwnGuardArea = tConditionFactorySingleton::Instance().RegisterNewClass<GuardIsInOwnGuardArea>("GuardIsInOwnGuardArea"); // 0x84170918

static bool RegisteredSkaterInGuardArea = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterInGuardArea>("SkaterInGuardArea"); // 0x84170968
static bool RegisteredSkaterIsOutsideGuardAreaAndBuffer = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterIsOutsideGuardAreaAndBuffer>("SkaterIsOutsideGuardAreaAndBuffer"); // 0x841709B8

static bool RegisteredIsReturningToGuardArea = tConditionFactorySingleton::Instance().RegisterNewClass<IsReturningToGuardArea>("IsReturningToGuardArea"); // 0x84170A08
static bool RegisteredDistanceFromChaseStart = tConditionFactorySingleton::Instance().RegisterNewClass<DistanceFromChaseStart>("DistanceFromChaseStart"); // 0x84170A58

static bool RegisteredSGAlertComplete = tConditionFactorySingleton::Instance().RegisterNewClass<SGAlertComplete>("SGAlertComplete"); // 0x84170AA8
static bool RegisteredSGIntentPacketComplete = tConditionFactorySingleton::Instance().RegisterNewClass<SGIntentPacketComplete>("SGIntentPacketComplete"); // 0x84170AF8

static bool RegisteredIsHighAlert = tConditionFactorySingleton::Instance().RegisterNewClass<IsHighAlert>("IsHighAlert"); // 0x84170B48

static bool RegisteredDistanceFromSkater = tConditionFactorySingleton::Instance().RegisterNewClass<DistanceFromSkater>("DistanceFromSkater"); // 0x84170B98
static bool RegisteredYDistanceFromSkater = tConditionFactorySingleton::Instance().RegisterNewClass<YDistanceFromSkater>("YDistanceFromSkater"); // 0x84170BE8
static bool RegisteredStartChaseTimerExpired = tConditionFactorySingleton::Instance().RegisterNewClass<StartChaseTimerExpired>("StartChaseTimerExpired"); // 0x84170C38
static bool RegisteredForceFirstWarningHasExpired = tConditionFactorySingleton::Instance().RegisterNewClass<ForceFirstWarningHasExpired>("ForceFirstWarningHasExpired"); // 0x84170C88

static bool RegisteredIsChasingSkater = tConditionFactorySingleton::Instance().RegisterNewClass<IsChasingSkater>("IsChasingSkater"); // 0x84170CD8

static bool RegisteredSkaterIsWipedOut = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterIsWipedOut>("SkaterIsWipedOut"); // 0x84170D28

} // namespace Conditions
} // namespace Sk8
