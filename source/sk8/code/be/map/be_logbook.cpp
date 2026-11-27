// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::LogBookBackend: the log book back end (challenge log, stats list, SBM and Thrasher magazine
/// coverages, past missions of a challenge type with their best scores).

#include "be_logbook.h"

#include "be_mapmanager.h"
#include "be/be_profile.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/progressiondata.h"
#include "challenge/progressionmanager.h"
#include "generated/attribsys/classes/challenges.h"

namespace Sk8 {
namespace BE {

/// Number of placeholder rows ReloadStatsData adds.
enum { kLogBookNumDebugStats = 27 };

/// Resets the module: no past mission type, the SBM coverage chapter, empty challenge log, stats and
/// coverage lists.
#line 10
// 0x8386CC48
void LogBookBackend::Init()
{
    mPastMissionType = Challenge::eChallengeTypes_Count;
    mCompletedMissionStartIndex = -1;

    mCurrentChapter = eLogBookChapters_Coverage_SBM;


    for (int i = 0; i < kMaxMapIconsTracked; ++i)
    {
        mChallengeLogEntryList[i].Default();
    }
    mNumChallengeLogEntries = 0;
    mCurrentChallengLogEntry = -1;


    for (int i = 0; i < kMaxStatsData; ++i)
    {
        mStatsDataList[i].Default();
    }
    mNumStatsData = 0;
    mCurrentStatsDataIndex = -1;

    mSBMCoverages.clear();
    mThrasherCoverages.clear();
    mCurrentSBMCoverageIndex = -1;
    mCurrentThrasherCoverageIndex = -1;
}





// 0x8386CD70
void LogBookBackend::Purge()
{
}
/// Fills the challenge log from the map's front-end icons (an odd challenge id counts as completed).
// 0x8386CD78
void LogBookBackend::ReloadChallangeData()
{
    MapBackEndManager *mapBackEnd = static_cast<MapBackEndManager *>(BackEndManager::GetInterface(BE_MODULE_MAP));
    MapIconData *mapIconData;

    mapBackEnd->ResetFEIconIterator();
    while (mapBackEnd->notFEEnd())
    {
        mapIconData = mapBackEnd->GetNextFEIcon();
        bool flag = (mapIconData->GetChallengeID() % 2) ? true : false; // placeholder: odd ids count as completed
        AddChallengeLogEntry(mapIconData->GetChallengeID(), flag);
    }
}
// 0x8386CE30
void LogBookBackend::ReloadStatsData()
{
    for (int i = 0; i < kLogBookNumDebugStats; ++i)
    {
        eastl::basic_string<char,eastl::allocator> unit("ID_COMMON_METER");
        char buffer[128];
        sprintf(buffer, "Stats %d", i);
        AddStatsData(buffer, (float)(i * 15 + 7), unit);
    }
}
/// Fills both coverage lists with placeholder entries ("Coverage N"; every fourth one has two pages).
// 0x8386CF40
void LogBookBackend::ReloadCoverageData()
{
    for (int i = 0; i < kMaxSkaterCoverages; ++i)
    {
        char buffer[128];
        sprintf(buffer, "Coverage %d", i);
        // bool arithmetic: 2 pages when i is a multiple of 4, else 1.
        int pages = (i % 4 == 0) + 1;

        AddCoverage(eCoverageTypes_SBM, i, buffer, buffer, pages);
    }

    for (int i = 0; i < kMaxThrasherCoverages; ++i)
    {
        char buffer[128];
        sprintf(buffer, "Coverage %d", i);
        int pages = (i % 4 == 0) + 1;

        AddCoverage(eCoverageTypes_Thrasher, i, buffer, buffer, pages);
    }
}

// 0x8386D118
eLogBookChapters LogBookBackend::GetCurrentChapter()
{
    return mCurrentChapter;
}
// 0x8386D128
void LogBookBackend::SetCurrentChapter(eLogBookChapters chapter)
{
    XCORE_ASSERT(chapter > eLogBookChapters_None && chapter < eLogBookChapters_MAX);
    mCurrentChapter = chapter;
}
/// Appends a challenge log entry; the first one becomes the current entry.
/// \return The new entry's index.
// 0x8386D190
int LogBookBackend::AddChallengeLogEntry(unsigned __int64 id, bool isCompleted)
{
    XCORE_ASSERT(this->mNumChallengeLogEntries < kMaxMapIconsTracked);
    int newIndex = mNumChallengeLogEntries;
    mChallengeLogEntryList[newIndex].mChallengeId = id;
    mChallengeLogEntryList[newIndex].mbIsCompleted = isCompleted;

    if (mCurrentChallengLogEntry == -1)
        mCurrentChallengLogEntry = newIndex;

    mNumChallengeLogEntries++;

    return newIndex;
}
// 0x8386D258
void LogBookBackend::SetCurrentChallengLogEntryIndex(int index)
{
    XCORE_ASSERT(index < mNumChallengeLogEntries);
    mCurrentChallengLogEntry = index;
}
// 0x8386D2B8
int LogBookBackend::GetCurrentChallengeLogEntryIndex()
{
    return mCurrentChallengLogEntry;
}
// 0x8386D2C8
int LogBookBackend::GetNumChallengeLogEntries()
{
    return mNumChallengeLogEntries;
}
// 0x8386D2D8
const LogBookBackend::sChallengeLogEntry *LogBookBackend::GetChallengeLogEntryDetail(int index)
{
    XCORE_ASSERT(index < mNumChallengeLogEntries);



    mRetChallengeLogEntry.mChallengeId = mChallengeLogEntryList[index].mChallengeId;
    mRetChallengeLogEntry.mbIsCompleted = mChallengeLogEntryList[index].mbIsCompleted;


    char buffer[128];
    sprintf(buffer, "Challenge ID %llu", mChallengeLogEntryList[index].mChallengeId);
    mRetChallengeLogEntry.mChallengeName = buffer;


    mRetChallengeLogEntry.mChallengeType = Challenge::eChallengeTypes_Photo;

    return &mRetChallengeLogEntry;
}

// 0x8386D3B0
int LogBookBackend::AddStatsData(eastl::basic_string<char,eastl::allocator> dataTitle, float dataValue, eastl::basic_string<char,eastl::allocator> dataUnit)
{
    XCORE_ASSERT(mNumStatsData < kMaxStatsData);

    int newIndex = mNumStatsData;
    mStatsDataList[newIndex].mId = mNumStatsData;
    mStatsDataList[newIndex].mTitle = dataTitle;
    mStatsDataList[newIndex].mValue = dataValue;
    mStatsDataList[newIndex].mUnit = dataUnit;

    if (mCurrentStatsDataIndex == -1)
        mCurrentStatsDataIndex = newIndex;

    mNumStatsData++;

    return newIndex;
}
// 0x8386D4D8
void LogBookBackend::SetCurrentStatsDataIndex(int index)
{
    XCORE_ASSERT(index < mNumStatsData);
    mCurrentStatsDataIndex = index;
}
// 0x8386D538
int LogBookBackend::GetCurrentStatsDataIndex()
{
    return mCurrentStatsDataIndex;
}
// 0x8386D548
int LogBookBackend::GetNumStatsData()
{
    return mNumStatsData;
}
// 0x8386D558
const LogBookBackend::sStatsData *LogBookBackend::GetStatsData(int index)
{
    XCORE_ASSERT(index < mNumStatsData);
    return &mStatsDataList[index];
}
// 0x8386D5C0
int LogBookBackend::AddCoverage(eCoverageTypes type, int id, eastl::basic_string<char,eastl::allocator> title, eastl::basic_string<char,eastl::allocator> desc, int pages)
{
    XCORE_ASSERT(type >=0 && type < eCoverageTypes_MAX);

    sCoverageData coverage = { id, title, desc, pages };





    int newIndex = -1;

    if (type == eCoverageTypes_SBM)
    {
        newIndex = mSBMCoverages.size();
        mSBMCoverages.push_back(coverage);


        if (mCurrentSBMCoverageIndex == -1)
            mCurrentSBMCoverageIndex = newIndex;
    }
    else if (type == eCoverageTypes_Thrasher)
    {
        newIndex = mThrasherCoverages.size();
        mThrasherCoverages.push_back(coverage);


        if (mCurrentThrasherCoverageIndex == -1)
            mCurrentThrasherCoverageIndex = newIndex;
    }
    return newIndex;
}

#line 235
// 0x8386D710
void LogBookBackend::SetCurrentCoverageIndex(eCoverageTypes type, int index)
{
    XCORE_ASSERT(type >=0 && type < eCoverageTypes_MAX);
    if (type == eCoverageTypes_SBM)
    {
        XCORE_ASSERT(index < static_cast<int>(mSBMCoverages.size()));
        mCurrentSBMCoverageIndex = index;
    }
    else if (type == eCoverageTypes_Thrasher)
    {
        XCORE_ASSERT(index < static_cast<int>(mThrasherCoverages.size()));
        mCurrentThrasherCoverageIndex = index;
    }
}

#line 249
// 0x8386D808
int LogBookBackend::GetCurrentCoverageIndex(eCoverageTypes type)
{
    XCORE_ASSERT(type >=0 && type < eCoverageTypes_MAX);

    int index = -1;
    if (type == eCoverageTypes_SBM)
    {
        index = mCurrentSBMCoverageIndex;
    }
    else if (type == eCoverageTypes_Thrasher)
    {
        index = mCurrentThrasherCoverageIndex;
    }
    return index;
}

#line 264
// 0x8386D8A0
int LogBookBackend::GetNumCoverages(eCoverageTypes type)
{
    XCORE_ASSERT(type >=0 && type < eCoverageTypes_MAX);

    int num = 0;
    if (type == eCoverageTypes_SBM)
    {
        num = mSBMCoverages.size();
    }
    else if (type == eCoverageTypes_Thrasher)
    {
        num = mThrasherCoverages.size();
    }
    return num;
}

#line 279
// 0x8386D940
const LogBookBackend::sCoverageData *LogBookBackend::GetCoverageData(eCoverageTypes type, int index)
{
    XCORE_ASSERT(type >=0 && type < eCoverageTypes_MAX);

    const sCoverageData *pData = NULL;

    if (type == eCoverageTypes_SBM)
    {
        XCORE_ASSERT(index < static_cast<int>(mSBMCoverages.size()));
        pData = &mSBMCoverages[index];
    }
    else if (type == eCoverageTypes_Thrasher)
    {
        XCORE_ASSERT(index < static_cast<int>(mThrasherCoverages.size()));
        pData = &mThrasherCoverages[index];
    }

    return pData;
}
// 0x8386DA58
void LogBookBackend::RefreshPastMissionList(Challenge::eChallengeTypes missionType)
{
    XCORE_ASSERT(missionType < Challenge::eChallengeTypes_Count);



    mPastMissionList.clear();

    eastl::vector<cImportedChallengeWrapper *> tempChallengeList;


    if (missionType == Challenge::eChallengeTypes_Tutorial)
    {
        mCompletedMissionStartIndex = mPastMissionList.size();

        tempChallengeList.clear();
        SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetCompletedChallenges(missionType, eMapProgCategory_Tutorial, &tempChallengeList);
        int size = tempChallengeList.size();
        for (int i = 0; i < size; ++i)
        {
            mPastMissionList.push_back(tempChallengeList[i]);
        }
    }
    else if (missionType == Challenge::eChallengeTypes_MegaRamp)
    {
        tempChallengeList.clear();
        SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetCompletedChallenges(Challenge::eChallengeTypes_MegaRamp, &tempChallengeList);
        int size = tempChallengeList.size();
        for (int i = 0; i < size; ++i)
        {
            mPastMissionList.push_back(tempChallengeList[i]);
        }

        tempChallengeList.clear();
        SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetCompletedChallenges(Challenge::eChallengeTypes_StreetSkating, &tempChallengeList);
        size = tempChallengeList.size();
        for (int i = 0; i < size; ++i)
        {
            mPastMissionList.push_back(tempChallengeList[i]);
        }
    }
    else
    {
        mCompletedMissionStartIndex = mPastMissionList.size();

        SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetCompletedChallenges(missionType, &tempChallengeList);
        int size = tempChallengeList.size();
        for (int i = 0; i < size; ++i)
        {
            mPastMissionList.push_back(tempChallengeList[i]);
        }
    }

    mPastMissionType = missionType;
}

// 0x8386DD10
int LogBookBackend::GetPastMissionCount(Challenge::eChallengeTypes missionType)
{


    RefreshPastMissionList(missionType);


    return mPastMissionList.size();
}
/// \return The title of a past mission of a type.
// 0x8386DD50
const char *LogBookBackend::GetMissionTitle(Challenge::eChallengeTypes missionType, int index)
{
    RefreshPastMissionList(missionType);

    XCORE_ASSERT(index < static_cast<int> (mPastMissionList.size()));

    Attrib::Gen::challenges activity(mPastMissionList[index]->mKey, 0);
    return activity.Title();
}
// 0x8386DDF8
MissionPathType LogBookBackend::GetMissionPath(Challenge::eChallengeTypes missionType, int index)
{
    RefreshPastMissionList(missionType);

    XCORE_ASSERT(index < static_cast<int> (mPastMissionList.size()));

    return MissionBackEndManager::GetMissionPathType(mPastMissionList[index]->mKey);
}
// 0x8386DE80
bool LogBookBackend::GetMissionStatus(Challenge::eChallengeTypes missionType, int index)
{
    RefreshPastMissionList(missionType);


    if (index < static_cast<int>(mPastMissionList.size()))
    {
        return true;

    }
    else
        return false;
}

// 0x8386DEE0
unsigned __int64 LogBookBackend::GetMissionChallengeId(Challenge::eChallengeTypes missionType, int index)
{
    RefreshPastMissionList(missionType);

    XCORE_ASSERT(index < static_cast<int> (mPastMissionList.size()));

    return mPastMissionList[index]->mKey;
}
// 0x8386DF60
eastl::basic_string<char,eastl::allocator> LogBookBackend::GetMissionBestScore(Challenge::eChallengeTypes missionType, int index)
{
    RefreshPastMissionList(missionType);

    XCORE_ASSERT(index < static_cast<int> (mPastMissionList.size()));

    eastl::basic_string<char,eastl::allocator> scoreText("ID_LOGBOOK_SCORE_NA");

    if (!GetMissionStatus(missionType, index))
    {
        return scoreText;
    }

    float score1 = 0.0f;
    float score2 = 0.0f;
    float score3 = 0.0f;
    unsigned __int64 key = mPastMissionList[index]->mKey;

    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetBestScore(key, score1, score2, score3);

    switch (missionType)
    {
        case Challenge::eChallengeTypes_BestTrick:
        {
            int finalscore = (int)(score1 + score2 + score3);
            // Shipped bug, kept: this local shadows the result, so best trick scores stay "N/A".
            eastl::basic_string<char,eastl::allocator> scoreText("");
            scoreText.sprintf("#Score: %d", finalscore);
            break;
        }

        case Challenge::eChallengeTypes_Demo:
        case Challenge::eChallengeTypes_Photo:
        case Challenge::eChallengeTypes_Film:
        case Challenge::eChallengeTypes_Jam:
        case Challenge::eChallengeTypes_Pro:
            scoreText.clear();
            scoreText.sprintf("#Score: %d", (int)score1);
            break;

        case Challenge::eChallengeTypes_DeathRace:
            scoreText.clear();
            scoreText.sprintf("#Best Time: %f", score1);
            break;

        case Challenge::eChallengeTypes_SKATE:
        {
            // The first score of a S.K.A.T.E. game is the number of letters.
            int numLetters = (int)score1;

            if (numLetters == 0)
                scoreText = "ID_LEADERBOARD_SKATE_NOLETTERS";
            else if (numLetters == 1)
                scoreText = "ID_LEADERBOARD_SKATE_1LETTER";
            else if (numLetters == 2)
                scoreText = "ID_LEADERBOARD_SKATE_2LETTER";
            else if (numLetters == 3)
                scoreText = "ID_LEADERBOARD_SKATE_3LETTER";
            else if (numLetters == 4)
                scoreText = "ID_LEADERBOARD_SKATE_4LETTER";
            else if (numLetters == 5)
                scoreText = "ID_LEADERBOARD_SKATE_5LETTER";
            break;
        }

        default:
            break;
    }

    return scoreText;
}








/// Which magazine coverages the skater has: hero coverage 1 counts only once "he_u4_goto01" is
/// completed, anti-hero coverage 1 only once "ah_u3_follow01" is.
// 0x8386E2F0
eCoverageStatus LogBookBackend::GetCoverageStatus()
{
    ProfileBackEnd *profileBackEnd = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));


