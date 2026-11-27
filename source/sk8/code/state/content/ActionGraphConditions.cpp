// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The action graph conditions: tests on the action graph intents (presence, magnitude, angle), the trick
/// gestures and the time since the last input, registered with the state graph condition factory.

#include "signalfilter.h"
#include "entity/iactiongraph.h"
#include "entity/intents.h"
#include "entity/SkaterManager.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_animation.h"
#include "rw/core/stdc/string.h"
#include "sim/sim.h"
#include "state/statecomparisoncondition.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
namespace Sk8 {
namespace Conditions {
/// Compare condition on the action graph intent "intent": false without that intent, else (with an operator)
/// the intent's value compared with the reference. The members are defined in the class (inline in the map).
class HasAGIntent : public StateGraph::CompareCondition
{
    Util::FastString<36> mIntent;
public:
    // 0x8307AB48
    HasAGIntent(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::CompareCondition(parent, attr)
    {
        XCORE_ASSERT(attr.HasAttribute("intent"));
        mIntent = attr.GetString("intent");
    }
    // 0x8307B7C0
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const IActionGraph *actionGraph;
        if (context.GetEntity()->QueryInterface(&actionGraph))
        {
            const Intents &actionGraphIntents = actionGraph->GetActionGraphIntents();
            float val;
            if (actionGraphIntents.HasIntent(mIntent, val))
            {
                // Without a comparison operator the intent only has to be present.
                if (mOp != NOP)
                    return EvalCompare(val);
                return true;
            }
        }
        return false;
    }
};

/// Condition: a trick gesture of the gesture group "group" (Square, Nose, Tail, 90Nose, 90Tail, N90Nose or
/// N90Tail) is in the action graph intents. The gesture tables are the skater manager's GestureTrickMapping,
/// which the condition reaches through the simulation singleton.
class HasGestureIntent : public StateGraph::Condition
{
    /// The gesture group from attribute "group" (set by the constructor; left unset for an
    /// unknown name).
    Sk8::Skater::GestureTrickMapping::eGestureGroup mGestureGroup;

public:
    /**
      \brief Reads the gesture group from attribute "group".

      The group names the set of trick gestures the condition looks for; GestureTrickMapping maps each
      group to its gestures. An unknown name asserts and leaves the group unset.

      \param parent  The expression the condition belongs to.
      \param attr    The condition's attributes; "group" is required.
    */
    // 0x83006098
    HasGestureIntent(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
        XCORE_ASSERT_MSG(attr.HasAttribute("group"), "HasGestureIntent -- Must pass group attribute");
        const char *group = attr.GetString("group");

        if (rw::core::stdc::StringCompare(group, "Square") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_Square;
        }
        else if (rw::core::stdc::StringCompare(group, "Nose") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_Nose;
        }
        else if (rw::core::stdc::StringCompare(group, "Tail") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_Tail;
        }
        else if (rw::core::stdc::StringCompare(group, "90Nose") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_90Nose;
        }
        else if (rw::core::stdc::StringCompare(group, "90Tail") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_90Tail;
        }
        else if (rw::core::stdc::StringCompare(group, "N90Nose") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_N90Nose;
        }
        else if (rw::core::stdc::StringCompare(group, "N90Tail") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_N90Tail;
        }
        else
        {
            XCORE_ASSERT_MSG(false, "HasGestureIntent -- Invalid gesture group %s", group);
        }
    }
    // 0x83006358
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const IActionGraph *actionGraph;
        if (context.GetEntity()->QueryInterface(&actionGraph))
        {
            const Intents &actionGraphIntents = actionGraph->GetActionGraphIntents();
            return TheSimulation::Get().GetSkaterManager().GetGestureTrickMapping().HasTrickGesture(actionGraphIntents, mGestureGroup);
        }
        return false;
    }
};

/// Compare condition on the magnitude of the 2D vector of the action graph intents "intentX" and "intentY" (a
/// missing intent counts as 0), whatever its direction. The reference value and operator come from the
/// CompareCondition attributes.
class AGIntentHasMagnitude : public StateGraph::CompareCondition
{
    Util::FastString<36> mIntentX;
    Util::FastString<36> mIntentY;

public:
    // 0x8307B8A8
    AGIntentHasMagnitude(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
        XCORE_ASSERT(attr.HasAttribute("intentX") && attr.HasAttribute("intentY"));
        mIntentX = attr.GetString("intentX");
        mIntentY = attr.GetString("intentY");
    }
    // 0x8307D028
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const IActionGraph *actionGraph;
        if (context.GetEntity()->QueryInterface(&actionGraph))
        {
            const Intents &actionGraphIntents = actionGraph->GetActionGraphIntents();
            float intentX = 0.0f;
            actionGraphIntents.HasIntent(mIntentX, intentX);
            float intentY = 0.0f;
            actionGraphIntents.HasIntent(mIntentY, intentY);
            return EvalCompare(rw::math::vpu::Magnitude(rw::math::vpu::Vector2(intentX, intentY)));
        }
        return false;
    }
};

