// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengeHudManager: the (empty) HUD manager of the challenge system.

#ifndef CHALLENGE_HUD_CHALLENGEHUDMANAGER_H
#define CHALLENGE_HUD_CHALLENGEHUDMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Challenge {

/// Challenge HUD manager: has no state and does nothing; DoNothing is an empty callback (int, void *).
class ChallengeHudManager
{
public:
    ChallengeHudManager();

    ~ChallengeHudManager();

    static void DoNothing(int, void *);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_HUD_CHALLENGEHUDMANAGER_H
