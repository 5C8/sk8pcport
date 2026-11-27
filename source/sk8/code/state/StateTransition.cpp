// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Transition: a transition of a state to the state named by its "target", with a priority
/// and the hooks run when it is taken.

#include "statetransition.h"

#include "stateexpressionoperator.h"
#include "StateState.h"
#include "statetransitionhook.h"
#include "rw/core/stdc/string.h"
#include "xcore/impl/print.h"

namespace StateGraph {

/**
  \brief Adds the transition to its state and reads "target" and "priority" (med, high, urgent; low
         without one or for anything else).
  \param parent  The state the transition leaves.
  \param attr    The definition's attributes.
*/
// 0x82FFA7A8
Transition::Transition(State *parent, IAttributeMap &attr)
    : Node(parent, attr), mpTargetState(NULL), mPriority(PRIORITY_LOW)
{
    if (parent != NULL)
        parent->AddTransition(this);

    mTargetName = attr.GetString("target");

    const char *priority = attr.GetString("priority", NULL);
    if (priority != NULL)
    {
        if (rw::core::stdc::StringCompare(priority, "med") == 0)
        {
            mPriority = PRIORITY_MED;
            return;
        }
        if (rw::core::stdc::StringCompare(priority, "high") == 0)
        {
            mPriority = PRIORITY_HIGH;
            return;
        }
        if (rw::core::stdc::StringCompare(priority, "urgent") == 0)
        {
            mPriority = PRIORITY_URGENT;
            return;
        }
    }
    mPriority = PRIORITY_LOW;
}

/**
  \brief Releases the hooks.
*/
// 0x82FF1CC0
Transition::~Transition()
{
}

/**
  \brief Processes the expression, resolves the target state (an unresolved one prints the parent chain
         and asserts), disables the transition when the target is disabled and processes the hooks.
*/
// 0x82FF3CD0
void Transition::Process()
{
    Node::Process();

    mpTargetState = mpParent->Find(mTargetName.c_str(), true);
    if (mpTargetState == NULL)
    {
        State *state = mpParent;
#line 55
        XCORE_PRINT("State", "%s unresolved transition: %s\n", state->GetPath(), mTargetName.c_str());
        do
        {
#line 59
            XCORE_PRINT("State", "%s has %d children\n", state->GetPath(), state->GetChildCount());
            state = state->GetParentState();
        }
        while (state != NULL);
    }
#line 63
    XCORE_ASSERT(mpTargetState);

    if (mpTargetState == NULL || !mpTargetState->IsEnabled())
        mEnabled = false;

    for (unsigned int i = 0; i < mTransitionHookList.size(); ++i)
        mTransitionHookList[i]->Process();
}

/**
  \brief Adds a hook (the list holds a reference).
  \param pTransitionHook  The hook.
*/
// 0x82FFAA08
void Transition::AddTransitionHook(TransitionHook *pTransitionHook)
{
    mTransitionHookList.push_back(eastl::intrusive_ptr<TransitionHook>(pTransitionHook));
}

} // namespace StateGraph
