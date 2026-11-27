// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengeScoringSystem: the trick line timer of challenge scoring.

#include "challengescoringsystem.h"

#include "challenge/sk8challengesystem.h"
#include "generated/eventsys/messages/cmsgtrickcomplete.h"
#include "physics/phystypes.h"

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

/**
  \brief Creates the scoring system with a stopped line timer; each trick extends the line by 3 seconds.
*/
// 0x829EABA8
ChallengeScoringSystem::ChallengeScoringSystem()
    : mExtendTime(3.0f)
    , handleAdded(false)
    , lineTimerRunning(false)
{
}

/**
  \brief Registers the trick complete handler on the challenge broadcaster, the first time only.
*/
// 0x829FE780
void ChallengeScoringSystem::Update()
{
    if (!handleAdded)
    {
        mTrickCompletedHandle = SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().AddHandler(this, &ChallengeScoringSystem::ReceiveTrickCompleteMsg, 0);
        handleAdded = true;
    }
}

/**
  \brief Starts the line timer.
  \param time  The line time in seconds.
*/
// 0x829E6F38
void ChallengeScoringSystem::StartLineTimer(float time)
{
    lineTimerRunning = true;
    mLineTimer.SetTimer(time);
}

/**
  \brief Adds mExtendTime seconds to the line timer.
*/
// 0x829E6F60
void ChallengeScoringSystem::ExtendLineTimer()
{
    mLineTimer.SetTimer(mLineTimer.GetTimerTicks() * kUpdateTime + mExtendTime);
}

/**
  \brief A completed trick extends the line timer while it runs.
  \param msg  The trick complete message.
*/
// 0x829E6FB0
void ChallengeScoringSystem::ReceiveTrickCompleteMsg(const cMsgTrickComplete &msg)
{
    if (mLineTimer.GetTimerTicks() > 0)
        ExtendLineTimer();
}

} // namespace Challenge
} // namespace Sk8
