// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Statistics back-end module: career statistics, milestones, personal bests, achievements and injury log.

#ifndef BE_BE_STATS_H
#define BE_BE_STATS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"
#include "be_online.h"
#include "be/beMemoryCard/dev/include/imemcardsavable.hpp"
#include "physics/physdata.h"
#include "be/be_tricks.h"
namespace Sk8 {
namespace BE {

/// Back-end module of the player's career statistics (BE_MODULE_STATS), saved to the memory card as
/// "STATISTICS": the statistics table, milestones, personal bests, achievement progress and the
/// injury log per skeleton part, all kept in static tables.
class StatsBackEnd : public IBackEndModule, public EA::Memcard::IMemcardSavable
{
public:
    /// Milestones (career goals), indices into mMilestoneInfo.
    enum eMilestone
    {
        eMilestone_Complete_All_challenges = 0,
        eMilestone_Cause_1_chase = 1,
        eMilestone_Cause_5_chases = 2,
        eMilestone_Cause_25_chases = 3,
        eMilestone_Cause_50_chases = 4,
        eMilestone_Escape_from_1_chase = 5,
        eMilestone_Escape_from_5_chases = 6,
        eMilestone_Escape_from_25_chases = 7,
        eMilestone_Escape_from_50_chases = 8,
        eMilestone_Spent_1_hour_in_no_skate_zone = 9,
        eMilestone_Spent_3_hours_in_no_skate_zone = 10,
        eMilestone_Played_Skate_24_hours = 11,
        eMilestone_Break_100_Bones = 12,
        eMilestone_Break_Each_Bone_10_Times = 13,
        eMilestone_5_minute_of_Air_Time = 14,
        eMilestone_Owned_A_Spot = 15,
        eMilestone_Owned_All_The_Spots = 16,
        eMilestone_Do_Every_Flip_Trick = 17,
        eMilestone_Do_Every_Trick = 18,
        eMilestone_Complete_Every_Pro_Challenge = 19,
        eMilestone_Won_All_Photo = 20,
        eMilestone_Won_All_Film = 21,
        eMilestone_Skated_10_Kilometre = 22,
        eMilestone_Skated_100_Kilometres = 23,
        eMilestone_First_In_All_Contests = 24,
        eMilestone_First_In_All_Races = 25,
        eMilestone_Grind_a_Kilometre = 26,
        eMilestone_Total = 27,
    };

