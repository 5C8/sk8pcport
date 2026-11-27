// (c) Electronic Arts. All Rights Reserved.

/// \file
/// State transition hook factory source of the game's state code.
///
/// Recreated (files1): the PDB names it in the file list of the state_lib.obj bulk-build unit, but no
/// function, line record or __FILE__ string of the binary comes from it; its one known definition is the
/// factory singleton's debug name (game178: SingletonHolder::sName, .data of state_lib.obj).

#include "statetransitionhookfactory.h"

#include "statefactory.h"
#include "statetransition.h"
#include "statetransitionhook.h"
#include "scaffold/util/singletonholder.h"

/// The factory singleton's debug name (its allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x84472BA8
template <>
const char *SingletonHolder<StateGraph::Factory<StateGraph::TransitionHook, StateGraph::Transition>, DynamicMemorySingletonTypeTraits<StateGraph::Factory<StateGraph::TransitionHook, StateGraph::Transition> > >::sName = "StateGraph::TheTransitionHookFactory";
