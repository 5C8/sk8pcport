// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIGraph: creates and destroys the hierarchical controller of an entity's AI graph.

#include "aigraph.h"

#include "Entity.h"
#include "state/statecontext.h"
#include "state/statehierarchicalcontroller.h"

namespace Sk8 {

/**
  \brief Registers the interface with the entity and creates the hierarchical controller for it (no debug output).
  \param pEntity  The entity the graph runs for (its context entity).
*/
// 0x82A3BCC0
AIGraph::AIGraph(Entity *pEntity)
    : IAIGraph(pEntity)
{
    StateGraph::Context context(pEntity);
    mpHierarchicalController = new StateGraph::HierarchicalController(context, StateGraph::DEBUG_NONE, StateGraph::DEBUG_NO_BUFFER);
}

/**
  \brief Destroys the hierarchical controller.
*/
// 0x82A3BD80
AIGraph::~AIGraph()
{
    delete mpHierarchicalController;
}

/**
  \brief Returns the hierarchical controller that runs the graph.
*/
// 0x82A3BE08
StateGraph::HierarchicalController *AIGraph::GetHierarchicalController()
{
    return mpHierarchicalController;
}

} // namespace Sk8
