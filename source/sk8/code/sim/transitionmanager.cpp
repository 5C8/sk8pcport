// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::TransitionManager: the transitions between game states (entering and leaving the game,
/// teleports, load screens), with the "Transition" console commands that start and end one.

#include "transitionmanager.h"

#include "sim.h"
#include "be/bestates/bestate_manager.h"
#include "challenge/sk8challengesystem.h"
#include "generated/eventsys/messages/cmsgpresentationtransitioncomplete.h"
#include "generated/eventsys/messages/cmsgpresentationtransitionstart.h"
#include "generated/eventsys/messages/cmsgtransitionbegincomplete.h"
#include "generated/eventsys/messages/cmsgtransitionendcomplete.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"

/// The console commands: Transition/BeginTransition starts an enter game transition,
/// Transition/EndTransition ends it.
#line 14
static cVarCallbackRef __BeginTransition("Transition", "BeginTransition", "Begin Transition", BeginTransition, NULL);
#line 16
static cVarCallbackRef __EndTransition("Transition", "EndTransition", "End Transition", EndTransition, NULL);

/**
  \brief The BeginTransition console command: starts an enter game transition.
*/
// 0x82FCE830
void BeginTransition(void *formal)
#line 19
{
    Sk8::TheSimulation::Get().GetTransitionManager().BeginTransition(Sk8::TRANSITION_TYPE_ENTER_GAME, Sk8::TRANSITION_END_PARAM_NORMAL);
}

/**
  \brief The EndTransition console command: ends the transition.
*/
// 0x82FCCFB0
void EndTransition(void *formal)
#line 24
{
    Sk8::TheSimulation::Get().GetTransitionManager().EndTransition();
}

namespace Sk8 {

/**
  \brief Not in a transition.
*/
// 0x82FC4A48
TransitionManager::TransitionManager()
    : mIsInTransition(false),
      mIsLoadingTransitionFinished(true),
      RequiredReleaseCount(0)
#line 32
{
}

/**
  \brief Drops the presentation's transition handler (with the handle).
*/
// 0x82FC4A70
TransitionManager::~TransitionManager()
#line 37
{
}

/**
  \brief Subscribes to cMsgPresentationTransitionComplete on the simulation queue.
*/
// 0x82FCD060
void TransitionManager::Init()
#line 42
{
    mHandlePresentationTransitionComplete = TheSimulation::Get().GetBroadcaster().AddHandler(this, &TransitionManager::ReceivePresentationTransitionCompleteMsg, 0);
}

// 0x82FC2F08
void TransitionManager::Purge()
#line 47
{
}

// 0x82FC2F10
void TransitionManager::Reset()
#line 52
{
}

// 0x82FC2F18
void TransitionManager::Update()
#line 57
{
}

// 0x82FC2F20
bool TransitionManager::IsInTransition()
#line 61
{
    return mIsInTransition;
}

// 0x82FC2F30
eTransitionType TransitionManager::GetTransitionType()
#line 66
{
    return mTransitionType;
}

// 0x82FC2F40
bool TransitionManager::IsLoadingTransitionFinished()
#line 71
{
    return mIsLoadingTransitionFinished;
}

/**
  \brief Starts a transition, unless one runs: entering or leaving the game and teleports fade
         to white; load screens (after the NIS HUD state for an NIS load screen) send the flow
         manager the loading message and wait for LoadScreenComplete. Either way the transition
         needs one more EndTransition (two with an external release; none to only activate).
  \param transitionType  The transition (TRANSITION_TYPE_NONE does nothing).
  \param endParam        How many EndTransition calls end it.
*/
// 0x82FCDEC8
void TransitionManager::BeginTransition(eTransitionType transitionType, eTransitionEndParam endParam)
#line 77
{
    if (transitionType == TRANSITION_TYPE_NONE)
    {
        return;
    }

    if (!mIsInTransition)
    {
        mTransitionType = transitionType;
        mIsInTransition = true;
        mIsLoadingTransitionFinished = true;

        switch (transitionType)
        {
        case TRANSITION_TYPE_ENTER_GAME:
        case TRANSITION_TYPE_LEAVE_GAME:
        case TRANSITION_TYPE_TELEPORT:
            RunTransition(VISUAL_TRANSITION_TYPE_WHITE_FADE, VISUAL_TRANSITION_DIRECTION_IN);
            break;
        case TRANSITION_TYPE_LOADSCREEN:
            SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_TransitionManagerLoading());
            mIsLoadingTransitionFinished = false;
            break;
        case TRANSITION_TYPE_NISLOADSCREEN:
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_NIS);
            SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_TransitionManagerLoading());
            mIsLoadingTransitionFinished = false;
            break;
        default:
            break;
        }
    }

    switch (endParam)
    {
    case TRANSITION_END_PARAM_NORMAL:
        ++RequiredReleaseCount;
        break;
    case TRANSITION_END_PARAM_EXTERNALRELEASE:
        RequiredReleaseCount += 2;
        break;
    case TRANSITION_END_PARAM_ACTIVATEONLY:
        break;
    default:
#line 143
        XCORE_ASSERT(0);
        break;
    }
}

