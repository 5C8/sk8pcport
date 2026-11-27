// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph conditions on a pedestrian's collision state, registered with the condition factory.
#include "interfaces/ipedestrian.h"
#include "livingworld/collision/livingworldcollision.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "scaffold/util/singletonholder.h"
#include "state/statecontext.h"
#include "state/stateexpressionoperator.h"
#include "state/statefactory.h"

namespace Sk8 {
namespace Behaviours {

// The members are defined in the classes (the linker map flags them inline). The context entity is taken
// to be a pedestrian without a check, except in IsPedestrianColliding, which queries it.

/// Condition "IsPedRequiredToBeginColliding": the pedestrian's collision says it has to begin colliding.
class IsPedRequiredToBeginColliding : public StateGraph::Condition
{
public:
    // 0x82B73DD8
#line 18
    IsPedRequiredToBeginColliding(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B73E28
#line 21
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pPed = static_cast<const Pedestrian *>(context.GetEntity());

        XCORE_ASSERT(pPed->GetLivingWorldCollision() != 0);
        return pPed->GetLivingWorldCollision()->IsRequiredToBeginColliding();
    }
};

/// Condition "IsCollisionWithLocalSkater": the pedestrian's last collision was with the local player.
class IsCollisionWithLocalSkater : public StateGraph::Condition
{
public:
    // 0x82B73EA0
#line 37
    IsCollisionWithLocalSkater(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B73EF0
#line 40
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pPed = static_cast<const Pedestrian *>(context.GetEntity());

        XCORE_ASSERT(pPed->GetLivingWorldCollision() != 0);
        return pPed->GetAIStateStorage().mEntityCollisionData.mbColliderIsLocalPlayer;
    }
};

/// Condition "IsCollisionWithActor": the pedestrian's last collision was with an actor.
class IsCollisionWithActor : public StateGraph::Condition
{
public:
    // 0x82B73F68
#line 56
    IsCollisionWithActor(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B73FB8
#line 59
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pPed = static_cast<const Pedestrian *>(context.GetEntity());

        XCORE_ASSERT(pPed->GetLivingWorldCollision() != 0);
        return pPed->GetAIStateStorage().mEntityCollisionData.mbColliderIsActor;
    }
};

/// Condition "IsPedestrianColliding": the pedestrian's collision is colliding.
class IsPedestrianColliding : public StateGraph::Condition
{
public:
    // 0x82B74030
#line 79
    IsPedestrianColliding(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B94540
#line 82
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pedestrian != 0);
        const LivingWorld::cLivingWorldCollision *collisionObject = pedestrian->GetLivingWorldCollision();
        XCORE_ASSERT(collisionObject != 0);
        return collisionObject->IsColliding();
    }
};

/// The condition factory the conditions register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// 0x8416C508
#line 93
static bool RegisteredIsPedRequiredToBeginColliding = tConditionFactorySingleton::Instance().RegisterNewClass<IsPedRequiredToBeginColliding>("IsPedRequiredToBeginColliding");
static bool RegisteredIsPedestrianColliding = tConditionFactorySingleton::Instance().RegisterNewClass<IsPedestrianColliding>("IsPedestrianColliding"); // 0x8416C558
static bool RegisteredIsCollisionWithLocalSkater = tConditionFactorySingleton::Instance().RegisterNewClass<IsCollisionWithLocalSkater>("IsCollisionWithLocalSkater"); // 0x8416C5A8
static bool RegisteredIsCollisionWithActor = tConditionFactorySingleton::Instance().RegisterNewClass<IsCollisionWithActor>("IsCollisionWithActor"); // 0x8416C5F8

} // namespace Behaviours
} // namespace Sk8
