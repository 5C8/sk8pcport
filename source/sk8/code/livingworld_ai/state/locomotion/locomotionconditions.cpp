// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph conditions on a pedestrian's locomotion transitions and turns, registered with the condition
/// factory.
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "scaffold/util/singletonholder.h"
#include "state/statecontext.h"
#include "state/stateexpressionoperator.h"
#include "state/statefactory.h"

namespace Sk8 {
namespace Behaviours {

/// Condition "IsLocomotionTransitioning": the pedestrian's locomotion transition has not completed.
class IsLocomotionTransitioning : public StateGraph::Condition
{
public:
    // 0x82B73C40
#line 17
    IsLocomotionTransitioning(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B942E0
#line 20
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pPed = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pPed);
        return !pPed->GetPedAnimData().GetAIGraphInput().LocomotionTransitionComplete;
    }
};

/// Condition "IsLocomotionTurning": the pedestrian's locomotion turn has not completed.
class IsLocomotionTurning : public StateGraph::Condition
{
public:
    // 0x82B73C98
#line 36
    IsLocomotionTurning(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B943A8
#line 39
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pPed = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pPed);
        return !pPed->GetPedAnimData().GetAIGraphInput().LocomotionTurnComplete;
    }
};

/// The condition factory the conditions register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// 0x8416C3C8
#line 48
static bool RegisteredIsLocomotionTransitioning = tConditionFactorySingleton::Instance().RegisterNewClass<IsLocomotionTransitioning>("IsLocomotionTransitioning");
static bool RegisteredIsLocomotionTurning = tConditionFactorySingleton::Instance().RegisterNewClass<IsLocomotionTurning>("IsLocomotionTurning"); // 0x8416C418

} // namespace Behaviours
} // namespace Sk8
