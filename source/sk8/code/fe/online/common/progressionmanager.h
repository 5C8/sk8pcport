// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Online front end progression manager: the local player's trick and race levels and points.

#ifndef FE_ONLINE_COMMON_PROGRESSIONMANAGER_H
#define FE_ONLINE_COMMON_PROGRESSIONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"

namespace Sk8 {
namespace FE {

/// The local player's online progression: trick and race levels, current points and points to the next level.
class ProgressionManager
{
    Sk8::Net::ProgressionLevel mTrickProgressionLevel;
    Sk8::Net::ProgressionLevel mRaceProgressionLevel;
    float mCurrentTrickPoints;
    float mCurrentRacePoints;
    float mTrickPointsToNextLevel;
    float mRacePointsToNextLevel;
public:
    ProgressionManager();
    ~ProgressionManager();
    Sk8::Net::ProgressionLevel GetCurrentRaceLevel() { return mRaceProgressionLevel; }
    Sk8::Net::ProgressionLevel GetCurrentTrickLevel() { return mTrickProgressionLevel; }
    Sk8::Net::ProgressionLevel GetNextRaceLevel() { return static_cast<Sk8::Net::ProgressionLevel>(mRaceProgressionLevel + 1); }  // not clamped at PL_Icon
    Sk8::Net::ProgressionLevel GetNextTrickLevel() { return static_cast<Sk8::Net::ProgressionLevel>(mTrickProgressionLevel + 1); }
    float GetPointsToNextRaceLevel();
    float GetPointsToNextTrickLevel();

    void SetCurrentRaceLevel(Sk8::Net::ProgressionLevel level) { mRaceProgressionLevel = level; }
    void SetCurrentRacePoints(float points) { mCurrentRacePoints = points; }
    void SetCurrentTrickLevel(Sk8::Net::ProgressionLevel level) { mTrickProgressionLevel = level; }
    void SetCurrentTrickPoints(float points) { mCurrentTrickPoints = points; }

    void Reset();

    const bool GetIsReady() const;
};

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_COMMON_PROGRESSIONMANAGER_H