    int skaterCoverageCount = profileBackEnd->GetHeroCoverageIndex();
    int thrasherCoverageCount = profileBackEnd->GetAntiHeroCoverageIndex();

    if (skaterCoverageCount == 1)
    {
        skaterCoverageCount = 0;

        eastl::vector<cImportedChallengeWrapper *> challenges;


        if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengeCompleted("he_u4_goto01"))
        {
            skaterCoverageCount = 1;
        }
    }

    if (thrasherCoverageCount == 1)
    {
        thrasherCoverageCount = 0;

        eastl::vector<cImportedChallengeWrapper *> challenges;
        SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetOpenChallenges(eMapProgCategory_AntiHero, &challenges);

        if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengeCompleted("ah_u3_follow01"))
        {
            thrasherCoverageCount = 1;
        }
    }

    if (skaterCoverageCount == 0 && thrasherCoverageCount == 0)
        return eCoverageStatus_NoCoverage;
    else if (skaterCoverageCount >= 1 && thrasherCoverageCount == 0)
        return eCoverageStatus_OnlySkater;
    else if (skaterCoverageCount == 0 && thrasherCoverageCount >= 1)
        return eCoverageStatus_OnlyThrasher;
    else
        return eCoverageStatus_MoreThanOne;
}

} // namespace BE
} // namespace Sk8
