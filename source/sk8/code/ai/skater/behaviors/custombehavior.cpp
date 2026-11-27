// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CustomBehavior: the AI behavior whose moves its user pushes and pops directly.

#include "custombehavior.h"

#include "ai/skater/aicontroller.h"

namespace Sk8 {
namespace AI {

// The next free AI process ID (each process class takes one when its mAIProcessID is initialized).
int AIProcessID::mNextIndex;
#line 9
AIProcessID CustomBehavior::mAIProcessID;

/**
    \brief Creates the behavior for a controller.
    \param controller  The AI controller the behavior runs on.
*/
// 0x827FA9D0
#line 11
CustomBehavior::CustomBehavior(AIController *controller)
: Behavior(controller)
{
}

} // namespace AI
} // namespace Sk8
