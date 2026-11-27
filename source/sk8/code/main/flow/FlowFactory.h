// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Flow state factory: one creation function per Sk8::Flow::StateType, registered at static init by
/// StateRegObject. Members sit on their PDB lines (XCORE_ASSERT passes __LINE__).
#ifndef MAIN_FLOW_FLOWFACTORY_H
#define MAIN_FLOW_FLOWFACTORY_H
#pragma once
#include "EASTL/array.h"
#include "main/flow/States/stategameunload.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Flow {

class Manager;
class State;

/// The flow state factory (a singleton): a table of state creation functions indexed by StateType.
class Factory
{
    typedef State *(*StateCreateFn)(Manager *);
    typedef eastl::array<State * (__cdecl*)(Manager *),49> CreateFns;
    eastl::array<State * (__cdecl*)(Manager *),49> mCreateFns;
public:
    Factory()
    {
        for (CreateFns::iterator it = mCreateFns.begin(); it != mCreateFns.end(); ++it)
            *it = NULL;
    }
    /// Sets the creation function of a state type; each type registers exactly once.
    void Register(StateType type, State *(*fn)(Manager *))
    {
        XCORE_ASSERT(type < STATE_Count);
        XCORE_ASSERT(fn != NULL);
        XCORE_ASSERT(mCreateFns[type] == NULL);
        mCreateFns[type] = fn;
    }
    /// Creates a state of the given type for the flow manager through its registered function.
    State *Create(StateType type, Manager *manager)
    {
        XCORE_ASSERT(mCreateFns[type] != NULL);
        return mCreateFns[type](manager);
    }
};

/**
  \brief Creates a state of class T (the function each state's StateRegObject registers).
  \param manager  The flow manager that owns the state.
  \return         The state, allocated from the System memory category as "FlowState"; NULL if out of memory.
*/
// 0x82C2B348: CreateHelper<StateGameUnload> (49 instantiations, one per state class)
template <typename T>
State *CreateHelper(Manager *manager)
{
    return new (kMemCategory_System, "FlowState", EA::Allocator::MEM_PERM) T(manager);
}
/// Registers a state type's creation function with the Factory singleton (one static object per state .cpp).
class StateRegObject
{
public:
    StateRegObject(StateType type, State *(*fn)(Manager *)) { SingletonHolder<Factory, DynamicMemorySingletonTypeTraits<Factory> >::Instance().Register(type, fn); }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_FLOWFACTORY_H
