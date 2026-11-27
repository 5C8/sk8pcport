// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::State: the game flow's state machine base (state functions, sub and branch states, transitions).

#include "FlowState.h"

#include "flowman.h"




static cVarBoolRef kbEnableFlowConsolePrint("FE", "kbEnableFlowConsolePrint", "Enable Flow ConsolePrint", true, NULL);

namespace Sk8 {
namespace Flow {

/**
  \brief Makes an idle state (no state function, no sub or branch state).
  \param flowManager  The flow manager that owns the state.
*/
// 0x82C1B188
State::State(Manager *flowManager)
    : mManager(flowManager),
      mStateFn(NULL),
      mExitRequested(false), mInTransition(false),
      mTimeInState(0),
      mSubState(NULL), mSubStateFn(NULL),
      mBranchState(NULL)
{
}

/** \brief Returns the flow's state of the given type. */
// 0x82C32CE0
State *State::GetState(StateType type)
{
    return mManager->mStates[type];
}

/** \brief Resets the state once it has no state function; true when it is done (mStateFn reset too). */
// 0x82C1B1D0
bool State::CheckForExit()
{
    if (mStateFn == NULL)
    {
        mStateFn = NULL;
        mSubState = NULL;
        mSubStateFn = NULL;
        mExitRequested = false;
        mBranchState = NULL;
        mTimeInState = 0;
        return true;
    }
    return false;
}

/** \brief Runs one tick of the state function; true when the state is done. */
// 0x82C1B218
bool State::Update()
{
    if (mStateFn != NULL)
    {
        // The tick is counted before the state function sees it.
        ++mTimeInState;
        (this->*mStateFn)(Event_Update);
    }
    return CheckForExit();
}

/** \brief Asks the state function to end (Event_RequestExit, sent once); true when the state is done. */
// 0x82C1B2C8
bool State::RequestExit()
{
    if (mStateFn != NULL && !mExitRequested)
    {
        // Remembered, so a running sub state hands the request on when it ends.
        mExitRequested = true;
        (this->*mStateFn)(Event_RequestExit);
    }
    return CheckForExit();
}

/** \brief State function while a sub state runs: drives the sub state, then hands control back to the waiting function. */
// 0x82C1B388
void State::SubStateUpdate(EventType event)
{
    XCORE_ASSERT(mSubState !=NULL);
    XCORE_ASSERT(mSubStateFn != NULL);

    switch (event)
    {
        case Event_Enter:
            // The transition entered the sub state already; the waiting state
            // function is entered here.
            (this->*mSubStateFn)(Event_Enter);
            break;

        case Event_SubstateExit:
            // Only sent by this function, to the waiting state function.
            XCORE_ASSERT(xFAIL);
            break;

        case Event_Update:
            // The sub state runs first. When it is done, the waiting state function becomes the
            // state function again and learns why: an exit request made meanwhile, or the sub
            // state's end. Otherwise the waiting function gets the update as well.
            if (mSubState->Update())
            {
                const bool exitRequested = mExitRequested;
                const StateFuncPtr waitingFn = mSubStateFn;

                mSubState = NULL;
                mSubStateFn = NULL;
                mStateFn = waitingFn;

                if (exitRequested)
                    (this->*waitingFn)(Event_RequestExit);
                else
                    (this->*waitingFn)(Event_SubstateExit);
            }
            else
            {
                (this->*mSubStateFn)(Event_Update);
            }
            break;

        case Event_RequestExit:
            // The request goes to the sub state. It may take more ticks to wind down: until it is
            // done, Event_Update keeps running it and hands the request on (mExitRequested). Once
            // it is done, the waiting state function is the state function again and gets the
            // request itself.
            if (mSubState->RequestExit())
            {
                const StateFuncPtr waitingFn = mSubStateFn;

                mSubState = NULL;
                mSubStateFn = NULL;
                mStateFn = waitingFn;
                (this->*waitingFn)(Event_RequestExit);
            }
            break;

        case Event_Exit:
            // Leaving the state while a sub state is set: the sub state must have ended
            // already (Update and RequestExit clear mSubState once it is done, so this means
            // it ended within the same transition); the waiting state function is left
            // with it.
            XCORE_ASSERT(mSubState && !mSubState->IsActive());
            (this->*mSubStateFn)(Event_Exit);
            break;
    }
}

/** \brief State function while a sub state and a branch state run side by side; the branch state is
    driven first. */
// 0x82C1B5E0
void State::BranchStateUpdate(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            // The transition entered both states already; the waiting function is entered here.
            (this->*mSubStateFn)(Event_Enter);
            break;

        case Event_SubstateExit:
            // Only sent by SubStateUpdate, to the waiting state function; a branch state
            // never ends that way.
            XCORE_ASSERT(xFAIL);
            break;

        case Event_Update:
            if (mBranchState->Update())
            {
                // The branch state is done: the sub state runs on alone, and gets an exit
                // request made meanwhile.
                mBranchState = NULL;
                mStateFn = &State::SubStateUpdate;

                if (mExitRequested)
                    (this->*mStateFn)(Event_RequestExit);
            }
            else if (mSubState->Update())
            {
                // The sub state is done: the branch state takes its place.
                mSubState = mBranchState;
                mBranchState = NULL;
                mStateFn = &State::SubStateUpdate;
            }
            else
            {
                (this->*mSubStateFn)(Event_Update);
            }
            break;

        case Event_RequestExit:
            // The branch state ends first, then the sub state; when both are done the waiting
            // state function is the state function again and gets the request itself.
            if (mBranchState->RequestExit())
            {
                mBranchState = NULL;

                if (mSubState->RequestExit())
                {
                    const StateFuncPtr waitingFn = mSubStateFn;

                    mSubState = NULL;
                    mSubStateFn = NULL;
                    mStateFn = waitingFn;
                    (this->*waitingFn)(Event_RequestExit);
                }
                else
                {
                    // The sub state still winds down on its own.
                    mStateFn = &State::SubStateUpdate;
                }
            }
            break;

        case Event_Exit:
            (this->*mSubStateFn)(Event_Exit);
            mSubState = NULL;
            mBranchState = NULL;
            break;
    }
}

/**
  \brief State function of TransitionToFail: prints on entry and ends the state on its first update or exit request.
*/
// 0x82C3DC30
void State::FailStateUpdate(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            // A flow that fails has to show up in the log.
            StatePrintHelper(this).Print("Entering Fail State!");
            break;

        case Event_SubstateExit:
            // The fail state runs no sub state, so nothing sends it
            // Event_SubstateExit.
            XCORE_ASSERT(xFAIL);
            break;

        case Event_Update:
        case Event_RequestExit:
            TransitionToExit();
            break;
    }
}

