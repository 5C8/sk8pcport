// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutModule_MissionSystem: the mission system module of the physics output.

#ifndef PHYSICS_OUTPUT_MODULES_MISSIONSYSTEM_H
#define PHYSICS_OUTPUT_MODULES_MISSIONSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutmodule.h"
#include "score/trickpattern.h"

namespace Sk8 {

class Actor;

namespace Physics {

/// Module that feeds the challenge system from the skaters: for each skater in the update mask Update calls
/// GenerateScoringMessages and, for the local skater, counts push attempts (mPushedLastFrame,
/// mPushAttemptsSinceLastMessage) and sends a message about them to the challenge system's event broadcaster, then
/// waits for mPushMessageDelay (set to 60) to run out before the next one.
class PhysOutModule_MissionSystem : public IPhysOutModule
{
    int mPushMessageDelay;
    int mPushAttemptsSinceLastMessage;
    bool mPushedLastFrame;
    int mLastBonesBroken[7];

public:
    PhysOutModule_MissionSystem();

    virtual void Update(Sk8::SimulationFlags updateMask);
};

/// FixupInitialAirScorableIdForChallenges gives eScorableID_INVALID for a variation of the ollie in a single player SKATE
/// challenge and the scorable itself otherwise; GenerateScoringMessages sends the scoring messages of an actor's PhysOut to
/// the challenge system (wipeout, finished grind, finished air trick, broken bones; mLastBonesBroken remembers the broken
/// bones between calls).
Sk8::Score::EScorableID FixupInitialAirScorableIdForChallenges(Sk8::Score::EScorableID scorableId);

void GenerateScoringMessages(const Sk8::Actor *actor, int &mLastBonesBroken);

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_MISSIONSYSTEM_H
