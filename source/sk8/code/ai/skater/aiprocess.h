// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI process base class (behaviors and moves) and the process type ID.

#ifndef AI_SKATER_AIPROCESS_H
#define AI_SKATER_AIPROCESS_H

#if defined _MSC_VER
    #pragma once
#endif
#include "ai/skater/aiskatermanager.h"
#include "be/be_players.h"
namespace Sk8 {
namespace AI {

class AIController;

/// Identifies an AI process type: each type's static ID takes the next index when it is constructed.
class AIProcessID
{
    int mIndex;
    static int mNextIndex;

public:
    // 0x827F52E0
    AIProcessID()
    : mIndex(AIProcessID::mNextIndex++)
    {
    }

    // 0x827F5308
    bool operator==(const AIProcessID &rhs) const
    {
        return mIndex == rhs.mIndex;
    }
};

/// The base of the AI behaviors and moves: begins, updates and ends for an AI controller.
class AIProcess
{
protected:
    AIController *mAIController;

public:
    // 0x827F5328
    AIProcess(AIController *controller)
    : mAIController(controller)
    {
    }

    // 0x827F5348
    virtual ~AIProcess()
    {
    }

    virtual const char *GetName() = 0;

    virtual AIProcessID GetID() const = 0;

    void Begin();

    void End();

    bool Update(const float dT);

protected:
    // 0x827F5360
    virtual void OnBegin()
    {
    }

    // 0x827F5368
    virtual void OnEnd()
    {
    }

    // 0x827F5370
    virtual bool OnUpdate(const float dT)
    {
        return false;
    }
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_AIPROCESS_H
