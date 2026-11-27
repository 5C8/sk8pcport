// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::TransitionHook: code run when its transition is taken (OnTransition).

#include "statetransitionhook.h"

#include "statetransition.h"

namespace StateGraph {

/**
  \brief Adds the hook to its transition.
  \param parent  The transition (asserted).
  \param attr    The definition's attributes.
*/
// 0x82FFAB48
TransitionHook::TransitionHook(Transition *parent, IAttributeMap &attr)
    : Base(parent, attr)
{
#line 11
    XCORE_ASSERT(parent);
    parent->AddTransitionHook(this);
}

} // namespace StateGraph
