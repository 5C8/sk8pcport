// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::FollowMeMissionBackEnd: back-end data of a follow-me mission.

#ifndef BE_MISSIONS_BE_FOLLOWMEMISSION_H
#define BE_MISSIONS_BE_FOLLOWMEMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"
#include "be/missions/be_filmmission.h"
namespace Sk8 {
namespace BE {

/// Back-end data of a follow-me mission (follow a skater): subtitle and description, the distance
/// to the followee and its allowed range, and the warning and recovery speech (line, character,
/// followee, delay before the warning, repeat time).
class FollowMeMissionBackEnd : public BaseMissionBackEnd
{
    eastl::basic_string<char,eastl::allocator> mSubTitleHal;
    eastl::basic_string<char,eastl::allocator> mDescriptionHal;
    float mDistance;
    int mMinDistance;
    int mMaxDistance;
    int mWarningSpeechID;
    Sk8::Audio::eSk8Characters mWarningCharacter;
    Sk8::Audio::eSk8Spch_Follow_ID mWarningFollowee;
    int mRecoverySpeechID;
    Sk8::Audio::eSk8Characters mRecoveryCharacter;
    int mTimeBeforeWarningPlayed;
    int mRepeatTime;

public:
    FollowMeMissionBackEnd();

    virtual ~FollowMeMissionBackEnd();

    const float GetDistance() const;

    // 0x829E7B58
    void SetDistance(float distance)
    {
        mDistance = distance;
    }

    virtual void GrabDataFromDatabase();

    virtual void GrabUpdatingDataFromDatabase();

    void Init();

    // 0x82F9C608
    void SetMinDistance(int minDist)
    {
        mMinDistance = minDist;
    }

    // 0x82F9C618
    const int GetMinDistance() const
    {
        return mMinDistance;
    }

    // 0x82F9C628
    void SetMaxDistance(int maxDist)
    {
        mMaxDistance = maxDist;
    }

    const int GetMaxDistance() const;

    // 0x82F9C638
    void SetWarningSpeechID(int warningID)
    {
        mWarningSpeechID = warningID;
    }

    // 0x82F9C648
    const int GetWarningSpeechID() const
    {
        return mWarningSpeechID;
    }

    // 0x82F9C658
    void SetRecoverySpeechID(int warningID)
    {
        mRecoverySpeechID = warningID;
    }

    // 0x82F9C668
    const int GetRecoverySpeechID() const
    {
        return mRecoverySpeechID;
    }

    // 0x82F9C678
    void SetTimeBeforeWarningPlayed(int time)
    {
        mTimeBeforeWarningPlayed = time;
    }

    // 0x82F9C688
    const int GetTimeBeforeWarningPlayed() const
    {
        return mTimeBeforeWarningPlayed;
    }

    // 0x82F9C698
    void SetRepeatTime(int time)
    {
        mRepeatTime = time;
    }

    // 0x82F9C6A8
    const int GetRepeatTime() const
    {
        return mRepeatTime;
    }

    // 0x82F9C6B8
    void SetWarningCharacter(Sk8::Audio::eSk8Characters warningCharacter)
    {
        mWarningCharacter = warningCharacter;
    }

    // 0x82F9C6C8
    Sk8::Audio::eSk8Characters GetWarningCharacter()
    {
        return mWarningCharacter;
    }

    // 0x82F9C6D8
    void SetWarningFollowee(Sk8::Audio::eSk8Spch_Follow_ID followee)
    {
        mWarningFollowee = followee;
    }

    // 0x82F9C6E8
    Sk8::Audio::eSk8Spch_Follow_ID GetWarningFollowee()
    {
        return mWarningFollowee;
    }

    // 0x82F9C6F8
    void SetRecoveryCharacter(Sk8::Audio::eSk8Characters recoveryCharacter)
    {
        mRecoveryCharacter = recoveryCharacter;
    }

    // 0x82F9C708
    Sk8::Audio::eSk8Characters GetRecoveryCharacter()
    {
        return mRecoveryCharacter;
    }
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_FOLLOWMEMISSION_H
