// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Common state graph conditions: the skater's physics output, animation state and state graph times.

#include "entity/iskatermotiongraph.h"
#include "generated/attribsys/classes/anim_motion.h"
#include "interfaces/iskateranim.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "rw/core/stdc/string.h"
#include "state/statecomparisoncondition.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"
#include "util/globalattributecollection.h"
namespace Sk8 {
namespace Conditions {
/// Condition: the filtered physics state is the one named by "state" (ground, air, grind, wipeout, ...).
class PhysFilteredState : public StateGraph::Condition
{
    Sk8::Physics::eFilteredPhysicsState mState;
public:

    // 0x83009318
    PhysFilteredState(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
        const char *state = attr.GetString("state", "");
        if (rw::core::stdc::StringCompare(state, "ground") == 0)
        {
            mState = Physics::FILTERED_PHYSICS_STATE_GROUND;
        }
        else if (rw::core::stdc::StringCompare(state, "air") == 0)
        {
            mState = Physics::FILTERED_PHYSICS_STATE_AIR;
        }
        else if (rw::core::stdc::StringCompare(state, "grind") == 0)
        {
            mState = Physics::FILTERED_PHYSICS_STATE_GRIND;
        }
        else if (rw::core::stdc::StringCompare(state, "wipeout") == 0)
        {
            mState = Physics::FILTERED_PHYSICS_STATE_WIPEOUT;
        }
        else if (rw::core::stdc::StringCompare(state, "teleport") == 0)
        {
            mState = Physics::FILTERED_PHYSICS_STATE_TELEPORT;
        }
        else if (rw::core::stdc::StringCompare(state, "invalid") == 0)
        {
            mState = Physics::FILTERED_PHYSICS_STATE_INVALID;
        }
        else
        {
            XCORE_ASSERT(0);
        }
    }
    // 0x830094D0
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        const Sk8::Entity *entity = context.GetEntity();
        if (entity != NULL && entity->QueryInterface(&physical))
            return GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState) == mState;
        return false;
    }
};

/// Compare condition on the skateboard motion's HeadingAdjustFactor (the binary reads that value, whatever
/// the name says).
class PhysicsSpeedAndSlopeCompare : public StateGraph::CompareCondition
{
public:


    /// Reads the reference value and operator (CompareCondition).
    // 0x8307D378
    PhysicsSpeedAndSlopeCompare(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
    }
    // 0x8307D420
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
            return EvalCompare(GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, HeadingAdjustFactor));
        return false;
    }
};

/// Compare condition on the skateboard's speed over the surface, or with "alongSkateZ" its speed along the
/// board's z axis.
class PhysicsSpeedCompare : public StateGraph::CompareCondition
{
    bool mAlongSkateZ;

public:


    // 0x8307D550
    PhysicsSpeedCompare(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr), mAlongSkateZ(false)
    {
        mAlongSkateZ = attr.GetBool("alongSkateZ", false);
    }
    // 0x8307D600
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            return EvalCompare(mAlongSkateZ ? GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardZSpeed)
                                            : GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardSurfaceSpeed));
        }
        return false;
    }
};

/// Compare condition on the centre of mass velocity: component "axis" (X, Y, Z), else its magnitude.
class ComVelCompare : public StateGraph::CompareCondition
{
public:
    enum Axis
    {
        X = 0,
        Y = 1,
        Z = 2,
        ALL = 3,
    };
private:
    ComVelCompare::Axis mAxis;
public:

    // 0x8307D770
    ComVelCompare(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
        switch (attr.GetString("axis", "0")[0])
        {
        case 'X':
        case 'x':
            mAxis = X;
            break;
        case 'Y':
        case 'y':
            mAxis = Y;
            break;
        case 'Z':
        case 'z':
            mAxis = Z;
            break;
        default:
            mAxis = ALL;
            break;
        }
    }

    // 0x8307D950
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            const rw::math::vpu::Vector3 velocity =GetPhysOutVar(physical->GetPhysOut(), SystemReckoning, CentreOfMassVelocity);
            if (mAxis == ALL)
                return EvalCompare(rw::math::vpu::Magnitude(velocity));
            return EvalCompare(velocity[mAxis]);
        }
        return false;
    }
};

