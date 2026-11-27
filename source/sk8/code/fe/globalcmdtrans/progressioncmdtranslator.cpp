// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::ProgressionCmdTranslator: the "Progression" Apt command translator, which gives the career screens
/// the spot bible, the active mission's cash, hero/anti-hero path progress and coverages, sponsor status and the
/// newly unlocked challenges and unlockables.

#include "progressioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_unlock.h"
#include "be/map/be_spotbible.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/progressiondata.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"

// The #line directives put the asserts on the lines the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the unlock overlay state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;
/// The progression manager singleton (career paths, coverages, challenge cash).
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > TheProgressionManager;
/// The simulation singleton (owner of the challenge system).
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

AptNativeFunction *ProgressionCmdTranslator::psMethod_GetSpotCount;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetSpotTitle;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetSpotDescription;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetSpotStatus;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetSpotScore;
AptNativeFunction *ProgressionCmdTranslator::psMethod_SetWayPoint;
AptNativeFunction *ProgressionCmdTranslator::psMethod_OpenOnlineLeaderBoard;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetActiveMissionCash;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetActiveMissionWheelCash;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetActiveMissionTruckCash;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetActiveMissionBoardCash;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetActiveMissionShoeCash;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetHeroProgressionPercentage;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetAntiHeroProgressionPercentage;
AptNativeFunction *ProgressionCmdTranslator::psMethod_IsCompletedChallengeHero;
AptNativeFunction *ProgressionCmdTranslator::psMethod_IsCompletedChallengeAntiHero;
AptNativeFunction *ProgressionCmdTranslator::psMethod_IsActiveChallengeCoverageMoment;
AptNativeFunction *ProgressionCmdTranslator::psMethod_IsActiveChallengeCompleted;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetInitialSpotIndex;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetAllNewChallenges;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetAllNewUnlockables;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetHeroCoverageIndex;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetAntiHeroCoverageIndex;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetWheelSponsorshipStatus;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetTruckSponsorshipStatus;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetShoeSponsorshipStatus;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetBoardSponsorshipStatus;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetUnlockPageNum;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetUnlockState;
AptNativeFunction *ProgressionCmdTranslator::psMethod_IsThrasherPathOpen;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetHeroCoverageCount;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetAntiHeroCoverageCount;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetNumHeroCoveragesReceived;
AptNativeFunction *ProgressionCmdTranslator::psMethod_GetNumAntiHeroCoveragesReceived;
AptNativeFunction *ProgressionCmdTranslator::psMethod_IsHeroPathCompleted;
AptNativeFunction *ProgressionCmdTranslator::psMethod_IsAntiHeroPathCompleted;

// 0x837CA090
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void ProgressionCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetSpotCount);
    APT_REGISTER_METHOD(GetSpotTitle);
    APT_REGISTER_METHOD(GetSpotDescription);
    APT_REGISTER_METHOD(GetSpotStatus);
    APT_REGISTER_METHOD(GetSpotScore);
    APT_REGISTER_METHOD(SetWayPoint);
    APT_REGISTER_METHOD(OpenOnlineLeaderBoard);
    APT_REGISTER_METHOD(GetInitialSpotIndex);

    APT_REGISTER_METHOD(GetActiveMissionCash);
    APT_REGISTER_METHOD(GetActiveMissionWheelCash);
    APT_REGISTER_METHOD(GetActiveMissionTruckCash);
    APT_REGISTER_METHOD(GetActiveMissionBoardCash);
    APT_REGISTER_METHOD(GetActiveMissionShoeCash);
    APT_REGISTER_METHOD(GetHeroProgressionPercentage);
    APT_REGISTER_METHOD(GetAntiHeroProgressionPercentage);
    APT_REGISTER_METHOD(IsCompletedChallengeHero);
    APT_REGISTER_METHOD(IsCompletedChallengeAntiHero);
    APT_REGISTER_METHOD(IsActiveChallengeCoverageMoment);
    APT_REGISTER_METHOD(IsActiveChallengeCompleted);
    APT_REGISTER_METHOD(GetAllNewChallenges);
    APT_REGISTER_METHOD(GetAllNewUnlockables);
    APT_REGISTER_METHOD(GetHeroCoverageIndex);
    APT_REGISTER_METHOD(GetAntiHeroCoverageIndex);
    APT_REGISTER_METHOD(GetHeroCoverageCount);
    APT_REGISTER_METHOD(GetAntiHeroCoverageCount);

    APT_REGISTER_METHOD(GetWheelSponsorshipStatus);
    APT_REGISTER_METHOD(GetTruckSponsorshipStatus);
    APT_REGISTER_METHOD(GetShoeSponsorshipStatus);
    APT_REGISTER_METHOD(GetBoardSponsorshipStatus);

    APT_REGISTER_METHOD(GetNumHeroCoveragesReceived);
    APT_REGISTER_METHOD(GetNumAntiHeroCoveragesReceived);

    APT_REGISTER_METHOD(GetUnlockPageNum);
    APT_REGISTER_METHOD(GetUnlockState);
    APT_REGISTER_METHOD(IsThrasherPathOpen);

    APT_REGISTER_METHOD(IsHeroPathCompleted);
    APT_REGISTER_METHOD(IsAntiHeroPathCompleted);
}

