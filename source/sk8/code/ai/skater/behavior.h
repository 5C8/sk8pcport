// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Base class of the AI skater behaviors: AI processes that drive the controller's move stack.

#ifndef AI_SKATER_BEHAVIOR_H
#define AI_SKATER_BEHAVIOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aiprocess.h"
#include "singletons/theaiskatermanager.h"
namespace Sk8 {
namespace AI {

class AIController;
class Move;

/// Base class of an AI skater behavior (8 bytes; e.g. FollowPathBehavior): an AI process that pushes
/// and pops moves on its controller's move stack.
class Behavior : public AIProcess
{
public:
    // 0x827F53E0
    Behavior(AIController *controller)
        : AIProcess(controller)
    {
    }

protected:
    virtual void OnBegin();

    template <class MoveType>
    Move *DoPushMove();

    void DoPopMove();

    Move *DoGetCurrentMove();

    const Move *DoGetCurrentMove() const;

    void DoClearMoveStack();
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_BEHAVIOR_H
