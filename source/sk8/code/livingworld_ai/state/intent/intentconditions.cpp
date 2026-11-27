// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph condition on the intent packet a pedestrian monitors for its current state, registered with the
/// condition factory.
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld_ai/intent/intentgenpacket.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "scaffold/util/singletonholder.h"
#include "state/statecontext.h"
#include "state/stateexpressionoperator.h"
#include "state/statefactory.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"
#include "util/hashname.h"
#include "util/tlistproxy.h"

namespace Sk8 {
namespace Behaviours {

/// Condition "MonitoredIntentComplete": the intent packet the pedestrian registered for the graph's current
/// state (by state name) is done: completed, or cleared by a call or a higher-priority packet. Its members
/// are defined in the class (the linker map flags them inline).
class MonitoredIntentComplete : public StateGraph::Condition
{
public:
    // 0x82B73BD8
#line 22
    MonitoredIntentComplete(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BB7948
#line 25
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const char *stateName = context.GetController()->GetCurrentState()->GetName();
        const Pedestrian *pPed = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));

        // No null check: the context entity is a pedestrian.
        const LivingWorld::cIntentGenPacket *pPacket = pPed->GetAIStateStorage().GetMonitoredIntent(stateName);
        if (pPacket != NULL)
        {
            LivingWorld::cIntentGenPacket::ePacketState packetState = pPacket->GetPacketState();
            return packetState == LivingWorld::cIntentGenPacket::ePacketState_ClearedByCall
                || packetState == LivingWorld::cIntentGenPacket::ePacketState_ClearedByHighPriority
                || packetState == LivingWorld::cIntentGenPacket::ePacketState_CompleteNormal;
        }
        return false;
    }
};

/// The condition factory the condition registers with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// 0x8416C378
#line 57
static bool RegisteredMonitoredIntentComplete = tConditionFactorySingleton::Instance().RegisterNewClass<MonitoredIntentComplete>("MonitoredIntentComplete");

} // namespace Behaviours
} // namespace Sk8
