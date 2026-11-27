// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Behaviour: a state's behaviour, added to its parent state on construction.

#include "statebehaviour.h"

#include "StateState.h"

namespace StateGraph {

/**
  \brief Builds the behaviour and adds it to its parent state's behaviours (which hold a reference).
  \param parent  The state the behaviour runs in (asserted).
  \param attr    The definition's attributes.
*/
// 0x82FF9F70
Behaviour::Behaviour(State *parent, IAttributeMap &attr)
    : Base(parent, attr), mParentState(parent)
{
#line 12
    XCORE_ASSERT(mParentState);
    mParentState->AddBehaviour(this);
}

} // namespace StateGraph
