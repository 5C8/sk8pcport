// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BE::StatsBackEnd: the career statistics, milestones, personal bests, achievement progress
/// and injury log, their display texts and their memory card chunk ("STATISTICS").
#include "be_stats.h"

#include "be_game.h"
#include "be_profile.h"
#include "be_tricks.h"
#include "audio/audiosystem.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_medicalbill.h"
#include "be/cac/be_cac.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/apt/aptintegration.h"
#include "net/netachievements.h"
#include "score/trickdatabase.h"
#include "score/trickscoringsettings.h"
#include "sim/sim.h"

#include <string.h>

static cVarBoolRef kbAllowPersonalBestsAnytime("FE", "kbAllowPersonalBestsAnytime", "Allow Personal Bests anytime", false, NULL);

namespace Sk8 {
namespace BE {

const float StatsBackEnd::MILESTONE33_VALUE = 10000.0f;
const float StatsBackEnd::MILESTONE34_VALUE = 100000.0f;
const float StatsBackEnd::MILESTONE37_VALUE = 1000.0f;
StatsBackEnd::tMilestoneInfo StatsBackEnd::mMilestoneInfo[27] = {
    { "ID_RECORD_MILESTONES_01", false, 0.0f }, { "ID_RECORD_MILESTONES_06", false, 0.0f }, { "ID_RECORD_MILESTONES_07", false, 0.0f },
    { "ID_RECORD_MILESTONES_08", false, 0.0f }, { "ID_RECORD_MILESTONES_09", false, 0.0f }, { "ID_RECORD_MILESTONES_10", false, 0.0f },
    { "ID_RECORD_MILESTONES_11", false, 0.0f }, { "ID_RECORD_MILESTONES_12", false, 0.0f }, { "ID_RECORD_MILESTONES_13", false, 0.0f },
    { "ID_RECORD_MILESTONES_15", false, 0.0f }, { "ID_RECORD_MILESTONES_16", false, 0.0f }, { "ID_RECORD_MILESTONES_19", false, 0.0f },
    { "ID_RECORD_MILESTONES_44", false, 0.0f }, { "ID_RECORD_MILESTONES_45", false, 0.0f }, { "ID_RECORD_MILESTONES_21", false, 0.0f },
    { "ID_RECORD_MILESTONES_22", false, 0.0f }, { "ID_RECORD_MILESTONES_23", false, 0.0f }, { "ID_RECORD_MILESTONES_24", false, 0.0f },
    { "ID_RECORD_MILESTONES_25", false, 0.0f }, { "ID_RECORD_MILESTONES_26", false, 0.0f }, { "ID_RECORD_MILESTONES_42", false, 0.0f },
    { "ID_RECORD_MILESTONES_43", false, 0.0f }, { "ID_RECORD_MILESTONES_33", false, 0.0f }, { "ID_RECORD_MILESTONES_34", false, 0.0f },
    { "ID_RECORD_MILESTONES_35", false, 0.0f }, { "ID_RECORD_MILESTONES_36", false, 0.0f }, { "ID_RECORD_MILESTONES_37", false, 0.0f }
};
// Value, display threshold, name, shown on the HUD, camera man speech event, broken/recorded/HUD flags.
StatsBackEnd::tPersonalBestInfo StatsBackEnd::mPersonalBestsInfo[16] = {
    { 0.0f, 500.0f, "ID_RECORD_BESTS_01", false, 929, false, false, false }, { 0.0f, 9.0f, "ID_RECORD_BESTS_02", false, 929, false, false, false },
    { 0.0f, 6.0f, "ID_RECORD_BESTS_03", true, 929, false, false, false }, { 0.0f, 6.0f, "ID_RECORD_BESTS_04", true, 943, false, false, false },
    { 0.0f, 2000.0f, "ID_RECORD_BESTS_05", true, 943, false, false, false }, { 0.0f, 35.0f, "ID_RECORD_BESTS_06", false, 934, false, false, false },
    { 0.0f, 4.0f, "ID_RECORD_BESTS_07", true, 943, false, false, false }, { 0.0f, 12.0f, "ID_RECORD_BESTS_08", true, 943, false, false, false },
    { 0.0f, 10.0f, "ID_RECORD_BESTS_09", false, 603, false, false, false }, { 0.0f, 2.0f, "ID_RECORD_BESTS_10", true, 943, false, false, false },
    { 0.0f, 4.0f, "ID_RECORD_BESTS_11", false, 943, false, false, false }, { 0.0f, 15.0f, "ID_RECORD_BESTS_12", true, 943, false, false, false },
    { 0.0f, 5.0f, "ID_RECORD_BESTS_13", true, 933, false, false, false }, { 0.0f, 2.0f, "ID_RECORD_BESTS_14", false, 932, false, false, false },
    { 0.0f, 2.0f, "ID_RECORD_BESTS_15", false, 928, false, false, false }, { 0.0f, 2.0f, "ID_RECORD_BESTS_16", false, 830, false, false, false }
};
StatsBackEnd::tStatsInfo StatsBackEnd::mStatsInfo[66] = {
    { true, "ID_RECORD_STATS_03", 0.0f }, { true, "ID_RECORD_STATS_05", 0.0f }, { true, "ID_RECORD_STATS_08", 0.0f }, { true, "ID_RECORD_STATS_09", 0.0f },
    { true, "ID_RECORD_STATS_10", 0.0f }, { true, "ID_RECORD_STATS_82", 0.0f }, { true, "ID_RECORD_STATS_84", 0.0f }, { true, "ID_RECORD_STATS_14", 0.0f },
    { true, "ID_RECORD_STATS_15", 0.0f }, { true, "ID_RECORD_STATS_83", 0.0f }, { true, "ID_RECORD_STATS_20", 0.0f }, { true, "ID_RECORD_STATS_19", 0.0f },
    { true, "ID_RECORD_STATS_17", 0.0f }, { true, "ID_RECORD_STATS_16", 0.0f }, { true, "ID_RECORD_STATS_18", 0.0f }, { true, "ID_RECORD_STATS_38", 0.0f },
    { true, "ID_RECORD_STATS_39", 0.0f }, { true, "ID_RECORD_STATS_21", 0.0f }, { true, "ID_RECORD_STATS_85", 0.0f }, { true, "ID_RECORD_STATS_27", 0.0f },
    { true, "ID_RECORD_STATS_32", 0.0f }, { true, "ID_RECORD_STATS_33", 0.0f }, { true, "ID_RECORD_STATS_30", 0.0f }, { true, "ID_RECORD_STATS_31", 0.0f },
    { true, "ID_RECORD_STATS_35", 0.0f }, { true, "ID_RECORD_STATS_86", 0.0f }, { true, "ID_RECORD_STATS_46", 0.0f }, { true, "ID_RECORD_STATS_37", 0.0f },
    { true, "ID_RECORD_STATS_50", 0.0f }, { false, "ID_RECORD_STATS_36", 0.0f }, { false, "ID_RECORD_STATS_49", 0.0f }, { false, "ID_RECORD_STATS_40", 0.0f },
    { false, "ID_RECORD_STATS_41", 0.0f }, { false, "NULL", 0.0f }, { false, "ID_RECORD_STATS_43", 0.0f }, { false, "ID_RECORD_STATS_44", 0.0f },
    { false, "ID_RECORD_STATS_45", 0.0f }, { false, "ID_RECORD_STATS_76", 0.0f }, { false, "ID_RECORD_STATS_77", 0.0f }, { false, "ID_RECORD_STATS_78", 0.0f },
    { false, "ID_RECORD_STATS_79", 0.0f }, { false, "ID_RECORD_STATS_80", 0.0f }, { false, "ID_RECORD_STATS_81", 0.0f }, { false, "ID_RECORD_STATS_74", 0.0f },
    { false, "ID_RECORD_STATS_75", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f },
    { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f },
    { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f },
    { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f }, { false, "NULL", 0.0f },
    { false, "NULL", 0.0f }, { false, "NULL", 0.0f }
};
// Xbox Live achievement ids (Net::AchievementType) and whether each was granted.
StatsBackEnd::tAchievementInfo StatsBackEnd::mAchievementsInfo[27] = {
    { 0, false }, { 2, false }, { 3, false }, { 4, false }, { 1, false }, { 6, false }, { 7, false }, { 8, false }, { 11, false },
    { 12, false }, { 33, false }, { 5, false }, { 10, false }, { 32, false }, { 13, false }, { 14, false }, { 43, false }, { 39, false },
    { 40, false }, { 41, false }, { 42, false }, { 36, false }, { 9, false }, { 38, false }, { 34, false }, { 35, false }, { 37, false }
};
StatsBackEnd::tInjuryLogInfo StatsBackEnd::mInjuryLogInfo[24] = {
    { "ID_SKELETON_SKATEBOARD_ROOT", 0, 0, 0 }, { "ID_SKELETON_PART_NECK1", 0, 0, 0 }, { "ID_SKELETON_PART_NECK", 0, 0, 0 },
    { "ID_SKELETON_PART_LEFTHAND", 0, 0, 0 }, { "ID_SKELETON_PART_LEFTFOREARM", 0, 0, 0 }, { "ID_SKELETON_PART_LEFTARM", 0, 0, 0 },
    { "ID_SKELETON_PART_LEFTSHOULDER", 0, 0, 0 }, { "ID_SKELETON_PART_RIGHTHAND", 0, 0, 0 }, { "ID_SKELETON_PART_RIGHTFOREARM", 0, 0, 0 },
    { "ID_SKELETON_PART_RIGHTARM", 0, 0, 0 }, { "ID_SKELETON_PART_RIGHTSHOULDER", 0, 0, 0 }, { "ID_SKELETON_PART_SPINE3", 0, 0, 0 },
    { "ID_SKELETON_PART_SPINE2", 0, 0, 0 }, { "ID_SKELETON_PART_SPINE1", 0, 0, 0 }, { "ID_SKELETON_PART_SPINE", 0, 0, 0 },
    { "ID_SKELETON_PART_LEFTTOEBASE", 0, 0, 0 }, { "ID_SKELETON_PART_LEFTFOOT", 0, 0, 0 }, { "ID_SKELETON_PART_LEFTLEG", 0, 0, 0 },
    { "ID_SKELETON_PART_LEFTUPLEG", 0, 0, 0 }, { "ID_SKELETON_PART_RIGHTTOEBASE", 0, 0, 0 }, { "ID_SKELETON_PART_RIGHTFOOT", 0, 0, 0 },
    { "ID_SKELETON_PART_RIGHTLEG", 0, 0, 0 }, { "ID_SKELETON_PART_RIGHTUPLEG", 0, 0, 0 }, { "ID_SKELETON_PART_HIPS", 0, 0, 0 }
};
char StatsBackEnd::mScratchBuffer[64];

/// Localized string ids of the statistic texts.
enum
{
    kLocIdPercent = 0x17216A00,         ///< A percentage (body flip and chase escape rates).
    kLocIdPercentRatio = 0x64EC7B2B,    ///< A percentage (late flip rate, share of the content bought).
    kLocIdDistanceFeet = 0xBE745EEF,    ///< A short distance (float), imperial.
    kLocIdDistanceMetres = 0x7F263AA8,  ///< A short distance (float), metric.
    kLocIdLongDistanceFeet = 0x413C56DA,   ///< A long distance (int), imperial.
    kLocIdLongDistanceMetres = 0x92099686, ///< A long distance (int), metric.
    kLocIdMilestone33 = 0x10C41AF1,     ///< Milestone text "skate MILESTONE33_VALUE" (ID_RECORD_MILESTONES_33).
    kLocIdMilestone34 = 0x10C41AF2,     ///< Milestone text "skate MILESTONE34_VALUE" (ID_RECORD_MILESTONES_34).
    kLocIdMilestone37 = 0x10C41AF5      ///< Milestone text "grind MILESTONE37_VALUE" (ID_RECORD_MILESTONES_37).
};

/// Imperial distances are the metric value times this (approximately metres to feet).
enum { kFeetPerMetre = 3, kBreaksPerBoneMilestone = 10, kBecomeAmateurDelayMS = 5000 };

typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > ProgressionManagerHolder;
#line 70
// 0x8387A310
StatsBackEnd::StatsBackEnd()
: IBackEndModule(BE_MODULE_STATS), IMemcardSavable("STATISTICS"), mLoading(false)
{
}
// 0x8387A380
/// Starts every personal best at its display threshold.
void StatsBackEnd::Init()
{
    for (int i = 0; i < ePersonalBests_Total; i++)
    {
        StatsBackEnd::mPersonalBestsInfo[i].mStatisticValue = StatsBackEnd::mPersonalBestsInfo[i].mThreshold;
    }
}


// 0x8387A3E0
void StatsBackEnd::Purge()
{
}
// 0x8387A3E8
/// Number of statistics shown on the statistics screen.
int StatsBackEnd::GetStatsCount() const
{
    int count = 0;
    for (int i = 0; i < eStatistic_Total; i++)
    {

        if (StatsBackEnd::mStatsInfo[i].mVisible) count++;
    }
    return count;
}

// 0x8387A450
const char *StatsBackEnd::GetStatsName(StatsBackEnd::eStatistic item)
{
    XCORE_ASSERT((int)item>=0 && item<eStatistic_Total);

    return StatsBackEnd::mStatsInfo[item].mName;
}
// 0x8387A4C0
/// The display text of a statistic (in mScratchBuffer).
const char *StatsBackEnd::GetStatsValue(StatsBackEnd::eStatistic item)
{
    memset(StatsBackEnd::mScratchBuffer, 0, sizeof(StatsBackEnd::mScratchBuffer) - 1);

    switch (item)
    {
        // Success rates of attempts: 0 % until there is an attempt.
        case eStatistic_Percentage_Successful_Body_Flips:
            if (StatsBackEnd::mStatsInfo[eStatistic_Attempted_Body_Flips].mStatisticValue > 0.0f)
            {
                float tempVal = 100.0f * StatsBackEnd::mStatsInfo[eStatistic_Successful_Body_Flips].mStatisticValue / StatsBackEnd::mStatsInfo[eStatistic_Attempted_Body_Flips].mStatisticValue;
                EA::Localizer::LocalizerManager::FormatString(StatsBackEnd::mScratchBuffer, kLocIdPercent, tempVal);
            }
            else
            {
                EA::Localizer::LocalizerManager::FormatString(StatsBackEnd::mScratchBuffer, kLocIdPercent, 0);
            }
            break;
        case eStatistic_Chase_Perc_Chases_Escaped:
            if (StatsBackEnd::mStatsInfo[eStatistic_Chase_Number_of_Chases_Caused].mStatisticValue > 0.0f)
            {
                float tempVal = 100.0f * StatsBackEnd::mStatsInfo[eStatistic_Number_of_Escape_from_Chases].mStatisticValue / StatsBackEnd::mStatsInfo[eStatistic_Chase_Number_of_Chases_Caused].mStatisticValue;
                EA::Localizer::LocalizerManager::FormatString(StatsBackEnd::mScratchBuffer, kLocIdPercent, tempVal);
            }
            else
            {
                EA::Localizer::LocalizerManager::FormatString(StatsBackEnd::mScratchBuffer, kLocIdPercent, 0);
            }
            break;
        case eStatistic_Shopping_Percentage_of_content_purchased:
        {

            float tempVal = 0.0f;

            if (StatsBackEnd::mStatsInfo[eStatistic_Total_Purchaseable_Items].mStatisticValue > 0.0f)
            {
                tempVal = 100.0f * (StatsBackEnd::mStatsInfo[eStatistic_Buy_An_Item].mStatisticValue / StatsBackEnd::mStatsInfo[eStatistic_Total_Purchaseable_Items].mStatisticValue);
            }
            EA::Localizer::LocalizerManager::FormatString(StatsBackEnd::mScratchBuffer, kLocIdPercentRatio, tempVal);
        }

            break;
        case eStatistic_Number_of_Late_Flips:


            EA::Localizer::LocalizerManager::FormatNumber(StatsBackEnd::mScratchBuffer, StatsBackEnd::mStatsInfo[eStatistic_Attempted_Late_Flips].mStatisticValue, true, 0);

            break;
        case eStatistic_Percentage_Successful_Late_Flip:
        {

            float tempVal = 0.0f;

            if (StatsBackEnd::mStatsInfo[eStatistic_Attempted_Late_Flips].mStatisticValue > 0.0f)
            {
                tempVal = 100.0f * (StatsBackEnd::mStatsInfo[eStatistic_Successful_Late_Flips].mStatisticValue / StatsBackEnd::mStatsInfo[eStatistic_Attempted_Late_Flips].mStatisticValue);
            }

            EA::Localizer::LocalizerManager::FormatString(StatsBackEnd::mScratchBuffer, kLocIdPercentRatio, tempVal);
        }
            break;
        case eStatistic_Shopping_Boards_Owned:
        {

            CACBackEnd *cacBE = (CACBackEnd *)BackEndManager::GetInterface(BE_MODULE_CAC);
            int NumBoards = cacBE->GetNumberOfItemsOwned(SKATE_DECK, PLAYER1);
            StatsBackEnd::mStatsInfo[item].mStatisticValue = (float)NumBoards;
            EA::Localizer::LocalizerManager::FormatNumber(StatsBackEnd::mScratchBuffer, StatsBackEnd::mStatsInfo[item].mStatisticValue, true, 0);
        }
            break;
        case eStatistic_Total_Grind_Distance:


            if (GetDistanceUnit() == eUnitsType_Imperial)
            {
                GetMetricText(StatsBackEnd::mScratchBuffer, kLocIdDistanceFeet, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            }
            else
            {
                GetMetricText(StatsBackEnd::mScratchBuffer, kLocIdDistanceMetres, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            }

            break;
        case eStatistic_Distance_Travelled:


            if (GetDistanceUnit() == eUnitsType_Imperial)
            {
                GetMetricText(StatsBackEnd::mScratchBuffer, kLocIdLongDistanceFeet, (int)StatsBackEnd::mStatsInfo[item].mStatisticValue);
            }
            else
            {
                GetMetricText(StatsBackEnd::mScratchBuffer, kLocIdLongDistanceMetres, (int)StatsBackEnd::mStatsInfo[item].mStatisticValue);
            }

            break;
        case eStatistic_Shopping_At_Joel_Money_Spent:
        case eStatistic_Shopping_At_Slappy_Money_Spent:
        case eStatistic_Shopping_At_Adidas_Money_Spent:
        case eStatistic_Cash_Total_Money_Earned:
        case eStatistic_Cash_Total_Money_Spent:
        case eStatistic_Cash_Highest_Bank_Balance:


            EA::Localizer::LocalizerManager::FormatCurrency(StatsBackEnd::mScratchBuffer, StatsBackEnd::mStatsInfo[item].mStatisticValue, true);

            break;
        case eStatistic_Total_Air_Grab_Time:
        case eStatistic_Time_Played:
        case eStatistic_Total_Chase_Time:
        case eStatistic_Total_Time_in_No_Skate_Zones:
        {
            int hour = 0, min = 0, sec = 0, millisec = 0;

            secondsToFormattedTime(StatsBackEnd::mStatsInfo[item].mStatisticValue, hour, min, sec, millisec);
            EA::Localizer::LocalizerManager::FormatTime(StatsBackEnd::mScratchBuffer, hour, min, sec, millisec, true, 0);

            // Time followed by the localized unit.
            unsigned int hash = EA::Localizer::LocalizerManager::StringHash("ID_COMMON_METRIC_TIME");
            char Buff[32];
            EA::Localizer::LocalizerManager::GetPackedString(Buff, sizeof(Buff), hash, true);
            rw::core::stdc::StringCat(StatsBackEnd::mScratchBuffer, " ");
            rw::core::stdc::StringCat(StatsBackEnd::mScratchBuffer, Buff);
        }
            break;
        default:

            EA::Localizer::LocalizerManager::FormatNumber(StatsBackEnd::mScratchBuffer, StatsBackEnd::mStatsInfo[item].mStatisticValue, true, 0);
            break;
    }

    return StatsBackEnd::mScratchBuffer;
}

// 0x8387AA98
void StatsBackEnd::UpdateStats(StatsBackEnd::eStatistic item, float value, bool bForce)
{
    if (!bForce && !IsRecordingAllowed())
    {

        return;
    }
    // Adds value (the bank balance high and the point line take it as their value) and updates
    // the milestones and achievements the statistic counts for.
    switch (item)
    {
        case eStatistic_Chase_Number_of_Chases_Caused:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_Cause_1_chase, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Cause_5_chases, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Cause_25_chases, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Cause_50_chases, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Number_of_Escape_from_Chases:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_Escape_from_1_chase, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Escape_from_5_chases, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Escape_from_25_chases, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Escape_from_50_chases, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Distance_Travelled:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_Skated_10_Kilometre, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Skated_100_Kilometres, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Total_Grind_Distance:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_Grind_a_Kilometre, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Air_Time:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_5_minute_of_Air_Time, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Milestone_Completed:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateAchievement(eAchievements_Earn_1_Milestone, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Earn_Half_Milestones, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Earn_all_Milestones, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Complete_all_medical_Milestones, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Replay_Saved:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateAchievement(eAchievements_Save_a_Replay, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Cash_Highest_Bank_Balance:
            if (value > StatsBackEnd::mStatsInfo[item].mStatisticValue)
            {
                StatsBackEnd::mStatsInfo[item].mStatisticValue = value;
            }
            break;
        case eStatistic_Challenge_Completed:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateAchievement(eAchievements_Beat_all_Challenges, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Win_Both_XGames, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Pro_Model_Board, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Get_the_cover_of_Thrasher_Magazine, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Get_the_cover_of_The_Skateboard_Mag, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Complete_All_challenges, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Challenge_Tutorial:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateAchievement(eAchievements_Finish_all_the_tutorials, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Challenge_Film_Completed:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_Won_All_Film, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Complete_all_Films, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Become_Amateur, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Challenge_Photo_Completed:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_Won_All_Photo, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Complete_all_Photos, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Challenge_Pro_Completed:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_Complete_Every_Pro_Challenge, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Beat_a_Pro, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Meet_all_the_Pros, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Challenge_Own_A_Spot:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateAchievement(eAchievements_Own_all_the_spots, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Owned_A_Spot, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Owned_All_The_Spots, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_UnlockLocation:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateAchievement(eAchievements_Unlock_1_Location, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Unlock_all_locations, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_UnlockSponsorship:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateAchievement(eAchievements_Earn_All_4_Sponsorships, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Challenge_Race_Completed:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_First_In_All_Races, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Complete_all_Races, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Challenge_Contest_Completed:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_First_In_All_Contests, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Complete_all_Contests, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Total_Air_Grab_Time:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            break;
        case eStatistic_Number_of_Body_Flips:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            break;
        case eStatistic_Time_Played:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            // Free skate time: whenever a main challenge could be started.
            if (TheSimulation::IsValid())
            {
                if (TheSimulation::Get().GetChallengeSys().GetActivityManager().CanStartMainChallenge())
                {
                    StatsBackEnd::mStatsInfo[eStatistic_Time_Played_In_FreeSkate].mStatisticValue += value;
                    UpdateAchievement(eAchievements_Spent_5_hours_free_skating, StatsBackEnd::mStatsInfo[eStatistic_Time_Played_In_FreeSkate].mStatisticValue);
                }
            }
            UpdateMilestone(eMilestone_Played_Skate_24_hours, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Total_Time_in_No_Skate_Zones:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;

            if (TheSimulation::IsValid())
            {
                if (TheSimulation::Get().GetChallengeSys().GetActivityManager().CanStartMainChallenge())
                {
                    UpdateMilestone(eMilestone_Spent_1_hour_in_no_skate_zone, StatsBackEnd::mStatsInfo[item].mStatisticValue);
                    UpdateMilestone(eMilestone_Spent_3_hours_in_no_skate_zone, StatsBackEnd::mStatsInfo[item].mStatisticValue);
                }
            }
            break;
        case eStatistic_Do_A_Trick:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateAchievement(eAchievements_Perform_A_Rocket_Air, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateAchievement(eAchievements_Performed_all_Tricks_in_the_Trick_Book, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Do_Every_Trick, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;

        case eStatistic_Do_A_FlipTrick:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_Do_Every_Flip_Trick, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;


        case eStatistic_Point_Line:
            StatsBackEnd::mStatsInfo[item].mStatisticValue = value;
            UpdateAchievement(eAchievements_10K_Point_Line, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Buy_An_Item:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateAchievement(eAchievements_Buy_50_Clothing_articles, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        case eStatistic_Injury_Total_Bones_Broken:
            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            UpdateMilestone(eMilestone_Break_100_Bones, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            UpdateMilestone(eMilestone_Break_Each_Bone_10_Times, StatsBackEnd::mStatsInfo[item].mStatisticValue);
            break;
        default:

            StatsBackEnd::mStatsInfo[item].mStatisticValue += value;
            break;
    }
}

// 0x8387BAD0
const char *StatsBackEnd::GetMilestoneName(StatsBackEnd::eMilestone item)
{
    switch (item)
    {
        char tempBuffer[64]; // distance milestones: their distance in the player's units
        case eMilestone_Skated_10_Kilometre:
        {
            if (GetDistanceUnit() == eUnitsType_Metric)
            {
                GetMetricText(tempBuffer, kLocIdLongDistanceMetres, (int)MILESTONE33_VALUE);
            }
            else
            {
                GetMetricText(tempBuffer, kLocIdLongDistanceFeet, (int)MILESTONE33_VALUE);
            }
            // The milestone text takes the distance without its first character.

            EA::Localizer::LocalizerManager::FormatString(StatsBackEnd::mScratchBuffer, kLocIdMilestone33, &tempBuffer[1]);
        }
            break;
        case eMilestone_Skated_100_Kilometres:
        {
            if (GetDistanceUnit() == eUnitsType_Metric)
            {
                GetMetricText(tempBuffer, kLocIdLongDistanceMetres, (int)MILESTONE34_VALUE);
            }
            else
            {
                GetMetricText(tempBuffer, kLocIdLongDistanceFeet, (int)MILESTONE34_VALUE);
            }


            EA::Localizer::LocalizerManager::FormatString(StatsBackEnd::mScratchBuffer, kLocIdMilestone34, &tempBuffer[1]);
        }
            break;
        case eMilestone_Grind_a_Kilometre:
        {
            if (GetDistanceUnit() == eUnitsType_Metric)
            {
                GetMetricText(tempBuffer, kLocIdLongDistanceMetres, (int)MILESTONE37_VALUE);
            }
            else
            {
                GetMetricText(tempBuffer, kLocIdLongDistanceFeet, (int)MILESTONE37_VALUE);
            }

            XCORE_PRINT("FE", "MILESTONE37_VALUE = %f\n", MILESTONE37_VALUE);
            XCORE_PRINT("FE", "tempBuffer = %s\n", tempBuffer);

            EA::Localizer::LocalizerManager::FormatString(StatsBackEnd::mScratchBuffer, kLocIdMilestone37, &tempBuffer[1]);
        }
            break;
        default:

            rw::core::stdc::StringCopy(StatsBackEnd::mScratchBuffer, StatsBackEnd::mMilestoneInfo[item].mName);
            break;
    }

    XCORE_PRINT("FE", "mScratchBuffer = %s\n", StatsBackEnd::mScratchBuffer);

    return StatsBackEnd::mScratchBuffer;
}

// 0x8387BDD0
const char *StatsBackEnd::GetMilestoneValue(StatsBackEnd::eMilestone item)
{
    rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "%.2f", StatsBackEnd::mMilestoneInfo[item].mRunningValue);
    return StatsBackEnd::mScratchBuffer;
}

// 0x8387BE38
void StatsBackEnd::UpdateMilestone(StatsBackEnd::eMilestone item, float value)
{
    if (!IsRecordingAllowed())
        return;

    bool achieved = StatsBackEnd::mMilestoneInfo[item].mAchieved;
    // Achieved once value (the statistic the milestone counts) reaches its goal.
    switch (item)
    {
        case eMilestone_Cause_1_chase:
        case eMilestone_Escape_from_1_chase:
        case eMilestone_Owned_A_Spot:

            if (value >= 1.0f) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_Cause_5_chases:
        case eMilestone_Escape_from_5_chases:


            if (value >= 5.0f) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_Cause_25_chases:
        case eMilestone_Escape_from_25_chases:


            if (value >= 25.0f) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_Cause_50_chases:
        case eMilestone_Escape_from_50_chases:


            if (value >= 50.0f) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_Skated_10_Kilometre:


            if (value >= MILESTONE33_VALUE) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_Skated_100_Kilometres:


            if (value >= MILESTONE34_VALUE) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_Break_100_Bones:


            if (value >= 100.0f) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_Break_Each_Bone_10_Times:
        {
            // Every part the medical bill counts must have been broken 10 times.
            BackEndState_MedicalBill *medicalBillBE = (BackEndState_MedicalBill *)SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_MedicalBill);
            bool bMilestone = true;

            for (int i = 0; i < eSkeletonPart_Total; i++)
            {
                if (!medicalBillBE->IsPartIgnored((Physics::SkeletonData::PartIndex)i) && StatsBackEnd::mInjuryLogInfo[i].mBreakCount < kBreaksPerBoneMilestone)
                {
                    bMilestone = false;
                    break;
                }
            }
            StatsBackEnd::mMilestoneInfo[item].mAchieved = bMilestone;
        }
            break;
        case eMilestone_Won_All_Film:
        {

            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_Film);
            if (value >= total) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;
        }
            break;
        case eMilestone_Won_All_Photo:
        {

            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_Photo);
            if (value >= total) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;
        }
            break;
        case eMilestone_Owned_All_The_Spots:
        {

            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_OwnTheSpot);
            if (value >= total) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;
        }
            break;
        case eMilestone_First_In_All_Races:
        {

            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_DeathRace);
            total += ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_SpotRace);
            if (value >= total) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;
        }
            break;
        case eMilestone_First_In_All_Contests:
        {

            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_BestTrick);
            total += ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_Jam);
            total += ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_MegaRamp);
            total += ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_StreetSkating);

            if (value >= total) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;
        }
            break;
        case eMilestone_Complete_All_challenges:
        {

            int total = ProgressionManagerHolder::Get().GetPlayableChallengeCount();
            if (value >= total) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

        }
            break;
        case eMilestone_Complete_Every_Pro_Challenge:
        {

            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_Pro);
            if (value >= total) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;
        }
            break;
        case eMilestone_Spent_1_hour_in_no_skate_zone:


            if (value >= 3600.0f) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_Spent_3_hours_in_no_skate_zone:


            if (value >= 10800.0f) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_Played_Skate_24_hours:
            // 43200 seconds: the goal is 12 hours, although the name says 24.

            if (value >= 43200.0f) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_5_minute_of_Air_Time:


            if (value >= 300.0f) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;

            break;
        case eMilestone_Do_Every_Flip_Trick:
        {

            TricksBackEnd *pTrickBE = (TricksBackEnd *)BackEndManager::GetInterface(BE_MODULE_TRICKS);
            int total = pTrickBE->GetMaxTrickBookFlipTricks();

            if (value >= total) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;
        }
            break;
        case eMilestone_Do_Every_Trick:
        {

            TricksBackEnd *pTrickBE = (TricksBackEnd *)BackEndManager::GetInterface(BE_MODULE_TRICKS);
            int total = pTrickBE->GetMaxTrickBookTricks();

            if (value >= total) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;
        }
            break;
        case eMilestone_Grind_a_Kilometre:


            if (value >= MILESTONE37_VALUE) StatsBackEnd::mMilestoneInfo[item].mAchieved = true;
            break;
        default:
            break;
    }





    if (!achieved && StatsBackEnd::mMilestoneInfo[item].mAchieved)
    {
        StatsBackEnd::mMilestoneInfo[item].mRunningValue = value;


        UpdateStats(eStatistic_Milestone_Completed, 1.0f, false);
    }
}

// 0x8387C660
const char *StatsBackEnd::GetPersonalBestsName(StatsBackEnd::ePersonalBests item)
{

    rw::core::stdc::StringCopy(StatsBackEnd::mScratchBuffer, StatsBackEnd::mPersonalBestsInfo[item].mName);
    return StatsBackEnd::mScratchBuffer;
}

// 0x8387C6B0
/// The display text of a personal best (in mScratchBuffer); a hyphen below its threshold.
const char *StatsBackEnd::GetPersonalBestsValue(StatsBackEnd::ePersonalBests item)
{
    memset(StatsBackEnd::mScratchBuffer, 0, sizeof(StatsBackEnd::mScratchBuffer) - 1);

    if (StatsBackEnd::mPersonalBestsInfo[item].mStatisticValue < StatsBackEnd::mPersonalBestsInfo[item].mThreshold)
    {
        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "%s", "ID_COMMON_HYPHEN");
    }
    else
    {
        switch (item)
        {
            case ePersonalBests_Highest_Sequence_Score:
            case ePersonalBests_Most_Tricks_In_A_Sequence:
            case ePersonalBests_Highest_Line_Score:
            case ePersonalBests_Most_Tricks_In_A_Line:
            case ePersonalBests_Most_Broken_Bones:
                EA::Localizer::LocalizerManager::FormatNumber(StatsBackEnd::mScratchBuffer, StatsBackEnd::mPersonalBestsInfo[item].mStatisticValue, true, 0);
                break;
            case ePersonalBests_Longest_Sequence_Time:
            case ePersonalBests_Longest_Sequence_In_A_Chase:
            case ePersonalBests_Longest_Line_Time:
            case ePersonalBests_Longest_Line_In_A_Chase:
            case ePersonalBests_Longest_Chase:
            case ePersonalBests_Longest_Air_Time:
            {

                int hour = 0, min = 0, sec = 0, millisec = 0;

                secondsToFormattedTime(StatsBackEnd::mPersonalBestsInfo[item].mStatisticValue, hour, min, sec, millisec);
                EA::Localizer::LocalizerManager::FormatTime(StatsBackEnd::mScratchBuffer, hour, min, sec, millisec, true, 0);

                unsigned int hash = EA::Localizer::LocalizerManager::StringHash("ID_COMMON_METRIC_TIME");
                char Buff[32];
                EA::Localizer::LocalizerManager::GetPackedString(Buff, sizeof(Buff), hash, true);
                rw::core::stdc::StringCat(StatsBackEnd::mScratchBuffer, " ");
                rw::core::stdc::StringCat(StatsBackEnd::mScratchBuffer, Buff);
                break;
            }
            case ePersonalBests_Longest_Powerslide:
            case ePersonalBests_Longest_Manual:
            case ePersonalBests_Longest_Grind:
            case ePersonalBests_Highest_Launch:
            case ePersonalBests_Biggest_Drop:

                if (GetDistanceUnit() == eUnitsType_Imperial)
                {
                    GetMetricText(StatsBackEnd::mScratchBuffer, kLocIdDistanceFeet, StatsBackEnd::mPersonalBestsInfo[item].mStatisticValue);
                }
                else
                {
                    GetMetricText(StatsBackEnd::mScratchBuffer, kLocIdDistanceMetres, StatsBackEnd::mPersonalBestsInfo[item].mStatisticValue);
                }
                break;
            default:
                break;
        }
    }








    return StatsBackEnd::mScratchBuffer;
}

// 0x8387C910
bool StatsBackEnd::GetPersonalBestsShowOnHUD(StatsBackEnd::ePersonalBests item) const
{

    return StatsBackEnd::mPersonalBestsInfo[item].mHudDisplay;
}
// 0x8387C938
/// Statistics are recorded only in single player, while in game and not while loading them.
bool StatsBackEnd::IsRecordingAllowed()
{


    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);


    if (gameBackEnd->GetGameMode() != CommonBackEnd::GM_SinglePlayer || mLoading || gameBackEnd->GetGameState() != GameBackEnd::eGameState_In_Game)
    {
        return false;
    }

    return true;
}
// 0x8387C9A0
/// Records a new personal best above the old one and the display threshold (not in tutorials).
void StatsBackEnd::UpdatePersonalBests(StatsBackEnd::ePersonalBests item, float value)
{
    if (!kbAllowPersonalBestsAnytime && !IsRecordingAllowed())


        return;


    MissionBackEndManager *missionBackEnd = (MissionBackEndManager *)BackEndManager::GetInterface(BE_MODULE_MISSION);
    if (missionBackEnd != NULL && MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_Tutorial)
        return;

    if (value > StatsBackEnd::mPersonalBestsInfo[item].mStatisticValue && value > StatsBackEnd::mPersonalBestsInfo[item].mThreshold)
    {

        StatsBackEnd::mPersonalBestsInfo[item].mStatisticValue = value;
        StatsBackEnd::mPersonalBestsInfo[item].mbBroken = true;
    }
}

// 0x8387CA98
void StatsBackEnd::LoadData()
{
    mLoading = true;
    // Unknown or missing entries keep their defaults; the personal best flags are cleared.

    for (int i = 0; i < eAchievements_Total; i++)
    {
        bool value = false;
        if (ReadHashSkipUnknownHashValues(i)) // achievements are keyed by their index
        {
            ReadBool(value, true);
            StatsBackEnd::mAchievementsInfo[i].mCompleted = value;
        }
    }

    for (int i = 0; i < eStatistic_Total; i++)
    {
        float value = 0.0f;
        if (ReadHashSkipUnknownHashValues(StatsBackEnd::mStatsInfo[i].mName))
        {
            ReadFloat(value, true);
            StatsBackEnd::mStatsInfo[i].mStatisticValue = value;
        }
    }
    for (int i = 0; i < eMilestone_Total; i++)
    {
        bool value = false;
        if (ReadHashSkipUnknownHashValues(StatsBackEnd::mMilestoneInfo[i].mName))
        {
            ReadBool(value, true);
            StatsBackEnd::mMilestoneInfo[i].mAchieved = value;
        }
    }
    for (int i = 0; i < ePersonalBests_Total; i++)
    {
        float value = 0.0f;
        if (ReadHashSkipUnknownHashValues(StatsBackEnd::mPersonalBestsInfo[i].mName))
        {
            ReadFloat(value, true);
            StatsBackEnd::mPersonalBestsInfo[i].mStatisticValue = value;
        }
        StatsBackEnd::mPersonalBestsInfo[i].mbRecorded = false;
        StatsBackEnd::mPersonalBestsInfo[i].mbBroken = false;
        StatsBackEnd::mPersonalBestsInfo[i].mbNotReadByHUD = false;
    }


    for (int i = 0; i < eSkeletonPart_Total; i++)
    {
        int bruiseCount = 0;
        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "InjuryLog:BruiseCount_%d", i);
        if (ReadHashSkipUnknownHashValues(StatsBackEnd::mScratchBuffer))
        {
            ReadInt(bruiseCount, true);
        }
        StatsBackEnd::mInjuryLogInfo[i].mBruiseCount = bruiseCount;

        int sprainCount = 0;
        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "InjuryLog:SprainCount_%d", i);
        if (ReadHashSkipUnknownHashValues(StatsBackEnd::mScratchBuffer))
        {
            ReadInt(sprainCount, true);
        }
        StatsBackEnd::mInjuryLogInfo[i].mSprainCount = sprainCount;

        int breakCount = 0;
        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "InjuryLog:BreakCount_%d", i);
        if (ReadHashSkipUnknownHashValues(StatsBackEnd::mScratchBuffer))
        {
            ReadInt(breakCount, true);
        }
        StatsBackEnd::mInjuryLogInfo[i].mBreakCount = breakCount;
    }


