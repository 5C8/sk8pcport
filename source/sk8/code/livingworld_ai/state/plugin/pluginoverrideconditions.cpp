// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph conditions on the overrides a pedestrian's behaviour plugin set, registered with the condition
/// factory.
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "livingworld_ai/state/plugin/pluginoverridedata.h"
#include "scaffold/util/singletonholder.h"
#include "state/statecontext.h"
#include "state/stateexpressionoperator.h"
#include "state/statefactory.h"

namespace Sk8 {
namespace Conditions {

/// Condition "IsPluginCollisionOverride": the pedestrian's plugin overrides external collision responses.
class IsPluginCollisionOverride : public StateGraph::Condition
{
public:
    // 0x82B73A48
#line 18
    IsPluginCollisionOverride(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B93D88
#line 21
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pedestrian != 0);
        return pedestrian->GetAIStateStorage().mPluginOverrideData.OverrideExternalCollision;
    }
};

/// Condition "IsPluginAvoidOverride": the pedestrian's plugin overrides external avoidance.
class IsPluginAvoidOverride : public StateGraph::Condition
{
public:
    // 0x82B73AA0
#line 37
    IsPluginAvoidOverride(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B93E48
#line 40
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pedestrian != 0);
        return pedestrian->GetAIStateStorage().mPluginOverrideData.OverrideExternalAvoid;
    }
};

/// The condition factory the conditions register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// 0x8416C238
#line 49
static bool RegisteredIsPluginCollisionOverride = tConditionFactorySingleton::Instance().RegisterNewClass<IsPluginCollisionOverride>("IsPluginCollisionOverride");
static bool RegisteredIsPluginAvoidOverride = tConditionFactorySingleton::Instance().RegisterNewClass<IsPluginAvoidOverride>("IsPluginAvoidOverride"); // 0x8416C288

} // namespace Conditions
} // namespace Sk8
