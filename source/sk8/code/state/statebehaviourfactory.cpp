// (c) Electronic Arts. All Rights Reserved.

/// \file
/// State behaviour factory source of the game's state code.
///
/// Recreated (files1): the PDB names it in the file list of the state_lib.obj bulk-build unit, but no
/// function, line record or __FILE__ string of the binary comes from it; its one known definition is the
/// factory singleton's debug name (game178: SingletonHolder::sName, .data of state_lib.obj).

#include "statebehaviourfactory.h"

#include "statefactory.h"
#include "statebehaviour.h"
#include "StateState.h"
#include "scaffold/util/singletonholder.h"

/// The factory singleton's debug name (its allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x84472BA0
template <>
const char *SingletonHolder<StateGraph::Factory<StateGraph::Behaviour, StateGraph::State>, DynamicMemorySingletonTypeTraits<StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> > >::sName = "StateGraph::TheBehaviourFactory";
