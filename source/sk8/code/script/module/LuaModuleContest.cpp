// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Contest module: competitor scores, points and ranks of the contest challenges (Best Trick, Jam, Demo,
/// Mega Ramp, Street Skating), their round and time state, the demo crowd meter and called tricks.

#include "be/be_players.h"
#include "be/missions/be_besttrickmission.h"
#include "be/missions/be_demomission.h"
#include "be/missions/be_jammission.h"
#include "be/missions/be_megarampmission.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_streetskatingmission.h"
#include "challenge/ai/challengeaimanager.h"
#include "challenge/stategraph/activity.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgtrickcallout.h"
#include "generated/eventsys/messages/cmsgtrickcalloutdone.h"
#include "Localizer/localizer.hpp"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleContest {

/// The front end manager singleton (no typedef in its header).
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> >
    TheFrontEndManager;

/// Highest gap or pipe score of one Mega Ramp round.
#define MEGARAMP_MAX_SCORE 50.0f
/// Highest score of one Street Skating round.
#define STREETSKATING_MAX_SCORE 100.0f
/// Called trick index that clears the called trick: Best Trick and Jam scripts use different values.
#define BESTTRICK_RESET_CALLED_TRICK -2
#define JAM_RESET_CALLED_TRICK -1

/**
  \brief Contest.InitScores(activity): resets every competitor's score, points and rank (rank = slot + 1) and the
         overall results of the activity's contest type.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB8F28
int InitScores(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int numCompetitors = activity->CompetitorNumber();
    // In a network game the challenge status knows how many skaters take part.
    if (Sk8::TheSimulation::Get().IsNetworkGame())
        numCompetitors = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetNumSkaters();

    Sk8::Challenge::eChallengeTypes challengeType = activity->ChallengeType();
    Sk8::BE::PlayersBackEnd *players =
        static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    for (int competitor = 0; competitor < numCompetitors; ++competitor)
    {
        players->SetPlayerPoints(competitor, 0);
        players->SetPlayerScore(competitor, 0);
        players->SetPlayerRank(competitor, competitor + 1);

        if (challengeType == Sk8::Challenge::eChallengeTypes_BestTrick)
        {
            Sk8::BE::MissionBackEndManager::GetBestTrickMission()->SetOverallPoints(competitor, 0);
            Sk8::BE::MissionBackEndManager::GetBestTrickMission()->SetOverallRank(competitor, competitor + 1);
            Sk8::BE::MissionBackEndManager::GetBestTrickMission()->SetOverallScore(competitor, 0);
        }
        else if (challengeType == Sk8::Challenge::eChallengeTypes_Jam)
        {
            Sk8::BE::MissionBackEndManager::GetJamMission()->SetOverallPoints(competitor, 0);
            Sk8::BE::MissionBackEndManager::GetJamMission()->SetOverallRank(competitor, competitor + 1);
            Sk8::BE::MissionBackEndManager::GetJamMission()->SetOverallScore(competitor, 0);
        }
        else if (challengeType == Sk8::Challenge::eChallengeTypes_MegaRamp)
        {
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetGapScore(competitor, 0.0f);
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetPipeScore(competitor, 0.0f);
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetTotalScore(competitor, 0.0f);
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetRoundRank(competitor, competitor + 1);
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetOverallBestGapScore(competitor, 0.0f);
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetOverallBestPipeScore(competitor, 0.0f);
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetOverallBestTotalScore(competitor, 0.0f);
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetOverallRank(competitor, competitor + 1);
        }
        else if (challengeType == Sk8::Challenge::eChallengeTypes_StreetSkating)
        {
            Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->SetRoundScore(competitor, 0.0f);
            Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->SetOverallScore(competitor, 0.0f);
            Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->SetOverallRank(competitor, competitor + 1);
        }
    }

    return 0;
}

/**
  \brief Contest.ResetRoundScores(activity): resets the per-round results before a new round: the Mega Ramp gap and
         pipe scores and round ranks, the Street Skating round scores, or else the players' points, scores and ranks.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB92F8
int ResetRoundScores(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int numCompetitors = activity->CompetitorNumber();
    if (Sk8::TheSimulation::Get().IsNetworkGame())
        numCompetitors = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetNumSkaters();

    Sk8::Challenge::eChallengeTypes challengeType = activity->ChallengeType();
    Sk8::BE::PlayersBackEnd *players =
        static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    for (int competitor = 0; competitor < numCompetitors; ++competitor)
    {
        if (challengeType == Sk8::Challenge::eChallengeTypes_MegaRamp)
        {
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetGapScore(competitor, 0.0f);
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetPipeScore(competitor, 0.0f);
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetRoundRank(competitor, competitor + 1);
        }
        else if (challengeType == Sk8::Challenge::eChallengeTypes_StreetSkating)
        {
            Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->SetRoundScore(competitor, 0.0f);
        }
        else
        {
            players->SetPlayerPoints(competitor, 0);
            players->SetPlayerScore(competitor, 0);
            players->SetPlayerRank(competitor, competitor + 1);
        }
    }

    return 0;
}

/**
  \brief Contest.SetMaxRounds(activity, maxRounds): sets the round count of the active mission.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA4F88
int SetMaxRounds(lua_State *lua)
{
    int maxRounds = Binding::GetInt(lua, 2);
    Sk8::BE::MissionBackEndManager::GetActiveMission()->SetMaxRounds(maxRounds);
    return 0;
}

/**
  \brief Contest.SetMaxTimedRounds(maxRounds): sets the timed round count of the Street Skating mission.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA4FD8
int SetMaxTimedRounds(lua_State *lua)
{
    int maxRounds = Binding::GetInt(lua, 1);
    Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->SetMaxTimedRounds(maxRounds);
    return 0;
}

/**
  \brief Contest.SetCurrentRound(activity, round): sets the current round of the active mission.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA5028
int SetCurrentRound(lua_State *lua)
{
    int round = Binding::GetInt(lua, 2);
    Sk8::BE::MissionBackEndManager::GetActiveMission()->SetCurrentRound(round);
    return 0;
}

/**
  \brief Contest.SetCompetitorScore(activity, competitor, score): sets a competitor's score (competitors count from 1)
         and re-sorts the player ranks by score. In a network game only a better-ranked pair is reordered, and a
         disconnected player always drops below a connected one.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB95B0
int SetCompetitorScore(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int numCompetitors = activity->CompetitorNumber();
    if (Sk8::TheSimulation::Get().IsNetworkGame())
        numCompetitors = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetNumSkaters();

    int competitor = Binding::GetInt(lua, 2);
    int score = Binding::GetInt(lua, 3);
    Sk8::BE::PlayersBackEnd *players =
        static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    players->SetPlayerScore(competitor - 1, score);

    // Swap the ranks of any out-of-order pair and start over until no pair is out of order.
    for (int i = 0; i < numCompetitors; ++i)
    {
        for (int j = 0; j < numCompetitors; ++j)
        {
            bool swapRanks = false;
            if (Sk8::TheSimulation::Get().IsNetworkGame())
            {
                if (players->GetPlayerRank(i) > players->GetPlayerRank(j))
                {
                    if (players->GetPlayerIsDisconnected(i) == players->GetPlayerIsDisconnected(j))
                        swapRanks = players->GetPlayerScore(i) > players->GetPlayerScore(j)
                            && players->GetPlayerRank(i) > players->GetPlayerRank(j);
                    else if (players->GetPlayerIsDisconnected(j))
                        swapRanks = true;
                }
            }
            else if (i != j)
            {
                swapRanks = players->GetPlayerScore(i) > players->GetPlayerScore(j)
                    && players->GetPlayerRank(i) > players->GetPlayerRank(j);
            }

            if (swapRanks)
            {
                int rankI = players->GetPlayerRank(i);
                int rankJ = players->GetPlayerRank(j);
                players->SetPlayerRank(i, rankJ);
                players->SetPlayerRank(j, rankI);
                i = 0;
                j = -1;
            }
        }
    }

    return 0;
}

/**
  \brief Contest.CheckIfWinning(activity, competitor): tells whether a competitor (counting from 1) is ranked first.
  \param lua  The Lua state.
  \return     1 (the boolean result).
*/
// 0x82FB9950
int CheckIfWinning(lua_State *lua)
{
    bool isWinning = false;
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    // The competitor count is computed as in the other functions but not used.
    int numCompetitors = activity->CompetitorNumber();
    if (Sk8::TheSimulation::Get().IsNetworkGame())
        numCompetitors = Sk8::TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetNumSkaters();

    int competitor = Binding::GetInt(lua, 2);
    const Sk8::BE::PlayersBackEnd *players =
        static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    if (players->GetPlayerRank(competitor - 1) == 1)
        isWinning = true;
    Binding::PushBool(lua, isWinning);
    return 1;
}

