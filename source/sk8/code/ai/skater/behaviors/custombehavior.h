// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI custom behavior: moves pushed and popped directly by its user.

#ifndef AI_SKATER_BEHAVIORS_CUSTOMBEHAVIOR_H
#define AI_SKATER_BEHAVIORS_CUSTOMBEHAVIOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/skater/behavior.h"
#include "ai/skater/moves/stopmove.h"
#include "ai/skater/skaterprofile.h"
namespace Sk8 {
namespace AI {

class AIController;
class Move;

/// The AI behavior with no logic of its own: its user pushes and pops the moves (e.g. a StopMove).
class CustomBehavior : public Behavior
{
    static AIProcessID mAIProcessID;

public:
    // 0x827FA9F0
    virtual const char *GetName()
    {
        return "Custom";
    }

    Move *PushMove(Move *move);

    // 0x829B5418: Sk8::AI::CustomBehavior::PushMove<Sk8::AI::StopMove>
    template <class MoveType>
    Move *PushMove()
    {
        return DoPushMove<MoveType>();
    }

    // 0x829B3A18
    void PopMove()
    {
        DoPopMove();
    }

    Move *GetCurrentMove();

    void ClearMoveStack();

private:
    // Created only by AIController::SetBehavior (the constructor is private in the binary, ??0...@AAA@);
    // the friend declaration is not in the PDB.
    friend class AIController;
    CustomBehavior(AIController *controller);

public:
    // 0x827FAA00
    virtual AIProcessID GetID() const
    {
        return mAIProcessID;
    }

    static AIProcessID GetIDStatic();
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_BEHAVIORS_CUSTOMBEHAVIOR_H
