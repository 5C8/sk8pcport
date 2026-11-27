// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AIProcess: the begin/end/update entry points of the AI behaviors and moves.

#include "aiprocess.h"

namespace Sk8 {
namespace AI {

/**
  \brief Starts the process.
*/
// 0x827F7BF8
void AIProcess::Begin()
{
    OnBegin();
}

/**
  \brief Ends the process.
*/
// 0x827F7C10
void AIProcess::End()
{
    OnEnd();
}

/**
  \brief Updates the process.
  \param dT  The frame time in seconds.
  \return    What the process's OnUpdate returns.
*/
// 0x827F7C28
bool AIProcess::Update(const float dT)
{
    return OnUpdate(dT);
}

} // namespace AI
} // namespace Sk8
