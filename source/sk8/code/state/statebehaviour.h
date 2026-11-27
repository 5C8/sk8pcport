// (c) Electronic Arts. All Rights Reserved.

/// \file
/// State graph behaviours: the actions a state runs while it is active.

#ifndef STATE_STATEBEHAVIOUR_H
#define STATE_STATEBEHAVIOUR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "statebase.h"
#include "stateinstance.h"
#include "EASTL/intrusive_ptr.h"

class IAttributeMap;
namespace StateGraph {

class Context;
class State;

/// A behaviour of a state (188 bytes): created for its parent state from the parsed attributes, it
/// makes the per-context instance that holds its data (CreateInstance) and is called when the state
/// begins, every update while it is active, and when it ends.
class Behaviour : public Base
{
    State *mParentState;

public:
    Behaviour(State *parent, IAttributeMap &attr);

    // 0x829672A0
    virtual ~Behaviour()
    {
    }

    // 0x82FE4E90
    State *GetParentState() const
    {
        return mParentState;
    }

    // 0x82967340
    virtual void Process()
    {
    }

    virtual eastl::intrusive_ptr<Instance> CreateInstance() const = 0;

    // 0x82967348
    virtual void Begin(Context &context) const
    {
    }

    // 0x82967350
    virtual void Update(Context &context) const
    {
    }

    // 0x82967358
    virtual void End(Context &context) const
    {
    }
};

} // namespace StateGraph

#endif // STATE_STATEBEHAVIOUR_H
