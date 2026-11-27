// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengePauseManager: pauses and resumes the simulation and the input for challenge scripts.

#include "challengepausemanager.h"

#include "main/pauseman.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {
namespace Challenge {

// 0x829E7010
ChallengePauseManager::ChallengePauseManager()
{
}

/**
  \brief Pauses the simulation: pushes the challenge pause state on the pause manager.
*/
// 0x829F0690
void ChallengePauseManager::PauseSimulation()
{
    SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> >::Get().Push(kPAUSE_STATE_CHALLENGE);
}

/**
  \brief Resumes the simulation: pulls the challenge pause state from the pause manager.
*/
// 0x829F0708
void ChallengePauseManager::UnpauseSimulation()
{
    SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> >::Get().Pull(kPAUSE_STATE_CHALLENGE);
}

/**
  \brief Blocks the player input: pushes the transition manager pause state.
*/
// 0x829F0780
void ChallengePauseManager::PauseInput()
{
    SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> >::Get().Push(kPAUSE_STATE_TRANSITIONMANAGER);
}

/**
  \brief Restores the player input: pulls the transition manager pause state.
*/
// 0x829F07F8
void ChallengePauseManager::UnpauseInput()
{
    SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> >::Get().Pull(kPAUSE_STATE_TRANSITIONMANAGER);
}

} // namespace Challenge
} // namespace Sk8
