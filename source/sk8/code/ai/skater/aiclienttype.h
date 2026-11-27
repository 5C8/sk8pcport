// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AI::AIClientType: what an AI controller is for.

#ifndef AI_SKATER_AICLIENTTYPE_H
#define AI_SKATER_AICLIENTTYPE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "interfaces/iskateranim.h"
namespace Sk8 {
namespace AI {

/// What an AIController serves (AIController::mClientType; AIClientTypeToString gives the names): an ambient skater,
/// a skater of a challenge, a test skater, a test scenario skater, or the player when it follows a path. AC_MAX is the
/// number of values.
enum AIClientType
{
    AC_AMBIENT = 0,
    AC_CHALLENGE = 1,
    AC_TEST = 2,
    AC_TEST_SCENARIO = 3,
    AC_PLAYER = 4,
    AC_MAX = 5,
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_AICLIENTTYPE_H
