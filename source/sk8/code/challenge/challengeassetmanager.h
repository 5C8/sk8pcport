// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cChallengeAssetManager: loads and unloads the assets of challenges (challenge hulls,
/// skater models, AI paths) and shows the challenge loading screen.

#ifndef CHALLENGE_CHALLENGEASSETMANAGER_H
#define CHALLENGE_CHALLENGEASSETMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assets/simpresassetloader.h"
#include "command/commanddata.h"
#include "EASTL/fixed_map.h"
#include "EASTL/fixed_string.h"

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {
namespace Challenge {

/// Loads and unloads the assets each challenge needs, one challenge at a time, and tracks their load state.
class cChallengeAssetManager : public cSimPresAssetLoader
{
    typedef eastl::fixed_string<char,256,0,eastl::allocator> tChallengeAssetFileName;
public:
    /// Where a challenge is in loading (hulls, living world characters, skater models, AI paths) or unloading its assets.
    enum eChallengeLoadState
    {
        eChallengeLoadState_LoadNotStarted = 0,
        eChallengeLoadState_WaitingForChallengeHull = 1,
        eChallengeLoadState_AllChallengeHullsLoaded = 2,
        eChallengeLoadState_RemoveLivingWorldChallengeCharactersNotStarted = 3,
        eChallengeLoadState_RemoveLivingWorldChallengeCharacters = 4,
        eChallengeLoadState_WaitingForSkaterModels = 5,
        eChallengeLoadState_WaitingForAIPaths = 6,
        eChallengeLoadState_LoadCompleteNotify = 7,
        eChallengeLoadState_LoadComplete = 8,
        eChallengeLoadState_UnloadNotStarted = 9,
        eChallengeLoadState_WaitingForChallengeHullUnload = 10,
        eChallengeLoadState_AllChallengeHullsUnloaded = 11,
        eChallengeLoadState_UnloadComplete = 12,
    };

    /// The load state of one challenge's assets: its challenge hulls (the challenge's collision/world pieces,
    /// at most kMaxChallengeHulls), where it is in loading or unloading, and whether it was accepted.
    struct tChallengeLoadInfo
    {
        enum
        {
            kMaxChallengeHulls = 4,
        };

        ChallengeRuntime::cActivity *Activity;
        cChallengeAssetManager::eChallengeLoadState State;
        int NumChallengeHulls;
        int ChallengeHullIndex;
        bool ChallengeAccepted;
        bool RequestedUnload;
        assman::cAssetID ChallengeHullAssetID[4];

        // 0x829B2608
        tChallengeLoadInfo()
        : Activity(NULL),
          State(eChallengeLoadState_LoadNotStarted),
          NumChallengeHulls(0),
          ChallengeHullIndex(-1),
          ChallengeAccepted(false),
          RequestedUnload(false)
        {
            for (int hullIndex = 0; hullIndex < kMaxChallengeHulls; ++hullIndex)
            {
                ChallengeHullAssetID[hullIndex] = assman::kNullAssetID;
            }
        }

        // 0x829B9390
        tChallengeLoadInfo(ChallengeRuntime::cActivity *activity)
        : Activity(activity),
          State(eChallengeLoadState_LoadNotStarted),
          NumChallengeHulls(cChallengeAssetManager::NumberOfRequiredChallengeHulls(activity)),
          ChallengeHullIndex(-1),
          ChallengeAccepted(false),
          RequestedUnload(false)
        {
            for (int hullIndex = 0; hullIndex < kMaxChallengeHulls; ++hullIndex)
            {
                ChallengeHullAssetID[hullIndex] = assman::kNullAssetID;
            }
        }
    };

    typedef eastl::fixed_map<unsigned int,cChallengeAssetManager::tChallengeLoadInfo,16,0,eastl::less<unsigned int>,eastl::allocator> tLoadInfoList;
private:
    eastl::fixed_map<unsigned int,cChallengeAssetManager::tChallengeLoadInfo,16,0,eastl::less<unsigned int>,eastl::allocator> LoadInfoList;
    cChallengeAssetManager::tChallengeLoadInfo *ActiveLoadInfo;
    cChallengeAssetManager::tChallengeLoadInfo *ActiveUnloadInfo;
    EA::Thread::AtomicInt<int> NumAllocatedAssets;
    ChallengeRuntime::cActivity *LoadScreenActivity;

public:
    cChallengeAssetManager();

    virtual ~cChallengeAssetManager();

    void Update(float dT);

    void LoadChallengeAssets(unsigned __int64 activityKey);

    void LoadChallengeAssets(ChallengeRuntime::cActivity *activity);

    void UnloadChallengeAssets(unsigned __int64 activityKey);

    void UnloadChallengeAssets(ChallengeRuntime::cActivity *activity);

    bool IsAssetLoadComplete(unsigned __int64 activityKey) const;

    bool IsAssetLoadComplete(ChallengeRuntime::cActivity *activity) const;

    bool IsAssetUnloadComplete(unsigned __int64 activityKey) const;

    bool IsAssetUnloadComplete(ChallengeRuntime::cActivity *activity) const;

    void UnloadAll();

    bool IsAllUnloadComplete() const;

    bool IsChallengeHullLoaded(unsigned __int64 activityKey) const;

    bool IsChallengeHullLoaded(ChallengeRuntime::cActivity *activity) const;

    void ActivateChallengeAssetLoadingScreen(ChallengeRuntime::cActivity *activity, Sk8::eTransitionEndParam endParam, Sk8::eTransitionType transitionType);

    void DeactivateChallengeAssetLoadingScreen(ChallengeRuntime::cActivity *activity);

    void ChallengeAccepted(ChallengeRuntime::cActivity *activity);

    static void GenerateChallengeHullFileName(ChallengeRuntime::cActivity *activity, eastl::fixed_string<char,256,0,eastl::allocator> &challengeRx2FileName, unsigned int index);

    static unsigned int NumberOfRequiredChallengeHulls(ChallengeRuntime::cActivity *activity);

private:
    void StartChallengeHullLoad(cChallengeAssetManager::tChallengeLoadInfo &info);

    void StartChallengeHullUnload(cChallengeAssetManager::tChallengeLoadInfo &info);

public:
    virtual void AssetMissing(assman::cAssetID assetID);

    virtual void AssetAdded(assman::cAssetID assetID);

    virtual void AssetRemoved(assman::cAssetID assetID);

    virtual void AssetLoaded(assman::cAssetID assetID);

    virtual void AssetUnloaded(assman::cAssetID assetID);

private:
    void LoadSkaterModels(cChallengeAssetManager::tChallengeLoadInfo &info);

    void LoadAIPaths(cChallengeAssetManager::tChallengeLoadInfo &info);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_CHALLENGEASSETMANAGER_H