    TricksBackEnd *pTrickBE = (TricksBackEnd *)BackEndManager::GetInterface(BE_MODULE_TRICKS);
    unsigned int numTricks = SingletonHolder<Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Score::TrickDatabase> >::Get().GetNumTricksInAttribulator();
    for (unsigned int i = 0; i < numTricks; i++)
    {
        // Per trick: "a_<name>" attempts, "s_<name>" successes, "w_<name>" wipeouts.
        Score::TrickScoringSettings trick(i);
        const char *key = trick.GetTrickName();

        int attemptCount = 0;
        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "a_%s", key);
        if (ReadHashSkipUnknownHashValues(StatsBackEnd::mScratchBuffer))
        {
            ReadInt(attemptCount, true);
        }
        pTrickBE->LoadTrickAttemptCount(key, attemptCount);

        int successCount = 0;
        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "s_%s", key);
        if (ReadHashSkipUnknownHashValues(StatsBackEnd::mScratchBuffer))
        {
            ReadInt(successCount, true);
        }
        pTrickBE->LoadTrickSuccessCount(key, successCount);

        int wipeoutCount = 0;
        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "w_%s", key);
        if (ReadHashSkipUnknownHashValues(StatsBackEnd::mScratchBuffer))
        {
            ReadInt(wipeoutCount, true);
        }
        pTrickBE->LoadTrickWipeoutCount(key, wipeoutCount);
    }

    mLoading = false;
}
// 0x8387D0D0
/// Writes the statistics chunk (see LoadData for the keys).
void StatsBackEnd::SaveData()
{
    for (int i = 0; i < eAchievements_Total; i++)
    {
        WriteBoolToChunk(i, StatsBackEnd::mAchievementsInfo[i].mCompleted);
    }
    for (int i = 0; i < eStatistic_Total; i++)
    {
        WriteFloatToChunk(EA::Localizer::LocalizerManager::StringHash(StatsBackEnd::mStatsInfo[i].mName), StatsBackEnd::mStatsInfo[i].mStatisticValue);
    }
    for (int i = 0; i < eMilestone_Total; i++)
    {
        WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash(StatsBackEnd::mMilestoneInfo[i].mName), StatsBackEnd::mMilestoneInfo[i].mAchieved);
    }
    for (int i = 0; i < ePersonalBests_Total; i++)
    {
        WriteFloatToChunk(EA::Localizer::LocalizerManager::StringHash(StatsBackEnd::mPersonalBestsInfo[i].mName), StatsBackEnd::mPersonalBestsInfo[i].mStatisticValue);
    }

    for (int i = 0; i < eSkeletonPart_Total; i++)
    {
        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "InjuryLog:BruiseCount_%d", i);
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash(StatsBackEnd::mScratchBuffer), StatsBackEnd::mInjuryLogInfo[i].mBruiseCount);

        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "InjuryLog:SprainCount_%d", i);
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash(StatsBackEnd::mScratchBuffer), StatsBackEnd::mInjuryLogInfo[i].mSprainCount);

        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "InjuryLog:BreakCount_%d", i);
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash(StatsBackEnd::mScratchBuffer), StatsBackEnd::mInjuryLogInfo[i].mBreakCount);
    }


    TricksBackEnd *pTrickBE = (TricksBackEnd *)BackEndManager::GetInterface(BE_MODULE_TRICKS);
    unsigned int numTricks = SingletonHolder<Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Score::TrickDatabase> >::Get().GetNumTricksInAttribulator();
    for (unsigned int i = 0; i < numTricks; i++)
    {
        Score::TrickScoringSettings trick(i);
        const char *key = trick.GetTrickName();
        unsigned int attemptCount = pTrickBE->GetTrickAttemptCount(key);
        unsigned int successCount = pTrickBE->GetTrickSuccessCount(key);
        unsigned int wipeoutCount = pTrickBE->GetTrickWipeoutCount(key);

        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "a_%s", key);
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash(StatsBackEnd::mScratchBuffer), attemptCount);

        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "s_%s", key);
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash(StatsBackEnd::mScratchBuffer), successCount);

        rw::core::stdc::Snprintf(StatsBackEnd::mScratchBuffer, sizeof(StatsBackEnd::mScratchBuffer), "w_%s", key);
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash(StatsBackEnd::mScratchBuffer), wipeoutCount);
    }
}
// 0x8387D540
/// Resets every statistic, milestone, achievement flag, personal best, injury count and trick count.
void StatsBackEnd::DefaultData()
{
    for (int i = 0; i < eMilestone_Total; i++)
    {
        StatsBackEnd::mMilestoneInfo[i].mAchieved = false;
        StatsBackEnd::mMilestoneInfo[i].mRunningValue = 0.0f;
    }

    for (int i = 0; i < eStatistic_Total; i++)
    {
        StatsBackEnd::mStatsInfo[i].mStatisticValue = 0.0f;
    }

    for (int i = 0; i < eAchievements_Total; i++)
    {
        StatsBackEnd::mAchievementsInfo[i].mCompleted = false;
    }
    for (int i = 0; i < ePersonalBests_Total; i++)
    {
        StatsBackEnd::mPersonalBestsInfo[i].mStatisticValue = 0.0f;
        StatsBackEnd::mPersonalBestsInfo[i].mbBroken = false;
        StatsBackEnd::mPersonalBestsInfo[i].mbRecorded = false;
        StatsBackEnd::mPersonalBestsInfo[i].mbNotReadByHUD = false;
    }


    for (int i = 0; i < eSkeletonPart_Total; i++)
    {
        StatsBackEnd::mInjuryLogInfo[i].mBruiseCount = 0;
        StatsBackEnd::mInjuryLogInfo[i].mSprainCount = 0;
        StatsBackEnd::mInjuryLogInfo[i].mBreakCount = 0;
    }


    TricksBackEnd *pTrickBE = (TricksBackEnd *)BackEndManager::GetInterface(BE_MODULE_TRICKS);
    unsigned int numTricks = SingletonHolder<Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Score::TrickDatabase> >::Get().GetNumTricksInAttribulator();
    for (unsigned int i = 0; i < numTricks; i++)
    {

        Score::TrickScoringSettings trick(i);
        const char *key = trick.GetTrickName();

        pTrickBE->LoadTrickAttemptCount(key, 0);
        pTrickBE->LoadTrickSuccessCount(key, 0);
        pTrickBE->LoadTrickWipeoutCount(key, 0);
    }
}

