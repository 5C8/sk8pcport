// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::tRaceGateInfo: one gate of a race challenge (its trigger and whether it is the finish line).

#ifndef CHALLENGE_RACEGATES_H
#define CHALLENGE_RACEGATES_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace pegasus {

struct tTriggerInstance;

} // namespace pegasus

namespace Sk8 {
namespace Challenge {

/// A race gate: the world trigger the skater passes through, and whether it ends the race.
struct tRaceGateInfo
{
    bool IsFinishLine;
    const pegasus::tTriggerInstance *TriggerInstance;

    // 0x829B1708
    tRaceGateInfo()
    : IsFinishLine(false),
          TriggerInstance(NULL)
    {
    }
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_RACEGATES_H
