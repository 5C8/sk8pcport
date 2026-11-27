// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChallengeRuntime::cState: a state of a challenge state graph.

#ifndef CHALLENGE_STATEGRAPH_STATE_H
#define CHALLENGE_STATEGRAPH_STATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/challenge_states.h"

namespace ChallengeRuntime {

/// State of a challenge state graph: an instance of the generated attribute class challenge_states (made from a
/// RefSpec or the state's key); IsCompleteState and IsTerminationState compare its state attribute with "complete" and
/// "terminate".
class cState : public Attrib::Gen::challenge_states
{
public:
    cState(const Attrib::RefSpec &refSpec);

    cState(const unsigned __int64 &stateKey);

    virtual ~cState();

    bool IsCompleteState() const;

    bool IsTerminationState() const;
};

} // namespace ChallengeRuntime

/// States of the printf format parser of the C runtime (output.c); a global enum of the PDB that the generator put in
/// this header because of its name (it has nothing to do with the challenge state graph).
enum STATE
{
    ST_NORMAL = 0,
    ST_PERCENT = 1,
    ST_FLAG = 2,
    ST_WIDTH = 3,
    ST_DOT = 4,
    ST_PRECIS = 5,
    ST_SIZE = 6,
    ST_TYPE = 7,
    ST_INVALID = 8,
};

#endif // CHALLENGE_STATEGRAPH_STATE_H
