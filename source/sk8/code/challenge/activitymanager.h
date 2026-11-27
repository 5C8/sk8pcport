// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cActivityManager: owns the challenge activities, starts the main challenge, evaluates
/// prerequisites and activity bounding boxes, and runs the character, sign-up and film managers.

#ifndef CHALLENGE_ACTIVITYMANAGER_H
#define CHALLENGE_ACTIVITYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "activityutils.h"
#include "activityocttree.h"
#include "challengecharactermanager.h"
#include "challengesignupmanager.h"
#include "filmmanager.h"
#include "EASTL/fixed_map.h"
#include "EASTL/fixed_vector.h"
#include "rw/collision/aabbox.h"
#include "rw/math/vpu/vector3.h"

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {
namespace Challenge {

class cChallengeAssetManager;
class cChallengeEventBroadcaster;

} // namespace Challenge

class cLocationManager;

namespace Challenge {

/// Owns and updates the challenge activities (global, progression launched, sign-up, living world, film, unlock)
/// and the main challenge; implements the activity controller for its sub-managers.
class cActivityManager : public ActivityUtils::IActivityController
{
    typedef eastl::fixed_map<unsigned __int64,ChallengeRuntime::cActivity *,512,1,eastl::less<unsigned __int64>,eastl::allocator> tActivityMapping;
public:
    enum eActivityManagerClassifications
    {
        eActivityManagerClassifications_Global = 0,
        eActivityManagerClassifications_ProgressionLaunched = 1,
        eActivityManagerClassifications_SignUp = 2,
        eActivityManagerClassifications_LivingWorldCharacters = 3,
        eActivityManagerClassifications_Film = 4,
        eActivityManagerClassifications_Unlock = 5,
        eActivityManagerClassifications_Count = 6,
    };

    /// Whether an activity holds the world streamer at a position.
    struct tLockedStreamerInfo
    {
        bool IsLocked;
        rw::math::vpu::Vector3 Position;

        // 0x829B9030
        tLockedStreamerInfo()
        : IsLocked(false),
          Position(rw::math::vpu::GetVector3_Zero())
        {
        }
    };

    enum eReleaseAICharacterState
    {
        eReleaseAICharacterState_WaitingForReeval = 0,
        eReleaseAICharacterState_WaitingForLoadRequest = 1,
        eReleaseAICharacterState_ClearAICharacters = 2,
        eReleaseAICharacterState_ClearAICharactersWaitingForUnspawn = 3,
        eReleaseAICharacterState_Complete = 4,
    };

private:
    bool IsQuittingToFE;
    ChallengeRuntime::cActivity *MainActivity;
    eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> PendingResetList;
    eastl::fixed_map<unsigned __int64,ChallengeRuntime::cActivity *,512,1,eastl::less<unsigned __int64>,eastl::allocator> ActivityMapping;
    eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> ClassifcationLists[6];
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> WorldBBox;
    cActivityOctTree GlobalActivityTree;
    eastl::fixed_vector<unsigned int,256,1,eastl::allocator> PreviousCollisionIndicies;
    eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> SuspendedGlobalActivities;
    eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> GlobalActivitiesPassedPrereq;
    cActivityManager::tLockedStreamerInfo LockedStreamerInfo;
    cChallengeCharacterManager CharacterManager;
    cChallengeSignUpManager SignUpManager;
    cFilmManager FilmManager;
    cChallengeAssetManager &AssetManager;
    cActivityManager::eReleaseAICharacterState ReleaseAICharacterState;
    unsigned int WaitingForUnspawnNumFramesRemaining;
    Sk8::cLocationManager *LocationManager;
    bool Initialized;
    bool GameLoaded;

public:
    cActivityManager(cChallengeEventBroadcaster &challengeEventBroadcaster, cChallengeAssetManager &assetManager);

    virtual ~cActivityManager();

    void AttachLocationManager(Sk8::cLocationManager &locationManager);

    void ClearLocationManager();

    const cChallengeCharacterManager &GetCharacterManager() const;

    // 0x829B1720
    cChallengeCharacterManager &GetCharacterManager()
    {
        return CharacterManager;
    }

    // 0x829B1730
    cFilmManager &GetFilmManager()
    {
        return FilmManager;
    }

    const cFilmManager &GetFilmManager() const;

    void Init();

    void DeInit();

    void GameLoad();

    void GameUnload();

    bool IsUnloadComplete();

    void ChallengeAccepted(ChallengeRuntime::cActivity *activity);

private:
    void Reset();

public:
    bool IsInPartyPlay();

    bool RequiresStreamerLockPosition(rw::math::vpu::Vector3 &position) const;

    void ChangeStreamerLockPosition(const ChallengeRuntime::cActivity *activity, unsigned int volumeIndex);

    virtual bool CanStartMainChallenge() const;

    virtual void StartMainChallenge(const unsigned __int64 &mainChallenge);

    // 0x829D2670
    virtual const ChallengeRuntime::cActivity *GetMainChallenge() const
    {
        return MainActivity;
    }

    // 0x829D2680
    virtual ChallengeRuntime::cActivity *GetMainChallenge()
    {
        return MainActivity;
    }

    virtual ChallengeRuntime::cActivity *GetChallenge(const unsigned __int64 &challengeKey) const;

    virtual bool IsChallengeRunning(const unsigned __int64 &challengeKey) const;

    void SuspendAllGlobalChallenges();

    void ResumeSuspendedGlobalChallenges();

    void RestartMainChallenge(int playerID);

    void CompleteChallenge(ChallengeRuntime::cActivity *activity);

private:
    bool AreGlobalChallengesSuspended();

public:
    void ReevaluatePrereqActivities();

    void QuittingToFE();

private:
    void ReevaluateGlobalActivtyBBoxes();

    void EvaluateProgressedLaunchedActivities();

    void FilterMiniMapIcons();

public:
    void DebugWinMainChallenge(int playerID);

    void DebugLoseMainChallenge(int playerID);

    void Update();

    void LoadingReset();

private:
    void DebugDrawActivityInfo();

    void DebugDrawBBoxes();

    void DebugDrawUnlockableInfo();

    void ResetReplaySystemToOneFrame();

    void PerformBBoxTests();
};

void UnitTesta(void *ptr);

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_ACTIVITYMANAGER_H
