// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengeScoringSystem: the line timer of challenge scoring.

#ifndef CHALLENGE_SCORING_CHALLENGESCORINGSYSTEM_H
#define CHALLENGE_SCORING_CHALLENGESCORINGSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challenge/challengetimermanager.h"
#include "eventsys/runtime/hermes.h"

class cMsgTrickComplete;

namespace Sk8 {
namespace Challenge {

/// Times a trick line for challenge scoring: StartLineTimer starts the timer (60 ticks per second) and every
/// completed trick (cMsgTrickComplete, received through a Hermes handler that Update registers) extends a running
/// timer by mExtendTime seconds (3 by default).
class ChallengeScoringSystem
{
    ChallengeTimer mLineTimer;
    float mExtendTime;
    Hermes::SmartHandle mTrickCompletedHandle;
    bool handleAdded;
    bool lineTimerRunning;

public:
    ChallengeScoringSystem();

    ~ChallengeScoringSystem();

    void Update();

    void StartLineTimer(float time);

    void ExtendLineTimer();

    void SetExtendTime(float extendTime);

private:
    void ReceiveTrickCompleteMsg(const cMsgTrickComplete &msg);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_SCORING_CHALLENGESCORINGSYSTEM_H
