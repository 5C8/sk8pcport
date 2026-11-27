// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI wander behavior.

#ifndef AI_SKATER_BEHAVIORS_WANDERBEHAVIOR_H
#define AI_SKATER_BEHAVIORS_WANDERBEHAVIOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/skater/behavior.h"

namespace Sk8 {
namespace AI {

class AIController;

/// The AI behavior that lets a skater wander the world (OnBegin/OnEnd set it up and take it down).
class WanderBehavior : public Behavior
{
    static AIProcessID mAIProcessID;

public:
    // 0x827FAA68
    virtual const char *GetName()
    {
        return "Wander";
    }

protected:
    virtual void OnBegin();

    virtual void OnEnd();

private:
    // Created only by AIController::SetBehavior (the constructor is private in the binary, ??0...@AAA@);
    // the friend declaration is not in the PDB.
    friend class AIController;
    WanderBehavior(AIController *controller);

public:
    // 0x827FAA78
    virtual AIProcessID GetID() const
    {
        return mAIProcessID;
    }

    static AIProcessID GetIDStatic();
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_BEHAVIORS_WANDERBEHAVIOR_H
