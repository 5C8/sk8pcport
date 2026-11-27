// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The base of the AI moves: short AI processes on an AI controller's move stack that drive the
/// skater's action graph intents.

#ifndef AI_SKATER_MOVE_H
#define AI_SKATER_MOVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aiprocess.h"
#include "ai/pathcontroller.h"
#include "ai/skater/aicontroller.h"

namespace Sk8 {
namespace AI {

class AIController;
struct AIOut;

} // namespace AI

class Intents;

namespace AI {

/// Base of the AI moves (FollowPathMove, StopMove, TeleportMove): an AI process pushed on the
/// controller's move stack that also writes the skater's action graph intents.
class Move : public AIProcess
{
    bool mHasBegun;

public:
    // 0x827F7B88
    Move(AIController *controller)
    : AIProcess(controller)
    , mHasBegun(false)
    {
    }

    // 0x827F7BB0
    void UpdateActionGraphIntent(Sk8::Intents *intents, AIOut *aiOut)
    {
        OnUpdateActionGraphIntent(intents, aiOut);
    }

    // 0x82829EC0
    virtual void Begin()
    {
        // A new move restarts path following (PathController::ExternalReset, inlined in the binary).
        mAIController->GetPathController()->ExternalReset();
        OnBegin();
        mHasBegun = true;
    }

    // 0x827F7BC8
    bool HasBegun() const
    {
        return mHasBegun;
    }

protected:
    // 0x827F7BD8
    virtual void OnUpdateActionGraphIntent(Sk8::Intents *intent, AIOut *aiOut)
    {
    }
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_MOVE_H