/**
  \brief Contest.SetCompetitorPoints(competitor, points): sets a competitor's points (competitors count from 1).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA5078
int SetCompetitorPoints(lua_State *lua)
{
    int competitor = Binding::GetInt(lua, 1);
    int points = Binding::GetInt(lua, 2);
    static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS))
        ->SetPlayerPoints(competitor - 1, points);
    return 0;
}

/**
  \brief Contest.SetTimeLeft(activity, timeLeft): sets the time left of a Best Trick, Jam or Demo mission.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FABD00
int SetTimeLeft(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int timeLeft = Binding::GetInt(lua, 2);
    Sk8::Challenge::eChallengeTypes challengeType = activity->ChallengeType();
    if (challengeType == Sk8::Challenge::eChallengeTypes_BestTrick)
        Sk8::BE::MissionBackEndManager::GetBestTrickMission()->SetTimeLeft(timeLeft);
    else if (challengeType == Sk8::Challenge::eChallengeTypes_Jam)
        Sk8::BE::MissionBackEndManager::GetJamMission()->SetTimeLeft(timeLeft);
    else if (challengeType == Sk8::Challenge::eChallengeTypes_Demo)
        Sk8::BE::MissionBackEndManager::GetDemoMission()->SetTimeLeft(timeLeft);

    return 0;
}

/**
  \brief Contest.SetForfeitTimeLeft(activity, timeLeft): sets the forfeit time left of a Best Trick, Jam, Demo or
         Street Skating mission.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FABE38
int SetForfeitTimeLeft(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int timeLeft = Binding::GetInt(lua, 2);
    Sk8::Challenge::eChallengeTypes challengeType = activity->ChallengeType();
    if (challengeType == Sk8::Challenge::eChallengeTypes_BestTrick)
        Sk8::BE::MissionBackEndManager::GetBestTrickMission()->SetForfeitTimeLeft(timeLeft);
    else if (challengeType == Sk8::Challenge::eChallengeTypes_Jam)
        Sk8::BE::MissionBackEndManager::GetJamMission()->SetForfeitTimeLeft(timeLeft);
    else if (challengeType == Sk8::Challenge::eChallengeTypes_Demo)
        Sk8::BE::MissionBackEndManager::GetDemoMission()->SetForfeitTimeLeft(timeLeft);
    else if (challengeType == Sk8::Challenge::eChallengeTypes_StreetSkating)
        Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->SetForfeitTimeLeft(timeLeft);

    return 0;
}

/**
  \brief Contest.SetOverallStanding(activity, competitor, score, points, rank): sets a competitor's overall score,
         points and rank (competitors count from 1) in a Best Trick or Jam mission.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FABF90
int SetOverallStanding(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int competitor = Binding::GetInt(lua, 2);
    int score = Binding::GetInt(lua, 3);
    int points = Binding::GetInt(lua, 4);
    int rank = Binding::GetInt(lua, 5);
    Sk8::Challenge::eChallengeTypes challengeType = activity->ChallengeType();
    if (challengeType == Sk8::Challenge::eChallengeTypes_BestTrick)
    {
        Sk8::BE::MissionBackEndManager::GetBestTrickMission()->SetOverallScore(competitor - 1, score);
        Sk8::BE::MissionBackEndManager::GetBestTrickMission()->SetOverallPoints(competitor - 1, points);
        Sk8::BE::MissionBackEndManager::GetBestTrickMission()->SetOverallRank(competitor - 1, rank);
    }
    else if (challengeType == Sk8::Challenge::eChallengeTypes_Jam)
    {
        Sk8::BE::MissionBackEndManager::GetJamMission()->SetOverallScore(competitor - 1, score);
        Sk8::BE::MissionBackEndManager::GetJamMission()->SetOverallPoints(competitor - 1, points);
        Sk8::BE::MissionBackEndManager::GetJamMission()->SetOverallRank(competitor - 1, rank);
    }

    return 0;
}

/**
  \brief Contest.UpdateCrowdMeter(activity, goal, crowd): sets the Demo mission's crowd meter. The meter spans
         DemoCrowdMeterRange points with the goal DemoCrowdMeterGoalNumber percent of the way up; the crowd value is
         clamped to the meter and both are stored as percentages of it (0-100).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAC138
// (#line: the print reports line 409, as in the original file.)
int UpdateCrowdMeter(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int goal = Binding::GetInt(lua, 2);
    int crowd = Binding::GetInt(lua, 3);
    int meterRange = activity->DemoCrowdMeterRange();
    int goalPosition = activity->DemoCrowdMeterGoalNumber();

    int meterMin = goal - static_cast<int>(static_cast<float>(goalPosition) * static_cast<float>(meterRange) * 0.01f);
    if (meterMin < 0)
        meterMin = 0;
    int meterMax = meterMin + meterRange;
    if (meterMax - meterMin == 0)
        ++meterMax;  // keeps the division below away from zero

    if (crowd < meterMin)
        crowd = meterMin;
    if (crowd > meterMax)
        crowd = meterMax;

    float minValue = static_cast<float>(meterMin);
    float maxValue = static_cast<float>(meterMax);
    int intCrowd = static_cast<int>((static_cast<float>(crowd) - minValue) / (maxValue - minValue) * 100.0f + 0.5f);
    int intGoal = static_cast<int>((static_cast<float>(goal) - minValue) / (maxValue - minValue) * 100.0f + 0.5f);
    if (intCrowd < 0)
        intCrowd = 0;
    else if (intCrowd > 100)
        intCrowd = 100;
    if (intGoal < 0)
        intGoal = 0;
    else if (intGoal > 100)
        intGoal = 100;

    Sk8::BE::MissionBackEndManager::GetDemoMission()->SetCrowdIntensity(intCrowd);
    Sk8::BE::MissionBackEndManager::GetDemoMission()->SetCrowdIntensityGoal(intGoal);
#line 409
    XCORE_SPAM("Crowd: %d  Goal: %d\n", intCrowd, intGoal);
    return 0;
}

/**
  \brief Contest.SetMegarampRoundScores(activity, competitor, gap, pipe): sets a competitor's Mega Ramp round scores
         (each clamped to 0-50, total = pipe + gap; competitors count from 1) and re-sorts the round ranks.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAC458
int SetMegarampRoundScores(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int numCompetitors = activity->CompetitorNumber();
    int competitor = Binding::GetInt(lua, 2);
    float gapScore = Binding::GetFloat(lua, 3);
    float pipeScore = Binding::GetFloat(lua, 4);
    if (gapScore < 0.0f)
        gapScore = 0.0f;
    else if (gapScore > MEGARAMP_MAX_SCORE)
        gapScore = MEGARAMP_MAX_SCORE;
    if (pipeScore < 0.0f)
        pipeScore = 0.0f;
    else if (pipeScore > MEGARAMP_MAX_SCORE)
        pipeScore = MEGARAMP_MAX_SCORE;

    Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetGapScore(competitor - 1, gapScore);
    Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetPipeScore(competitor - 1, pipeScore);
    Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetTotalScore(competitor - 1, pipeScore + gapScore);

    // Unlike the other sorts this one does not start over after a swap.
    for (int i = 0; i < numCompetitors; ++i)
    {
        for (int j = 0; j < numCompetitors; ++j)
        {
            if (Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetTotalScore(i)
                    > Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetTotalScore(j)
                && Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetRoundRank(i)
                    > Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetRoundRank(j))
            {
                int rankI = Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetRoundRank(i);
                int rankJ = Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetRoundRank(j);
                Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetRoundRank(i, rankJ);
                Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetRoundRank(j, rankI);
            }
        }
    }

    return 0;
}

/**
  \brief Contest.UpdateMegarampOverallScores(activity): keeps each competitor's best Mega Ramp round as the overall
         best scores, re-sorts the overall ranks by best total score and prints the standings.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAC748
// (#line: the print reports line 522, as in the original file: the line its macro call ends on.)
int UpdateMegarampOverallScores(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int numCompetitors = activity->CompetitorNumber();
    for (int competitor = 0; competitor < numCompetitors; ++competitor)
    {
        if (Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetTotalScore(competitor)
            > Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallBestTotalScore(competitor))
        {
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetOverallBestGapScore(
                competitor, Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetGapScore(competitor));
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetOverallBestPipeScore(
                competitor, Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetPipeScore(competitor));
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetOverallBestTotalScore(
                competitor, Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetTotalScore(competitor));
        }
    }

    // Swap the ranks of any out-of-order pair and start over until no pair is out of order.
    for (int i = 0; i < numCompetitors; ++i)
    {
        for (int j = 0; j < numCompetitors; ++j)
        {
            bool swapRanks = false;
            if (Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallRank(i)
                > Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallRank(j))
            {
                swapRanks = Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallBestTotalScore(i)
                        > Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallBestTotalScore(j)
                    && Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallRank(i)
                        > Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallRank(j);
            }

            if (swapRanks)
            {
                int rankI = Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallRank(i);
                int rankJ = Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallRank(j);
                Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetOverallRank(i, rankJ);
                Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetOverallRank(j, rankI);
                i = 0;
                j = -1;
            }
        }
    }

    for (int competitor = 0; competitor < numCompetitors; ++competitor)
    {
#line 518
        XCORE_SPAM("Player[%d]: Gap=%.2f Pipe=%.2f Total=%.2f Rank=%d\n", competitor,
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallBestGapScore(competitor),
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallBestPipeScore(competitor),
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallBestTotalScore(competitor),
            Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallRank(competitor));
    }

    return 0;
}

/**
  \brief Contest.MegarampGetWinnerIndex(activity): the competitor (counting from 1) ranked first overall in the Mega
         Ramp, or -1 when none is.
  \param lua  The Lua state.
  \return     1 (the competitor number).
*/
// 0x82FACAD8
int MegarampGetWinnerIndex(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int numCompetitors = activity->CompetitorNumber();
    int winner = -1;
    for (int competitor = 0; competitor < numCompetitors; ++competitor)
    {
        if (Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallRank(competitor) == 1)
            winner = competitor + 1;
    }

    Binding::PushInt(lua, winner);
    return 1;
}

