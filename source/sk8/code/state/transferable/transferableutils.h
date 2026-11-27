// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::TransferableUtils: helpers of the transferable behaviours.

#ifndef STATE_TRANSFERABLE_TRANSFERABLEUTILS_H
#define STATE_TRANSFERABLE_TRANSFERABLEUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "state/transferable/transferablebehaviourfactory.h"
namespace StateGraph {

class Context;

} // namespace StateGraph

namespace BehaviourGraph {
namespace TransferableUtils {

// Exits the behaviour plugin of a state context: when the context has a behaviour sink, removes it from the behaviour
// source (if there is one) and releases it.
void ExitBehaviourPlugin(StateGraph::Context &context);

} // namespace TransferableUtils
} // namespace BehaviourGraph

#endif // STATE_TRANSFERABLE_TRANSFERABLEUTILS_H
