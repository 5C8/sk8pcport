// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::StatisticCmdTranslator: the "Stats" Apt command translator, which gives the log book and stats screens
/// the career statistics, milestones, personal bests, past missions, magazine coverage and injury counts.

#include "statisticcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_stats.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/scrapbook/bestate_logbook.h"
#include "be/map/be_logbook.h"

// The #line directives put each function on its PDB lines, so the assert passes the binary's __LINE__.

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the log book state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

/// Coverage unlocks are laid out per magazine: seven coverage types for Thrasher, then seven for SBM.
enum { kCoverageTypesPerMagazine = 7 };

AptNativeFunction *StatisticCmdTranslator::psMethod_GetStatCount;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetStatTitle;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetStatValueText;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetMilestoneCount;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetMilestoneTitle;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetMilestoneValueText;
AptNativeFunction *StatisticCmdTranslator::psMethod_IsMilestoneAchieved;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetPersonalBestCount;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetPersonalBestTitle;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetPersonalBestValueText;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetPastMissionCount;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetPastMissionHeader;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetPastMissionTitle;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetPastMissionStatus;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetPastMissionScore;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetPastMissionPath;
AptNativeFunction *StatisticCmdTranslator::psMethod_IsCoverageUnlocked;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetCoverageState;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetInjuryCount;
AptNativeFunction *StatisticCmdTranslator::psMethod_SetSelectedPastEventIndex;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetJackedPenalty;
AptNativeFunction *StatisticCmdTranslator::psMethod_GetNewPersonalBests;

// 0x837C6C90
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
#line 20
void StatisticCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetStatCount);
    APT_REGISTER_METHOD(GetStatTitle);
    APT_REGISTER_METHOD(GetStatValueText);

    APT_REGISTER_METHOD(GetMilestoneCount);
    APT_REGISTER_METHOD(GetMilestoneTitle);
    APT_REGISTER_METHOD(GetMilestoneValueText);
    APT_REGISTER_METHOD(IsMilestoneAchieved);


    APT_REGISTER_METHOD(GetNewPersonalBests);


    APT_REGISTER_METHOD(GetPersonalBestCount);
    APT_REGISTER_METHOD(GetPersonalBestTitle);
    APT_REGISTER_METHOD(GetPersonalBestValueText);

    APT_REGISTER_METHOD(GetPastMissionCount);
    APT_REGISTER_METHOD(GetPastMissionHeader);
    APT_REGISTER_METHOD(GetPastMissionTitle);
    APT_REGISTER_METHOD(GetPastMissionStatus);
    APT_REGISTER_METHOD(GetPastMissionScore);
    APT_REGISTER_METHOD(GetPastMissionPath);

    APT_REGISTER_METHOD(IsCoverageUnlocked);
    APT_REGISTER_METHOD(GetCoverageState);

    APT_REGISTER_METHOD(GetInjuryCount);
    APT_REGISTER_METHOD(SetSelectedPastEventIndex);
    APT_REGISTER_METHOD(GetJackedPenalty);
}

// 0x837C7128
/**
  \brief The number of career statistics.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 55
AptValue *StatisticCmdTranslator::sMethod_GetStatCount(AptValue *pThis, int nParams)
{
    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    return AptValueFactory::CreateInteger(pStatsBE->GetStatsCount());
}

// 0x837C7168
/**
  \brief The display name of one career statistic.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the statistic (StatsBackEnd::eStatistic).
  \return         The name as a string.
*/
#line 62
AptValue *StatisticCmdTranslator::sMethod_GetStatTitle(AptValue *pThis, int nParams)
{
    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    int statIndex = GetIntParam(0);
    return AptValueFactory::CreateString(pStatsBE->GetStatsName((BE::StatsBackEnd::eStatistic)statIndex));
}

// 0x837C71B8
/**
  \brief The value text of one career statistic.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the statistic (StatsBackEnd::eStatistic).
  \return         The formatted value as a string.
*/
#line 70
AptValue *StatisticCmdTranslator::sMethod_GetStatValueText(AptValue *pThis, int nParams)
{
    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    int statIndex = GetIntParam(0);
    return AptValueFactory::CreateString(pStatsBE->GetStatsValue((BE::StatsBackEnd::eStatistic)statIndex));
}

