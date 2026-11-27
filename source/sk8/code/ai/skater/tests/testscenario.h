// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The base class of the AI debug test scenarios.

#ifndef AI_SKATER_TESTS_TESTSCENARIO_H
#define AI_SKATER_TESTS_TESTSCENARIO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/skater/aiprocess.h"

namespace Sk8 {
namespace AI {

/// An AI process run as a debug test scenario (not bound to an AI controller).
class TestScenario : public AIProcess
{
public:
    // 0x827F5430
#line 15
    TestScenario() : AIProcess(NULL)
    {
    }
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_TESTS_TESTSCENARIO_H