/// Condition: the skater is grinding; with "grindName", only on the grind of that name.
class IsGrinding : public StateGraph::Condition
{
    const bool mHasSpecificGrind;
    const Util::FastString<30> mGrindName;

public:

    /**
      \brief Reads "grindName"; without it any grind passes.
      \param parent  The expression the condition belongs to.
      \param attr    The condition's attributes.
    */
    // 0x83009610
    IsGrinding(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), mHasSpecificGrind(attr.HasAttribute("grindName")), mGrindName(attr.GetString("grindName", ""))
    {
    }
    // 0x83009FC0
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        const Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&skaterAnim)
            && GetPhysOutVar(physical->GetPhysOut(), Filtered, IsGrinding))
        {
            if (!mHasSpecificGrind)
                return true;
            return GetPhysOutVar(physical->GetPhysOut(), Filtered, SkatingGrindName) == mGrindName;
        }
        return false;
    }
};

/// Condition: a truck or the deck of the skateboard touches something.
class TrucksOrDeckInContact : public StateGraph::Condition
{
public:


    /// No attributes of its own.
    // 0x8300A1C0
    TrucksOrDeckInContact(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8300A210
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        const Sk8::Entity *entity = context.GetEntity();
        if (entity != NULL && entity->QueryInterface(&physical))
        {
            return GetPhysOutVar(physical->GetPhysOut(), Collision, IsATruckInContact)
                   || GetPhysOutVar(physical->GetPhysOut(), Collision, IsDeckInContact);
        }
        return false;
    }
};

/// Condition: the physics is wiping out.
class IsPhysicsWiping : public StateGraph::Condition
{
public:
    // 0x8300A388
    IsPhysicsWiping(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8300A3D8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
            return GetPhysOutVar(physical->GetPhysOut(), State, IsWipingOut);
        return false;
    }
};

/// Condition: the physics state or the physics itself asks for a wipe out.
class PhysicsWantsWipeOut : public StateGraph::Condition
{
public:
    // 0x8300A4E8
    PhysicsWantsWipeOut(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8300A548
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            return GetPhysOutVar(physical->GetPhysOut(), State, PhysStateWantsWipeout)
                   || GetPhysOutVar(physical->GetPhysOut(), State, PhysicsRequestsWipeout);
        }
        return false;
    }
};

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;

/// Compare condition on the time the state graph has spent in the condition's parent state (never passes
/// while that state has no time recorded).
class InParentStateForTime : public StateGraph::CompareCondition
{
public:
    // 0x8307DB30
    InParentStateForTime(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
    }
    // 0x8307DBC8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        // GetTimeInState gives -1 for a state without a time.
        const float timeInState = context.GetController()->GetTimeInState(GetParentState());
        return timeInState >= 0.0f && EvalCompare(timeInState);
    }
};

/// Compare condition on the time the state graph has spent in the state named by "state" (found from the
/// parent state once the graph is built, Process).
class InStateForTime : public StateGraph::CompareCondition
{
    eastl::basic_string<char,eastl::allocator> mStateName;
    const StateGraph::State *mState;

public:
    // 0x8307DD10
    InStateForTime(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr), mState(NULL)
    {
        XCORE_ASSERT(attr.HasAttribute("state"));
        mStateName = attr.GetString("state");
    }
    // 0x8307DF28
    virtual void Process()
    {
        mState = GetParentState()->Find(mStateName.c_str(), true);
        XCORE_ASSERT(mState);
    }
    // 0x8307DE70
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        // GetTimeInState gives -1 for a state without a time.
        const float timeInState = context.GetController()->GetTimeInState(mState);
        return timeInState >= 0.0f && EvalCompare(timeInState);
    }
};

/// Condition: the last state is the state named by "state" (resolved by Process) or one of its children.
class LastState : public StateGraph::Condition
{
    eastl::basic_string<char,eastl::allocator> mStateName;
    const StateGraph::State *mState;
public:
    // 0x8300A6B0
    LastState(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), mState(NULL)
    {
        XCORE_ASSERT(attr.HasAttribute("state"));
        mStateName = attr.GetString("state");
    }
    // 0x8300A820
    virtual void Process()
    {
        mState = GetParentState()->Find(mStateName.c_str(), true);
        XCORE_ASSERT(mState);
    }
    // 0x8300A7D8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        for (const StateGraph::State *state = context.GetController()->GetLastState(); state != NULL; state = state->GetParentState())
            if (mState == state)
                return true;
        return false;
    }
};

