// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::TransferableUtils: helpers of the transferable behaviour plugins.

#include "transferableutils.h"

#include "interfaces/ibehavioursink.h"
#include "interfaces/ibehavioursource.h"
#include "state/statecontext.h"

namespace BehaviourGraph {
namespace TransferableUtils {

/**
  \brief Leaves the behaviour plugin a state graph context runs: when the context has a behaviour
         sink, takes the sink off its behaviour source (when there is one) and asks it to remove
         the plugin once the state graph update is over.
  \param context  The context of the plugin's state graph.
*/
// 0x82FE8140
void ExitBehaviourPlugin(StateGraph::Context &context)
{
    Sk8::LivingWorld::IBehaviourSink *sink = context.GetBehaviourSink();
    if (sink != NULL)
    {
        Sk8::LivingWorld::IBehaviourSource *source = context.GetBehaviourSource();
        if (source != NULL)
            source->RemoveBehaviourSink(*sink);
        sink->RequestBehaviourPluginRemovalDuringStateGraphUpdate();
    }
}

} // namespace TransferableUtils
} // namespace BehaviourGraph
