// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph behaviours that override a pedestrian's external collision and avoidance handling while their
/// state is active, registered with the behaviour factory.
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "livingworld_ai/state/plugin/pluginoverridedata.h"
#include "scaffold/util/singletonholder.h"
#include "state/statebehaviour.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/StateState.h"

namespace Sk8 {
namespace Behaviours {

// The classes are defined here with their members in the class bodies (the linker map flags them inline; no
// header of the original declares them).

/// Behaviour "OverridePluginCollision": sets the pedestrian's tPluginOverrideData::OverrideExternalCollision
/// on Begin and clears it on End.
class OverridePluginCollision : public StateGraph::Behaviour
{
public:
    // 0x82B73AF8
#line 19
    OverridePluginCollision(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B93FA0
#line 22
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B93FB0
#line 27
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->GetAIStateStorage().mPluginOverrideData.OverrideExternalCollision = true;
    }

    // 0x82B94078
#line 35
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->GetAIStateStorage().mPluginOverrideData.OverrideExternalCollision = false;
    }
};

/// Behaviour "OverridePluginAvoid": sets the pedestrian's tPluginOverrideData::OverrideExternalAvoid on Begin
/// and clears it on End.
class OverridePluginAvoid : public StateGraph::Behaviour
{
public:
    // 0x82B73B70
#line 50
    OverridePluginAvoid(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B94140
#line 53
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B94150
#line 58
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->GetAIStateStorage().mPluginOverrideData.OverrideExternalAvoid = true;
    }

    // 0x82B94218
#line 66
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->GetAIStateStorage().mPluginOverrideData.OverrideExternalAvoid = false;
    }
};

/// The behaviour factory the behaviours register with.
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;

// 0x8416C2D8
#line 75
static bool RegisteredOverridePluginCollision = tBehaviourFactorySingleton::Instance().RegisterNewClass<OverridePluginCollision>("OverridePluginCollision");
static bool RegisteredOverridePluginAvoid = tBehaviourFactorySingleton::Instance().RegisterNewClass<OverridePluginAvoid>("OverridePluginAvoid"); // 0x8416C328

} // namespace Behaviours
} // namespace Sk8