// 0x837C7208
/**
  \brief The number of milestones.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 78
AptValue *StatisticCmdTranslator::sMethod_GetMilestoneCount(AptValue *pThis, int nParams)
{
    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    return AptValueFactory::CreateInteger(pStatsBE->GetMilestoneCount());
}

// 0x837C7248
/**
  \brief The display name of one milestone.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the milestone (StatsBackEnd::eMilestone).
  \return         The name as a string.
*/
#line 85
AptValue *StatisticCmdTranslator::sMethod_GetMilestoneTitle(AptValue *pThis, int nParams)
{
    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    int statIndex = GetIntParam(0);
    return AptValueFactory::CreateString(pStatsBE->GetMilestoneName((BE::StatsBackEnd::eMilestone)statIndex));
}

// 0x837C7298
/**
  \brief The value text of one milestone.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the milestone (StatsBackEnd::eMilestone).
  \return         The formatted value as a string.
*/
#line 93
AptValue *StatisticCmdTranslator::sMethod_GetMilestoneValueText(AptValue *pThis, int nParams)
{
    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    int statIndex = GetIntParam(0);
    return AptValueFactory::CreateString(pStatsBE->GetMilestoneValue((BE::StatsBackEnd::eMilestone)statIndex));
}

// 0x837C72E8
/**
  \brief Whether one milestone has been achieved.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the milestone (StatsBackEnd::eMilestone).
  \return         The achieved flag as a boolean.
*/
#line 101
AptValue *StatisticCmdTranslator::sMethod_IsMilestoneAchieved(AptValue *pThis, int nParams)
{
    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    int statIndex = GetIntParam(0);
    return AptValueFactory::CreateBoolean(pStatsBE->IsMilestoneAchieved((BE::StatsBackEnd::eMilestone)statIndex));
}

// 0x837C7338
/**
  \brief The number of personal bests.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 110
AptValue *StatisticCmdTranslator::sMethod_GetPersonalBestCount(AptValue *pThis, int nParams)
{
    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    return AptValueFactory::CreateInteger(pStatsBE->GetPersonalBestsCount());
}

// 0x837C7378
/**
  \brief The display name of one personal best.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the personal best (StatsBackEnd::ePersonalBests).
  \return         The name as a string.
*/
#line 116
AptValue *StatisticCmdTranslator::sMethod_GetPersonalBestTitle(AptValue *pThis, int nParams)
{
    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    int statIndex = GetIntParam(0);
    return AptValueFactory::CreateString(pStatsBE->GetPersonalBestsName((BE::StatsBackEnd::ePersonalBests)statIndex));
}

// 0x837C73C8
/**
  \brief The value text of one personal best.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the personal best (StatsBackEnd::ePersonalBests).
  \return         The formatted value as a string.
*/
#line 124
AptValue *StatisticCmdTranslator::sMethod_GetPersonalBestValueText(AptValue *pThis, int nParams)
{
    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    int statIndex = GetIntParam(0);
    return AptValueFactory::CreateString(pStatsBE->GetPersonalBestsValue((BE::StatsBackEnd::ePersonalBests)statIndex));
}

// 0x837C7418
/**
  \brief The number of past missions of one challenge type in the log book.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the challenge type (Challenge::eChallengeTypes).
  \return         The count as an integer.
*/
#line 132
AptValue *StatisticCmdTranslator::sMethod_GetPastMissionCount(AptValue *pThis, int nParams)
{
    BE::LogBookBackend *pLogBookBE = (BE::LogBookBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_LOGBOOK);
    Challenge::eChallengeTypes chalType = (Challenge::eChallengeTypes)GetIntParam(0);


    return AptValueFactory::CreateInteger(pLogBookBE->GetPastMissionCount(chalType));
}