/// Condition: the current state is the state named by "state" (resolved by Process) or one of its children.
class CurrentState : public StateGraph::Condition
{
    eastl::basic_string<char,eastl::allocator> mStateName;
    const StateGraph::State *mState;
public:
    // 0x8300A9C0
    CurrentState(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr), mState(NULL)
    {
        XCORE_ASSERT(attr.HasAttribute("state"));
        mStateName = attr.GetString("state");
    }
    // 0x8300AB30
    virtual void Process()
    {
        mState = GetParentState()->Find(mStateName.c_str(), true);
        XCORE_ASSERT(mState);
    }
    // 0x8300AAE8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        for (const StateGraph::State *state = context.GetController()->GetCurrentState(); state != NULL; state = state->GetParentState())
            if (mState == state)
                return true;
        return false;
    }
};

/// Condition: the skater rides switch.
class IsRidingSwitch : public StateGraph::Condition
{
public:
    // 0x8300ACD0
    IsRidingSwitch(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8300AD20
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterAnim))
            return skaterAnim->GetIsSwitch();
        return false;
    }
};

/// Condition: the skater's animation is mirrored.
class IsMirrored : public StateGraph::Condition
{
public:
    // 0x8300AE28
    IsMirrored(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8300AE78
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterAnim))
            return skaterAnim->GetIsMirrored();
        return false;
    }
};

/// Condition: the skater rides fakie.
class IsRidingFakie : public StateGraph::Condition
{
public:
    // 0x8300AF80
    IsRidingFakie(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8300AFD0
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterAnim))
            return skaterAnim->GetIsRidingFakie();
        return false;
    }
};

/// Condition: the skateboard's speed along its z axis is below "threshold" (rolling backwards for a
/// threshold of 0 or less).
class IsRollingBackwards : public StateGraph::Condition
{
    float mThreshold;

public:
    // 0x8300B0D8
    IsRollingBackwards(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), mThreshold(0.0f)
    {
        mThreshold = attr.GetFloat("threshold", mThreshold);
    }
    // 0x8300B170
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
            return GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardZSpeed) < mThreshold;
        return false;
    }
};

/// Condition: the skater motion graph's random number is even (a coin toss for the graph).
class RandomCond : public StateGraph::Condition
{
public:
    // 0x8300B2B0
    RandomCond(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8300B358
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Skater::ISkaterMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
            return motionGraph->GetRandomInt() % 2 == 0;
        return false;
    }
};

/// Compare condition on the slope of the ground, in degrees from horizontal (90 minus the elevation of the
/// ground up vector).
class SurfaceSlope : public StateGraph::CompareCondition
{
public:
    // 0x8307E0C8
    SurfaceSlope(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
    }
    // 0x8307E160
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            const rw::math::vpu::Vector3 &groundUp = GetPhysOutVar(physical->GetPhysOut(), Ground, GroundUpVector);
            const rw::math::vpu::VecFloat slope = 90.0f - rw::math::vpu::RadToDeg(rw::math::vpu::ASin(groundUp.GetY()));
            return EvalCompare(slope);
        }
        return false;
    }
};

