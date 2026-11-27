// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengePauseManager: pauses and resumes the simulation and the input for challenge scripts.

#ifndef CHALLENGE_PAUSE_CHALLENGEPAUSEMANAGER_H
#define CHALLENGE_PAUSE_CHALLENGEPAUSEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Challenge {

/// Stateless helper the challenge scripts use to pause and resume the simulation and the player input.
class ChallengePauseManager
{
public:
    ChallengePauseManager();

    // 0x829B1AB8
    ~ChallengePauseManager()
    {
    }

    void PauseSimulation();

    void UnpauseSimulation();

    void PauseInput();

    void UnpauseInput();
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_PAUSE_CHALLENGEPAUSEMANAGER_H
