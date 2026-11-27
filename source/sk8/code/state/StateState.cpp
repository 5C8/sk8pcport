// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::State: a state of a state graph with its child states, behaviours and transitions.

#include "StateState.h"

#include "statecontext.h"
#include "stateexpressionoperator.h"
#include "rw/core/stdc/string.h"
#include "xcore/impl/print.h"
#include "EASTL/string.h"

#include <string.h>

namespace StateGraph {

/**
  \brief Builds the state, adds it to its parent's children (one level deeper) and reads "active" (default
         true) and "interruptable": true (by the root, the default), false (not), or the name of the state
         whose conditions may interrupt it.
  \param parent  The enclosing state, or NULL for a root.
  \param attr    The definition's attributes.
*/
// 0x82FFA4C8
State::State(State *parent, IAttributeMap &attr)
    : Node(parent, attr)
{
    if (parent != NULL)
    {
        mDepth = parent->mDepth + 1;
        parent->mChildren.push_back(eastl::intrusive_ptr<State>(this));
    }
    else
    {
        mDepth = 0;
    }

    mActive = attr.GetBool("active", true);
    const char *interruptable = attr.GetString("interruptable", "true");
    if (rw::core::stdc::StringCompare(interruptable, "true") == 0)
    {
        mInterruptable.mInterruptableType = Interruptable::ROOT_INTERRUPTABLE;
    }
    else if (rw::core::stdc::StringCompare(interruptable, "false") == 0)
    {
        mInterruptable.mInterruptableType = Interruptable::NOT_INTERRUPTABLE;
    }
    else
    {
        mInterruptable.mInterruptableType = Interruptable::STATE_INTERRUPTABLE;
        mInterruptable.mTargetName = interruptable;
        mInterruptable.mTargetState = NULL;
    }
}

/**
  \brief Releases the children, behaviours and transitions.
*/
// 0x82FF1B98
State::~State()
{
}

/**
  \brief Resolves the interrupting state (it must be this state or an ancestor; else the parent chain is
         printed and it asserts), then processes the expression, the children, the behaviours and the
         transitions.
*/
// 0x82FF62A8
void State::Process()
{
    if (mInterruptable.mInterruptableType == Interruptable::STATE_INTERRUPTABLE)
    {
        mInterruptable.mTargetState = Find(mInterruptable.mTargetName.c_str(), true);
        if (mInterruptable.mTargetState == NULL || !mInterruptable.mTargetState->HasDescendent(this))
        {
            State *state = mpParent;
#line 52
            XCORE_PRINT("State", "%s unresolved evaluate target state: %s\n", state->GetPath(), mInterruptable.mTargetName.c_str());
            do
            {
#line 56
                XCORE_PRINT("State", "%s has %d children\n", state->GetPath(), state->mChildren.size());
                state = state->mpParent;
            }
            while (state != NULL);
#line 60
            XCORE_ASSERT(0);
        }
    }

    Node::Process();
    for (unsigned int i = 0; i < mChildren.size(); ++i)
        mChildren[i]->Process();
    for (unsigned int i = 0; i < mBehaviours.size(); ++i)
        mBehaviours[i]->Process();
    for (unsigned int i = 0; i < mTransitions.size(); ++i)
        mTransitions[i]->Process();
}

/**
  \brief Whether the state's expression and those of all enclosing states hold in the condition masks.
  \param context  The context the expressions are evaluated in.
  \param mask     The condition masks being evaluated.
*/
// 0x82FE8D30
bool State::GetActivationParent(const Context &context, CondMask mask)
{
    bool active = GetActivation(context, mask);
    if (!active)
        return false;

    State *parentState = StateCast(mpParent);
    if (parentState != NULL)
    {
        if (!parentState->GetActivationParent(context, mask))
            return false;
        active = true;
    }
    return active;
}

/**
  \brief Finds a state by a dotted path: the first part is looked up with Find(part, true), the rest below
         it; a single name is a child's name or, with parent, this state's name or (recursively) one found
         from the parent.
  \param str     The name or path.
  \param parent  Also look at this state and up the parent chain.
  \return        The state, or NULL.
*/
// 0x82FF35D0
State *State::Find(const char *str, bool parent)
{
    const char *dot = rw::core::stdc::FindLastCharInString(str, '.');
    if (dot != NULL)
    {
        eastl::string head(str, dot);
        eastl::string tail(dot + 1);
        State *state = Find(head.c_str(), true);
        if (state != NULL)
            return state->Find(tail.c_str(), false);
        return NULL;
    }

    for (unsigned int i = 0; i < mChildren.size(); ++i)
    {
        if (mChildren[i]->mName == str)
            return mChildren[i].get();
    }

    if (!parent)
        return NULL;
    if (mName == str)
        return this;
    if (mpParent == NULL)
        return NULL;
    return mpParent->Find(str, true);
}

/**
  \brief Finds a state by a dotted path (the first part ends at the first '.'); see the non-const Find.
  \param str     The name or path.
  \param parent  Also look at this state and up the parent chain.
  \return        The state, or NULL.
*/
// 0x82FF3920
const State *State::Find(const char *str, bool parent) const
{
    const char *dot = strchr(str, '.');
    if (dot != NULL)
    {
        eastl::string head(str, dot);
        eastl::string tail(dot + 1);
        const State *state = Find(head.c_str(), true);
        if (state != NULL)
            return state->Find(tail.c_str(), false);
        return NULL;
    }

    for (unsigned int i = 0; i < mChildren.size(); ++i)
    {
        if (mChildren[i]->mName == str)
            return mChildren[i].get();
    }

    if (!parent)
        return NULL;
    if (mName == str)
        return this;
    if (mpParent == NULL)
        return NULL;
    // mpParent is not const: this calls the non-const Find, as in the binary.
    return mpParent->Find(str, true);
}

/**
  \brief Whether other is a proper descendant of this state.
  \param other  A state, or NULL.
*/
// 0x82FE55D8
bool State::ContainsDescendent(const State *other) const
{
    if (other != NULL)
    {
        do
        {
            other = other->GetParentState();
            if (this == other)
                return true;
        }
        while (other != NULL);
    }
    return false;
}

/**
  \brief Whether other is this state or one of its descendants.
  \param other  A state, or NULL.
*/
// 0x82FE5610
bool State::HasDescendent(const State *other) const
{
    if (other != NULL)
    {
        do
        {
            if (this == other)
                return true;
            other = other->GetParentState();
        }
        while (other != NULL);
    }
    return false;
}

} // namespace StateGraph
