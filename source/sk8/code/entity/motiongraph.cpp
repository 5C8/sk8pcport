// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::MotionGraph: creates and destroys the hierarchical controller of an entity's motion graph.

#include "motiongraph.h"

#include "Entity.h"
#include "state/statecontext.h"
#include "state/statehierarchicalcontroller.h"

namespace Sk8 {

/**
  \brief Registers the interface with the entity and creates the hierarchical controller for it; the
         transition override starts as the default transition.
  \param pEntity       The entity the graph runs for (its context entity).
  \param dbgLevel      Debug level of the controller.
  \param dbgFlushWhen  When the controller flushes its debug buffer.
*/
// 0x82A5AE98
MotionGraph::MotionGraph(Entity *pEntity, StateGraph::eDebugLevel dbgLevel, StateGraph::eDebugFlushWhen dbgFlushWhen)
    : IMotionGraph(pEntity)
    , mController(NULL)
{
    StateGraph::Context context(pEntity);
    mController = new StateGraph::HierarchicalController(context, dbgLevel, dbgFlushWhen);
}

/**
  \brief Destroys the hierarchical controller.
*/
// 0x82A50528
MotionGraph::~MotionGraph()
{
    delete mController;
}

} // namespace Sk8
