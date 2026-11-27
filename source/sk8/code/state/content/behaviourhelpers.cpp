// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers of the state graph behaviours: animation-tag overrides of behaviour parameters.

#include "behaviourhelpers.h"

#include "interfaces/ianiminfo.h"
#include "state/statecontext.h"

#include <string.h>

namespace Sk8 {
namespace Behaviours {
namespace BehaviourHelpers {

/**
  \brief Resolves a behaviour parameter that the current animation may override through a number tag.
  \param context  The state graph context; its entity's Anim::IAnimInfo answers the tag.
  \param value    The behaviour's own value.
  \param tag      Name of the animation info overriding value; empty for none.
  \return         The animation's value for tag, or value when there is no tag or no animation info.
*/
// 0x82FE9310
float ResolveAnimNumberTagOverride(const StateGraph::Context &context, float value, const char *tag)
{
    bool overridden = false;
    float overrideValue = 0.0f;

    if (strlen(tag) != 0)
    {
        const Anim::IAnimInfo *animInfo;
        if (context.GetEntity()->QueryInterface(&animInfo))
        {
            overrideValue = animInfo->GetAnimInfoWithSpecialTags(tag);
            overridden = true;
        }
    }

    if (overridden)
        return overrideValue;
    else
        return value;
}

} // namespace BehaviourHelpers
} // namespace Behaviours
} // namespace Sk8
