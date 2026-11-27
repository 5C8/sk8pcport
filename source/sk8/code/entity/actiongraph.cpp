// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ActionGraph: creates and destroys the hierarchical controller of an entity's action graph.

#include "actiongraph.h"

#include "Entity.h"
#include "state/statecontext.h"
#include "state/statehierarchicalcontroller.h"

namespace Sk8 {

/**
  \brief Registers the interface with the entity and creates the hierarchical controller for it.
  \param pEntity       The entity the graph runs for (its context entity).
  \param dbgLevel      Debug level of the controller.
  \param dbgFlushWhen  When the controller flushes its debug buffer.
*/
// 0x82A5B5A8
ActionGraph::ActionGraph(Entity *pEntity, StateGraph::eDebugLevel dbgLevel, StateGraph::eDebugFlushWhen dbgFlushWhen)
    : IActionGraph(pEntity)
    , mController(NULL)
{
    StateGraph::Context context(pEntity);
    mController = new StateGraph::HierarchicalController(context, dbgLevel, dbgFlushWhen);
}

/**
  \brief Destroys the hierarchical controller.
*/
// 0x82A4D3E8
ActionGraph::~ActionGraph()
{
    delete mController;
}

} // namespace Sk8