// 0x8387D808
void StatsBackEnd::ClearPersonalBestFlags()
{
    bool bPersonalBestsBroken = false;
    int idToPlay = 0;
    // Personal bests recorded this run become HUD notifications; the camera man comments on the last.
    for (int i = 0; i < ePersonalBests_Total; i++)
    {
        if (StatsBackEnd::mPersonalBestsInfo[i].mbRecorded == true)
        {
            StatsBackEnd::mPersonalBestsInfo[i].mbBroken = false;
            StatsBackEnd::mPersonalBestsInfo[i].mbRecorded = false;
            StatsBackEnd::mPersonalBestsInfo[i].mbNotReadByHUD = true;
            bPersonalBestsBroken = true;
            idToPlay = StatsBackEnd::mPersonalBestsInfo[i].mSpeechEventId;
        }
    }

    if (bPersonalBestsBroken)
    {
        FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
        aptInt.CallFunction(FE::eASCall_UpdatePersonalBests, true, NULL, NULL, 0);

        Challenge::eChallengeTypes type = MissionBackEndManager::GetActiveMissionType();





        if (type != Challenge::eChallengeTypes_BestTrick && type != Challenge::eChallengeTypes_Jam && type != Challenge::eChallengeTypes_MegaRamp && type != Challenge::eChallengeTypes_StreetSkating && type != Challenge::eChallengeTypes_SKATE && type != Challenge::eChallengeTypes_DeathRace)
        {
            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayMissionSpeech(Audio::eSk8Character_CameraMan, idToPlay, 0);
        }
    }
}