    /// Tracked statistics and stat events, indices into mStatsInfo.
    enum eStatistic
    {
        eStatistic_Total_Grind_Distance = 0,
        eStatistic_Total_Air_Grab_Time = 1,
        eStatistic_Number_of_Flip_Tricks = 2,
        eStatistic_Number_of_Body_Flips = 3,
        eStatistic_Percentage_Successful_Body_Flips = 4,
        eStatistic_Number_of_Late_Flips = 5,
        eStatistic_Percentage_Successful_Late_Flip = 6,
        eStatistic_Shopping_At_Joel_Money_Spent = 7,
        eStatistic_Shopping_At_Slappy_Money_Spent = 8,
        eStatistic_Shopping_At_Adidas_Money_Spent = 9,
        eStatistic_Number_of_Pushes = 10,
        eStatistic_Number_of_Mongo_Pushes = 11,
        eStatistic_Cash_Total_Money_Earned = 12,
        eStatistic_Cash_Total_Money_Spent = 13,
        eStatistic_Cash_Highest_Bank_Balance = 14,
        eStatistic_Shopping_Boards_Owned = 15,
        eStatistic_Shopping_Percentage_of_content_purchased = 16,
        eStatistic_Distance_Travelled = 17,
        eStatistic_Number_Of_Wipeouts = 18,
        eStatistic_Injury_Total_Bones_Broken = 19,
        eStatistic_Head_Hit = 20,
        eStatistic_Groin_Hit = 21,
        eStatistic_Time_Played = 22,
        eStatistic_Public_Transport_Number_of_times_used = 23,
        eStatistic_Chase_Number_of_Chases_Caused = 24,
        eStatistic_Chase_Perc_Chases_Escaped = 25,
        eStatistic_Total_Chase_Time = 26,
        eStatistic_Looking_at_Stats = 27,
        eStatistic_Total_Time_in_No_Skate_Zones = 28,
        eStatistic_Chase_Number_of_Chases_Caught = 29,
        eStatistic_Number_of_Escape_from_Chases = 30,
        eStatistic_Number_of_Chase_by_Security_Guard = 31,
        eStatistic_Number_of_Chase_by_Jock = 32,
        eStatistic_Do_A_FlipTrick = 33,
        eStatistic_Number_of_Takedown_by_Security_Guard = 34,
        eStatistic_Attempted_Late_Flips = 35,
        eStatistic_Successful_Late_Flips = 36,
        eStatistic_Attempted_Flip_Tricks = 37,
        eStatistic_Successful_Flip_Tricks = 38,
        eStatistic_Attempted_Grabs = 39,
        eStatistic_Successful_Grabs = 40,
        eStatistic_Attempted_Grinds = 41,
        eStatistic_Successful_Grinds = 42,
        eStatistic_Attempted_Body_Flips = 43,
        eStatistic_Successful_Body_Flips = 44,
        eStatistic_Challenge_Completed = 45,
        eStatistic_Challenge_Film_Completed = 46,
        eStatistic_Challenge_Photo_Completed = 47,
        eStatistic_Challenge_Pro_Completed = 48,
        eStatistic_Challenge_Race_Completed = 49,
        eStatistic_Challenge_Contest_Completed = 50,
        eStatistic_Challenge_Tutorial = 51,
        eStatistic_Challenge_Own_A_Spot = 52,
        eStatistic_UnlockLocation = 53,
        eStatistic_UnlockSponsorship = 54,
        eStatistic_Contest_Won = 55,
        eStatistic_Race_Won = 56,
        eStatistic_Do_A_Trick = 57,
        eStatistic_Money_Earned = 58,
        eStatistic_Air_Time = 59,
        eStatistic_Milestone_Completed = 60,
        eStatistic_Replay_Saved = 61,
        eStatistic_Time_Played_In_FreeSkate = 62,
        eStatistic_Point_Line = 63,
        eStatistic_Buy_An_Item = 64,
        eStatistic_Total_Purchaseable_Items = 65,
        eStatistic_Total = 66,
    };

    /// Personal-best records, indices into mPersonalBestsInfo.
    enum ePersonalBests
    {
        ePersonalBests_Highest_Sequence_Score = 0,
        ePersonalBests_Longest_Sequence_Time = 1,
        ePersonalBests_Most_Tricks_In_A_Sequence = 2,
        ePersonalBests_Longest_Sequence_In_A_Chase = 3,
        ePersonalBests_Highest_Line_Score = 4,
        ePersonalBests_Longest_Line_Time = 5,
        ePersonalBests_Most_Tricks_In_A_Line = 6,
        ePersonalBests_Longest_Line_In_A_Chase = 7,
        ePersonalBests_Longest_Chase = 8,
        ePersonalBests_Longest_Air_Time = 9,
        ePersonalBests_Longest_Powerslide = 10,
        ePersonalBests_Longest_Manual = 11,
        ePersonalBests_Longest_Grind = 12,
        ePersonalBests_Highest_Launch = 13,
        ePersonalBests_Biggest_Drop = 14,
        ePersonalBests_Most_Broken_Bones = 15,
        ePersonalBests_Total = 16,
        ePersonalBests_None = 17,
    };

