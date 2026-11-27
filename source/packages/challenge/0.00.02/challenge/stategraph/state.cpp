// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChallengeRuntime::cState: a state of a challenge state graph (a challenge_states attribute instance).

#include "state.h"

#include <string.h>

namespace ChallengeRuntime {

/**
  \brief Makes the state from the key of its challenge_states collection.
  \param stateKey  Collection key of the state.
*/
// 0x8377C5F8
cState::cState(const unsigned __int64 &stateKey)
    : Attrib::Gen::challenge_states(stateKey, 0)
{
}

/**
  \brief Makes the state from a reference to its challenge_states collection.
  \param refSpec  Reference to the state's collection.
*/
// 0x8377A170
cState::cState(const Attrib::RefSpec &refSpec)
    : Attrib::Gen::challenge_states(refSpec, 0)
{
}

// 0x8377A220
cState::~cState()
{
}

/**
  \brief Whether this is the graph's "complete" state.
  \return  true when the state's Name is "complete".
*/
// 0x8377A238
bool cState::IsCompleteState() const
{
    return strcmp(Name(), "complete") == 0;
}

/**
  \brief Whether this is the graph's "terminate" state.
  \return  true when the state's Name is "terminate".
*/
// 0x8377A2C0
bool cState::IsTerminationState() const
{
    return strcmp(Name(), "terminate") == 0;
}

} // namespace ChallengeRuntime