// 0x8387D9A0
/// Marks a personal best broken this run as recorded (not in tutorials).
void StatsBackEnd::RecordPersonalBests(StatsBackEnd::ePersonalBests item)
{
    if (!IsRecordingAllowed())
        return;

    MissionBackEndManager *missionBackEnd = (MissionBackEndManager *)BackEndManager::GetInterface(BE_MODULE_MISSION);
    if (missionBackEnd != NULL && MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_Tutorial)
        return;


    if (StatsBackEnd::mPersonalBestsInfo[item].mbBroken)
    {
        StatsBackEnd::mPersonalBestsInfo[item].mbRecorded = true;
    }
}

// 0x8387DA40
float StatsBackEnd::ConvertUnits(float metervalue)
{

    float newvalue = metervalue;

    if (GetDistanceUnit() == eUnitsType_Imperial)
        newvalue *= 3.0f;
    else
        newvalue *= 1.0f;

    return newvalue;
}

// 0x8387DAB8
int StatsBackEnd::ConvertUnits(int metervalue)
{

    int newvalue = metervalue;

    if (GetDistanceUnit() == eUnitsType_Imperial)
        newvalue *= kFeetPerMetre;

    return newvalue;
}

// 0x8387DB08
void StatsBackEnd::GetMetricText(char *pBuffer, unsigned int halid, float value)
{
    float newvalue = ConvertUnits(value);
    EA::Localizer::LocalizerManager::FormatString(pBuffer, halid, newvalue);
}

