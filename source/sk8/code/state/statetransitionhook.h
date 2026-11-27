// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::TransitionHook: code a transition runs when it is taken.

#ifndef STATE_STATETRANSITIONHOOK_H
#define STATE_STATETRANSITIONHOOK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "statebase.h"

class IAttributeMap;
namespace StateGraph {
class Context;
class Transition;

/// Element of a transition whose OnTransition runs when the transition is taken (before the new
/// states are entered); the constructor adds it to its transition.
class TransitionHook : public Base
{
public:
    TransitionHook(Transition *parent, IAttributeMap &attr);
    virtual ~TransitionHook() {}                    // 0x82B7B5C0
    virtual void Process() const {}                 // 0x82B7B5E0
    virtual void OnTransition(Context &) const = 0;
};

} // namespace StateGraph

#endif // STATE_STATETRANSITIONHOOK_H