/**
  \brief Releases the transition once; the last release fades back in from white, or marks a
         load screen transition finished (LoadScreenComplete ends it).
*/
// 0x82FCC7A8
void TransitionManager::EndTransition()
#line 151
{
    if (!mIsInTransition)
    {
        return;
    }

    RequiredReleaseCount = (RequiredReleaseCount != 0) ? RequiredReleaseCount - 1 : 0;
    if (RequiredReleaseCount != 0)
    {
        return;
    }

    switch (mTransitionType)
    {
    case TRANSITION_TYPE_ENTER_GAME:
    case TRANSITION_TYPE_LEAVE_GAME:
    case TRANSITION_TYPE_TELEPORT:
        RunTransition(VISUAL_TRANSITION_TYPE_WHITE_FADE, VISUAL_TRANSITION_DIRECTION_OUT);
        break;
    case TRANSITION_TYPE_LOADSCREEN:
    case TRANSITION_TYPE_NISLOADSCREEN:
        mIsLoadingTransitionFinished = true;
        break;
    default:
        break;
    }
}

/**
  \brief The load screen is done: ends a load screen transition (telling the challenges with
         cMsgTransitionEndComplete) and marks the loading finished.
*/
// 0x82FCA038
void TransitionManager::LoadScreenComplete()
#line 188
{
    if (mIsInTransition)
    {
        if (mTransitionType == TRANSITION_TYPE_LOADSCREEN || mTransitionType == TRANSITION_TYPE_NISLOADSCREEN)
        {
            mIsInTransition = false;
            cMsgTransitionEndComplete msg;
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        }

        mIsLoadingTransitionFinished = true;
    }
}

/**
  \brief Asks the presentation to run a visual transition.
  \param visualTransitionType       The visual transition.
  \param visualTransitionDirection  In (start) or out (end).
*/
// 0x82FCA0F8
void TransitionManager::RunTransition(eVisualTransitionType visualTransitionType, eVisualTransitionDirection visualTransitionDirection)
#line 213
{
    mIsInTransition = true;
    cMsgPresentationTransitionStart msg(visualTransitionType, visualTransitionDirection);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}

/**
  \brief cMsgPresentationTransitionComplete: the fade in finished (the challenges get
         cMsgTransitionBeginComplete), or the fade out did and the transition ends
         (cMsgTransitionEndComplete).
  \param msg  The finished visual transition.
*/
// 0x82FCA1B8
void TransitionManager::ReceivePresentationTransitionCompleteMsg(const cMsgPresentationTransitionComplete &msg)
#line 221
{
    switch (msg.GetVisualTransitionDirection())
    {
    case VISUAL_TRANSITION_DIRECTION_IN:
    {
        cMsgTransitionBeginComplete beginCompleteMsg;
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(beginCompleteMsg);
        break;
    }
    case VISUAL_TRANSITION_DIRECTION_OUT:
    {
        mIsInTransition = false;
        cMsgTransitionEndComplete endCompleteMsg;
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(endCompleteMsg);
        break;
    }
    default:
        break;
    }
}

} // namespace Sk8