/// Condition: the 2D vector of the action graph intents "intentX" and "intentY" (a missing intent counts as 0)
/// points into the arc from "startAngle" to "endAngle" (degrees, InAngle).
class AGIntentInAngle : public StateGraph::Condition
{
    Util::FastString<36> mIntentX;
    Util::FastString<36> mIntentY;
    float mStartAngle;
    float mEndAngle;

public:
    /**
      \brief Reads the intent names and the arc from the attributes.
      \param parent  The expression the condition belongs to.
      \param attr    The condition's attributes: intentX, intentY, startAngle in [0, 360), endAngle in [0, 360].
    */
    // 0x830064D8
    AGIntentInAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr),
          mStartAngle(0.0f),
          mEndAngle(0.0f)
    {
        // All four attributes are required.
        XCORE_ASSERT(attr.HasAttribute("intentX")
                     && attr.HasAttribute("intentY")
                     && attr.HasAttribute("startAngle")
                     && attr.GetFloat("startAngle") >= 0.0f
                     && attr.GetFloat("startAngle") < 360.0f
                     && attr.HasAttribute("endAngle")
                     && attr.GetFloat("endAngle") >= 0.0f
                     && attr.GetFloat("endAngle") <= 360.0f);
        mIntentX = attr.GetString("intentX");
        mIntentY = attr.GetString("intentY");
        mStartAngle = attr.GetFloat("startAngle");
        mEndAngle = attr.GetFloat("endAngle");
    }
    // 0x83007D88
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const IActionGraph *actionGraph;
        if (context.GetEntity()->QueryInterface(&actionGraph))
        {
            const Intents &actionGraphIntents = actionGraph->GetActionGraphIntents();
            float intentX = 0.0f;
            actionGraphIntents.HasIntent(mIntentX, intentX);
            float intentY = 0.0f;
            actionGraphIntents.HasIntent(mIntentY, intentY);
            return InAngle(intentX, intentY, mStartAngle, mEndAngle);
        }
        return false;
    }
};

/// The factory the conditions register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

/// Compare condition on the time since the skater's last input (PhysOut animation block TimeSinceLastInput).
/// The time comes from the entity's physics (IPhysical); an entity without physics never passes.
/// It has no members of its own: the reference value and operator are CompareCondition's.
class TimeSinceLastInput : public StateGraph::CompareCondition
{
public:


    // 0x8307D1A0
    TimeSinceLastInput(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
    }
    // 0x8307D248
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
            return EvalCompare(GetPhysOutVar(physical->GetPhysOut(), Animation, TimeSinceLastInput));
        return false;
    }
};

// Registration with the condition factory: 0x841E35C8 ... 0x841E3708, dynamic initializers in this order.
static bool RegisteredHasAGIntent = tConditionFactorySingleton::Instance().RegisterNewClass<HasAGIntent>("HasAGIntent");
static bool RegisteredAGIntentHasMagnitude = tConditionFactorySingleton::Instance().RegisterNewClass<AGIntentHasMagnitude>("AGIntentHasMagnitude");
static bool RegisteredAGIntentInAngle = tConditionFactorySingleton::Instance().RegisterNewClass<AGIntentInAngle>("AGIntentInAngle");
static bool RegisteredHasGestureIntent = tConditionFactorySingleton::Instance().RegisterNewClass<HasGestureIntent>("HasGestureIntent");
static bool RegisteredTimeSinceLastInput = tConditionFactorySingleton::Instance().RegisterNewClass<TimeSinceLastInput>("TimeSinceLastInput");

} // namespace Conditions
} // namespace Sk8