// 0x8387DB60
void StatsBackEnd::GetMetricText(char *pBuffer, unsigned int halid, int value)
{
    int newvalue = ConvertUnits(value);
    EA::Localizer::LocalizerManager::FormatString(pBuffer, halid, newvalue);
}

// 0x8387DBB0
void StatsBackEnd::UpdateAchievement(StatsBackEnd::eAchievements item, float value)
{
    // Granted once value (the statistic it counts) reaches its goal; never in the demo.
    if (kbEnableDownloadableDEMO)
    {
        return;
    }

    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);


    if (gameBackEnd->GetGameMode() != CommonBackEnd::GM_SinglePlayer || mLoading || gameBackEnd->GetGameState() != GameBackEnd::eGameState_In_Game)
    {
        return;
    }

    bool completed = false;
    unsigned int timeDelayMS = 0;
    switch (item)
    {
        case eAchievements_Complete_all_medical_Milestones:


            if (StatsBackEnd::mMilestoneInfo[eMilestone_Break_100_Bones].mAchieved && StatsBackEnd::mMilestoneInfo[eMilestone_Break_Each_Bone_10_Times].mAchieved)
            {
                completed = true;
            }
            break;
        case eAchievements_Beat_all_Challenges:

            if (value >= ProgressionManagerHolder::Get().GetPlayableChallengeCount()) completed = true;
            break;
        case eAchievements_Finish_all_the_tutorials:
        {
            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_Tutorial);
            if (value >= total) completed = true;
            break;
        }
        case eAchievements_Unlock_all_locations:

            if (value >= 9.0f) completed = true;
            break;
        case eAchievements_Earn_All_4_Sponsorships:



            if (value >= 1.0f) completed = true;
            break;
        case eAchievements_Own_all_the_spots:
        {

            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_OwnTheSpot);
            if (value >= total) completed = true;
            break;
        }
        case eAchievements_Beat_a_Pro:

            if (value >= 1.0f) completed = true;
            break;
        case eAchievements_Meet_all_the_Pros:
        {


            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_Pro);



            if (value >= total) completed = true;
            break;
        }
        case eAchievements_Performed_all_Tricks_in_the_Trick_Book:
        {
            TricksBackEnd *pTrickBE = (TricksBackEnd *)BackEndManager::GetInterface(BE_MODULE_TRICKS);
            int total = pTrickBE->GetMaxTrickBookTricks();
            if (value >= total) completed = true;
            break;
        }
        case eAchievements_Perform_A_Rocket_Air:
        {
            const char *trickName = "rocketair";
            TricksBackEnd *trickBackEnd = (TricksBackEnd *)BackEndManager::GetInterface(BE_MODULE_TRICKS);
            if (trickBackEnd->GetTrickSuccessCount(trickName) != 0) completed = true;
            break;
        }
        case eAchievements_Earn_all_Milestones:
            if (value >= 27.0f) completed = true;
            break;
        case eAchievements_Earn_Half_Milestones:
            if (value >= 13.0f) completed = true;
            break;
        case eAchievements_Earn_1_Milestone:
        case eAchievements_Unlock_1_Location:
            if (value >= 1.0f) completed = true;
            break;
        case eAchievements_Spent_5_hours_free_skating:
            if (value >= 18000.0f) completed = true;
            break;
        case eAchievements_Save_a_Replay:
            if (value >= 1.0f) completed = true;
            break;
        case eAchievements_Buy_50_Clothing_articles:
            if (value >= 50.0f) completed = true;
            break;
        case eAchievements_Complete_all_Contests:
        {
            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_BestTrick);
            total += ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_Jam);
            total += ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_MegaRamp);
            total += ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_StreetSkating);
            if (value >= total) completed = true;
            break;
        }
        case eAchievements_Complete_all_Races:
        {
            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_DeathRace);
            if (value >= total) completed = true;
            break;
        }
        case eAchievements_Complete_all_Photos:
        {
            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_Photo);
            if (value >= total) completed = true;
            break;
        }
        case eAchievements_Complete_all_Films:
        {
            int total = ProgressionManagerHolder::Get().GetChallengeCount(Challenge::eChallengeTypes_Film);
            if (value >= total) completed = true;
            break;
        }
        case eAchievements_Become_Amateur:

            completed = ProgressionManagerHolder::Get().IsChallengeCompleted("he_u6_film01");
            timeDelayMS = kBecomeAmateurDelayMS;
            break;
        case eAchievements_Get_the_cover_of_Thrasher_Magazine:


            if (ProgressionManagerHolder::Get().IsChallengeCompleted("ah_p7_photo01"))
            {
                completed = true;
            }
            break;
        case eAchievements_Get_the_cover_of_The_Skateboard_Mag:


            if (ProgressionManagerHolder::Get().IsChallengeCompleted("he_p7_photo01"))
            {
                completed = true;
            }
            break;
        case eAchievements_Win_Both_XGames:



            if (ProgressionManagerHolder::Get().IsChallengeCompleted("fp_pe_besttrick01") && ProgressionManagerHolder::Get().IsChallengeCompleted("fp_pe_besttrick02"))
            {
                completed = true;
            }
            break;
        case eAchievements_Pro_Model_Board:



            if (ProgressionManagerHolder::Get().IsChallengeCompleted("he_a6_film01") || ProgressionManagerHolder::Get().IsChallengeCompleted("ah_a6_film01"))
            {
                completed = true;
            }
            break;
        case eAchievements_10K_Point_Line:


            if (value >= 10000.0f) completed = true;
            break;
        default:
            break;
    }




    if (completed && !StatsBackEnd::mAchievementsInfo[item].mCompleted)
    {
        Net::GrantAchievement((Net::AchievementType)StatsBackEnd::mAchievementsInfo[item].mId, timeDelayMS);
    }
}