#line 261
/**
  \brief Leaves the current state function (Event_Exit) and enters stateFn (Event_Enter).
  \param stateFn     The new state function; NULL ends the state.
  \param allowEnter  Call OnEnterState when the state starts running (it had no state function).
  \param allowLeave  Call OnLeaveState when the state stops running (stateFn is NULL).
*/
// 0x82C1B808
void State::TransitionToInternal(void (State::*stateFn)(EventType), bool allowEnter, bool allowLeave)
{
    // Transitions are made only while the flow manager updates, and never nested.
    XCORE_ASSERT(mManager->IsUpdating());

    XCORE_ASSERT(mInTransition == false);
    mInTransition = true;

    mTimeInState = 0;

    if (mStateFn != NULL)
    {
        (this->*mStateFn)(Event_Exit);
    }
    else if (stateFn != NULL && allowEnter)
    {
        OnEnterState();
    }

    // The new state function is entered at once; without one the state is left.
    mStateFn = stateFn;
    if (stateFn != NULL)
    {
        (this->*stateFn)(Event_Enter);
    }
    else if (allowLeave)
    {
        OnLeaveState();
    }

    mInTransition = false;
}

/** \brief Prints "<state name>: " and then fmt formatted with args (StatePrintHelper::Print). */
// 0x82C32D00
void State::DebugPrint(const char *fmt, char *args) const
{
    XCORE_SPAM("%s: ", GetName());
    xcore::GetPrintManager()->Print(__FILE__, __LINE__, fmt, args);
}

} // namespace Flow
} // namespace Sk8
