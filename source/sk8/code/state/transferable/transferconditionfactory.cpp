// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Transfer condition factory source of the game's state\transferable code.
///
/// Recreated (files1): the PDB names it in the file list of the state_lib.obj bulk-build unit, but no
/// function, line record or __FILE__ string of the binary comes from it; its one known definition is the
/// factory singleton's debug name (game178: SingletonHolder::sName, .data of state_lib.obj).

#include "transferconditionfactory.h"

#include "transfercondition.h"
#include "transferexpression.h"
#include "state/statefactory.h"
#include "scaffold/util/singletonholder.h"

/// The factory singleton's debug name (its allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x84472BB0
template <>
const char *SingletonHolder<StateGraph::Factory<BehaviourGraph::TransferCondition, BehaviourGraph::TransferExpression>, DynamicMemorySingletonTypeTraits<StateGraph::Factory<BehaviourGraph::TransferCondition, BehaviourGraph::TransferExpression> > >::sName = "BehaviourGraph::TheTransferConditionFactory";