// 0x8387E2E0
eUnitsType StatsBackEnd::GetDistanceUnit()
{
    const ProfileBackEnd *pProfileBE = (const ProfileBackEnd *)BackEndManager::GetInterface(BE_MODULE_PROFILE);

    return pProfileBE->GetUnits();
}
// 0x8387E318
/// Splits a time in seconds into hours, minutes, seconds and hundredths.
void StatsBackEnd::secondsToFormattedTime(float time, int &retHr, int &retMin, int &retSec, int &retMSec)
{




    retHr = (int)(time / 3600.0f);
    retMin = (int)(time / 60.0f - retHr * 60);
    retSec = (int)(time - retHr * 3600 - retMin * 60);
    retMSec = (int)((time - (int)time) * 100.0f);
}

// 0x8387E470
void StatsBackEnd::UpdateInjury(StatsBackEnd::eSkeletonParts item, Sk8::Physics::eSkeletonDamageLevel injuryLevel, float value)
{
    XCORE_ASSERT(item < static_cast<int>(Physics::SkeletonData::NUM_PART_INDEX));
    XCORE_ASSERT(injuryLevel <= Physics::eDAMAGELEVEL_BROKEN);
    switch (injuryLevel)
    {
        case Physics::eDAMAGELEVEL_BRUISED:
            StatsBackEnd::mInjuryLogInfo[item].mBruiseCount += (unsigned int)value;
            break;
        case Physics::eDAMAGELEVEL_SPRAINED:
            StatsBackEnd::mInjuryLogInfo[item].mSprainCount += (unsigned int)value;
            break;
        case Physics::eDAMAGELEVEL_BROKEN:
            StatsBackEnd::mInjuryLogInfo[item].mBreakCount += (unsigned int)value;
            break;
        default:
            break;
    }
}

// 0x8387E600
int StatsBackEnd::GetInjuryCount(StatsBackEnd::eSkeletonParts item, Sk8::Physics::eSkeletonDamageLevel injuryLevel)
{
    XCORE_ASSERT(item < static_cast<int>(Physics::SkeletonData::NUM_PART_INDEX));
    XCORE_ASSERT(injuryLevel <= Physics::eDAMAGELEVEL_BROKEN);

    switch (injuryLevel)
    {
        case Physics::eDAMAGELEVEL_BRUISED:
            return StatsBackEnd::mInjuryLogInfo[item].mBruiseCount;
        case Physics::eDAMAGELEVEL_SPRAINED:
            return StatsBackEnd::mInjuryLogInfo[item].mSprainCount;
        case Physics::eDAMAGELEVEL_BROKEN:
            return StatsBackEnd::mInjuryLogInfo[item].mBreakCount;
        default:
            return 0;
    }
}

} // namespace BE
} // namespace Sk8
