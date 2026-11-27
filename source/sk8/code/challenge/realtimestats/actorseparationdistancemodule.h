// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ActorSeparationDistanceModule: distance between two challenge actors.

#ifndef CHALLENGE_REALTIMESTATS_ACTORSEPARATIONDISTANCEMODULE_H
#define CHALLENGE_REALTIMESTATS_ACTORSEPARATIONDISTANCEMODULE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Challenge {

/// Measures the distance between two challenge actors (by actor ID).
class ActorSeparationDistanceModule
{
public:
    ActorSeparationDistanceModule();

    // 0x829B25A8
    ~ActorSeparationDistanceModule()
    {
    }

    float GetActorSeparationDistance(int actorOneID, int actorTwoID);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_REALTIMESTATS_ACTORSEPARATIONDISTANCEMODULE_H
