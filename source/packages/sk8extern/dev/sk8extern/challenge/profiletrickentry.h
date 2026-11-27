// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ProfileTrickEntry: the attribute type of an AI skater profile's trick weights.

#ifndef SK8EXTERN_CHALLENGE_PROFILETRICKENTRY_H
#define SK8EXTERN_CHALLENGE_PROFILETRICKENTRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "score/trickpattern.h"
#include "sk8extern/challenge/modelinfo.h"

namespace Sk8 {
namespace AI {

/// One trick of an AI skater profile (the ai_skater_profiles attribute class's ollie and nollie
/// trick weight arrays): the scorable trick and its weight in the AI's choice of tricks.
struct ProfileTrickEntry
{
    Sk8::Score::EScorableID ID;
    float Weight;
};

} // namespace AI
} // namespace Sk8

#endif // SK8EXTERN_CHALLENGE_PROFILETRICKENTRY_H
