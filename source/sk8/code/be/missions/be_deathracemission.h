// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::DeathRaceMissionBackEnd: back end (race HUD, lap and gate texts, leaderboard) of the death race missions.

#ifndef BE_MISSIONS_BE_DEATHRACEMISSION_H
#define BE_MISSIONS_BE_DEATHRACEMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Back end of the death race missions: racer count, the race description texts, the player's position, lap, lap and
/// race times and missed gates, and the split and lap time update counters; it overrides the leaderboard and race HUD
/// texts and formats times with LocalizeTime.
class DeathRaceMissionBackEnd : public BaseMissionBackEnd
{
protected:
    int mNumberOfSkaters;
    eastl::basic_string<char,eastl::allocator> mRaceDescriptionID;
    eastl::basic_string<char,eastl::allocator> mRaceConditionsID;
    eastl::basic_string<char,eastl::allocator> mRaceAdditionalInfoID;
    int mPlayerPosition;
    int mPlayerCurrentLap;
    int mTotalLaps;
    float mPlayerLapTime;
    float mTotalRaceTimeSeconds;
    float mExpiringTime;
    int mPlayerGatesMissed;
    int mTotalGates;
    bool mDrawLeaderSeperationLine;
private:
    int mActiveDeathRaceMission;
    int mSplitTimeUpdateCount;
    int mLapTimeUpdateCount;
    static const int kUpdateCycles = 4;
    bool mShowLapTime;

public:
    DeathRaceMissionBackEnd();

    virtual ~DeathRaceMissionBackEnd();

    void SetActiveDeathRaceMission(int index);

    const int GetActiveDeathRaceMission();

    void Init();

    void Purge();

    // 0x83836450
    const int GetNumberOfSkaters()
    {
        return mNumberOfSkaters;
    }

    const int GetPlayerCurrentLap();

    // 0x838364F8
    const int GetTotalLaps()
    {
        return mTotalLaps;
    }

    // 0x83836518
    const float GetPlayerLapTime()
    {
        return mPlayerLapTime;
    }

    // 0x83836528
    const float GetTotalRaceTime()
    {
        return mTotalRaceTimeSeconds;
    }

    const float GetExpiringTime();

    // 0x83836538
    const int GetPlayerPosition()
    {
        return mPlayerPosition;
    }

    const int GetPlayerGatesMissed();

    // 0x83836508
    const int GetTotalGates()
    {
        return mTotalGates;
    }

    virtual void GrabDataFromDatabase();

    virtual void GrabUpdatingDataFromDatabase();

    void LocalizeTime(char *localizedTimeStr, float time);

    virtual int GetLeaderboardPlayerIndex(int row) const;

    virtual const char *GetLeaderboardCellText(int row, int column);

    virtual void SetLeaderboardType(eLeaderboardType leaderboardType);

    virtual const char *GetRaceHUDCurrentPlayerValue();

    virtual const char *GetRaceHUDPlayerValue(int playerIndex);

    // 0x838EA2B0
    virtual eRaceHUDStyle GetRaceHUDStyle()
    {
        return eRaceHUDStyle_AboveAndBelow;
    }

    virtual const char *GetRaceHUDLapField();
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_DEATHRACEMISSION_H
