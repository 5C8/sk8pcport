// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::HierarchicalController: runs a state graph, evaluating its transitions, exiting and entering
/// states and running the behaviours of the current states.

#include "statehierarchicalcontroller.h"

#include "statecache.h"
#include "StateState.h"
#include "statebehaviour.h"
#include "stateinstance.h"
#include "statetransitionhook.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"
#include "util/synclog.h"

namespace StateGraph {

/**
  \brief A controller without a graph.
  \param context         The context the graph runs in (copied; its controller becomes this one).
  \param debugLevel      Unused.
  \param debugFlushWhen  Unused.
*/
// 0x82FF3090
HierarchicalController::HierarchicalController(Context &context, eDebugLevel debugLevel, eDebugFlushWhen debugFlushWhen)
    : mContext(context), mDeltaTime(0.0f)
{
    mContext.SetController(this);
}

/**
  \brief Releases the graph, the running behaviours and their instances.
*/
// 0x82FF1728
HierarchicalController::~HierarchicalController()
{
}

/**
  \brief Loads the state graph of a file (from the state graph cache).
  \param filename  The state file.
*/
// 0x830830C8
void HierarchicalController::Load(const char *filename)
{
    mFilename = filename;
    Reload(false);
}

/**
  \brief Takes the graph of the loaded file from the state graph cache again (parsing it again with
         flushCache) and starts over from no current state.
  \param flushCache  Parse the file even when it is cached.
*/
// 0x83079BE8
void HierarchicalController::Reload(bool flushCache)
{
    mRootState = NULL;

    if (!mFilename.empty())
    {
        mRootState = Sk8::TheSimulation::Get().GetStateGraphCache().Load(mFilename.c_str(), flushCache);
    }
    else
    {
#line 67
        XCORE_PRINT("State", "WARNING: Attempting to reload a blank StateGraph::HierarchicalController\n");
    }

    mCurrentState = NULL;
}

/**
  \brief Runs one step of the graph: finds the next state, exits the states left, runs the transition's
         hooks, enters the new states and updates the running behaviours.
  \param dt  The time step.
*/
// 0x8308A368
void HierarchicalController::Update(float dt)
{
    mDeltaTime = dt;

    StateHierarchyList exitStates;
    StateHierarchyList updateStates;
    StateHierarchyList enterStates;
    Transition *transition;
    {
#line 89
        PROFILE_SCOPE(UpdateLists);
        transition = UpdateLists(exitStates, updateStates, enterStates);
    }

    // The original names this scope UpdateBehaviours too; it covers the rest of the update.
#line 94
    PROFILE_SCOPE(UpdateBehaviours);
    UpdateTimeInState(dt);
    UpdateExitStates(exitStates);
    UpdateTransition(transition);
    UpdateEnterStates(enterStates);
    {
#line 125
        PROFILE_SCOPE(UpdateBehaviours);
        UpdateBehaviours();
    }
}

/**
  \brief Finds the next state and fills the lists of the states to exit, keep and enter: the chains from
         the current and the next state up to their common ancestor. A transition into the current state
         or one of its ancestors exits and enters that state again.
  \param exitStates    Receives the states to exit.
  \param updateStates  Receives the states the current and the next state share.
  \param enterStates   Receives the states to enter.
  \return              The transition taken, or NULL.
*/
// 0x8308A198
Transition *HierarchicalController::UpdateLists(StateHierarchyList &exitStates, StateHierarchyList &updateStates, StateHierarchyList &enterStates)
{
    State *nextState = NULL;
    Transition *transition;
    {
#line 150
        PROFILE_SCOPE(GetNextState);
        transition = GetNextState(nextState);
#line 153
        XCORE_ASSERT(nextState);
    }

    State *commonState;
    if (transition != NULL)
    {
        // Taking a transition to the current state or an ancestor of it exits and enters the target again.
        State *targetState = transition->GetTargetState();
        if (targetState->HasDescendent(mCurrentState.get()))
            targetState = targetState->GetParentState();
        commonState = updateStates.FillCommon(mCurrentState.get(), targetState);
        exitStates.Fill(mCurrentState.get(), commonState);
        enterStates.Fill(nextState, commonState);
    }
    else
    {
        commonState = updateStates.FillCommon(mCurrentState.get(), nextState);
        enterStates.Fill(nextState, commonState);
        exitStates.Fill(mCurrentState.get(), commonState);
    }

    mLastState = mCurrentState;
    mCurrentState = nextState;
    return transition;
}

/**
  \brief Updates the running behaviours, each with its instance in the context.
*/
// 0x82FE8878
void HierarchicalController::UpdateBehaviours()
{
#line 210
    XCORE_ASSERT(mCurrentBehaviours.size() == mCurrentInstances.size());

    eastl::vector<eastl::intrusive_ptr<Behaviour> >::iterator behaviourIt = mCurrentBehaviours.begin();
    const eastl::vector<eastl::intrusive_ptr<Behaviour> >::iterator behaviourEnd = mCurrentBehaviours.end();
    eastl::vector<eastl::intrusive_ptr<Instance> >::iterator instanceIt = mCurrentInstances.begin();
    for (; behaviourIt != behaviourEnd; ++behaviourIt, ++instanceIt)
    {
        Context context = mContext;
        context.SetInstance(instanceIt->get());
        (*behaviourIt)->Update(context);
    }
}

/**
  \brief Runs the hooks of the transition taken.
  \param transition  The transition, or NULL.
*/
// 0x82FE8970
void HierarchicalController::UpdateTransition(Transition *transition)
{
    if (transition != NULL)
    {
        eastl::vector<eastl::intrusive_ptr<TransitionHook> >::iterator it = transition->mTransitionHookList.begin();
        const eastl::vector<eastl::intrusive_ptr<TransitionHook> >::iterator itEnd = transition->mTransitionHookList.end();
        for (; it != itEnd; ++it)
            (*it)->OnTransition(mContext);
    }
}

/**
  \brief Adds the time step to the time spent in each current state.
  \param dT  The time step.
*/
// 0x82FECE08
void HierarchicalController::UpdateTimeInState(float dT)
{
    for (TimeMap::iterator it = mTimeInState.begin(); it != mTimeInState.end(); ++it)
        it->second += dT;
}

/**
  \brief Enters states: starts their time in state, then creates an instance of each enabled behaviour,
         adds both to the running ones and begins the behaviour.
  \param enterStates  The states to enter, outermost first.
*/
// 0x83079E38
void HierarchicalController::UpdateEnterStates(StateHierarchyList &enterStates)
{
    for (unsigned int i = 0; i < enterStates.GetCount(); ++i)
        mTimeInState[enterStates.GetState(i)] = 0.0f;

    for (unsigned int i = 0; i < enterStates.GetCount(); ++i)
    {
        const eastl::vector<eastl::intrusive_ptr<Behaviour> > &behaviours = enterStates.GetState(i)->mBehaviours;
        const unsigned int numBehaviours = behaviours.size();
        for (unsigned int j = 0; j < numBehaviours; ++j)
        {
            eastl::intrusive_ptr<Behaviour> newBehaviour = behaviours[j];
            if (newBehaviour->IsEnabled())
            {
                eastl::intrusive_ptr<Instance> instance = newBehaviour->CreateInstance();
                mCurrentBehaviours.push_back(newBehaviour);
                mCurrentInstances.push_back(instance);

                Context context = mContext;
                context.SetInstance(instance.get());
                newBehaviour->Begin(context);
            }
        }
    }
}

/**
  \brief Exits states: ends and removes the running behaviours of the states (latest first), then drops
         their time in state.
  \param exitStates  The states to exit.
*/
// 0x82FF8DF0
void HierarchicalController::UpdateExitStates(StateHierarchyList &exitStates)
{
    // Backwards: the index wraps past 0 and ends the loop.
    for (unsigned int i = mCurrentBehaviours.size() - 1; i < mCurrentBehaviours.size(); --i)
    {
        eastl::intrusive_ptr<Behaviour> behaviour = mCurrentBehaviours[i];
        if (exitStates.Contains(behaviour->GetParentState()))
        {
            Context context = mContext;
            context.SetInstance(mCurrentInstances[i].get());
            behaviour->End(context);
            mCurrentBehaviours.erase(mCurrentBehaviours.begin() + i);
            mCurrentInstances.erase(mCurrentInstances.begin() + i);
        }
    }

    for (unsigned int i = 0; i < exitStates.GetCount(); ++i)
    {
        TimeMap::iterator it = mTimeInState.find(exitStates.GetState(i));
#line 326
        XCORE_ASSERT(it != mTimeInState.end());
        mTimeInState.erase(it);
    }
}

/**
  \brief Finds the next state: from the root without a current state, else by the current state's
         transitions, else by re-evaluating the current state.
  \param outNextState  Receives the next state.
  \return              The transition taken, or NULL.
*/
// 0x8308A038
Transition *HierarchicalController::GetNextState(State *&outNextState)
{
    if (mCurrentState)
    {
        Transition *transition;
        {
#line 351
            PROFILE_SCOPE(SearchTransitions);
            transition = SearchTransitions(mCurrentState.get(), outNextState);
        }
        if (transition != NULL)
            return transition;

        {
#line 367
            PROFILE_SCOPE(EvaluateState_No_Transition);
            EvaluateState(outNextState);
        }
        return NULL;
    }
    else
    {
#line 338
        PROFILE_SCOPE(Evaluate_From_Root);
        outNextState = EvaluateByPriority(mRootState.get(), PreCond);
        return NULL;
    }
}

/**
  \brief Re-evaluates the current state with the sustain conditions, as its interruptable type says:
         from the root; from its target state, else the root; or itself while it holds, else the root.
  \param outNextState  Receives the next state.
*/
// 0x82FF3248
void HierarchicalController::EvaluateState(State *&outNextState)
{
#line 378
    PROFILE_FUNCTION();

    switch (mCurrentState->mInterruptable.mInterruptableType)
    {
        case State::Interruptable::ROOT_INTERRUPTABLE:
        {
#line 385
            PROFILE_SCOPE(ROOT_INTERRUPTABLE);
            outNextState = EvaluateByPriority(mRootState.get(), SustainCond);
            break;
        }

        case State::Interruptable::STATE_INTERRUPTABLE:
        {
#line 393
            PROFILE_SCOPE(STATE_INTERRUPTABLE);
            if (mCurrentState->mInterruptable.mTargetState->GetActivationParent(mContext, SustainCond))
            {
                outNextState = EvaluateByPriority(mCurrentState->mInterruptable.mTargetState, SustainCond);
                if (outNextState == NULL)
                    outNextState = EvaluateByPriority(mRootState.get(), SustainCond);
            }
            else
            {
                outNextState = EvaluateByPriority(mRootState.get(), SustainCond);
            }
            break;
        }

        case State::Interruptable::NOT_INTERRUPTABLE:
        {
#line 419
            PROFILE_SCOPE(NOT_INTERRUPTABLE);
            if (mCurrentState->GetActivationParent(mContext, SustainCond))
                outNextState = mCurrentState.get();
            else
                outNextState = EvaluateByPriority(mRootState.get(), SustainCond);
            break;
        }

        default:
#line 435
            XCORE_ASSERT(0);
            break;
    }
}

/**
  \brief EvaluateByPriority.
*/
// 0x82FEFE60
State *HierarchicalController::Evaluate(State *inState, CondMask condMask)
{
    return EvaluateByPriority(inState, condMask);
}

/**
  \brief The state to be in below inState: inState must hold (with the sustain conditions when it is the
         current state or an ancestor of it and condMask is SustainCond, else the preconditions); then the
         first enabled, active child that yields a state, or inState itself when it has no children.
  \param inState   The state to evaluate.
  \param condMask  PreCond or SustainCond (asserted).
  \return          The state, or NULL.
*/
// 0x82FECE80
State *HierarchicalController::EvaluateByPriority(State *inState, CondMask condMask)
{
#line 450
    XCORE_ASSERT(condMask == PreCond || condMask == SustainCond);

    // The current state and its ancestors are held by their sustain conditions, the others need their
    // preconditions.
    bool active;
    if (condMask == SustainCond && inState->HasDescendent(mCurrentState.get()))
        active = inState->GetActivation(mContext, SustainCond);
    else
        active = inState->GetActivation(mContext, PreCond);
    if (!active)
        return NULL;

    const int numChildren = inState->mChildren.size();
    if (numChildren == 0)
        return inState;

    for (int i = 0; i < numChildren; ++i)
    {
        State *child = inState->mChildren[i].get();
        if (child->IsEnabled() && child->mActive)
        {
            State *result = EvaluateByPriority(child, condMask);
            if (result != NULL)
                return result;
        }
    }
    return NULL;
}

/**
  \brief Searches the transitions of a state and its ancestors, by priority (urgent first).
  \param inState       The state to start at.
  \param outNextState  Receives the next state of the transition taken.
  \return              The transition taken, or NULL.
*/
// 0x830899D0
Transition *HierarchicalController::SearchTransitions(State *inState, State *&outNextState)
{
    Transition *transition = SearchTransitions(Transition::PRIORITY_URGENT, inState, outNextState);
    if (transition == NULL)
    {
        transition = SearchTransitions(Transition::PRIORITY_HIGH, inState, outNextState);
        if (transition == NULL)
        {
            transition = SearchTransitions(Transition::PRIORITY_MED, inState, outNextState);
            if (transition == NULL)
                transition = SearchTransitions(Transition::PRIORITY_LOW, inState, outNextState);
        }
    }
    return transition;
}

/**
  \brief The first transition of a priority, in inState or the nearest ancestor, that is enabled, holds,
         has an enabled, valid target and leads to a state.
  \param priority      The priority to look at.
  \param inState       The state to start at.
  \param outNextState  Receives the state the transition leads to.
  \return              The transition, or NULL.
*/
// 0x83088D28
Transition *HierarchicalController::SearchTransitions(Transition::ePriority priority, State *inState, State *&outNextState)
{
    for (State *state = inState; ; state = state->GetParentState())
    {
        eastl::vector<eastl::intrusive_ptr<Transition> >::iterator it = state->mTransitions.begin();
        const eastl::vector<eastl::intrusive_ptr<Transition> >::iterator itEnd = state->mTransitions.end();
        for (; it != itEnd; ++it)
        {
            Transition *transition = it->get();
            State *targetState = transition->GetTargetState();
            if (transition->GetPriority() == priority && transition->IsEnabled() && targetState->IsEnabled()
                && transition->GetActivation(mContext, PreCond) && ValidTarget(mCurrentState.get(), targetState))
            {
                State *nextState = EvaluateByPriority(targetState, PreCond);
                if (nextState != NULL)
                {
                    outNextState = nextState;
                    return transition;
                }
            }
        }

        if (state->GetParentState() == NULL)
            return NULL;
    }
}

/**
  \brief Whether target may be entered from current: going down from the outermost state of target's
         chain, a state current is also in (other than target) must hold with the sustain conditions, and
         every other state must hold with its preconditions.
  \param current  The current state.
  \param target   The target state.
*/
// 0x83083118
bool HierarchicalController::ValidTarget(State *current, State *target)
{
    StateHierarchyList oldStateList(current, NULL);
    StateHierarchyList newStateList(target, NULL);
    for (int i = newStateList.GetCount() - 1; i >= 0; --i)
    {
        State *state = newStateList.GetState(i);
        if (oldStateList.Contains(state) && state != target)
            return state->GetActivationParent(mContext, SustainCond) != false;
        if (!state->GetActivation(mContext, PreCond))
            return false;
    }
    return true;
}

/**
  \brief Runs one step of the graph after checking that the state at path exists (asserted).
  \param path  The path of a state below the root.
*/
// 0x8308A4F8
void HierarchicalController::Execute(const char *path)
{
    State *state = mRootState->Find(path, true);
#line 658
    XCORE_ASSERT(state);
    if (state != NULL)
        Update(0.0f);
}

/**
  \brief Ends and removes all running behaviours (latest first).
*/
// 0x82FF91C8
void HierarchicalController::EndAllBehaviours()
{
    // Backwards: the index wraps past 0 and ends the loop.
    for (unsigned int i = mCurrentBehaviours.size() - 1; i < mCurrentBehaviours.size(); --i)
    {
        eastl::intrusive_ptr<Behaviour> behaviour = mCurrentBehaviours[i];
        Context context = mContext;
        context.SetInstance(mCurrentInstances[i].get());
        behaviour->End(context);
        mCurrentBehaviours.erase(mCurrentBehaviours.begin() + i);
        mCurrentInstances.erase(mCurrentInstances.begin() + i);
    }
}

/**
  \brief The time spent in a current state.
  \param state  The state.
  \return       The time, or -1 when the state is not current.
*/
// 0x82FEFE68
float HierarchicalController::GetTimeInState(const State *state) const
{
    TimeMap::const_iterator it = mTimeInState.find(state);
    if (it != mTimeInState.end())
        return it->second;
    return -1.0f;
}

/**
  \brief Writes the running instances to a sync log.
  \param log  The sync log.
*/
// 0x82FE89E0
void HierarchicalController::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(Sk8::MakeTableToken(log, "HierarchicalController", Sk8::TableSyncToken::PUSH));
    log.AddToken(Sk8::MakeTableToken(log, "Instances", Sk8::TableSyncToken::PUSH));
    const eastl::vector<eastl::intrusive_ptr<Instance> >::const_iterator itEnd = mCurrentInstances.end();
    for (eastl::vector<eastl::intrusive_ptr<Instance> >::const_iterator it = mCurrentInstances.begin(); it != itEnd; ++it)
    {
        if (*it)
            (*it)->GetSyncLog(log);
    }
    log.AddToken(Sk8::MakeTableToken(log, NULL, Sk8::TableSyncToken::POP));
    log.AddToken(Sk8::MakeTableToken(log, NULL, Sk8::TableSyncToken::POP));
}

} // namespace StateGraph
