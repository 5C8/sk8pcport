// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::DemoMissionBackEnd: mission back end of the demo events.

#ifndef BE_MISSIONS_BE_DEMOMISSION_H
#define BE_MISSIONS_BE_DEMOMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Mission back end of the demo events (eChallengeTypes_Demo): the crowd intensity and its goal, the time left and the
/// forfeit time left, and the event leaderboard.
class DemoMissionBackEnd : public BaseMissionBackEnd
{
    int mCrowdIntensity;
    int mCrowdIntensityGoal;
    int mTimeLeft;
    int mForfeitTimeLeft;

public:
    DemoMissionBackEnd();

    virtual ~DemoMissionBackEnd();

    // 0x82F9C5E8
    void SetCrowdIntensity(int val)
    {
        mCrowdIntensity = val;
    }

    // 0x83836568
    int GetCrowdIntensity() const
    {
        return mCrowdIntensity;
    }

    // 0x82F9C5F8
    void SetCrowdIntensityGoal(int val)
    {
        mCrowdIntensityGoal = val;
    }

    // 0x83836578
    int GetCrowdIntensityGoal() const
    {
        return mCrowdIntensityGoal;
    }

    // 0x838EA4C0
    virtual void GrabDataFromDatabase()
    {
    }

    void SetTimeLeft(int timeLeft);

    int GetTimeLeft() const;

    void SetForfeitTimeLeft(int timeLeft);

    int GetForfeitTimeLeft() const;

    const char *GetLeaderboardRowClip();

    virtual const char *GetLeaderboardCellText(int row, int column);

    virtual eSk8HUDLeaderboardBottomScreen GetLeaderboardBottomState();

    virtual const char *GetLeaderboardMessage();

    virtual eSk8HUDLeaderboardOptions GetLeaderboardOptions();
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_DEMOMISSION_H