// 0x837C7468
/**
  \brief The header of a challenge type's past mission list: the type's title from the challenge templates.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the challenge type (Challenge::eChallengeTypes).
  \return         The title as a string.
*/
#line 142
AptValue *StatisticCmdTranslator::sMethod_GetPastMissionHeader(AptValue *pThis, int nParams)
{
    Challenge::eChallengeTypes chalType = (Challenge::eChallengeTypes)GetIntParam(0);
    return AptValueFactory::CreateString(Challenge::gChallengeTemplate[chalType].mTitle);
}

// 0x837C74B8
/**
  \brief The title of one past mission.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the challenge type (Challenge::eChallengeTypes), param 1 the mission index.
  \return         The title as a string.
*/
#line 149
AptValue *StatisticCmdTranslator::sMethod_GetPastMissionTitle(AptValue *pThis, int nParams)
{
    BE::LogBookBackend *pLogBookBE = (BE::LogBookBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_LOGBOOK);
    Challenge::eChallengeTypes chalType = (Challenge::eChallengeTypes)GetIntParam(0);
    int index = GetIntParam(1);

    return AptValueFactory::CreateString(pLogBookBE->GetMissionTitle(chalType, index));
}

// 0x837C7518
/**
  \brief The completion status text of one past mission.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the challenge type (Challenge::eChallengeTypes), param 1 the mission index.
  \return         The string ID "ID_LOGBOOK_COMPLETED" or "ID_LOGBOOK_NOT_COMPLETED".
*/
#line 159
AptValue *StatisticCmdTranslator::sMethod_GetPastMissionStatus(AptValue *pThis, int nParams)
{
    BE::LogBookBackend *pLogBookBE = (BE::LogBookBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_LOGBOOK);
    Challenge::eChallengeTypes chalType = (Challenge::eChallengeTypes)GetIntParam(0);
    int index = GetIntParam(1);

    bool completed = pLogBookBE->GetMissionStatus(chalType, index);
    if (completed)
    {
        return AptValueFactory::CreateString("ID_LOGBOOK_COMPLETED");
    }
    else
    {
        return AptValueFactory::CreateString("ID_LOGBOOK_NOT_COMPLETED");
    }
}

// 0x837C75A0
/**
  \brief The best score of one past mission.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the challenge type (Challenge::eChallengeTypes), param 1 the mission index.
  \return         The formatted score as a string.
*/
#line 177
AptValue *StatisticCmdTranslator::sMethod_GetPastMissionScore(AptValue *pThis, int nParams)
{
    BE::LogBookBackend *pLogBookBE = (BE::LogBookBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_LOGBOOK);
    Challenge::eChallengeTypes chalType = (Challenge::eChallengeTypes)GetIntParam(0);
    int index = GetIntParam(1);

    eastl::basic_string<char, eastl::allocator> returned = pLogBookBE->GetMissionBestScore(chalType, index);
    return AptValueFactory::CreateString(returned.c_str());
}

// 0x837C7618
/**
  \brief The career path one past mission was played on.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the challenge type (Challenge::eChallengeTypes), param 1 the mission index.
  \return         "hero", "antihero" or "none".
*/
#line 189
AptValue *StatisticCmdTranslator::sMethod_GetPastMissionPath(AptValue *pThis, int nParams)
{
    BE::LogBookBackend *pLogBookBE = (BE::LogBookBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_LOGBOOK);
    Challenge::eChallengeTypes chalType = (Challenge::eChallengeTypes)GetIntParam(0);
    int index = GetIntParam(1);

    BE::MissionPathType path = pLogBookBE->GetMissionPath(chalType, index);

    if (path == BE::eMissionType_Hero)
    {
        return AptValueFactory::CreateString("hero");
    }
    else if (path == BE::eMissionType_AntiHero)
    {
        return AptValueFactory::CreateString("antihero");
    }

    return AptValueFactory::CreateString("none");
}

// 0x837C76C0
/**
  \brief Whether one magazine coverage unlock has been unlocked.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the magazine (0 Thrasher, 1 SBM), param 1 the coverage type within it.
  \return         The unlocked flag as a boolean.
*/
#line 211
AptValue *StatisticCmdTranslator::sMethod_IsCoverageUnlocked(AptValue *pThis, int nParams)
{
    int path = GetIntParam(0);
    int coverageIndex = GetIntParam(1);
    int realIndex = path * kCoverageTypesPerMagazine + coverageIndex;

    XCORE_ASSERT((BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES)realIndex < BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_MAX);

    BE::UnlockablesBackEnd *unlockBackEnd = (BE::UnlockablesBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES);

    return AptValueFactory::CreateBoolean(unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_COVERAGE, realIndex));
}

