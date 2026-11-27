// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RaceBehavior: the AI behavior that races a skater along an AI path.

#include "racebehavior.h"

#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aicontroller.h"
#include "ai/skater/skaterprofile.h"
#include "ai/skater/moves/followpathmove.h"
#include "ai/skater/moves/stopmove.h"

namespace Sk8 {
namespace AI {
AIProcessID RaceBehavior::mAIProcessID;

/**
  \brief Creates the behavior for a controller, with no race state yet and the path manager's universal filter
         path as the single path to race.
  \param controller  The AI controller the behavior runs on.
*/
// 0x82819EA0
#line 17
RaceBehavior::RaceBehavior(AIController *controller)
: Behavior(controller)
{
    mRaceState = eRaceState_Invalid;
    mLapRace = false;
    mSingleFilter.SetPathID(Sk8::AIPath::ThePathManager::Get().GetUniversalFilterPathID());
    mCurrentFilter = NULL;
}

/**
  \brief Starts the behavior: clears the controller's moves (SetRaceState pushes the moves of each race state).
*/
// 0x82808A48
#line 26
void RaceBehavior::OnBegin()
{
    DoClearMoveStack();
}

/**
  \brief Updates the behavior: while racing, keeps the follow path move's filter and speed up to date.
  \param dT  Time step (unused).
  \return    True (the behavior keeps running).
*/
// 0x8281A010
#line 31
bool RaceBehavior::OnUpdate(const float dT)
{
    if (mRaceState == eRaceState_Racing)
        UpdateRacing();

    return true;
}

/**
  \brief Moves the race to another state and sets up its moves (nothing when the state does not change).
  \param state  The new race state.
*/
// 0x8283B118
#line 52
void RaceBehavior::SetRaceState(const RaceBehavior::RaceState state)
{
    if (state != mRaceState)
    {
        mRaceState = state;

        switch (state)
        {
        case eRaceState_StartLine:
            SetupStartLineState();
            break;

        case eRaceState_Racing:
            SetupRacingState();
            break;

        case eRaceState_Ended:
            SetupRaceEndedState();
            break;
        }
    }
}

/**
  \brief Stops the behavior: pops the current move.
*/
// 0x82808A58
#line 80
void RaceBehavior::OnEnd()
{
    DoPopMove();
}

/**
  \brief Waits at the start line: pushes a stop move.
*/
// 0x8283A710
#line 85
void RaceBehavior::SetupStartLineState()
{
    XCORE_ASSERT(mAIController);
    DoPushMove<StopMove>();
}

/**
  \brief Starts racing: replaces the stop move with a follow path move that branches at random.
*/
// 0x8283A780
#line 92
void RaceBehavior::SetupRacingState()
{
    XCORE_ASSERT(mAIController);
    DoPopMove();

    FollowPathMove *move = static_cast<FollowPathMove *>(DoPushMove<FollowPathMove>());

    // The binary reports this assert on line 100.
    XCORE_ASSERT(move);
    if (move != NULL)
        move->SetBranchMode(PathFollowing::eBranchMode_BranchRandom);
}

/**
  \brief Ends the race: replaces the follow path move with a stop move.
*/
// 0x8283A838
#line 110
void RaceBehavior::SetupRaceEndedState()
{
    XCORE_ASSERT(mAIController);
    DoPopMove();
    DoPushMove<StopMove>();
}

/**
  \brief While racing, hands the current filter and the skater profile's speed adjustment to the follow path
         move (when the current move is one).
*/
// 0x82808A68
#line 118
void RaceBehavior::UpdateRacing()
{
    Move *move = DoGetCurrentMove();

    if (move != NULL && move->GetID() == FollowPathMove::GetIDStatic())
    {
        FollowPathMove *followPathMove = static_cast<FollowPathMove *>(move);
        followPathMove->SetFilter(mCurrentFilter);
        followPathMove->SetSpeedAdjustment(mAIController->GetSkaterProfile()->GetSpeedAdjustment());
    }
}

/**
  \brief Sets the filter that chooses the paths to race.
  \param filter  The path filter.
*/
// 0x827FAAA8
#line 131
void RaceBehavior::SetFilter(const Sk8::AIPath::IFilter *filter)
{
    mCurrentFilter = filter;
}

/**
  \brief Races one path: the behavior's single filter, set to the path ID.
  \param id  The path ID.
*/
// 0x827FAAB8
#line 136
void RaceBehavior::SetPathID(const Sk8::AIPath::AIPathID &id)
{
    mSingleFilter.SetPathID(id);
    mCurrentFilter = &mSingleFilter;
}

} // namespace AI
} // namespace Sk8
