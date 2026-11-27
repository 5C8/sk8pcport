// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ActionGraph, the IActionGraph implementation: an entity's action state graph and the intents it produces.

#ifndef ENTITY_ACTIONGRAPH_H
#define ENTITY_ACTIONGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iactiongraph.h"
#include "intents.h"
#include "state/StateCommon.h"

namespace Sk8 {

class Entity;

} // namespace Sk8

namespace StateGraph {

class HierarchicalController;

} // namespace StateGraph

namespace Sk8 {

/// An entity's action graph: owns the hierarchical state graph controller that runs it and the intents it
/// produces each frame.
class ActionGraph : public IActionGraph
{
    StateGraph::HierarchicalController *mController;
    Intents mActionGraphIntents;

public:
    ActionGraph(Entity *pEntity, StateGraph::eDebugLevel dbgLevel, StateGraph::eDebugFlushWhen dbgFlushWhen);

    virtual ~ActionGraph();

    // Members in source order (PDB lines 25, 26, 41, 47, 53); the vtable order comes from IActionGraph.
    // 0x82A4D480
    virtual StateGraph::HierarchicalController *GetController()
    {
        return mController;
    }

    // 0x82A4D490
    virtual const StateGraph::HierarchicalController *GetController() const
    {
        return mController;
    }

    // 0x82A4D4A0
    virtual const Intents &GetActionGraphIntents() const
    {
        return mActionGraphIntents;
    }

    // 0x82A4D4B0
    virtual Intents &GetActionGraphIntents()
    {
        return mActionGraphIntents;
    }

    /**
      \brief Clears the intents.
    */
    // 0x82A4D4C0
    virtual void Reset()
    {
        mActionGraphIntents.clear();
    }
};

} // namespace Sk8

#endif // ENTITY_ACTIONGRAPH_H