/**
  \brief Contest.MegarampWonCheck(): tells whether the player (competitor 1) is ranked first overall in the Mega Ramp.
  \param lua  The Lua state.
  \return     1 (the boolean result).
*/
// 0x82FA50F8
int MegarampWonCheck(lua_State *lua)
{
    bool hasWon = false;
    if (Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallRank(0) == 1)
        hasWon = true;
    Binding::PushBool(lua, hasWon);
    return 1;
}

/**
  \brief Contest.SetStreetSkatingScores(competitor, score): sets a competitor's Street Skating round score (clamped
         to 0-100; competitors count from 1) and adds it to the overall score.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA5170
int SetStreetSkatingScores(lua_State *lua)
{
    int competitor = Binding::GetInt(lua, 1);
    float roundScore = Binding::GetFloat(lua, 2);
    if (roundScore < 0.0f)
        roundScore = 0.0f;
    else if (roundScore > STREETSKATING_MAX_SCORE)
        roundScore = STREETSKATING_MAX_SCORE;

    Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->SetRoundScore(competitor - 1, roundScore);
    float overallScore =
        Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetOverallScore(competitor - 1) + roundScore;
    Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->SetOverallScore(competitor - 1, overallScore);
    return 0;
}

/**
  \brief Contest.UpdateStreetskatingOverallScores(activity): re-sorts the Street Skating overall ranks by overall
         score.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FACBF0
int UpdateStreetskatingOverallScores(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int numCompetitors = activity->CompetitorNumber();

    // Swap the ranks of any out-of-order pair and start over until no pair is out of order.
    for (int i = 0; i < numCompetitors; ++i)
    {
        for (int j = 0; j < numCompetitors; ++j)
        {
            int rankI = Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetOverallRank(i);
            int rankJ = Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetOverallRank(j);
            float scoreI = Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetOverallScore(i);
            float scoreJ = Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetOverallScore(j);
            bool swapRanks = rankI > rankJ && scoreI > scoreJ;
            if (swapRanks)
            {
                int oldRankI = Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetOverallRank(i);
                int oldRankJ = Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetOverallRank(j);
                Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->SetOverallRank(i, oldRankJ);
                Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->SetOverallRank(j, oldRankI);
                i = 0;
                j = -1;
            }
        }
    }

    return 0;
}

/**
  \brief Contest.StreetSkatingWonCheck(activity): tells whether the player (competitor 1) has the highest Street
         Skating overall score (ties count as a win).
  \param lua  The Lua state.
  \return     1 (the boolean result).
*/
// 0x82FACDB0
int StreetSkatingWonCheck(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int numCompetitors = activity->CompetitorNumber();
    bool hasWon = false;
    float highestScore = -1.0f;
    for (int competitor = 0; competitor < numCompetitors; ++competitor)
    {
        float score = Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetOverallScore(competitor);
        if (highestScore < score)
            highestScore = score;
    }

    if (highestScore == Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetOverallScore(0))
        hasWon = true;
    Binding::PushBool(lua, hasWon);
    return 1;
}

