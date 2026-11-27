// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The ranking (stats) transactions: user profiles, skill and ranking summaries, overall, skill,
/// challenge and Own The Spot stats of given users or of the top N, stat updates and the stats of
/// the achievement checks, read from the Fesl ranking service.

#include "netranking.h"

#include "NetUtil.h"
#include "fesl/accountservice.h"
#include "fesl/feslstats.h"
#include "fesl/rankingservice.h"
#include "fesl/transactor.h"
#include "scaffold/attrib/attribsysutils.h"

#include <string.h>

namespace Sk8 {
namespace Net {

/// Sizes of the request arrays: stat kStatKeys of one request, owners of one transaction (mOwners).
enum { kMaxStatKeys = 64, kMaxOwners = 100 };

/// A stat key as a string (the results are matched against the stat keys by string compare).
typedef eastl::fixed_string<char, 128> StatKeyString;

// (Each function body starts on its line of the original file (#line), so the asserts and prints
// report the binary's lines.)

/**
  \brief The ranking service's transactor (none when Fesl is not connected).
*/
// 0x82CC4F50
Fesl::Transactor *Transaction_RankingBase::GetTransactor()
#line 23
{
    return GetRankingService()->GetTransactor();
}

/**
  \brief Asks for the profile of one user (all-time stats).
  \param userId  The user.
*/
// 0x82CE2278
Transaction_GetUserProfile::Transaction_GetUserProfile(__int64 userId)
#line 31
    : mPeriodType(RSPT_PERIOD_INDEFINITE)
{
    mOwner = Fesl::Owner(userId, Fesl::kOwnerTypeUser);
}

/**
  \brief Requests the user's overall points of every challenge and the race and trick skill,
         ranked game counts and wins.
*/
// 0x82CC4FD0
void Transaction_GetUserProfile::FillTransaction(Fesl::Transaction *ft)
#line 38
{
    const char *kStatKeys[kMaxStatKeys] = { 0 };
    int numKeys = 0;

    for (ChallengeType type = Challenge_SKATE; type < Challenge_Count; ++type)
        kStatKeys[numKeys++] = GetChallengeOverallStatKey(type);

    kStatKeys[numKeys++] = GetSkillStatKey(Skill_Race);
    kStatKeys[numKeys++] = GetSkillStatKey(Skill_Trick);
    kStatKeys[numKeys++] = GetNumRankedStatKey(Skill_Race);
    kStatKeys[numKeys++] = GetNumRankedStatKey(Skill_Trick);
    kStatKeys[numKeys++] = GetNumWinsStatKey(Skill_Race);
    kStatKeys[numKeys++] = GetNumWinsStatKey(Skill_Trick);

    GetRankingService()->GetStats(ft, &mOwner, kStatKeys, numKeys, static_cast<Fesl::StatPeriodType>(mPeriodType), 0);
}

/**
  \brief Reads the profile; the best event is the challenge with the highest overall points
         (none while every one is 0).
*/
// 0x82CED108
void Transaction_GetUserProfile::GetResults(Fesl::Transaction *result)
#line 69
{
    Fesl::RankingGetStatsResult rankingResults(result);
    Fesl::RankedStatData stat;
    mResult.userId = mOwner.GetId();
    float bestEventPoints = -1.0f;

    while (rankingResults.GetNextStat(&stat))
    {
        StatKeyString statKey(stat.GetKey());

        if (statKey == GetSkillStatKey(Skill_Race))
        {
            mResult.racePoints = stat.GetValue();
        }
        else if (statKey == GetSkillStatKey(Skill_Trick))
        {
            mResult.trickPoints = stat.GetValue();
        }
        else if (statKey == GetNumRankedStatKey(Skill_Race))
        {
            mResult.numRankedRace = stat.GetValue();
        }
        else if (statKey == GetNumRankedStatKey(Skill_Trick))
        {
            mResult.numRankedTrick = stat.GetValue();
        }
        else if (statKey == GetNumWinsStatKey(Skill_Race))
        {
            mResult.raceWins = stat.GetValue();
        }
        else if (statKey == GetNumWinsStatKey(Skill_Trick))
        {
            mResult.trickWins = stat.GetValue();
        }
        else
        {
            for (ChallengeType type = Challenge_SKATE; type < Challenge_Count; ++type)
            {
                if (statKey == GetChallengeOverallStatKey(type) && stat.GetValue() > bestEventPoints)
                {
                    bestEventPoints = stat.GetValue();
                    if (stat.GetValue() > 0.0f)
                        mResult.indexOfBestEvent = type;
                }
            }
        }
    }
}

/**
  \brief Prints the profile (Plasma channel).
*/
// 0x82CC5110
void Transaction_GetUserProfile::PrintResults()
#line 130
{
    XCORE_PRINT("Plasma", "INFO: ==Transaction_GetUserProfile==\n");
    XCORE_PRINT("Plasma", "INFO: userid: %i\n", mResult.userId);
    XCORE_PRINT("Plasma", "INFO: trickPoints: %f\n", mResult.trickPoints);
    XCORE_PRINT("Plasma", "INFO: racePoints: %f\n", mResult.racePoints);
    XCORE_PRINT("Plasma", "INFO: # trick games: %f\n", mResult.numRankedTrick);
    XCORE_PRINT("Plasma", "INFO: # race games: %f\n", mResult.numRankedRace);
    XCORE_PRINT("Plasma", "INFO: race wins: %f\n", mResult.raceWins);
    XCORE_PRINT("Plasma", "INFO: trick wins: %f\n", mResult.trickWins);
    XCORE_PRINT("Plasma", "INFO: idx of best event: %i\n", mResult.indexOfBestEvent);
}

/**
  \brief Asks for the race and trick skill of up to kMaxOwners users.
  \param userIds         The users.
  \param numberOfOwners  How many (at least one).
  \param periodType      The stat period.
*/
// 0x82CE23C0
Transaction_GetSkillForOwners::Transaction_GetSkillForOwners(const __int64 *userIds, int numberOfOwners, RankingStatsPeriodType periodType)
    : mNumOwners(eastl::min_alt(numberOfOwners, static_cast<int>(kMaxOwners))),
      mPeriodType(periodType),
      mNumResults(0)
#line 149
{
    XCORE_ASSERT_MSG(numberOfOwners > 0, "Need to have atleast one owner to do this transaction!\n");
    for (int i = 0; i < mNumOwners; ++i)
        mOwners[i] = Fesl::Owner(userIds[i], Fesl::kOwnerTypeUser);
}

/**
  \brief Requests the race and trick skill of the owners.
*/
// 0x82CC5350
void Transaction_GetSkillForOwners::FillTransaction(Fesl::Transaction *ft)
#line 160
{
    const char *kStatKeys[] = { GetSkillStatKey(Skill_Race), GetSkillStatKey(Skill_Trick) };
    GetRankingService()->GetRankedStatsForOwners(ft, mOwners, mNumOwners, kStatKeys, 2, static_cast<Fesl::StatPeriodType>(mPeriodType));
}

/**
  \brief Reads the race and trick skill of each owner of the response.
*/
// 0x82CED578
void Transaction_GetSkillForOwners::GetResults(Fesl::Transaction *result)
#line 173
{
    Fesl::RankingGetRankedStatsForOwnersResult rankingResults(result);
    Fesl::Owner owner;

    for (mNumResults = 0; rankingResults.GetNextOwner(&owner); ++mNumResults)
    {
#line 180
        XCORE_PRINT("Plasma", "INFO: Transaction_GetSkillForOwners::nStatsReceived ownerId: %d \n", owner.GetId());
        mResults[mNumResults].userId = owner.GetId();

        Fesl::RankedStatData stat;
        while (rankingResults.GetNextStat(&stat))
        {
            StatKeyString statKey(stat.GetKey());

            if (statKey == GetSkillStatKey(Skill_Race))
                mResults[mNumResults].skillRace = stat.GetValue();
            else if (statKey == GetSkillStatKey(Skill_Trick))
                mResults[mNumResults].skillTrick = stat.GetValue();
        }
    }
}

/**
  \brief Asks for the ranks of one user (all-time stats).
  \param userId  The user.
*/
// 0x82CE2600
Transaction_GetUserRankingSummary::Transaction_GetUserRankingSummary(__int64 userId)
#line 210
    : mPeriodType(RSPT_PERIOD_INDEFINITE)
{
    mOwner = Fesl::Owner(userId, Fesl::kOwnerTypeUser);
}

/**
  \brief Requests the user's rank of every challenge, the overall skill and the race and trick
         skill.
*/
// 0x82CC5428
void Transaction_GetUserRankingSummary::FillTransaction(Fesl::Transaction *ft)
#line 217
{
    const char *kStatKeys[kMaxStatKeys] = { 0 };
    int numKeys = 0;

    for (ChallengeType type = Challenge_SKATE; type < Challenge_Count; ++type)
        kStatKeys[numKeys++] = GetChallengeOverallStatKey(type);

    kStatKeys[numKeys++] = GetOverallSkillStatKey();
    kStatKeys[numKeys++] = GetSkillStatKey(Skill_Race);
    kStatKeys[numKeys++] = GetSkillStatKey(Skill_Trick);

    GetRankingService()->GetRankedStats(ft, &mOwner, kStatKeys, numKeys, static_cast<Fesl::StatPeriodType>(mPeriodType), 0);
}

/**
  \brief Reads the ranks.
*/
// 0x82CED950
void Transaction_GetUserRankingSummary::GetResults(Fesl::Transaction *result)
#line 242
{
    Fesl::RankingGetRankedStatsResult rankingResults(result);
    Fesl::RankedStatData stat;
    mResult.userId = mOwner.GetId();

    while (rankingResults.GetNextStat(&stat))
    {
        StatKeyString statKey(stat.GetKey());

        if (statKey == GetOverallSkillStatKey())
        {
            mResult.rankOverall = stat.GetRank();
        }
        else if (statKey == GetSkillStatKey(Skill_Trick))
        {
            mResult.rankTrickOverall = stat.GetRank();
        }
        else if (statKey == GetSkillStatKey(Skill_Race))
        {
            mResult.rankRaceOverall = stat.GetRank();
        }
        else
        {
            for (ChallengeType type = Challenge_SKATE; type < Challenge_Count; ++type)
            {
                if (statKey == GetChallengeOverallStatKey(type))
                    mResult.eventRankings[type] = stat.GetRank();
            }
        }
    }
}

/**
  \brief Prints the ranks (Plasma channel).
*/
// 0x82CC5538
void Transaction_GetUserRankingSummary::PrintResults()
#line 284
{
    XCORE_PRINT("Plasma", "INFO: ==Transaction_GetUserRankingSummary==\n");
    XCORE_PRINT("Plasma", "INFO: userid: %i\n", mResult.userId);
    XCORE_PRINT("Plasma", "INFO: overall ranking: %d\n", mResult.rankOverall);
    XCORE_PRINT("Plasma", "INFO: trick overall ranking: %d\n", mResult.rankTrickOverall);
    XCORE_PRINT("Plasma", "INFO: race overall ranking: %d\n", mResult.rankRaceOverall);

    for (int i = 0; i < Challenge_Count; ++i)
    {
        XCORE_PRINT("Plasma", "INFO: event %d ranking is %d\n", i, mResult.eventRankings[i]);
    }
}

/**
  \brief Prints every result (Plasma channel).
*/
// 0x82CC56B0
void StatsBase::PrintResults()
#line 302
{
    XCORE_PRINT("Plasma", "INFO: ==StatsBase numberOfResults:%d ==\n", mNumResults);

    for (int i = 0; i < mNumResults; ++i)
    {
        XCORE_PRINT("Plasma", "INFO: ---------------------------\n");
        XCORE_PRINT("Plasma", "INFO: userid: %i\n", mResults[i].userId);
        XCORE_PRINT("Plasma", "INFO: userName: %s\n", mResults[i].userName);
        XCORE_PRINT("Plasma", "INFO: rank: %i\n", mResults[i].rank);
        XCORE_PRINT("Plasma", "INFO: totalPoints: %f\n", mResults[i].overallPoints);
        XCORE_PRINT("Plasma", "INFO: # games: %f\n", mResults[i].numGames);
        // (line 312 of the original is not in the binary)
        XCORE_PRINT("Plasma", "INFO: XUID: %d\n", mResults[i].platformData.xuid);
        // (line 314 of the original is not in the binary)
        XCORE_PRINT("Plasma", "INFO: idx of best event: %d\n", mResults[i].indexOfBestEvent);
        XCORE_PRINT("Plasma", "INFO: best score: %f\n", mResults[i].bestScore);
        XCORE_PRINT("Plasma", "INFO: challengeKey: %I64d\n", mResults[i].challengeKey);
    }
}

/**
  \brief The index of a user's result.
  \param results           The results.
  \param numbeerOfResults  How many there are.
  \param userId            The user.
  \return                  The index, or -1 when the user has none.
*/
// 0x82CC5950
int StatsBase::FindResultIndexByUserId(StatsBase::StatsResult results[], int numbeerOfResults, __int64 userId)
#line 324
{
    int index = -1;
    for (int i = 0; i < numbeerOfResults; ++i)
    {
        if (results[i].userId == userId)
        {
            index = i;
            break;
        }
    }

    return index;
}

/**
  \brief Whether the ranked and the other stats have both been read.
*/
// 0x82CC59A0
bool Transaction_StatsForUsersBase::IsEndOfTransactionChain()
#line 341
{
    return mCurrentTransaction == CT_END;
}

/**
  \brief Requests the stats of the current step of the chain.
*/
// 0x82CC59C0
void Transaction_StatsForUsersBase::FillTransaction(Fesl::Transaction *ft)
#line 348
{
    if (mCurrentTransaction == CT_GET_RANKED_STATS)
        FillTransactionToGetRankedStats(ft);
    else
        FillTransactionToGetOtherStats(ft);
}

/**
  \brief Reads the stats of the current step and moves to the next one (the other stats follow
         the ranked stats unless only the ranked stats were asked for).
*/
// 0x82CC59F8
void Transaction_StatsForUsersBase::GetResults(Fesl::Transaction *result)
#line 363
{
    if (mCurrentTransaction == CT_GET_RANKED_STATS)
    {
        GetResultsForRankedStats(result);
        mCurrentTransaction = mGetRankedStatsOnly ? CT_END : CT_GET_OTHER_STATS;
    }
    else
    {
        GetResultsForOtherStats(result);
        mCurrentTransaction = CT_END;
    }
}

/**
  \brief Sets the users to get the stats of.
  \param userIds  The users.
  \param count    How many (1 to kMaxOwners - 1).
*/
// 0x82CC5A88
void Transaction_StatsForUsersBase::SetUserIds(const __int64 *userIds, int count)
#line 386
{
    XCORE_ASSERT_MSG(count > 0, "Transaction_StatsForUsersBase::SetUserIds: Must have atleast one userId!\n");
    XCORE_ASSERT_MSG(count < kMaxOwners, "Transaction_StatsForUsersBase::SetUserIds: Too many usersIds!!\n");

    int numOwners = eastl::min_alt(static_cast<int>(kMaxOwners), count);
    for (int i = 0; i < numOwners; ++i)
    {
        mOwners[i].SetId(userIds[i]);
        mOwners[i].SetType(Fesl::kOwnerTypeUser);
    }

    mNumOwners = numOwners;
}

/**
  \brief The ranking service's transactor for the top N stats, the account service's for the
         platform data.
*/
// 0x82CC5B88
Fesl::Transactor *Transaction_StatsForTopNUsersBase::GetTransactor()
#line 401
{
    Fesl::Service *service;
    if (mCurrentTransaction == CT_GET_TOPN_STATS)
        service = GetRankingService();
    else
        service = GetAccountService();

    return service->GetTransactor();
}

/**
  \brief Whether the top N stats and the platform data have both been read.
*/
// 0x82CC5BE0
bool Transaction_StatsForTopNUsersBase::IsEndOfTransactionChain()
#line 416
{
    return mCurrentTransaction == CT_END;
}

/**
  \brief Requests the top N stats or the platform data, by the step of the chain.
*/
// 0x82CC5C00
void Transaction_StatsForTopNUsersBase::FillTransaction(Fesl::Transaction *ft)
#line 423
{
    if (mCurrentTransaction == CT_GET_TOPN_STATS)
        FillTransactionToGetTopNStats(ft);
    else
        FillTransactionToGetPlatformData(ft);
}

/**
  \brief Looks up the account info (XUID) of the users of the results.
*/
// 0x82CC5C38
void Transaction_StatsForTopNUsersBase::FillTransactionToGetPlatformData(Fesl::Transaction *ft)
#line 437
{
    __int64 userIds[kMaxOwners];
    for (int i = 0; i < mNumResults; ++i)
        userIds[i] = mResults[i].userId;

    GetAccountService()->LookupUserInfo(ft, userIds, mNumResults, NULL, 0, NULL, 0);
}

/**
  \brief Reads the stats of the current step and moves to the next one (the platform data
         follow the top N stats unless only those were asked for or there are none).
*/
// 0x82CC5D38
void Transaction_StatsForTopNUsersBase::GetResults(Fesl::Transaction *result)
#line 451
{
    if (mCurrentTransaction == CT_GET_TOPN_STATS)
    {
        GetResultsForTopNStats(result);
        if (mGetTopNOnly || mNumResults == 0)
            mCurrentTransaction = CT_END;
        else
            mCurrentTransaction = CT_GET_USER_PLATFORMDATA;
    }
    else
    {
        GetResultsForPlatformData(result);
        mCurrentTransaction = CT_END;
    }
}

/**
  \brief Stores the XUID of each user the account service found.
*/
// 0x82CC5DD0
void Transaction_StatsForTopNUsersBase::GetResultsForPlatformData(Fesl::Transaction *result)
#line 474
{
    Fesl::AccountLookupUserInfoResult lookupResults(result);
    int count = lookupResults.GetUserInfoCount();

    for (int i = 0; i < count; ++i)
    {
        Fesl::AccountLookupUserInfo userInfo;
        lookupResults.GetUserInfoAtIndex(i, &userInfo);

        int index = FindResultIndexByUserId(mResults, mNumResults, userInfo.GetUserId());
        if (index != -1)
            mResults[index].platformData.xuid = *userInfo.GetXUID();
    }
}

/**
  \brief Asks for the overall stats of given users.
  \param userIds             The users.
  \param numberOfOwners      How many.
  \param getRankedStatsOnly  Whether to skip the ranked game counts.
*/
// 0x82CE6670
Transaction_GetOverallStatsForUsers::Transaction_GetOverallStatsForUsers(const __int64 *userIds, int numberOfOwners, bool getRankedStatsOnly)
    : Transaction_StatsForUsersBase(getRankedStatsOnly)
#line 497
{
    SetUserIds(userIds, numberOfOwners);
    mCurrentTransaction = CT_GET_RANKED_STATS;
}

/**
  \brief Requests the overall skill (points and rank) of the users.
*/
// 0x82CC5E90
void Transaction_GetOverallStatsForUsers::FillTransactionToGetRankedStats(Fesl::Transaction *ft)
#line 506
{
    const char *kStatKeys[] = { GetOverallSkillStatKey() };
    GetRankingService()->GetRankedStatsForOwners(ft, mOwners, mNumOwners, kStatKeys, 1, static_cast<Fesl::StatPeriodType>(mPeriodType));
}

/**
  \brief Requests the ranked race and trick game counts of the users.
*/
// 0x82CC5F58
void Transaction_GetOverallStatsForUsers::FillTransactionToGetOtherStats(Fesl::Transaction *ft)
#line 518
{
    const char *kStatKeys[] = { GetNumRankedStatKey(Skill_Race), GetNumRankedStatKey(Skill_Trick) };
    GetRankingService()->GetStatsForOwners(ft, mOwners, mNumOwners, kStatKeys, 2, static_cast<Fesl::StatPeriodType>(mPeriodType));
}

/**
  \brief Reads each owner's overall skill points and rank, with the name and XUID of the users
         the user manager knows.
*/
// 0x82CEDD78
void Transaction_GetOverallStatsForUsers::GetResultsForRankedStats(Fesl::Transaction *result)
#line 531
{
    Fesl::RankingGetRankedStatsForOwnersResult rankingResults(result);
    Fesl::Owner owner;

    for (mNumResults = 0; rankingResults.GetNextOwner(&owner); ++mNumResults)
    {
#line 538
        XCORE_PRINT("Plasma", "INFO: Transaction_GetOverallStatsForUsers::nStatsReceived ownerId: %d \n", owner.GetId());
        mResults[mNumResults].userId = owner.GetId();

        Fesl::PlasmaUser *user = GetUserManager()->GetById(owner.GetId());
        if (user != NULL)
        {
            _snprintf(mResults[mNumResults].userName, sizeof(mResults[mNumResults].userName), "%s", user->GetUsername());
            user->GetXuid(&mResults[mNumResults].platformData.xuid);
        }

        Fesl::RankedStatData stat;
        while (rankingResults.GetNextStat(&stat))
        {
            StatKeyString statKey(stat.GetKey());

            if (statKey == GetOverallSkillStatKey())
            {
                mResults[mNumResults].rank = stat.GetRank();
                mResults[mNumResults].overallPoints = stat.GetValue();
                break;
            }
        }
    }
}

/**
  \brief Reads each owner's ranked race and trick game counts (their sum is the game count).
*/
// 0x82CEE1A0
void Transaction_GetOverallStatsForUsers::GetResultsForOtherStats(Fesl::Transaction *result)
#line 577
{
    Fesl::RankingGetStatsForOwnersResult rankingResults(result);
    Fesl::Owner owner;

    while (rankingResults.GetNextOwner(&owner))
    {
        int index = FindResultIndexByUserId(mResults, mNumResults, owner.GetId());
        if (index != -1)
        {
            Fesl::RankedStatData stat;
            float numRankedRace = 0.0f;
            float numRankedTrick = 0.0f;

            while (rankingResults.GetNextStat(&stat))
            {
                StatKeyString statKey(stat.GetKey());

                if (statKey == GetNumRankedStatKey(Skill_Race))
                    numRankedRace = stat.GetValue();
                else if (statKey == GetNumRankedStatKey(Skill_Trick))
                    numRankedTrick = stat.GetValue();
            }

            mResults[index].numGames = numRankedRace + numRankedTrick;
        }
    }
}

/**
  \brief Requests the top N by overall skill, with their ranked race and trick game counts.
*/
// 0x82CC6030
void Transaction_GetOverallStatsForTopNUsers::FillTransactionToGetTopNStats(Fesl::Transaction *ft)
#line 615
{
    const char *kStatKeys[] = { GetNumRankedStatKey(Skill_Race), GetNumRankedStatKey(Skill_Trick) };
    GetRankingService()->GetTopNAndStats(ft, GetOverallSkillStatKey(), Fesl::kOwnerTypeUser, mMinRank, mMaxRank, static_cast<Fesl::StatPeriodType>(mPeriodType), 0, kStatKeys, 2, Fesl::STAT_RANK_DESCENDING);
}

/**
  \brief Reads the top N: name, rank and overall skill points, and the sum of the ranked game
         counts.
*/
// 0x82CEE558
void Transaction_GetOverallStatsForTopNUsers::GetResultsForTopNStats(Fesl::Transaction *result)
#line 628
{
    Fesl::RankingGetTopNAndStatsResult rankingResults(result);
    Fesl::GetTopNRankData ownerStats;

    for (mNumResults = 0; rankingResults.GetNextRank(&ownerStats); ++mNumResults)
    {
#line 640
        XCORE_PRINT("Plasma", "INFO: Transaction_GetOverallStatsForTopNUsers::nStatsReceived ownerId: %d \n", ownerStats.GetOwnerId());
        mResults[mNumResults].userId = ownerStats.GetOwnerId();
        _snprintf(mResults[mNumResults].userName, sizeof(mResults[mNumResults].userName), "%s", ownerStats.GetOwnerName());

        float numRankedRace = 0.0f;
        float numRankedTrick = 0.0f;
        mResults[mNumResults].rank = ownerStats.GetRank();
        mResults[mNumResults].overallPoints = ownerStats.GetValue();

        Fesl::StatData stat;
        while (rankingResults.GetNextStat(&stat))
        {
            StatKeyString statKey(stat.GetKey());

            if (statKey == GetNumRankedStatKey(Skill_Race))
                numRankedRace = stat.GetValue();
            else if (statKey == GetNumRankedStatKey(Skill_Trick))
                numRankedTrick = stat.GetValue();
        }

        mResults[mNumResults].numGames = numRankedRace + numRankedTrick;
    }
}

/**
  \brief Asks for the skill stats (race or trick) of given users.
  \param userIds             The users.
  \param numberOfOwners      How many.
  \param skillType           Race or trick.
  \param getRankedStatsOnly  Whether to skip the game count and best event.
*/
// 0x82CE67D8
Transaction_GetSkillOverallStatsForUsers::Transaction_GetSkillOverallStatsForUsers(const __int64 *userIds, int numberOfOwners, ChallengeSkillType skillType, bool getRankedStatsOnly)
    : Transaction_GetSkillOverallStatsBase(skillType),
      Transaction_StatsForUsersBase(getRankedStatsOnly)
#line 680
{
    SetUserIds(userIds, numberOfOwners);
    mCurrentTransaction = CT_GET_RANKED_STATS;
}

/**
  \brief Requests the skill (points and rank) of the users.
*/
// 0x82CC6130
void Transaction_GetSkillOverallStatsForUsers::FillTransactionToGetRankedStats(Fesl::Transaction *ft)
#line 688
{
    const char *kStatKeys[] = { GetSkillStatKey(mSkillType) };
    GetRankingService()->GetRankedStatsForOwners(ft, mOwners, mNumOwners, kStatKeys, 1, static_cast<Fesl::StatPeriodType>(mPeriodType));
}

/**
  \brief Requests the overall points of each challenge of the skill and the ranked game count.
*/
// 0x82CC61F8
void Transaction_GetSkillOverallStatsForUsers::FillTransactionToGetOtherStats(Fesl::Transaction *ft)
#line 701
{
    const char *kStatKeys[kMaxStatKeys] = { 0 };
    int numKeys = 0;

    for (int i = 0; i < mNumChallenges; ++i)
        kStatKeys[numKeys++] = GetChallengeOverallStatKey(mChallengeTypes[i]);

    kStatKeys[numKeys++] = GetNumRankedStatKey(mSkillType);

    GetRankingService()->GetStatsForOwners(ft, mOwners, mNumOwners, kStatKeys, numKeys, static_cast<Fesl::StatPeriodType>(mPeriodType));
}

/**
  \brief Reads each owner's skill points and rank, with the name and XUID of the users the user
         manager knows.
*/
// 0x82CEE9A0
void Transaction_GetSkillOverallStatsForUsers::GetResultsForRankedStats(Fesl::Transaction *result)
#line 725
{
    Fesl::RankingGetRankedStatsForOwnersResult rankingResults(result);
    Fesl::Owner owner;

    for (mNumResults = 0; rankingResults.GetNextOwner(&owner); ++mNumResults)
    {
        // (the message names Transaction_GetOverallStatsForUsers, as in the binary)
#line 733
        XCORE_PRINT("Plasma", "INFO: Transaction_GetOverallStatsForUsers::nStatsReceived ownerId: %d \n", owner.GetId());
        mResults[mNumResults].userId = owner.GetId();

        if (GetUserManager()->GetById(owner.GetId()) != NULL)
        {
            Fesl::PlasmaUser *user = GetUserManager()->GetById(owner.GetId());
            _snprintf(mResults[mNumResults].userName, sizeof(mResults[mNumResults].userName), "%s", user->GetUsername());
            user->GetXuid(&mResults[mNumResults].platformData.xuid);
        }

        Fesl::RankedStatData stat;
        while (rankingResults.GetNextStat(&stat))
        {
            StatKeyString statKey(stat.GetKey());

            if (statKey == GetSkillStatKey(mSkillType))
            {
                mResults[mNumResults].overallPoints = stat.GetValue();
                mResults[mNumResults].rank = stat.GetRank();
            }
        }
    }
}

/**
  \brief Reads each owner's ranked game count and best event (the challenge of the skill with the
         highest overall points; none while every one is 0).
*/
// 0x82CEEDF8
void Transaction_GetSkillOverallStatsForUsers::GetResultsForOtherStats(Fesl::Transaction *result)
#line 771
{
    Fesl::RankingGetStatsForOwnersResult rankingResults(result);
    Fesl::Owner owner;

    while (rankingResults.GetNextOwner(&owner))
    {
        int index = FindResultIndexByUserId(mResults, mNumResults, owner.GetId());
        if (index != -1)
        {
            Fesl::RankedStatData stat;
            float bestEventPoints = -1.0f;

            while (rankingResults.GetNextStat(&stat))
            {
                StatKeyString statKey(stat.GetKey());

                if (statKey == GetNumRankedStatKey(mSkillType))
                {
                    mResults[index].numGames = stat.GetValue();
                }
                else
                {
                    for (int i = 0; i < mNumChallenges; ++i)
                    {
                        if (statKey == GetChallengeOverallStatKey(mChallengeTypes[i]) && stat.GetValue() > bestEventPoints)
                        {
                            bestEventPoints = stat.GetValue();
                            if (stat.GetValue() > 0.0f)
                                mResults[index].indexOfBestEvent = mChallengeTypes[i];
                        }
                    }
                }
            }
        }
    }
}

/**
  \brief Asks for the skill stats (race or trick) of the users ranked minRank to maxRank.
  \param minRank    First rank (from 1).
  \param maxRank    Last rank.
  \param skillType  Race or trick.
*/
// 0x82CE2730
Transaction_GetSkillOverallStatsForTopNUsers::Transaction_GetSkillOverallStatsForTopNUsers(int minRank, int maxRank, ChallengeSkillType skillType)
    : Transaction_GetSkillOverallStatsBase(skillType),
      Transaction_StatsForTopNUsersBase(minRank, maxRank)
#line 823
{
    XCORE_ASSERT_MSG(minRank > 0, "TopN minRank must be greater than 0!\n");
}

/**
  \brief Requests the top N by skill, with the overall points of each challenge of the skill,
         the ranked game count and the skill.
*/
// 0x82CC6328
void Transaction_GetSkillOverallStatsForTopNUsers::FillTransactionToGetTopNStats(Fesl::Transaction *ft)
#line 830
{
    const char *kStatKeys[kMaxStatKeys] = { 0 };
    int numKeys = 0;

    for (int i = 0; i < mNumChallenges; ++i)
        kStatKeys[numKeys++] = GetChallengeOverallStatKey(mChallengeTypes[i]);

    kStatKeys[numKeys++] = GetNumRankedStatKey(mSkillType);
    kStatKeys[numKeys++] = GetSkillStatKey(mSkillType);

    GetRankingService()->GetTopNAndStats(ft, GetSkillStatKey(mSkillType), Fesl::kOwnerTypeUser, mMinRank, mMaxRank, static_cast<Fesl::StatPeriodType>(mPeriodType), 0, kStatKeys, numKeys, Fesl::STAT_RANK_DESCENDING);
}

/**
  \brief Reads the top N: name, rank and skill points, the ranked game count and the best event
         (the challenge of the skill with the highest overall points).
*/
// 0x82CEF210
void Transaction_GetSkillOverallStatsForTopNUsers::GetResultsForTopNStats(Fesl::Transaction *result)
#line 854
{
    Fesl::RankingGetTopNAndStatsResult rankingResults(result);
    Fesl::GetTopNRankData ownerStats;

    for (mNumResults = 0; rankingResults.GetNextRank(&ownerStats); ++mNumResults)
    {
#line 866
        XCORE_PRINT("Plasma", "INFO: Transaction_GetSkillOverallStatsForTopNUsers::nStatsReceived ownerId: %d \n", ownerStats.GetOwnerId());
        mResults[mNumResults].userId = ownerStats.GetOwnerId();
        _snprintf(mResults[mNumResults].userName, sizeof(mResults[mNumResults].userName), "%s", ownerStats.GetOwnerName());

        float bestEventPoints = -1.0f;
        mResults[mNumResults].rank = ownerStats.GetRank();
        mResults[mNumResults].overallPoints = ownerStats.GetValue();

        Fesl::StatData stat;
        while (rankingResults.GetNextStat(&stat))
        {
            StatKeyString statKey(stat.GetKey());

            if (statKey == GetNumRankedStatKey(mSkillType))
            {
                mResults[mNumResults].numGames = stat.GetValue();
            }
            else
            {
                for (int i = 0; i < mNumChallenges; ++i)
                {
                    // (unlike the stats of given users, a best event of 0 points counts here)
                    if (statKey == GetChallengeOverallStatKey(mChallengeTypes[i]) && stat.GetValue() > bestEventPoints)
                    {
                        bestEventPoints = stat.GetValue();
                        mResults[mNumResults].indexOfBestEvent = mChallengeTypes[i];
                    }
                }
            }
        }
    }
}

/**
  \brief Asks for the stats of one challenge of given users.
  \param challengeType       The challenge.
  \param userIds             The users.
  \param numberOfOwners      How many.
  \param getRankedStatsOnly  Unused by this transaction (it has no other stats).
*/
// 0x82CE6958
Transaction_GetChallengeStatsForUsers::Transaction_GetChallengeStatsForUsers(ChallengeType challengeType, const __int64 *userIds, int numberOfOwners, bool getRankedStatsOnly)
    : Transaction_GetChallengeStatsBase(challengeType),
      Transaction_StatsForUsersBase(getRankedStatsOnly)
#line 911
{
    SetUserIds(userIds, numberOfOwners);
}

/**
  \brief Requests the challenge's top score, overall points (and rank) and game count of the
         users.
*/
// 0x82CC64B8
void Transaction_GetChallengeStatsForUsers::FillTransactionToGetRankedStats(Fesl::Transaction *ft)
#line 918
{
    const char *kStatKeys[] = { GetChallengeTopStatKey(mChallengeType), GetChallengeOverallStatKey(mChallengeType), GetChallengeNumStatKey(mChallengeType) };
    GetRankingService()->GetRankedStatsForOwners(ft, mOwners, mNumOwners, kStatKeys, 3, static_cast<Fesl::StatPeriodType>(mPeriodType));
}

/**
  \brief Reads each owner's overall points, rank, best score (with the challenge key of the
         score's text) and game count, with the name and XUID of the users the user manager
         knows.
*/
// 0x82CEF6C0
void Transaction_GetChallengeStatsForUsers::GetResultsForRankedStats(Fesl::Transaction *result)
#line 931
{
    Fesl::RankingGetRankedStatsForOwnersResult rankingResults(result);
    Fesl::Owner owner;

    for (mNumResults = 0; rankingResults.GetNextOwner(&owner); ++mNumResults)
    {
#line 938
        XCORE_PRINT("Plasma", "INFO: Transaction_GetEventStatsForUsers::nStatsReceived ownerId: %d \n", owner.GetId());
        mResults[mNumResults].userId = owner.GetId();

        Fesl::PlasmaUser *user = GetUserManager()->GetById(owner.GetId());
        if (user != NULL)
        {
            _snprintf(mResults[mNumResults].userName, sizeof(mResults[mNumResults].userName), "%s", user->GetUsername());
            user->GetXuid(&mResults[mNumResults].platformData.xuid);
        }

        Fesl::RankedStatData stat;
        while (rankingResults.GetNextStat(&stat))
        {
            StatKeyString statKey(stat.GetKey());

            if (statKey == GetChallengeOverallStatKey(mChallengeType))
            {
                mResults[mNumResults].overallPoints = stat.GetValue();
                mResults[mNumResults].rank = stat.GetRank();
            }
            else if (statKey == GetChallengeTopStatKey(mChallengeType))
            {
                mResults[mNumResults].bestScore = stat.GetValue();
                AttribSysUtils::StringToKey(stat.GetText(), mResults[mNumResults].challengeKey);
            }
            else if (statKey == GetChallengeNumStatKey(mChallengeType))
            {
                mResults[mNumResults].numGames = stat.GetValue();
            }
        }
    }
}

/**
  \brief Asks for the stats of one challenge of the users ranked minRank to maxRank.
  \param minRank        First rank (from 1).
  \param maxRank        Last rank.
  \param challengeType  The challenge.
*/
// 0x82CE28C0
Transaction_GetChallengeStatsForTopNUsers::Transaction_GetChallengeStatsForTopNUsers(int minRank, int maxRank, ChallengeType challengeType)
    : Transaction_GetChallengeStatsBase(challengeType),
      Transaction_StatsForTopNUsersBase(minRank, maxRank)
#line 989
{
    XCORE_ASSERT_MSG(minRank > 0, "TopN minRank must be greater than 0!\n");
}

/**
  \brief Requests the top N by the challenge's overall points, with their game count and top
         score.
*/
// 0x82CC65A0
void Transaction_GetChallengeStatsForTopNUsers::FillTransactionToGetTopNStats(Fesl::Transaction *ft)
#line 996
{
    const char *kStatKeys[] = { GetChallengeNumStatKey(mChallengeType), GetChallengeTopStatKey(mChallengeType) };
    GetRankingService()->GetTopNAndStats(ft, GetChallengeOverallStatKey(mChallengeType), Fesl::kOwnerTypeUser, mMinRank, mMaxRank, static_cast<Fesl::StatPeriodType>(mPeriodType), 0, kStatKeys, 2, Fesl::STAT_RANK_DESCENDING);
}

/**
  \brief Reads the top N: name, rank and overall points, game count and best score.
*/
// 0x82CEFC78
void Transaction_GetChallengeStatsForTopNUsers::GetResultsForTopNStats(Fesl::Transaction *result)
#line 1009
{
    Fesl::RankingGetTopNAndStatsResult rankingResults(result);
    Fesl::GetTopNRankData ownerStats;

    for (mNumResults = 0; rankingResults.GetNextRank(&ownerStats); ++mNumResults)
    {
        // (the message names Transaction_GetSkillOverallStatsForTopNUsers, as in the binary)
#line 1021
        XCORE_PRINT("Plasma", "INFO: Transaction_GetSkillOverallStatsForTopNUsers::nStatsReceived ownerId: %d \n", ownerStats.GetOwnerId());
        mResults[mNumResults].userId = ownerStats.GetOwnerId();
        _snprintf(mResults[mNumResults].userName, sizeof(mResults[mNumResults].userName), "%s", ownerStats.GetOwnerName());
        mResults[mNumResults].rank = ownerStats.GetRank();
        mResults[mNumResults].overallPoints = ownerStats.GetValue();

        Fesl::StatData stat;
        while (rankingResults.GetNextStat(&stat))
        {
            StatKeyString statKey(stat.GetKey());

            if (statKey == GetChallengeNumStatKey(mChallengeType))
            {
                mResults[mNumResults].numGames = stat.GetValue();
            }
            else if (statKey == GetChallengeTopStatKey(mChallengeType))
            {
                mResults[mNumResults].bestScore = stat.GetValue();
                // Binary bug, kept: the challenge key is read from the owner's rank data (ownerStats), not the
                // top score stat's.
                AttribSysUtils::StringToKey(ownerStats.GetText(), mResults[mNumResults].challengeKey);
            }
        }
    }
}

/**
  \brief Requests the spot's score (and rank) of the users.
*/
// 0x82CC66A0
void Transaction_GetOTSStatsForUsers::FillTransactionToGetRankedStats(Fesl::Transaction *ft)
#line 1059
{
    char statKey[64];
    _snprintf(statKey, sizeof(statKey), "OTS_%08X%08X", static_cast<unsigned int>(mChallengeKey >> 32), static_cast<unsigned int>(mChallengeKey));

    const char *kStatKeys[] = { statKey };
    GetRankingService()->GetRankedStatsForOwners(ft, mOwners, mNumOwners, kStatKeys, 1, static_cast<Fesl::StatPeriodType>(mPeriodType));
}

/**
  \brief Reads each owner's spot score and rank, with the name and XUID of the users the user
         manager knows.
*/
// 0x82CF00D0
void Transaction_GetOTSStatsForUsers::GetResultsForRankedStats(Fesl::Transaction *result)
#line 1076
{
    Fesl::RankingGetRankedStatsForOwnersResult rankingResults(result);
    char statKey[64];
    _snprintf(statKey, sizeof(statKey), "OTS_%08X%08X", static_cast<unsigned int>(mChallengeKey >> 32), static_cast<unsigned int>(mChallengeKey));
    Fesl::Owner owner;

    for (mNumResults = 0; rankingResults.GetNextOwner(&owner); ++mNumResults)
    {
#line 1086
        XCORE_PRINT("Plasma", "INFO: Transaction_GetOTSStatsForUsers::nStatsReceived ownerId: %d \n", owner.GetId());
        mResults[mNumResults].userId = owner.GetId();

        Fesl::PlasmaUser *user = GetUserManager()->GetById(owner.GetId());
        if (user != NULL)
        {
            _snprintf(mResults[mNumResults].userName, sizeof(mResults[mNumResults].userName), "%s", user->GetUsername());
            user->GetXuid(&mResults[mNumResults].platformData.xuid);
        }

        Fesl::RankedStatData stat;
        while (rankingResults.GetNextStat(&stat))
        {
            StatKeyString statKey(stat.GetKey());

            // Binary bug, kept: this statKey hides the spot's statKey above, so the key is compared
            // with itself and every stat of the owner matches (the request had only the spot's).
            if (statKey == statKey)
            {
                mResults[mNumResults].bestScore = stat.GetValue();
                mResults[mNumResults].rank = stat.GetRank();
                mResults[mNumResults].challengeKey = mChallengeKey;
            }
        }
    }
}

/**
  \brief Requests the top N of the spot.
*/
// 0x82CC6790
void Transaction_GetOTSStatsForTopNUsers::FillTransactionToGetTopNStats(Fesl::Transaction *ft)
#line 1122
{
    char statKey[64];
    _snprintf(statKey, sizeof(statKey), "OTS_%08X%08X", static_cast<unsigned int>(mChallengeKey >> 32), static_cast<unsigned int>(mChallengeKey));

    GetRankingService()->GetTopN(ft, statKey, Fesl::kOwnerTypeUser, mMinRank, mMaxRank, static_cast<Fesl::StatPeriodType>(mPeriodType), 0, Fesl::STAT_RANK_DESCENDING);
}

/**
  \brief Reads the top N of the spot: rank, score and name.
*/
// 0x82CCFCB0
void Transaction_GetOTSStatsForTopNUsers::GetResultsForTopNStats(Fesl::Transaction *result)
#line 1136
{
    Fesl::RankingGetTopNResult rankingResults(result);
    Fesl::GetTopNRankData ownerStats;

    for (mNumResults = 0; rankingResults.GetNextRank(&ownerStats); ++mNumResults)
    {
#line 1149
        XCORE_PRINT("Plasma", "INFO: Transaction_GetOTSStatsForTopNUsers::nStatsReceived ownerId: %d \n", ownerStats.GetOwnerId());
        mResults[mNumResults].userId = ownerStats.GetOwnerId();
        mResults[mNumResults].rank = ownerStats.GetRank();
        mResults[mNumResults].bestScore = ownerStats.GetValue();
        mResults[mNumResults].challengeKey = mChallengeKey;
        _snprintf(mResults[mNumResults].userName, sizeof(mResults[mNumResults].userName), "%s", ownerStats.GetOwnerName());
    }
}

/**
  \brief Sends the stat update of the local user.
*/
// 0x82CCFE18
void Transaction_SetStat::FillTransaction(Fesl::Transaction *ft)
#line 1168
{
    Fesl::SingleStatUpdate statUpdate;
    statUpdate.SetKey(mStat.begin());
    statUpdate.SetValue(mValue);
    statUpdate.SetUpdateType(mUpdateType);

    Fesl::Owner owner(GetLocalUser());
    Fesl::OwnerStatUpdateSet statSet;
    statSet.SetOwner(&owner);
    statSet.SetSingleStatUpdates(&statUpdate);
    statSet.SetSingleStatUpdateCount(1);

    GetRankingService()->UpdateStats(ft, &statSet, 1);
}

/**
  \brief A stat update has no results.
*/
// 0x82CC6888
void Transaction_SetStat::GetResults(Fesl::Transaction *result)
#line 1186
{
}

/**
  \brief Requests the user's streak, overall skill and wins, session count and photo and video
         upload counts (all-time stats).
*/
// 0x82CC6890
void Transaction_GetAchievementStats::FillTransaction(Fesl::Transaction *ft)
#line 1193
{
    const char *kStatKeys[] =
    {
        GetStreakStatKey(),
        GetOverallSkillStatKey(),
        GetOverallWinsStatKey(),
        GetNumSessionsStatKey(),
        GetContentStatKey(CT_ScreenShot),
        GetContentStatKey(CT_Video)
    };
    Fesl::Owner owner(mUserId, Fesl::kOwnerTypeUser);

    GetRankingService()->GetStats(ft, &owner, kStatKeys, 6, Fesl::STAT_PERIOD_INDEFINITE, 0);
}

/**
  \brief Reads the stats of the achievement checks.
*/
// 0x82CF04B8
void Transaction_GetAchievementStats::GetResults(Fesl::Transaction *result)
#line 1215
{
    Fesl::RankingGetStatsResult rankingResults(result);
    Fesl::StatData stat;

    while (rankingResults.GetNextStat(&stat))
    {
        StatKeyString statKey(stat.GetKey());

        if (statKey == GetStreakStatKey())
            mResult.streak = static_cast<int>(stat.GetValue());
        else if (statKey == GetOverallSkillStatKey())
            mResult.skill = stat.GetValue();
        else if (statKey == GetOverallWinsStatKey())
            mResult.wins = static_cast<int>(stat.GetValue());
        else if (statKey == GetNumSessionsStatKey())
            mResult.sessions = static_cast<int>(stat.GetValue());
        else if (statKey == GetContentStatKey(CT_Video))
            mResult.videoUploads = static_cast<int>(stat.GetValue());
        else if (statKey == GetContentStatKey(CT_ScreenShot))
            mResult.photoUploads = static_cast<int>(stat.GetValue());
    }
}

} // namespace Net
} // namespace Sk8
