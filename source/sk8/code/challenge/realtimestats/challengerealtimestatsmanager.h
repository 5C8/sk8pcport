// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengeRealTimeStatsManager: real-time statistics of a running challenge.

#ifndef CHALLENGE_REALTIMESTATS_CHALLENGEREALTIMESTATSMANAGER_H
#define CHALLENGE_REALTIMESTATS_CHALLENGEREALTIMESTATSMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "actorseparationdistancemodule.h"

namespace Sk8 {
namespace Challenge {

/// Real-time challenge statistics: while switched on, Update measures the separation distance of two chosen actors.
class ChallengeRealTimeStatsManager
{
    ActorSeparationDistanceModule mActorDistanceSeparationModule;
    bool mContinuouslyGetSeparationDistance;
    int mDistanceActorOneID;
    int mDistanceActorTwoID;

public:
    // 0x829B25B0
    ChallengeRealTimeStatsManager()
        : mContinuouslyGetSeparationDistance(false)
        , mDistanceActorOneID(0)
        , mDistanceActorTwoID(0)
    {
    }

    // 0x829B2600
    ~ChallengeRealTimeStatsManager()
    {
    }

    void Update();

    // 0x82F9A418
    void StartGetSeparationDistance()
    {
        mContinuouslyGetSeparationDistance = true;
    }

    // 0x82F9A428
    void StopGetSeparationDistance()
    {
        mContinuouslyGetSeparationDistance = false;
    }

    // 0x82F9A438
    void SetDistanceActorIDs(int actorOneID, int actorTwoID)
    {
        mDistanceActorOneID = actorOneID;
        mDistanceActorTwoID = actorTwoID;
    }
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_REALTIMESTATS_CHALLENGEREALTIMESTATSMANAGER_H