// 0x837CA800
/**
  \brief The number of spots in the spot bible.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The spot count as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetSpotCount(AptValue *pThis, int nParams)
{
    BE::SpotBibleBackend *pSbbe = (BE::SpotBibleBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE);
    return AptValueFactory::CreateInteger(pSbbe->GetSpotCount());
}

// 0x837CA840
/**
  \brief A spot's title.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the spot index.
  \return         The title as a string.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetSpotTitle(AptValue *pThis, int nParams)
{
    int spotIndex = GetIntParam(0);

    BE::SpotBibleBackend *pSbbe = (BE::SpotBibleBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE);
    return AptValueFactory::CreateString(pSbbe->GetSpotTitle(spotIndex));
}

// 0x837CA890
/**
  \brief A spot's description.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the spot index.
  \return         The description as a string.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetSpotDescription(AptValue *pThis, int nParams)
{
    int spotIndex = GetIntParam(0);

    BE::SpotBibleBackend *pSbbe = (BE::SpotBibleBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE);
    return AptValueFactory::CreateString(pSbbe->GetSpotDescription(spotIndex));
}

// 0x837CA8E0
/**
  \brief A spot's status.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the spot index.
  \return         The BE::eSpotStatus as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetSpotStatus(AptValue *pThis, int nParams)
{
    int spotIndex = GetIntParam(0);
    BE::SpotBibleBackend *pSbbe = (BE::SpotBibleBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE);

    return AptValueFactory::CreateInteger(pSbbe->GetSpotStatus(spotIndex));
}

// 0x837CA930
/**
  \brief A spot's score (its ABD).
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the spot index.
  \return         The score as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetSpotScore(AptValue *pThis, int nParams)
{
    int spotIndex = GetIntParam(0);
    BE::SpotBibleBackend *pSbbe = (BE::SpotBibleBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE);

    return AptValueFactory::CreateInteger(pSbbe->GetSpotABD(spotIndex));
}

// 0x837CA980
/**
  \brief Sets a waypoint on a spot; does nothing in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ProgressionCmdTranslator::sMethod_SetWayPoint(AptValue *pThis, int nParams)
{

    return AptValueFactory::CreateUndefined();
}

// 0x837CA9A8
/**
  \brief Opens the online leaderboard of a spot.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the spot index.
  \return         Undefined.
*/
AptValue *ProgressionCmdTranslator::sMethod_OpenOnlineLeaderBoard(AptValue *pThis, int nParams)
{
    int spotIndex = GetIntParam(0);
    BE::SpotBibleBackend *pSbbe = (BE::SpotBibleBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE);

    pSbbe->OpenOnlineLeaderBoard(spotIndex);

    return AptValueFactory::CreateUndefined();
}