    /// Skeleton parts the injury log counts bruises, sprains and breaks for (mInjuryLogInfo).
    enum eSkeletonParts
    {
        eSkeletonPart_SKATEBOARD_ROOT = 0,
        eSkeletonPart_NECK1 = 1,
        eSkeletonPart_NECK = 2,
        eSkeletonPart_LEFTHAND = 3,
        eSkeletonPart_LEFTFOREARM = 4,
        eSkeletonPart_LEFTARM = 5,
        eSkeletonPart_LEFTSHOULDER = 6,
        eSkeletonPart_RIGHTHAND = 7,
        eSkeletonPart_RIGHTFOREARM = 8,
        eSkeletonPart_RIGHTARM = 9,
        eSkeletonPart_RIGHTSHOULDER = 10,
        eSkeletonPart_SPINE3 = 11,
        eSkeletonPart_SPINE2 = 12,
        eSkeletonPart_SPINE1 = 13,
        eSkeletonPart_SPINE = 14,
        eSkeletonPart_LEFTTOEBASE = 15,
        eSkeletonPart_LEFTFOOT = 16,
        eSkeletonPart_LEFTLEG = 17,
        eSkeletonPart_LEFTUPLEG = 18,
        eSkeletonPart_RIGHTTOEBASE = 19,
        eSkeletonPart_RIGHTFOOT = 20,
        eSkeletonPart_RIGHTLEG = 21,
        eSkeletonPart_RIGHTUPLEG = 22,
        eSkeletonPart_HIPS = 23,
        eSkeletonPart_Total = 24,
    };

    /// Xbox Live achievements the module tracks progress for, indices into mAchievementsInfo.
    enum eAchievements
    {
        eAchievements_Buy_50_Clothing_articles = 0,
        eAchievements_Finish_all_the_tutorials = 1,
        eAchievements_Save_a_Replay = 2,
        eAchievements_Spent_5_hours_free_skating = 3,
        eAchievements_Earn_1_Milestone = 4,
        eAchievements_Unlock_1_Location = 5,
        eAchievements_Get_the_cover_of_The_Skateboard_Mag = 6,
        eAchievements_Get_the_cover_of_Thrasher_Magazine = 7,
        eAchievements_Earn_Half_Milestones = 8,
        eAchievements_Performed_all_Tricks_in_the_Trick_Book = 9,
        eAchievements_Beat_a_Pro = 10,
        eAchievements_Meet_all_the_Pros = 11,
        eAchievements_Own_all_the_spots = 12,
        eAchievements_Unlock_all_locations = 13,
        eAchievements_Beat_all_Challenges = 14,
        eAchievements_Earn_all_Milestones = 15,
        eAchievements_Complete_all_medical_Milestones = 16,
        eAchievements_Complete_all_Films = 17,
        eAchievements_Complete_all_Races = 18,
        eAchievements_Complete_all_Contests = 19,
        eAchievements_Complete_all_Photos = 20,
        eAchievements_Become_Amateur = 21,
        eAchievements_Win_Both_XGames = 22,
        eAchievements_Pro_Model_Board = 23,
        eAchievements_10K_Point_Line = 24,
        eAchievements_Perform_A_Rocket_Air = 25,
        eAchievements_Earn_All_4_Sponsorships = 26,
        eAchievements_Total = 27,
    };

    /// Table rows: one per statistic, milestone, personal best, achievement and skeleton part
    /// (display name or HAL string, current value, flags).
    struct tStatsInfo
    {
        bool mVisible;
        const char *mName;
        float mStatisticValue;
    };

    struct tMilestoneInfo
    {
        const char *mName;
        bool mAchieved;
        float mRunningValue;
    };

    struct tPersonalBestInfo
    {
        float mStatisticValue;
        float mThreshold;
        const char *mName;
        bool mHudDisplay;
        int mSpeechEventId;
        bool mbBroken;
        bool mbRecorded;
        bool mbNotReadByHUD;
    };

    struct tAchievementInfo
    {
        int mId;
        bool mCompleted;
    };

    struct tInjuryLogInfo
    {
        const char *mNameHAL;
        unsigned int mBruiseCount;
        unsigned int mSprainCount;
        unsigned int mBreakCount;
    };

