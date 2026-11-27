// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::TransferableBehaviour, a behaviour that a behaviour source hands to the entities near it.

#ifndef STATE_TRANSFERABLE_TRANSFERABLEBEHAVIOUR_H
#define STATE_TRANSFERABLE_TRANSFERABLEBEHAVIOUR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "nodebase.h"
#include "EASTL/string.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"

class IAttributeMap;
namespace StateGraph {

class HierarchicalController;

} // namespace StateGraph

namespace Sk8 {
namespace LivingWorld {

class IBehaviourSource;

} // namespace LivingWorld
} // namespace Sk8

namespace BehaviourGraph {

/// A behaviour graph node holding a behaviour (a HierarchicalController loaded from its behaviour file) that
/// a behaviour source (Sk8::LivingWorld::IBehaviourSource) offers to behaviour sinks within its radius.
class TransferableBehaviour : public NodeBase
{
    rw::math::vpu::VecFloat mRadius;
    eastl::basic_string<char,eastl::allocator> mszBehaviourFileName;
    StateGraph::HierarchicalController *mpBehaviour;

    TransferableBehaviour(const TransferableBehaviour &other);

public:
    TransferableBehaviour(NodeBase *parent, IAttributeMap &attr);

    virtual ~TransferableBehaviour();

    bool operator==(const TransferableBehaviour &rhs);

    void SetBehaviourSource(Sk8::LivingWorld::IBehaviourSource *pSource);

    Sk8::LivingWorld::IBehaviourSource *GetBehaviourSource();

    TransferableBehaviour *Copy();

    // 0x82AC7C18
    const rw::math::vpu::VecFloat &GetRadius() const
    {
        return mRadius;
    }

    StateGraph::HierarchicalController *GetController();

    virtual void Process();
};

} // namespace BehaviourGraph

#endif // STATE_TRANSFERABLE_TRANSFERABLEBEHAVIOUR_H