// 0x837CA9F8
/**
  \brief The event cash the active mission pays for a finishing rank.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the rank.
  \return         The mission's event cash for rank 1, otherwise 0, as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetActiveMissionCash(AptValue *pThis, int nParams)
{
    int rank = GetIntParam(0);

    unsigned __int64 key = BE::MissionBackEndManager::GetActiveMissionKey();

    int cash = TheProgressionManager::Get().GetEventCash(key);

    // Only first place is paid.
    if (rank != 1)
        return AptValueFactory::CreateInteger(0);

    return AptValueFactory::CreateInteger(cash);
}

// 0x837CAA70
/**
  \brief The wheel sponsor's cash for the active mission.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The cash as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetActiveMissionWheelCash(AptValue *pThis, int nParams)
{
    unsigned __int64 key = BE::MissionBackEndManager::GetActiveMissionKey();
    int cash = TheProgressionManager::Get().GetSponsorCash(key, BE::ProfileBackEnd::eSponsorType_Wheel);

    return AptValueFactory::CreateInteger(cash);
}

// 0x837CAAC8
/**
  \brief The truck sponsor's cash for the active mission.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The cash as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetActiveMissionTruckCash(AptValue *pThis, int nParams)
{
    unsigned __int64 key = BE::MissionBackEndManager::GetActiveMissionKey();
    int cash = TheProgressionManager::Get().GetSponsorCash(key, BE::ProfileBackEnd::eSponsorType_Truck);

    return AptValueFactory::CreateInteger(cash);
}

// 0x837CAB20
/**
  \brief The board sponsor's cash for the active mission.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The cash as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetActiveMissionBoardCash(AptValue *pThis, int nParams)
{
    unsigned __int64 key = BE::MissionBackEndManager::GetActiveMissionKey();
    int cash = TheProgressionManager::Get().GetSponsorCash(key, BE::ProfileBackEnd::eSponsorType_Board);

    return AptValueFactory::CreateInteger(cash);
}

// 0x837CAB78
/**
  \brief The shoe sponsor's cash for the active mission.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The cash as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetActiveMissionShoeCash(AptValue *pThis, int nParams)
{
    unsigned __int64 key = BE::MissionBackEndManager::GetActiveMissionKey();
    int cash = TheProgressionManager::Get().GetSponsorCash(key, BE::ProfileBackEnd::eSponsorType_Shoe);

    return AptValueFactory::CreateInteger(cash);
}

// 0x837CABD0
/**
  \brief How far the hero path is towards its next coverage.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The progression in percent (0-100) as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetHeroProgressionPercentage(AptValue *pThis, int nParams)
{
    float percent = 0.0f;

    eastl::vector<cImportedChallengeWrapper *, eastl::allocator> challenges;
    TheProgressionManager::Get().GetOpenChallenges(BE::eMapProgCategory_Hero, &challenges);

    // The last open challenge of the path already earns the coverage: show it as full once its photo shoot is done
    // (or when only the final goto challenge is left).
    if (challenges.size() == 1 && ((TheProgressionManager::Get().IsChallengeCoverageMoment(challenges[0]->mKey) && TheProgressionManager::Get().IsChallengeCompleted("he_u2_photo01")) || rw::core::stdc::StringCompare(challenges[0]->mName, "he_u4_goto01") == 0))
    {
        percent = 1.0f;
    }
    else
    {
        percent = TheProgressionManager::Get().GetProgressionTowardsNextCoverage(BE::eMapProgCategory_Hero);
        // A full bar means the coverage was given: start the next one empty.
        if (percent == 1.0f)
        {
            percent = 0.0f;
        }
    }

    return AptValueFactory::CreateInteger((int)(percent * 100.0f));
}

// 0x837CAD58
/**
  \brief How far the anti-hero path is towards its next coverage.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The progression in percent (0-100) as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetAntiHeroProgressionPercentage(AptValue *pThis, int nParams)
{
    float percent = 0.0f;

    eastl::vector<cImportedChallengeWrapper *, eastl::allocator> challenges;
    TheProgressionManager::Get().GetOpenChallenges(BE::eMapProgCategory_AntiHero, &challenges);

    // Same as the hero path, with the anti-hero path's photo shoot and final follow challenge.
    if (challenges.size() == 1 && ((TheProgressionManager::Get().IsChallengeCoverageMoment(challenges[0]->mKey) && TheProgressionManager::Get().IsChallengeCompleted("ah_u1_photo01")) || rw::core::stdc::StringCompare(challenges[0]->mName, "ah_u3_follow01") == 0))
    {
        percent = 1.0f;
    }
    else
    {
        percent = TheProgressionManager::Get().GetProgressionTowardsNextCoverage(BE::eMapProgCategory_AntiHero);
        if (percent == 1.0f)
        {
            percent = 0.0f;
        }
    }

    return AptValueFactory::CreateInteger((int)(percent * 100.0f));
}

// 0x837CAEE0
/**
  \brief Whether the last completed challenge was on the hero path (always false in the downloadable demo).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *ProgressionCmdTranslator::sMethod_IsCompletedChallengeHero(AptValue *pThis, int nParams)
{
    if (kbEnableDownloadableDEMO)
    {
        return AptValueFactory::CreateBoolean(false);
    }

    unsigned __int64 key = TheProgressionManager::Instance().GetLastCompletedChallenge();

    bool isHero = TheProgressionManager::Instance().GetChallengePath(key) == BE::eMapProgCategory_Hero;
    return AptValueFactory::CreateBoolean(isHero);
}

// 0x837CAF68
/**
  \brief Whether the last completed challenge was on the anti-hero path (always false in the downloadable demo).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *ProgressionCmdTranslator::sMethod_IsCompletedChallengeAntiHero(AptValue *pThis, int nParams)
{
    if (kbEnableDownloadableDEMO)
    {
        return AptValueFactory::CreateBoolean(false);
    }

    unsigned __int64 key = TheProgressionManager::Instance().GetLastCompletedChallenge();

    bool isAntiHero = TheProgressionManager::Instance().GetChallengePath(key) == BE::eMapProgCategory_AntiHero;
    return AptValueFactory::CreateBoolean(isAntiHero);
}

// 0x837CAFF0
/**
  \brief Whether the active mission is a coverage moment.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *ProgressionCmdTranslator::sMethod_IsActiveChallengeCoverageMoment(AptValue *pThis, int nParams)
{
    unsigned __int64 key = BE::MissionBackEndManager::GetActiveMissionKey();
    bool isCoverageMoment = TheProgressionManager::Instance().IsChallengeCoverageMoment(key);
    return AptValueFactory::CreateBoolean(isCoverageMoment);
}

// 0x837CB040
/**
  \brief Whether the active mission has been completed before.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *ProgressionCmdTranslator::sMethod_IsActiveChallengeCompleted(AptValue *pThis, int nParams)
{
    unsigned __int64 key = BE::MissionBackEndManager::GetActiveMissionKey();
    bool isChallengeCompleted = TheProgressionManager::Get().IsChallengeCompleted(key);
    return AptValueFactory::CreateBoolean(isChallengeCompleted);
}

// 0x837CB098
/**
  \brief The spot the spot list selects first.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The spot index as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetInitialSpotIndex(AptValue *pThis, int nParams)
{
    BE::SpotBibleBackend *pSbbe = (BE::SpotBibleBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE);

    return AptValueFactory::CreateInteger(pSbbe->GetInitialSpotIndex());
}

// 0x837CB0D8
/**
  \brief The challenges the unlock overlay announces as newly unlocked.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A flat array of (challenge type, title, path) triples, or undefined when there are none.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetAllNewChallenges(AptValue *pThis, int nParams)
{
    BE::UnlockablesBackEnd *unlockBE = (BE::UnlockablesBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES);

    // Fetched but never used: the list comes from the unlock overlay state below.
    eastl::vector<BE::UnlockablesBackEnd::UnlockableItem *, eastl::allocator> newChallenges;
    unlockBE->GetAllNewUnlocks(BE::UnlockablesBackEnd::eUNLOCK_CHALLENGES, newChallenges);

    eastl::vector<Challenge::eChallengeTypes, eastl::allocator> challengeTypes;
    eastl::vector<const char *, eastl::allocator> challengeNames;
    eastl::vector<BE::eMapProgCategory, eastl::allocator> challengePaths;

    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    BackEndState_Unlock *be_unlock = static_cast<BackEndState_Unlock *>(be.GetBackEndState(eSk8HUDState_UnlockOverlay));
    const eastl::vector<cImportedChallengeWrapper *, eastl::allocator> &allUnlockedChallenges = be_unlock->GetUnlockedChallenges();

    for (cImportedChallengeWrapper *const *iter = allUnlockedChallenges.begin(); iter != allUnlockedChallenges.end(); ++iter)
    {
        ChallengeRuntime::cActivity *pActivity = SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge((*iter)->mKey);
        if (pActivity)
        {
            challengeTypes.push_back(pActivity->ChallengeType());
            challengeNames.push_back(pActivity->Title());
            challengePaths.push_back(TheProgressionManager::Instance().GetChallengePath((*iter)->mKey));
        }
    }


    AptValue **pUnlocks = NULL;
    AptValue *retVal = NULL;
    int size = challengeTypes.size();

    if (size > 0)
    {
        pUnlocks = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[size * 3];
#line 318
        XCORE_ASSERT(pUnlocks);
        int i = 0;

        const char **iter2 = challengeNames.begin();
        BE::eMapProgCategory *iter3 = challengePaths.begin();

        for (Challenge::eChallengeTypes *iter = challengeTypes.begin(); iter != challengeTypes.end(); ++iter)
        {
            pUnlocks[i++] = AptValueFactory::CreateInteger(*iter);
            pUnlocks[i++] = AptValueFactory::CreateString(*iter2);
            pUnlocks[i++] = AptValueFactory::CreateInteger(*iter3);
            ++iter2;
            ++iter3;
        }

        retVal = AptValueFactory::CreateArray(size * 3, pUnlocks);
        delete[] pUnlocks;

        return retVal;
    }
    else
    {
        return AptValueFactory::CreateUndefined();
    }
}

// 0x837CB4C8
/**
  \brief The unlockables (filtered) the front end announces as new.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A flat array of (category, name, 0) triples, or undefined when there are none.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetAllNewUnlockables(AptValue *pThis, int nParams)
{
    BE::UnlockablesBackEnd *unlockBE = (BE::UnlockablesBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES);

    eastl::vector<BE::UnlockablesBackEnd::UnlockableItem *, eastl::allocator> allUnlocks;
    unlockBE->GetAllNewUnlocksFiltered(allUnlocks);


    AptValue **pUnlocks = NULL;
    AptValue *retVal = NULL;
    int size = allUnlocks.size();

    if (size > 0)
    {
        pUnlocks = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[size * 3];
#line 360
        XCORE_ASSERT(pUnlocks);
        int i = 0;

        for (BE::UnlockablesBackEnd::UnlockableItem **iter = allUnlocks.begin(); iter != allUnlocks.end(); ++iter)
        {
            pUnlocks[i++] = AptValueFactory::CreateInteger((*iter)->mCategory);

            char unlockName[64];
            unlockBE->GetUnlockableName((*iter)->mCategory, (*iter)->mId, unlockName);
            pUnlocks[i++] = AptValueFactory::CreateString(unlockName);
            pUnlocks[i++] = AptValueFactory::CreateInteger(0);
        }

        retVal = AptValueFactory::CreateArray(size * 3, pUnlocks);
        delete[] pUnlocks;

        return retVal;
    }
    else
    {
        return AptValueFactory::CreateUndefined();
    }
}

// 0x837CB708
/**
  \brief The hero path's current coverage moment.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The cProgressionManager::eCoverageMoment as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetHeroCoverageIndex(AptValue *pThis, int nParams)
{
    int index = TheProgressionManager::Get().GetCoverageMomentIndex(BE::eMapProgCategory_Hero);

    return AptValueFactory::CreateInteger(index);
}

// 0x837CB748
/**
  \brief The anti-hero path's current coverage moment.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The cProgressionManager::eCoverageMoment as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetAntiHeroCoverageIndex(AptValue *pThis, int nParams)
{
    int index = TheProgressionManager::Get().GetCoverageMomentIndex(BE::eMapProgCategory_AntiHero);

    return AptValueFactory::CreateInteger(index);
}

// 0x837CB788
/**
  \brief The wheel sponsor's happiness.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The BE::ProfileBackEnd::eSponsorHappiness as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetWheelSponsorshipStatus(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    return AptValueFactory::CreateInteger(profileBackEnd->GetSponsorStatus(BE::ProfileBackEnd::eSponsorType_Wheel));
}

// 0x837CB7C8
/**
  \brief The truck sponsor's happiness.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The BE::ProfileBackEnd::eSponsorHappiness as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetTruckSponsorshipStatus(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    return AptValueFactory::CreateInteger(profileBackEnd->GetSponsorStatus(BE::ProfileBackEnd::eSponsorType_Truck));
}

// 0x837CB808
/**
  \brief The shoe sponsor's happiness.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The BE::ProfileBackEnd::eSponsorHappiness as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetShoeSponsorshipStatus(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    return AptValueFactory::CreateInteger(profileBackEnd->GetSponsorStatus(BE::ProfileBackEnd::eSponsorType_Shoe));
}

// 0x837CB848
/**
  \brief The board sponsor's happiness.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The BE::ProfileBackEnd::eSponsorHappiness as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetBoardSponsorshipStatus(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    return AptValueFactory::CreateInteger(profileBackEnd->GetSponsorStatus(BE::ProfileBackEnd::eSponsorType_Board));
}

// 0x837CB888
/**
  \brief The page the unlock overlay shows.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The page number as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetUnlockPageNum(AptValue *pThis, int nParams)
{
    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    BackEndState_Unlock *be_unlock = static_cast<BackEndState_Unlock *>(be.GetBackEndState(eSk8HUDState_UnlockOverlay));

    return AptValueFactory::CreateInteger(be_unlock->GetCurrentPage());
}

// 0x837CB8D0
/**
  \brief The unlock overlay's state.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The state as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetUnlockState(AptValue *pThis, int nParams)
{
    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    BackEndState_Unlock *be_unlock = static_cast<BackEndState_Unlock *>(be.GetBackEndState(eSk8HUDState_UnlockOverlay));

    return AptValueFactory::CreateInteger(be_unlock->GetState());
}

// 0x837CB918
/**
  \brief Whether the Thrasher (anti-hero) path is open.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *ProgressionCmdTranslator::sMethod_IsThrasherPathOpen(AptValue *pThis, int nParams)
{
    bool isOpen = TheProgressionManager::Get().IsThrasherPathOpen();

    return AptValueFactory::CreateBoolean(isOpen);
}

// 0x837CB958
/**
  \brief The profile's hero coverage count.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetHeroCoverageCount(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);


    int count = profileBackEnd->GetHeroCoverageIndex();

    return AptValueFactory::CreateInteger(count);
}

// 0x837CB9A0
/**
  \brief The profile's anti-hero coverage count.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetAntiHeroCoverageCount(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);


    int count = profileBackEnd->GetAntiHeroCoverageIndex();

    return AptValueFactory::CreateInteger(count);
}

// 0x837CB9E8
/**
  \brief The number of hero (Skater magazine) coverages the profile has received.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetNumHeroCoveragesReceived(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    int skaterCoverageCount = profileBackEnd->GetHeroCoverageIndex();

    // The first coverage only counts as received once its goto challenge is done.
    if (skaterCoverageCount == 1 && !TheProgressionManager::Get().IsChallengeCompleted("he_u4_goto01"))
        skaterCoverageCount = 0;

    return AptValueFactory::CreateInteger(skaterCoverageCount);

}

// 0x837CBA70
/**
  \brief The number of anti-hero (Thrasher magazine) coverages the profile has received.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *ProgressionCmdTranslator::sMethod_GetNumAntiHeroCoveragesReceived(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    int thrasherCoverageCount = profileBackEnd->GetAntiHeroCoverageIndex();

    // The first coverage only counts as received once its follow challenge is done.
    if (thrasherCoverageCount == 1 && !TheProgressionManager::Get().IsChallengeCompleted("ah_u3_follow01"))
        thrasherCoverageCount = 0;


    return AptValueFactory::CreateInteger(thrasherCoverageCount);
}

// 0x837CBAF8
/**
  \brief Whether the hero path is completed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *ProgressionCmdTranslator::sMethod_IsHeroPathCompleted(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateBoolean(TheProgressionManager::Get().IsPathCompleted(BE::eMapProgCategory_Hero));
}

// 0x837CBB30
/**
  \brief Whether the anti-hero path is completed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *ProgressionCmdTranslator::sMethod_IsAntiHeroPathCompleted(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateBoolean(TheProgressionManager::Get().IsPathCompleted(BE::eMapProgCategory_AntiHero));
}

} // namespace FE
} // namespace Sk8