/// Compare condition on the slope of the skateboard, in degrees from horizontal (90 minus the elevation of
/// the board's y axis).
class SkateSlope : public StateGraph::CompareCondition
{
public:
    // 0x8307E318
    SkateSlope(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
    }
    // 0x8307E3B0
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            const rw::math::vpu::VecFloat slope = 90.0f - rw::math::vpu::RadToDeg(rw::math::vpu::ASin(GetPhysOutVar(physical->GetPhysOut(), SkateboardReckoning, Transform).YAxis().GetY()));
            return EvalCompare(slope);
        }
        return false;
    }
};
/// Condition: no pushing or braking (ground steeper than disable_push_brake_at_slope, or the skeleton says so).
class DisablePushBrake : public StateGraph::Condition
{
public:
    // 0x8300B480
    DisablePushBrake(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8300B4F0
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            const rw::math::vpu::Vector3 norm = GetPhysOutVar(physical->GetPhysOut(), Ground, GroundUpVector);
            const rw::math::vpu::VecFloat upY = norm.GetY();
            const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
            const rw::math::vpu::VecFloat slope = 90.0f - rw::math::vpu::RadToDeg(rw::math::vpu::ASin(upY));
            // Both tests are made before either is used (the binary reads the skeleton flag either way).
            const bool tooSteep = slope > attributes.anim_motion_pushing->disable_push_brake_at_slope();
            const bool dontPushOrBrake = GetPhysOutVar(physical->GetPhysOut(), Skeleton, TellAnimDontPushOrBrake);
            return tooSteep || dontPushOrBrake;
        }
        return false;
    }
};

/// The factory the conditions register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// Registration with the condition factory: 0x841E39B0 ... 0x841E3FA0, dynamic initializers in this order.
static bool RegisteredIsGrinding = tConditionFactorySingleton::Instance().RegisterNewClass<IsGrinding>("IsGrinding");
static bool RegisteredPhysFilteredState = tConditionFactorySingleton::Instance().RegisterNewClass<PhysFilteredState>("PhysFilteredState");
static bool RegisteredIsPhysicsWiping = tConditionFactorySingleton::Instance().RegisterNewClass<IsPhysicsWiping>("IsPhysicsWiping");
static bool RegisteredPhysicsWantsWipeOut = tConditionFactorySingleton::Instance().RegisterNewClass<PhysicsWantsWipeOut>("PhysicsWantsWipeOut");
static bool RegisteredTrucksOrDeckInContact = tConditionFactorySingleton::Instance().RegisterNewClass<TrucksOrDeckInContact>("TrucksOrDeckInContact");
static bool RegisteredSurfaceSlope = tConditionFactorySingleton::Instance().RegisterNewClass<SurfaceSlope>("SurfaceSlope");
static bool RegisteredSkateSlope = tConditionFactorySingleton::Instance().RegisterNewClass<SkateSlope>("SkateSlope");
static bool RegisteredDisablePushBrake = tConditionFactorySingleton::Instance().RegisterNewClass<DisablePushBrake>("DisablePushBrake");

static bool RegisteredPhysicsSpeedAndSlopeCompare = tConditionFactorySingleton::Instance().RegisterNewClass<PhysicsSpeedAndSlopeCompare>("PhysicsSpeedAndSlopeCompare");
static bool RegisteredPhysicsSpeedCompare = tConditionFactorySingleton::Instance().RegisterNewClass<PhysicsSpeedCompare>("PhysicsSpeedCompare");
static bool RegisteredComVelCompare = tConditionFactorySingleton::Instance().RegisterNewClass<ComVelCompare>("ComVelCompare");
static bool RegisteredInParentStateForTime = tConditionFactorySingleton::Instance().RegisterNewClass<InParentStateForTime>("InParentStateForTime");
static bool RegisteredInStateForTime = tConditionFactorySingleton::Instance().RegisterNewClass<InStateForTime>("InStateForTime");
static bool RegisteredLastState = tConditionFactorySingleton::Instance().RegisterNewClass<LastState>("LastState");
static bool RegisteredCurrentState = tConditionFactorySingleton::Instance().RegisterNewClass<CurrentState>("CurrentState");
static bool RegisteredIsRidingSwitch = tConditionFactorySingleton::Instance().RegisterNewClass<IsRidingSwitch>("IsRidingSwitch");
static bool RegisteredIsMirrored = tConditionFactorySingleton::Instance().RegisterNewClass<IsMirrored>("IsMirrored");
static bool RegisteredIsRidingFakie = tConditionFactorySingleton::Instance().RegisterNewClass<IsRidingFakie>("IsRidingFakie");
static bool RegisteredIsRollingBackwards = tConditionFactorySingleton::Instance().RegisterNewClass<IsRollingBackwards>("IsRollingBackwards");
static bool RegisteredRandomCond = tConditionFactorySingleton::Instance().RegisterNewClass<RandomCond>("RandomCond");

} // namespace Conditions
} // namespace Sk8
