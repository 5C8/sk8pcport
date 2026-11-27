// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_Sleeping: the state of a skater whose physics does not run.
#include "sleeping.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Nothing to set up when the state starts.
*/
// 0x82DBE2D8
void PhysState_Sleeping::Enter()
{
}

/**
  \brief Nothing to tear down when the state ends.
*/
// 0x82DBE2E0
void PhysState_Sleeping::Exit()
{
}

/**
  \brief A sleeping skater's physics does nothing.
*/
// 0x82DBE2E8
void PhysState_Sleeping::Update()
{
}

} // namespace Physics
} // namespace Sk8
