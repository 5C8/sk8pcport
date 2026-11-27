// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cChallengeAssetManager: loads the assets of a challenge one challenge at a time
/// (its challenge hulls, then, once accepted, the living world characters are culled and the AI
/// skater models and paths loaded) and unloads them again; shows the challenge loading screen.
/// Asserts pass __LINE__: functions and asserts sit on their shipped lines (a #line directive where
/// the shipped file had no room for the comments; laid out by Rewrite\_tests\game89_layout.py).

#include "challengeassetmanager.h"

#include "sk8challengesystem.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aiskatermanager.h"
#include "be/be_game.h"
#include "challenge/stategraph/activity.h"
#include "generated/eventsys/messages/cmsgchallengeassetloadcomplete.h"
#include "rw/core/stdc/string.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/sim.h"
#include "sim/transitionmanager.h"
#include "util/hashname.h"
#include "xcore/impl/fileloader.h"

namespace Sk8 {
namespace Challenge {

#line 14
static cVarBoolRef kEnableChallengeAssetLoad("Challenge_Assets", "kEnableChallengeAssetLoad", "Enable Challenge Asset Load", true, NULL);

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Sk8::AI::AISkaterManager, DynamicMemorySingletonTypeTraits<Sk8::AI::AISkaterManager> > AISkaterManagerSingleton;
typedef SingletonHolder<Sk8::AIPath::PathManager, DynamicMemorySingletonTypeTraits<Sk8::AIPath::PathManager> > PathManagerSingleton;

/// The number of asset requests the asset activation manager runs at once.
enum { kMaxAssetRequests = 4 };

/**
  \brief Creates the manager with no challenge loading, unloading or on the loading screen.
*/
// 0x829D8120
#line 17
cChallengeAssetManager::cChallengeAssetManager()
    : cSimPresAssetLoader(kMaxAssetRequests),
      ActiveLoadInfo(NULL),
      ActiveUnloadInfo(NULL),
      NumAllocatedAssets(0),
      LoadScreenActivity(NULL)
{
}

/**
  \brief Destroys the manager; every challenge's assets must be unloaded.
*/
// 0x829D8208
#line 26
cChallengeAssetManager::~cChallengeAssetManager()
{

    XCORE_ASSERT(this->LoadInfoList.size() == 0);
    XCORE_ASSERT(this->NumAllocatedAssets == 0);
}

/**
  \brief Starts loading the assets of a challenge (Update loads them), unless they are loading or
         loaded already.
  \param activity  The challenge.
*/
// 0x829DE708
#line 34
void cChallengeAssetManager::LoadChallengeAssets(ChallengeRuntime::cActivity *activity)
{
    if (kEnableChallengeAssetLoad)
    {



        XCORE_ASSERT(activity != 0);

        unsigned int activityHash = GetHashValue32(activity->Name());
        tLoadInfoList::iterator it = LoadInfoList.find(activityHash);
        if (it == LoadInfoList.end())
        {
            tChallengeLoadInfo info(activity);
            LoadInfoList[activityHash] = info;
        }
    }
}

/**
  \brief Starts loading the assets of a challenge.
  \param activityKey   The challenge's collection key.
*/
// 0x829DE840
#line 55
void cChallengeAssetManager::LoadChallengeAssets(unsigned __int64 activityKey)
{
    LoadChallengeAssets(SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge(activityKey));
}

/**
  \brief Has the challenge AI pick its characters for an AI challenge (jam, mega ramp and street
         skating challenges can skip the asset load, CAIAssetOverride); next: wait for the
         skater models.
  \param info  The challenge's load state.
*/
// 0x829C1A90
#line 62
void cChallengeAssetManager::LoadSkaterModels(cChallengeAssetManager::tChallengeLoadInfo &info)
{
    XCORE_ASSERT(info.Activity != 0);

    if (AISkaterManagerSingleton::Get().IsActivityAnAiChallenge(info.Activity))
    {
        ChallengeAIManager &aiManager = SimulationSingleton::Get().GetChallengeSys().GetAIManager();

        const bool noAssetLoad = (info.Activity->ChallengeType() == eChallengeTypes_Jam
                                  || info.Activity->ChallengeType() == eChallengeTypes_MegaRamp
                                  || info.Activity->ChallengeType() == eChallengeTypes_StreetSkating)
                                 ? info.Activity->CAIAssetOverride()
                                 : false;

        aiManager.SelectCharacters(info.Activity, noAssetLoad);
    }

    info.State = eChallengeLoadState_WaitingForSkaterModels;
}

/**
  \brief Starts loading the AI paths of an AI challenge (when static paths load from binaries);
         next: wait for them, or the load is complete.
  \param info  The challenge's load state.
*/
// 0x829C1CE0
#line 87
void cChallengeAssetManager::LoadAIPaths(cChallengeAssetManager::tChallengeLoadInfo &info)
{
    XCORE_ASSERT(info.Activity != 0);

    if (AISkaterManagerSingleton::Get().IsActivityAnAiChallenge(info.Activity) && PathManagerSingleton::Get().GetStaticPathBinaryLoadingEnabled())
    {
        SimulationSingleton::Get().GetChallengeSys().GetAIManager().LoadPaths(info.Activity, false);
        info.State = eChallengeLoadState_WaitingForAIPaths;
    }
    else
    {
        info.State = eChallengeLoadState_LoadCompleteNotify;
    }
}









/**
  \brief Asks for the assets of a challenge to be unloaded: one that never started loading is done
         at once, one loading its hulls or culling the living world characters starts unloading,
         and the others unload once they reach a state that can (Update).
  \param activity  The challenge.
*/
// 0x829C1E40
void cChallengeAssetManager::UnloadChallengeAssets(ChallengeRuntime::cActivity *activity)
{
    XCORE_ASSERT(activity != 0);

    unsigned int activityHash = GetHashValue32(activity->Name());
    tLoadInfoList::iterator it = LoadInfoList.find(activityHash);
    if (it != LoadInfoList.end())
    {
        tChallengeLoadInfo &info = it->second;
        info.RequestedUnload = true;

        switch (info.State)
        {
        case eChallengeLoadState_LoadNotStarted:
            // Nothing was loaded.
            info.State = eChallengeLoadState_UnloadComplete;
            break;

        case eChallengeLoadState_WaitingForChallengeHull:
            // The hull being loaded calls back first (AssetAdded / AssetMissing).
            break;

        case eChallengeLoadState_AllChallengeHullsLoaded:
        case eChallengeLoadState_RemoveLivingWorldChallengeCharactersNotStarted:
        case eChallengeLoadState_RemoveLivingWorldChallengeCharacters:
            info.State = eChallengeLoadState_UnloadNotStarted;
            if (ActiveLoadInfo == &info)
                ActiveLoadInfo = NULL;
            break;

        case eChallengeLoadState_WaitingForSkaterModels:
        case eChallengeLoadState_WaitingForAIPaths:
        case eChallengeLoadState_LoadCompleteNotify:
        case eChallengeLoadState_LoadComplete:
            // Update starts the unload once the load is complete (RequestedUnload).
            break;

        case eChallengeLoadState_UnloadNotStarted:
        case eChallengeLoadState_WaitingForChallengeHullUnload:
        case eChallengeLoadState_AllChallengeHullsUnloaded:
        case eChallengeLoadState_UnloadComplete:
            // Unloading already.
            break;
        }
    }
}
















/**
  \brief Asks for the assets of a challenge to be unloaded.
  \param activityKey   The challenge's collection key.
*/
// 0x829C1F90
void cChallengeAssetManager::UnloadChallengeAssets(unsigned __int64 activityKey)
{
    UnloadChallengeAssets(SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge(activityKey));
}

/**
  \brief Says whether the assets of a challenge are loaded.
  \param activity  The challenge.
  \return          True when they are (or the challenge has no load state).
*/
// 0x829C7278
#line 191
bool cChallengeAssetManager::IsAssetLoadComplete(ChallengeRuntime::cActivity *activity) const
{
    unsigned int activityHash = GetHashValue32(activity->Name());
    tLoadInfoList::const_iterator it = LoadInfoList.find(activityHash);
    return it == LoadInfoList.end()
        || it->second.State == eChallengeLoadState_LoadCompleteNotify
        || it->second.State == eChallengeLoadState_LoadComplete;
}





/**
  \brief Says whether the assets of a challenge are loaded.
  \param activityKey   The challenge's collection key.
  \return              True when they are.
*/
// 0x829C7378
bool cChallengeAssetManager::IsAssetLoadComplete(unsigned __int64 activityKey) const
{
    return IsAssetLoadComplete(SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge(activityKey));
}

/**
  \brief Says whether the assets of a challenge are unloaded.
  \param activity  The challenge.
  \return          True when they are (or the challenge has no load state).
*/
// 0x829C7440
#line 217
bool cChallengeAssetManager::IsAssetUnloadComplete(ChallengeRuntime::cActivity *activity) const
{
    unsigned int activityHash = GetHashValue32(activity->Name());
    tLoadInfoList::const_iterator it = LoadInfoList.find(activityHash);
    if (it == LoadInfoList.end())
        return true;

    return it->second.State == eChallengeLoadState_UnloadComplete;
}



/**
  \brief Says whether the assets of a challenge are unloaded.
  \param activityKey   The challenge's collection key.
  \return              True when they are.
*/
// 0x829C7528
bool cChallengeAssetManager::IsAssetUnloadComplete(unsigned __int64 activityKey) const
{
    return IsAssetUnloadComplete(SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge(activityKey));
}

/**
  \brief Says whether the challenge hulls of a challenge are loaded.
  \param activity  The challenge.
  \return          True when they are (or the challenge has no load state).
*/
// 0x829C75F0
#line 242
bool cChallengeAssetManager::IsChallengeHullLoaded(ChallengeRuntime::cActivity *activity) const
{
    unsigned int activityHash = GetHashValue32(activity->Name());
    tLoadInfoList::const_iterator it = LoadInfoList.find(activityHash);
    if (it == LoadInfoList.end())
        return true;

    return it->second.State >= eChallengeLoadState_AllChallengeHullsLoaded;
}



/**
  \brief Says whether the challenge hulls of a challenge are loaded.
  \param activityKey   The challenge's collection key.
  \return              True when they are.
*/
// 0x829C76E0
bool cChallengeAssetManager::IsChallengeHullLoaded(unsigned __int64 activityKey) const
{
    return IsChallengeHullLoaded(SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge(activityKey));
}

/**
  \brief Asks for the assets of every challenge to be unloaded.
*/
// 0x829C2058
#line 268
void cChallengeAssetManager::UnloadAll()
{
    for (tLoadInfoList::iterator it = LoadInfoList.begin(); it != LoadInfoList.end(); ++it)
        UnloadChallengeAssets(it->second.Activity);
}

/**
  \brief Says whether the assets of every challenge are unloaded.
  \return  True when no challenge has a load state.
*/
// 0x829BA440
bool cChallengeAssetManager::IsAllUnloadComplete() const
{
    return LoadInfoList.size() == 0;
}

/**
  \brief A challenge was accepted: its load goes on past the challenge hulls.
  \param activity  The challenge.
*/
// 0x829C20C8
#line 286
void cChallengeAssetManager::ChallengeAccepted(ChallengeRuntime::cActivity *activity)
{
    unsigned int activityHash = GetHashValue32(activity->Name());
    tLoadInfoList::iterator it = LoadInfoList.find(activityHash);
    if (it != LoadInfoList.end())
        it->second.ChallengeAccepted = true;
}

/**
  \brief Runs every challenge's load or unload one step (one challenge loads and one unloads at a
         time: ActiveLoadInfo, ActiveUnloadInfo), then the asset requests.
  \param dT  The frame time (not used).
*/
// 0x829D8318
#line 298
void cChallengeAssetManager::Update(float dT)
{
    tLoadInfoList::iterator it = LoadInfoList.begin();
    while (it != LoadInfoList.end())
    {
        tChallengeLoadInfo &info = it->second;
#line 303
        XCORE_ASSERT(info.Activity != 0);

        bool erased = false;
        switch (info.State)
        {
        case eChallengeLoadState_LoadNotStarted:
            if (ActiveLoadInfo == NULL)
            {
                ActiveLoadInfo = &info;
                ++info.ChallengeHullIndex;







                XCORE_ASSERT(info.ChallengeHullIndex == 0);
                StartChallengeHullLoad(info);
                info.State = eChallengeLoadState_WaitingForChallengeHull;
            }
            break;

        case eChallengeLoadState_WaitingForChallengeHull:
            // AssetAdded / AssetMissing move on.
            break;

        case eChallengeLoadState_AllChallengeHullsLoaded:
            if (info.RequestedUnload == true)
            {
                info.State = eChallengeLoadState_UnloadNotStarted;
                if (ActiveLoadInfo == &info)
                    ActiveLoadInfo = NULL;
            }
            else
            {









                XCORE_ASSERT(info.ChallengeHullIndex == ( info.NumChallengeHulls - 1 ));

                // Challenges that load without interruption, and every challenge in network and
                // party games, count as accepted right away.
                if (info.Activity->ChallengeAssetLoadType() == eChallengeAssetLoadType_UninterruptedLoad
                    || SimulationSingleton::Get().IsNetworkGame() == true
                    || static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay)
                {
                    info.ChallengeAccepted = true;
                }

                info.State = eChallengeLoadState_RemoveLivingWorldChallengeCharactersNotStarted;
            }
            break;

        case eChallengeLoadState_RemoveLivingWorldChallengeCharactersNotStarted:
            if (info.ChallengeAccepted)
            {
                SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetCharacterManager().ForceCullChallengeSpawnedLivingWorld(info.Activity);
                info.State = eChallengeLoadState_RemoveLivingWorldChallengeCharacters;
            }
            break;

        case eChallengeLoadState_RemoveLivingWorldChallengeCharacters:









            XCORE_ASSERT(info.ChallengeAccepted == true);
            LoadSkaterModels(info);
            break;

        case eChallengeLoadState_WaitingForSkaterModels:
            if (AISkaterManagerSingleton::Get().AreAllAssetsLoaded())
                LoadAIPaths(info);
            break;

        case eChallengeLoadState_WaitingForAIPaths:
            if (PathManagerSingleton::Get().AreStaticAIPathsLoaded())
                info.State = eChallengeLoadState_LoadCompleteNotify;
            break;

        case eChallengeLoadState_LoadCompleteNotify:
        {
            if (ActiveLoadInfo == &info)
                ActiveLoadInfo = NULL;

            cMsgChallengeAssetLoadComplete msg(info.Activity->GetBase().GetCollection());
            SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
            info.State = eChallengeLoadState_LoadComplete;
            break;
        }

        case eChallengeLoadState_LoadComplete:
            if (ActiveLoadInfo == &info)
                ActiveLoadInfo = NULL;

            // The loading screen of this challenge ends with its load.
            if (LoadScreenActivity == info.Activity)
            {
                SimulationSingleton::Get().GetTransitionManager().EndTransition();
                LoadScreenActivity = NULL;
            }

            if (info.RequestedUnload == true)
                info.State = eChallengeLoadState_UnloadNotStarted;
            break;

        case eChallengeLoadState_UnloadNotStarted:
            if (ActiveUnloadInfo == NULL)
            {
                ActiveUnloadInfo = &info;
                StartChallengeHullUnload(info);
                info.State = (info.ChallengeHullIndex < 0) ? eChallengeLoadState_AllChallengeHullsUnloaded : eChallengeLoadState_WaitingForChallengeHullUnload;
            }
            break;

        case eChallengeLoadState_WaitingForChallengeHullUnload:
            // AssetRemoved moves on.
            break;

        case eChallengeLoadState_AllChallengeHullsUnloaded:






































            XCORE_ASSERT(info.ChallengeHullIndex == -1);
            info.State = eChallengeLoadState_UnloadComplete;
            break;

        case eChallengeLoadState_UnloadComplete:
            ActiveUnloadInfo = NULL;
            it = LoadInfoList.erase(it);
            erased = true;
            break;
        }

        if (!erased)
            ++it;
    }

    cAssetActivationManager::Update();
}










/**
  \brief Requests the challenge's next challenge hull (info.ChallengeHullIndex).
  \param info  The challenge's load state.
*/
// 0x829D6798
void cChallengeAssetManager::StartChallengeHullLoad(cChallengeAssetManager::tChallengeLoadInfo &info)
{
    XCORE_ASSERT(info.ChallengeHullIndex < info.NumChallengeHulls);

    tChallengeAssetFileName challengeHullFileName;
    GenerateChallengeHullFileName(info.Activity, challengeHullFileName, info.ChallengeHullIndex);
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge);
    info.ChallengeHullAssetID[info.ChallengeHullIndex] = LoadArenaAsset(challengeHullFileName.c_str(), &allocator, NULL);
}

/**
  \brief Requests the unload of the challenge's last loaded challenge hull, from
         info.ChallengeHullIndex down (hulls that did not load are skipped).
  \param info  The challenge's load state.
*/
// 0x829B4398
#line 518
void cChallengeAssetManager::StartChallengeHullUnload(cChallengeAssetManager::tChallengeLoadInfo &info)
{
    while (info.ChallengeHullIndex >= 0)
    {
        if (info.ChallengeHullAssetID[info.ChallengeHullIndex] != assman::kNullAssetID)
        {
            UnloadArenaAsset(info.ChallengeHullAssetID[info.ChallengeHullIndex], NULL);
            return;
        }

        --info.ChallengeHullIndex;
    }
}

/**
  \brief The file of a challenge hull: data\content\missions\<hull>.rx2, the hull being the
         challenge's RequiredChallengeHulls entry, or its name when it lists none.
  \param activity              The challenge.
  \param challengeRx2FileName  Receives the file name.
  \param index                 The hull.
*/
// 0x829D2B80
#line 538
void cChallengeAssetManager::GenerateChallengeHullFileName(ChallengeRuntime::cActivity *activity, eastl::fixed_string<char,256,0,eastl::allocator> &challengeRx2FileName, unsigned int index)
{
    XCORE_ASSERT(activity != 0);

    const char *hullName;
    if (activity->Num_RequiredChallengeHulls() != 0)
    {

        XCORE_ASSERT(index < activity->Num_RequiredChallengeHulls());
        hullName = activity->RequiredChallengeHulls(index);
    }
    else
    {

        XCORE_ASSERT(index == 0);
        hullName = activity->Name();
    }

    XCORE_ASSERT(hullName != 0);

    char fileName[256];
    rw::core::stdc::Snprintf(fileName, sizeof(fileName) - 1, "data\\content\\missions\\%s" ASSMANEX_ARENA_EXT, hullName);
    char challengeHullFileName[256];
    xcore::ConvertSlashes(fileName, challengeHullFileName);
    challengeRx2FileName = challengeHullFileName;
}

/**
  \brief The number of challenge hulls of a challenge.
  \param activity  The challenge.
  \return          Its RequiredChallengeHulls count, 1 when it lists none (the hull is named
                   after the challenge).
*/
// 0x829B4410
#line 567
unsigned int cChallengeAssetManager::NumberOfRequiredChallengeHulls(ChallengeRuntime::cActivity *activity)
{
    XCORE_ASSERT(activity != 0);

    // A challenge that lists no hulls has one, named after it.
    const unsigned int numHulls = activity->Num_RequiredChallengeHulls();
    if (numHulls != 0)
        return numHulls;

    return 1;
}

/**
  \brief Shows the loading screen for a challenge (Update ends it when its load is complete).
  \param activity        The challenge.
  \param endParam        How the transition ends.
  \param transitionType  The transition.
*/
// 0x829C2188
#line 578
void cChallengeAssetManager::ActivateChallengeAssetLoadingScreen(ChallengeRuntime::cActivity *activity, Sk8::eTransitionEndParam endParam, Sk8::eTransitionType transitionType)
{
    XCORE_ASSERT(activity != 0);


    XCORE_ASSERT(this->LoadScreenActivity == 0);
    LoadScreenActivity = activity;
    SimulationSingleton::Get().GetTransitionManager().BeginTransition(transitionType, endParam);
}

/**
  \brief Ends the loading screen of a challenge.
  \param activity  The challenge.
*/
// 0x829C22A0
#line 591
void cChallengeAssetManager::DeactivateChallengeAssetLoadingScreen(ChallengeRuntime::cActivity *activity)
{
    XCORE_ASSERT(( this->LoadScreenActivity == activity ) || ( this->LoadScreenActivity == 0 ));

    if (LoadScreenActivity != NULL)
        SimulationSingleton::Get().GetTransitionManager().EndTransition();

    LoadScreenActivity = NULL;
}

/**
  \brief The challenge hull being loaded does not exist: it is skipped (a challenge asked to
         unload loads no more hulls).
  \param assetID  The hull's asset.
*/
// 0x829D68C0
#line 606
void cChallengeAssetManager::AssetMissing(assman::cAssetID assetID)
{
    XCORE_ASSERT(this->ActiveLoadInfo != 0);

    switch (ActiveLoadInfo->State)
    {
    case eChallengeLoadState_WaitingForChallengeHull:


        XCORE_ASSERT(this->ActiveLoadInfo->ChallengeHullAssetID[ this->ActiveLoadInfo->ChallengeHullIndex ] == assetID);
        ActiveLoadInfo->ChallengeHullAssetID[ActiveLoadInfo->ChallengeHullIndex] = assman::kNullAssetID;

        if (ActiveLoadInfo->RequestedUnload == true)
            ActiveLoadInfo->NumChallengeHulls = ActiveLoadInfo->ChallengeHullIndex;

        if (ActiveLoadInfo->ChallengeHullIndex + 1 < ActiveLoadInfo->NumChallengeHulls)
        {
            ++ActiveLoadInfo->ChallengeHullIndex;
            StartChallengeHullLoad(*ActiveLoadInfo);
        }
        else
        {
            ActiveLoadInfo->State = eChallengeLoadState_AllChallengeHullsLoaded;
        }
        break;

    default:









        XCORE_ASSERT_MSG(false, "Invalid cChallengeAssetManager state for load request callback");
        break;
    }
}

/**
  \brief The challenge hull being loaded was added: the next one is requested (a challenge asked
         to unload loads no more hulls).
  \param assetID  The hull's asset.
*/
// 0x829D6A38
#line 648
void cChallengeAssetManager::AssetAdded(assman::cAssetID assetID)
{
    XCORE_ASSERT(this->ActiveLoadInfo != 0);

    switch (ActiveLoadInfo->State)
    {
    case eChallengeLoadState_WaitingForChallengeHull:

        XCORE_ASSERT(this->ActiveLoadInfo->ChallengeHullAssetID[ this->ActiveLoadInfo->ChallengeHullIndex ] == assetID);

        if (ActiveLoadInfo->RequestedUnload == true)
            ActiveLoadInfo->NumChallengeHulls = ActiveLoadInfo->ChallengeHullIndex;

        if (ActiveLoadInfo->ChallengeHullIndex + 1 < ActiveLoadInfo->NumChallengeHulls)
        {
            ++ActiveLoadInfo->ChallengeHullIndex;
            StartChallengeHullLoad(*ActiveLoadInfo);
        }
        else
        {
            ActiveLoadInfo->State = eChallengeLoadState_AllChallengeHullsLoaded;
        }
        break;

    default:









        XCORE_ASSERT_MSG(false, "Invalid cChallengeAssetManager state for load request callback");
        break;
    }
}

/**
  \brief The challenge hull being unloaded was removed: the next one down is unloaded.
  \param assetID  The hull's asset.
*/
// 0x829B44C0
#line 688
void cChallengeAssetManager::AssetRemoved(assman::cAssetID assetID)
{
    XCORE_ASSERT(this->ActiveUnloadInfo != 0);

    switch (ActiveUnloadInfo->State)
    {
    case eChallengeLoadState_WaitingForChallengeHullUnload:

        XCORE_ASSERT(this->ActiveUnloadInfo->ChallengeHullAssetID[ this->ActiveUnloadInfo->ChallengeHullIndex ] == assetID);
        ActiveUnloadInfo->ChallengeHullAssetID[ActiveUnloadInfo->ChallengeHullIndex] = assman::kNullAssetID;

        --ActiveUnloadInfo->ChallengeHullIndex;
        StartChallengeHullUnload(*ActiveUnloadInfo);
        if (ActiveUnloadInfo->ChallengeHullIndex >= 0)
            ActiveUnloadInfo->State = eChallengeLoadState_WaitingForChallengeHullUnload;
        else
            ActiveUnloadInfo->State = eChallengeLoadState_AllChallengeHullsUnloaded;
        break;

    default:







        XCORE_ASSERT_MSG(false, "Invalid cChallengeAssetManager state for unload request callback");
        break;
    }
}

/**
  \brief Counts a loaded asset.
  \param assetID  The asset.
*/
// 0x829BA460
#line 721
void cChallengeAssetManager::AssetLoaded(assman::cAssetID assetID)
{
    ++NumAllocatedAssets;
}

/**
  \brief Counts an unloaded asset.
  \param assetID  The asset.
*/
// 0x829BA498
#line 726
void cChallengeAssetManager::AssetUnloaded(assman::cAssetID assetID)
{
    --NumAllocatedAssets;
}

} // namespace Challenge
} // namespace Sk8
