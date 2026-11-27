// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph conditions on what a photographer pedestrian is doing, registered with the condition factory.
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "scaffold/util/singletonholder.h"
#include "state/statecontext.h"
#include "state/stateexpressionoperator.h"
#include "state/statefactory.h"

namespace Sk8 {
namespace Behaviours {

/// Condition "IsPhotographerTakingPictures": the photographer's state storage says it is taking pictures.
class IsPhotographerTakingPictures : public StateGraph::Condition
{
public:
    // 0x82B79330
#line 17
    IsPhotographerTakingPictures(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA3DC8
#line 20
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *photographer = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(photographer != 0);
        return photographer->GetAIStateStorage().mPhotographerTakingPictures;
    }
};

/// Condition "IsPhotographerReviewingPictures": the photographer's state storage says it is reviewing its pictures.
class IsPhotographerReviewingPictures : public StateGraph::Condition
{
public:
    // 0x82B79388
#line 36
    IsPhotographerReviewingPictures(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BA3E90
#line 39
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Pedestrian *photographer = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(photographer != 0);
        return photographer->GetAIStateStorage().mPhotographerReviewingPictures;
    }
};

/// The condition factory the conditions register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// 0x8416FC88
#line 48
static bool RegisteredIsPhotographerTakingPictures = tConditionFactorySingleton::Instance().RegisterNewClass<IsPhotographerTakingPictures>("IsPhotographerTakingPictures");
static bool RegisteredIsPhotographerReviewingPictures = tConditionFactorySingleton::Instance().RegisterNewClass<IsPhotographerReviewingPictures>("IsPhotographerReviewingPictures"); // 0x8416FCD8

} // namespace Behaviours
} // namespace Sk8
