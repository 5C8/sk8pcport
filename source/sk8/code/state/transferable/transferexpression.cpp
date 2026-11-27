// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::TransferExpression: the node of a transfer expression tree.

#include "transferexpression.h"

namespace BehaviourGraph {

/**
  \brief An expression without a parent (the base of operators made without one).
*/
// 0x82FF2090
TransferExpression::TransferExpression()
    : NodeBase(NULL)
{
}

} // namespace BehaviourGraph
