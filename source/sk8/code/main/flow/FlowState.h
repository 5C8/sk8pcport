// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::State: base class of the game flow's states, with its inline and template transition helpers.

#ifndef MAIN_FLOW_FLOWSTATE_H
#define MAIN_FLOW_FLOWSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "flowmessages.h"
#include "physics/phystypes.h"
#include "xcore/impl/assert.h"
#include <stdarg.h>

namespace Sk8 {
namespace Flow {

class Manager;

/// A state of the game flow (Flow::Manager owns one per StateType). A state runs one state function at
/// a time (mStateFn), which gets the Event_* events. It can run a sub state, alone or with a branch
/// state: its own function then waits in mSubStateFn and gets Event_SubstateExit when the sub state is
/// done. Messages are offered to the branch state, then the sub state, before the state itself.
class State
{
    typedef void (State::*StateFuncPtr)(EventType);
    Manager *mManager;
    void (State::*mStateFn)(EventType);
    bool mExitRequested;
    bool mInTransition;
    unsigned int mTimeInState;
    State *mSubState;
    void (State::*mSubStateFn)(EventType);
    State *mBranchState;

    friend class StatePrintHelper;  // calls DebugPrint

protected:
    State(Manager *flowManager);

public:
    // 0x82C1AE68
    virtual ~State() {}

    virtual StateType GetType() const = 0;
    virtual const char *GetName() const = 0;

    bool Update();
    bool RequestExit();

    // 0x82C1AE80
    bool Accept(const Sk8::Net::Ptr<StateMessage> &msg) { return AcceptImpl(msg); }

    FilterResult Filter(const Sk8::Net::Ptr<StateMessage> &msg);

    // 0x82C1AE98
    void Enter(const Sk8::Net::Ptr<StateMessage> &msg) { EnterImpl(msg); }

    // 0x82C1AEB0
    State *GetSubState() { return mSubState; }
    // 0x82C1AEC0
    const State *GetSubState() const { return mSubState; }

    // 0x82C1AED0
    State *GetBranchState() { return mBranchState; }
    // 0x82C1AEE0
    const State *GetBranchState() const { return mBranchState; }

    /// The state function of this state: the one waiting in mSubStateFn while a sub state runs.
    // 0x82C1AEF0
    StateFuncPtr GetCurrentState() const
    {
        return (mSubState != NULL || mBranchState != NULL) ? mSubStateFn : mStateFn;
    }

    // 0x82C1AF28
    bool IsActive() const { return GetCurrentState() != NULL; }

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) = 0;
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg) = 0;
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) = 0;
    virtual void OnEnterState() = 0;
    virtual void OnLeaveState() = 0;

    /// Leaves the current state function for TFuncPtr (no sub state may run).
    template <typename T> void TransitionTo(void (T::*TFuncPtr)(EventType));
    /// Runs subState (active) as this state's sub state; TFuncPtr waits for it.
    template <typename T> void TransitionToSubState(void (T::*TFuncPtr)(EventType), State *subState);
    /// Runs subState and branchState (both active) side by side; TFuncPtr waits for them.
    template <typename T> void TransitionToBranch(void (T::*TFuncPtr)(EventType), State *subState, State *branchState);
    /// Ends the state: leaves the current state function without entering another.
    void TransitionToExit();

    // 0x82C4BEA8
    void TransitionToFail() { TransitionToInternal(&State::FailStateUpdate, true, false); }

    /// The flow's state of type T (T::STATE_TYPE).
    template <typename T> T *GetState();

private:
    State *GetState(StateType type);

protected:
    // 0x82C1AF78
    bool IsExitRequested() const { return mExitRequested; }

    // 0x82C1AF88
    unsigned int GetTicksInState() const { return mTimeInState; }

    // 0x82C1AF98
    float GetSecondsInState() const { return mTimeInState * kUpdateTime; }

    const Manager &GetManager() const;

    // 0x82C1AFC8
    Manager &GetManager() { return *mManager; }

