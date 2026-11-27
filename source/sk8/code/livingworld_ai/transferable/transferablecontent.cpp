// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world's transferable behaviours: named TransferableBehaviour types that behaviour sources
/// (props, gathering areas, waypoints) hand to pedestrians, registered with the TransferableBehaviour factory.

#include "livingworld/datatypes.h"
#include "scaffold/util/singletonholder.h"
#include "state/statefactory.h"
#include "state/transferable/transferablebehaviour.h"

namespace Sk8 {
namespace BehaviourGraph {
namespace TransferableBehaviours {

// The classes live only in this file (the binary's symbols put them in Sk8::BehaviourGraph, where an
// unqualified BehaviourGraph:: names this namespace, so the global one is written ::BehaviourGraph::).
// Their constructors were defined in the class bodies (the linker map flags them inline). None adds
// state or overrides anything: the type only names the behaviour a data file asks for.

/// Transferable behaviour "LookAt" (looking at the behaviour's source).
class LookAt : public ::BehaviourGraph::TransferableBehaviour, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8E5F8
    LookAt(::BehaviourGraph::NodeBase *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferableBehaviour(parent, attr)
    {
    }
};

/// Transferable behaviour "GatherBehaviourGeneric" (generic gathering-area behaviour).
class GatherBehaviourGeneric : public ::BehaviourGraph::TransferableBehaviour, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8E6A8
    GatherBehaviourGeneric(::BehaviourGraph::NodeBase *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferableBehaviour(parent, attr)
    {
    }
};

/// Transferable behaviour "SpectatorWaypointGeneric" (generic spectator waypoint behaviour).
class SpectatorWaypointGeneric : public ::BehaviourGraph::TransferableBehaviour, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8E758
    SpectatorWaypointGeneric(::BehaviourGraph::NodeBase *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferableBehaviour(parent, attr)
    {
    }
};

/// Transferable behaviour "ActorTrackerSpectate" (spectating an actor an ActorTracker follows).
class ActorTrackerSpectate : public ::BehaviourGraph::TransferableBehaviour, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8E808
    ActorTrackerSpectate(::BehaviourGraph::NodeBase *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferableBehaviour(parent, attr)
    {
    }
};

/// Transferable behaviour "Sit".
class Sit : public ::BehaviourGraph::TransferableBehaviour, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8E8B8
    Sit(::BehaviourGraph::NodeBase *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferableBehaviour(parent, attr)
    {
    }
};

/// The factory these behaviours register with.
typedef StateGraph::Factory< ::BehaviourGraph::TransferableBehaviour, ::BehaviourGraph::NodeBase> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;

// 0x84171FC8, 0x84172018, 0x84172068, 0x841720B8, 0x84172108: dynamic initializers
static bool RegisteredSit = tBehaviourFactorySingleton::Instance().RegisterNewClass<Sit>("Sit");
static bool RegisteredActorTrackerSpectate = tBehaviourFactorySingleton::Instance().RegisterNewClass<ActorTrackerSpectate>("ActorTrackerSpectate");
static bool RegisteredLookAt = tBehaviourFactorySingleton::Instance().RegisterNewClass<LookAt>("LookAt");
static bool RegisteredGatherBehaviourGeneric = tBehaviourFactorySingleton::Instance().RegisterNewClass<GatherBehaviourGeneric>("GatherBehaviourGeneric");
static bool RegisteredSpectatorWaypointGeneric = tBehaviourFactorySingleton::Instance().RegisterNewClass<SpectatorWaypointGeneric>("SpectatorWaypointGeneric");

} // namespace TransferableBehaviours
} // namespace BehaviourGraph
} // namespace Sk8
