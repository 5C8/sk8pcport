// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI stop move: brakes an AI skater to a halt.

#ifndef AI_SKATER_MOVES_STOPMOVE_H
#define AI_SKATER_MOVES_STOPMOVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/skater/move.h"

namespace Sk8 {
namespace AI {

class AIController;
struct AIOut;

} // namespace AI

class Intents;

namespace AI {

/// AI move that brakes the skater to a stop (pushed by AIController::PushMove<StopMove>).
class StopMove : public Move
{
    rw::math::vpu::Matrix44Affine mDeckTransform;
    float mBrakingAmount;
    static AIProcessID mAIProcessID;

public:
    // 0x82808C30
    virtual const char *GetName()
    {
        return "Stop";
    }

    void SetBrakingAmount(const float amount);

protected:
    virtual void OnBegin();

    virtual bool OnUpdate(const float dT);

    virtual void OnUpdateActionGraphIntent(Sk8::Intents *intents, AIOut *aiOut);

private:
    // Created only by AIController::PushMove<StopMove> (the constructor is private in the binary,
    // ??0...@AAA@); the friend declaration is not in the PDB.
    friend class AIController;
    StopMove(AIController *controller);

    void Reset();

public:
    // 0x82808C40
    virtual AIProcessID GetID() const
    {
        return mAIProcessID;
    }

    static AIProcessID GetIDStatic();
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_MOVES_STOPMOVE_H