private:
    void DebugPrint(const char *fmt, char *args) const;
    bool CheckForExit();
    void SubStateUpdate(EventType event);
    void FailStateUpdate(EventType event);
    void BranchStateUpdate(EventType event);
    void TransitionToInternal(void (State::*stateFn)(EventType), bool allowEnter, bool allowLeave);
};

// 0x82C32980
inline void State::TransitionToExit()
{
    XCORE_ASSERT(mSubState == NULL);
    TransitionToInternal(NULL, false, true);
}

// 0x82C2AC90: TransitionTo<Sk8::Flow::StateBootFlow>
template <typename T>
inline void State::TransitionTo(void (T::*TFuncPtr)(EventType))
{
    XCORE_ASSERT(TFuncPtr != NULL);
    XCORE_ASSERT(mSubState == NULL);
    TransitionToInternal(static_cast<StateFuncPtr>(TFuncPtr), true, false);
}

// 0x82C2AD98: TransitionToSubState<Sk8::Flow::StateBootFlow>
template <typename T>
inline void State::TransitionToSubState(void (T::*TFuncPtr)(EventType), State *subState)
{
    XCORE_ASSERT(TFuncPtr != NULL);
    XCORE_ASSERT(mSubState == NULL);
    XCORE_ASSERT(subState != NULL);
    XCORE_ASSERT(subState->IsActive());
    const bool wasActive = IsActive();
    TransitionToInternal(NULL, false, false);
    mSubState = subState;
    mSubStateFn = static_cast<StateFuncPtr>(TFuncPtr);
    TransitionToInternal(&State::SubStateUpdate, !wasActive, false);   // enter only a state not yet running
}

// 0x82C2E410: TransitionToBranch<Sk8::Flow::StateGameRootFlow>
template <typename T>
inline void State::TransitionToBranch(void (T::*TFuncPtr)(EventType), State *subState, State *branchState)
{
    XCORE_ASSERT(TFuncPtr != NULL);
    XCORE_ASSERT(subState != NULL);
    XCORE_ASSERT(subState->IsActive());

    XCORE_ASSERT(branchState != NULL);
    XCORE_ASSERT(branchState->IsActive());

    const bool wasActive = IsActive();
    TransitionToInternal(NULL, false, false);
    mSubState = subState;
    mBranchState = branchState;
    mSubStateFn = static_cast<StateFuncPtr>(TFuncPtr);
    TransitionToInternal(&State::BranchStateUpdate, !wasActive, false);   // enter only a state not yet running
}

// 0x82C39358: GetState<Sk8::Flow::StateOnlineRecipe>
template <typename T>
inline T *State::GetState()
{
    return static_cast<T *>(GetState(static_cast<StateType>(T::STATE_TYPE)));
}

/// Offers msg to the branch state, then the sub state, then this state's FilterImpl; the first answer
/// other than FR_NotFiltered is the result.
// 0x82C1B038
inline FilterResult State::Filter(const Sk8::Net::Ptr<StateMessage> &msg)
{
    FilterResult result = FR_NotFiltered;

    if (mBranchState != NULL)
        result = mBranchState->Filter(msg);
    if (result == FR_NotFiltered && mSubState != NULL)
        result = mSubState->Filter(msg);
    if (result == FR_NotFiltered)
        result = FilterImpl(msg);

    return result;
}

/// Prints debug text for a state: Print hands its arguments to the state's private DebugPrint, which
/// prints "<state name>: " and then the formatted text through the xcore print system.
class StatePrintHelper
{
    const State *mState;

public:
    /**
      \brief Prints for state.
      \param state  The state whose name (GetName) prefixes the text.
    */
    // 0x82C1B0D8
    StatePrintHelper(const State *state) : mState(state) {}
    // 0x82C3DBD0
    void Print(const char *fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        mState->DebugPrint(fmt, args);
        va_end(args);
    }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_FLOWSTATE_H