// 0x837C7758
/**
  \brief The log book's magazine coverage status.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The BE::eCoverageStatus as an integer.
*/
#line 225
AptValue *StatisticCmdTranslator::sMethod_GetCoverageState(AptValue *pThis, int nParams)
{

    BE::LogBookBackend *pLogBookBE = (BE::LogBookBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_LOGBOOK);

    return AptValueFactory::CreateInteger(pLogBookBE->GetCoverageStatus());
}

// 0x837C7798
/**
  \brief How many injuries of one level a skeleton part has taken.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the part (StatsBackEnd::eSkeletonParts), param 1 the damage level
                  (Physics::eSkeletonDamageLevel).
  \return         The count as an integer.
*/
#line 234
AptValue *StatisticCmdTranslator::sMethod_GetInjuryCount(AptValue *pThis, int nParams)
{

    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    int partIndex = GetIntParam(0);
    int injuryLevel = GetIntParam(1);

    return AptValueFactory::CreateInteger(pStatsBE->GetInjuryCount((BE::StatsBackEnd::eSkeletonParts)partIndex,
                                                                   (Physics::eSkeletonDamageLevel)injuryLevel));
}

// 0x837C77F8
/**
  \brief Selects a past event in the log book state.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the event index (a number, truncated).
  \return         Undefined.
*/
#line 246
AptValue *StatisticCmdTranslator::sMethod_SetSelectedPastEventIndex(AptValue *pThis, int nParams)
{
    int index = (int)GetFloatParam(0);

    BackEndState_LogBook *logbook = static_cast<BackEndState_LogBook *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_LogBookFront));
    logbook->SetSelectedPastEventIndex(index);
    return AptValueFactory::CreateUndefined();
}

// 0x837C7858
/**
  \brief The score penalty for getting jacked.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         50, as an integer.
*/
#line 256
AptValue *StatisticCmdTranslator::sMethod_GetJackedPenalty(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(50);
}

// 0x837C7888
/**
  \brief The personal bests newly tagged for the UI, clearing each tag as it is read.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array: the number of new personal bests, then a name and a value string per personal best.
*/
#line 262
AptValue *StatisticCmdTranslator::sMethod_GetNewPersonalBests(AptValue *pThis, int nParams)
{
    AptValue *retval = NULL;

    BE::StatsBackEnd *pStatsBE = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);

    int NumItems = 0;

    for (int i = 0; i < BE::StatsBackEnd::ePersonalBests_Total; ++i)
    {
        if (pStatsBE->HasPersonalBestBeenTaggedForUI((BE::StatsBackEnd::ePersonalBests)i))
        {
            ++NumItems;
        }
    }


    AptValue **pBArray = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[NumItems * 2 + 1];

    pBArray[0] = AptValueFactory::CreateInteger(NumItems);

    int pBCount = 1;

    for (int v = 0; v < BE::StatsBackEnd::ePersonalBests_Total; ++v)
    {
        if (pStatsBE->HasPersonalBestBeenTaggedForUI((BE::StatsBackEnd::ePersonalBests)v))
        {
            pStatsBE->ClearPersonalBestUITag((BE::StatsBackEnd::ePersonalBests)v);
            pBArray[pBCount] = AptValueFactory::CreateString(pStatsBE->GetPersonalBestsName((BE::StatsBackEnd::ePersonalBests)v));
            pBArray[pBCount + 1] = AptValueFactory::CreateString(pStatsBE->GetPersonalBestsValue((BE::StatsBackEnd::ePersonalBests)v));
            pBCount += 2;
        }
    }


    retval = AptValueFactory::CreateArray(NumItems * 2 + 1, pBArray);
    delete[] pBArray;
    return retval;
}

} // namespace FE
} // namespace Sk8