    static const float MILESTONE33_VALUE;
    static const float MILESTONE34_VALUE;
    static const float MILESTONE37_VALUE;
private:
    bool mLoading;
    static StatsBackEnd::tMilestoneInfo mMilestoneInfo[27];
    static StatsBackEnd::tStatsInfo mStatsInfo[66];
    static StatsBackEnd::tPersonalBestInfo mPersonalBestsInfo[16];
    static StatsBackEnd::tAchievementInfo mAchievementsInfo[27];
    static StatsBackEnd::tInjuryLogInfo mInjuryLogInfo[24];
    static char mScratchBuffer[64];

public:
    StatsBackEnd();

    // 0x838E7948
    virtual ~StatsBackEnd()
    {
    }

    virtual void Init();

    virtual void Purge();

    int GetStatsCount() const;

    const char *GetStatsName(StatsBackEnd::eStatistic item);

    const char *GetStatsValue(StatsBackEnd::eStatistic item);

    // 0x8383BDE8
    float GetStatsData(StatsBackEnd::eStatistic item) const
    {
        return StatsBackEnd::mStatsInfo[item].mStatisticValue;
    }

    void UpdateStats(StatsBackEnd::eStatistic item, float value, bool bForce);

    // 0x83834D58
    int GetMilestoneCount() const
    {
        return eMilestone_Total;
    }

    // 0x83834D68
    bool IsMilestoneAchieved(StatsBackEnd::eMilestone item) const
    {
        return StatsBackEnd::mMilestoneInfo[item].mAchieved;
    }

    const char *GetMilestoneName(StatsBackEnd::eMilestone item);

    const char *GetMilestoneValue(StatsBackEnd::eMilestone item);

    // 0x83834D90
    int GetPersonalBestsCount() const
    {
        return ePersonalBests_Total;
    }

    // 0x82E84390
    float GetPersonalBests(StatsBackEnd::ePersonalBests item) const
    {
        return StatsBackEnd::mPersonalBestsInfo[item].mStatisticValue;
    }

    bool GetPersonalBestsShowOnHUD(StatsBackEnd::ePersonalBests item) const;

    bool HasPersonalBestBeenBroken(StatsBackEnd::ePersonalBests item) const;

    // 0x82E843B8
    bool HasPersonalBestBeenRecorded(StatsBackEnd::ePersonalBests item) const
    {
        return StatsBackEnd::mPersonalBestsInfo[item].mbRecorded;
    }

    // 0x83834DA0
    bool HasPersonalBestBeenTaggedForUI(StatsBackEnd::ePersonalBests item) const
    {
        return StatsBackEnd::mPersonalBestsInfo[item].mbNotReadByHUD;
    }

    // 0x83834DC8
    void ClearPersonalBestUITag(StatsBackEnd::ePersonalBests item)
    {
        StatsBackEnd::mPersonalBestsInfo[item].mbNotReadByHUD = false;
    }

    const char *GetPersonalBestsName(StatsBackEnd::ePersonalBests item);

    const char *GetPersonalBestsValue(StatsBackEnd::ePersonalBests item);

    void UpdatePersonalBests(StatsBackEnd::ePersonalBests item, float value);

    int GetInjuryCount(StatsBackEnd::eSkeletonParts item, Sk8::Physics::eSkeletonDamageLevel injuryLevel);

    void UpdateInjury(StatsBackEnd::eSkeletonParts item, Sk8::Physics::eSkeletonDamageLevel injuryLevel, float value);

    virtual void LoadData();

    virtual void SaveData();

    virtual void DefaultData();

    void RecordPersonalBests(StatsBackEnd::ePersonalBests item);

    void ClearPersonalBestFlags();

    bool IsRecordingAllowed();

    int ConvertUnits(int metervalue);

    float ConvertUnits(float metervalue);

    void secondsToFormattedTime(float time, int &retHr, int &retMin, int &retSec, int &retMSec);

private:
    void GetMetricText(char *pBuffer, unsigned int halid, int value);

    void GetMetricText(char *pBuffer, unsigned int halid, float value);

    void UpdateMilestone(StatsBackEnd::eMilestone item, float value);

    void UpdateAchievement(StatsBackEnd::eAchievements item, float value);

    eUnitsType GetDistanceUnit();
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_STATS_H
