// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers of the state graph behaviours.

#ifndef STATE_CONTENT_BEHAVIOURHELPERS_H
#define STATE_CONTENT_BEHAVIOURHELPERS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace StateGraph {

class Context;

} // namespace StateGraph

namespace Sk8 {
namespace Behaviours {
namespace BehaviourHelpers {

// A non-empty tag looks up the number the current animation (Anim::IAnimInfo of the context) holds under that
// name; it overrides the behaviour's own value, which is returned when there is no tag or no animation info.
float ResolveAnimNumberTagOverride(const StateGraph::Context &context, float value, const char *tag);

} // namespace BehaviourHelpers
} // namespace Behaviours
} // namespace Sk8

#endif // STATE_CONTENT_BEHAVIOURHELPERS_H
