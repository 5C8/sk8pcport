// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI teleport move: moves an AI skater to a given transform.

#ifndef AI_SKATER_MOVES_TELEPORTMOVE_H
#define AI_SKATER_MOVES_TELEPORTMOVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/skater/move.h"

namespace Sk8 {
namespace AI {

class AIController;

/// AI move that teleports the skater to mTeleportMatrix (its constructor is never called in the binary).
class TeleportMove : public Move
{
    rw::math::vpu::Matrix44Affine mTeleportMatrix;
    static AIProcessID mAIProcessID;

public:
    // 0x827FB158
    virtual const char *GetName()
    {
        return "Teleport";
    }

    void SetTeleportMatrix(const rw::math::vpu::Matrix44Affine &teleportMatrix);

protected:
    virtual void Begin();

    virtual bool OnUpdate(const float dT);

private:
    TeleportMove(AIController *controller);

public:
    // 0x827FB168
    virtual AIProcessID GetID() const
    {
        return mAIProcessID;
    }

    static AIProcessID GetIDStatic();
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_MOVES_TELEPORTMOVE_H