/**
  \brief Contest.SetCalledTrickData(activity, trickIndex): makes the activity's CalledTricksList[trickIndex] (with
         its CalledTricksCash) the called trick of the Best Trick or Jam mission and starts its HUD callout; the
         reset index (-2 for Best Trick, -1 for Jam) clears the called trick instead.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBF2F8
int SetCalledTrickData(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    int trickIndex = Binding::GetInt(lua, 2);
    Sk8::Challenge::eChallengeTypes challengeType = activity->ChallengeType();
    if (challengeType == Sk8::Challenge::eChallengeTypes_BestTrick)
    {
        if (trickIndex == BESTTRICK_RESET_CALLED_TRICK)
        {
            Sk8::BE::MissionBackEndManager::GetBestTrickMission()->ResetCalledTrick();
            return 0;
        }

        Sk8::BE::MissionBackEndManager::GetBestTrickMission()->SetCalledTrick(activity->CalledTricksList(trickIndex));
        Sk8::BE::MissionBackEndManager::GetBestTrickMission()->SetCalledTrickCash(activity->CalledTricksCash(trickIndex));
        cMsgTrickCallout trickCalled(trickIndex);
        TheFrontEndManager::Instance().GetBroadcaster().SendMsg(trickCalled);
    }
    else if (challengeType == Sk8::Challenge::eChallengeTypes_Jam)
    {
        if (trickIndex == JAM_RESET_CALLED_TRICK)
        {
            Sk8::BE::MissionBackEndManager::GetJamMission()->ResetCalledTrick();
            return 0;
        }

        Sk8::BE::MissionBackEndManager::GetJamMission()->SetCalledTrick(activity->CalledTricksList(trickIndex));
        Sk8::BE::MissionBackEndManager::GetJamMission()->SetCalledTrickCash(activity->CalledTricksCash(trickIndex));
        cMsgTrickCallout trickCalled(trickIndex);
        TheFrontEndManager::Instance().GetBroadcaster().SendMsg(trickCalled);
    }

    return 0;
}

/**
  \brief Contest.CalledTrickDataDone(trickIndex): ends the HUD callout of a called trick.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBF6A8
int CalledTrickDataDone(lua_State *lua)
{
    cMsgTrickCalloutDone trickDone(Binding::GetInt(lua, 1));
    TheFrontEndManager::Instance().GetBroadcaster().SendMsg(trickDone);
    return 0;
}

/**
  \brief Contest.SetPlayerNames(activity): sets the Mega Ramp mission's long and short name of each competitor
         (1 to Num_Competitors) from the challenge AI manager's character HAL strings, localized.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FB9B00
int SetPlayerNames(lua_State *lua)
{
    ChallengeRuntime::cActivity *activity = Binding::GetUserData<ChallengeRuntime::cActivity>(lua, 1);
    Sk8::Challenge::ChallengeAIManager &aiManager = Sk8::TheSimulation::Get().GetChallengeSys().GetAIManager();
    int numCompetitors = activity->Num_Competitors();
    char mScratchBuffer[128];
    for (int competitor = 1; competitor <= numCompetitors; ++competitor)
    {
        // The names are passed without the first character of the formatted string.
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer,
            EA::Localizer::LocalizerManager::StringHash(aiManager.GetCharacterLongHAL(competitor)));
        Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetPlayerLongName(competitor, &mScratchBuffer[1]);
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer,
            EA::Localizer::LocalizerManager::StringHash(aiManager.GetCharacterShortHAL(competitor)));
        Sk8::BE::MissionBackEndManager::GetMegaRampMission()->SetPlayerName(competitor, &mScratchBuffer[1]);
    }

    return 0;
}

} // namespace ModuleContest

/**
  \brief Registers the Contest module's functions with a Lua state.
  \param lua  The Lua state.
*/
// 0x82FBF758
void BindModuleContest(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "InitScores", ModuleContest::InitScores },
        { Binding::BIND::TYPE_FUNC, "ResetRoundScores", ModuleContest::ResetRoundScores },
        { Binding::BIND::TYPE_FUNC, "SetMaxRounds", ModuleContest::SetMaxRounds },
        { Binding::BIND::TYPE_FUNC, "SetMaxTimedRounds", ModuleContest::SetMaxTimedRounds },
        { Binding::BIND::TYPE_FUNC, "SetCurrentRound", ModuleContest::SetCurrentRound },
        { Binding::BIND::TYPE_FUNC, "SetTimeLeft", ModuleContest::SetTimeLeft },
        { Binding::BIND::TYPE_FUNC, "SetForfeitTimeLeft", ModuleContest::SetForfeitTimeLeft },
        { Binding::BIND::TYPE_FUNC, "SetCompetitorPoints", ModuleContest::SetCompetitorPoints },
        { Binding::BIND::TYPE_FUNC, "SetCompetitorScore", ModuleContest::SetCompetitorScore },
        { Binding::BIND::TYPE_FUNC, "CheckIfWinning", ModuleContest::CheckIfWinning },
        { Binding::BIND::TYPE_FUNC, "SetOverallStanding", ModuleContest::SetOverallStanding },
        { Binding::BIND::TYPE_FUNC, "UpdateCrowdMeter", ModuleContest::UpdateCrowdMeter },
        { Binding::BIND::TYPE_FUNC, "SetMegarampRoundScores", ModuleContest::SetMegarampRoundScores },
        { Binding::BIND::TYPE_FUNC, "UpdateMegarampOverallScores", ModuleContest::UpdateMegarampOverallScores },
        { Binding::BIND::TYPE_FUNC, "MegarampWonCheck", ModuleContest::MegarampWonCheck },
        { Binding::BIND::TYPE_FUNC, "MegarampGetWinnerIndex", ModuleContest::MegarampGetWinnerIndex },
        { Binding::BIND::TYPE_FUNC, "SetStreetSkatingScores", ModuleContest::SetStreetSkatingScores },
        { Binding::BIND::TYPE_FUNC, "UpdateStreetskatingOverallScores", ModuleContest::UpdateStreetskatingOverallScores },
        { Binding::BIND::TYPE_FUNC, "StreetSkatingWonCheck", ModuleContest::StreetSkatingWonCheck },
        { Binding::BIND::TYPE_FUNC, "SetCalledTrickData", ModuleContest::SetCalledTrickData },
        { Binding::BIND::TYPE_FUNC, "CalledTrickDataDone", ModuleContest::CalledTrickDataDone },
        { Binding::BIND::TYPE_FUNC, "SetPlayerNames", ModuleContest::SetPlayerNames },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Contest", binding);
}

} // namespace Lua
