// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph conditions on a pedestrian's channel animation, registered with the condition factory.
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "scaffold/util/singletonholder.h"
#include "state/statecontext.h"
#include "state/stateexpressionoperator.h"
#include "state/statefactory.h"

namespace Sk8 {
namespace Behaviours {

/// Condition "CanPlayPedestrianChannel": the pedestrian's channel animation has finished, so a new one can start.
class CanPlayPedestrianChannel : public StateGraph::Condition
{
public:
    // 0x82B73CF0
#line 17
    CanPlayPedestrianChannel(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B94470
#line 20
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pPed = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pPed);
        return pPed->GetPedAnimData().CanPlayChannelAnim();
    }
};

/// Condition "IsPedestrianChannelComplete": the pedestrian's channel animation has finished. The context entity is
/// taken to be a pedestrian without a check.
class IsPedestrianChannelComplete : public StateGraph::Condition
{
public:
    // 0x82B73D48
#line 37
    IsPedestrianChannelComplete(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B73DA8
#line 40
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pPed = static_cast<const Pedestrian *>(context.GetEntity());
        return pPed->GetPedAnimData().GetChannelInfo().Status == tPedChannelInfo::ePedChannelStatus_Finished;
    }
};

/// The condition factory the conditions register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// 0x8416C468
#line 48
static bool RegisteredCanPlayPedestrianChannel = tConditionFactorySingleton::Instance().RegisterNewClass<CanPlayPedestrianChannel>("CanPlayPedestrianChannel");
static bool RegisteredIsPedestrianChannelComplete = tConditionFactorySingleton::Instance().RegisterNewClass<IsPedestrianChannelComplete>("IsPedestrianChannelComplete"); // 0x8416C4B8

} // namespace Behaviours
} // namespace Sk8
