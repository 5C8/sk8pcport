// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::Sk8ChallengeSystem: the game's challenge system and its managers.

#ifndef CHALLENGE_SK8CHALLENGESYSTEM_H
#define CHALLENGE_SK8CHALLENGESYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "activitymanager.h"
#include "challengeassetmanager.h"
#include "challengeeventbroadcaster.h"
#include "challengetimermanager.h"
#include "visualindicatormanager.h"
#include "challenge/ai/challengeaimanager.h"
#include "challenge/audio/challengeaudiomanager.h"
#include "challenge/boundary/challengeboundarymanager.h"
#include "challenge/boundary/challengeinvisibleboundary.h"
#include "challenge/challengesystem.h"
#include "challenge/online/challengeonlinemanager.h"
#include "challenge/pause/challengepausemanager.h"
#include "challenge/realtimestats/challengerealtimestatsmanager.h"
#include "interfaces/inotifiable.h"
#include "generated/eventsys/messages/cmsgsetmarker.h"
#include "generated/eventsys/messages/cmsgusemarker.h"
namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {

class cLocationManager;

} // namespace Sk8

class cMsgSetMarker;
class cMsgUseMarker;

namespace Sk8 {
namespace Challenge {

/// The game side of the challenge system: owns the Lua challenge runtime
/// (ChallengeRuntime::cChallengeSystem) and the game's challenge managers (activities, assets,
/// timers, pause, online, AI, audio, status, real-time stats, boundaries, visual indicators),
/// updates them every frame, and keeps the challenge state saved with the session marker
/// (cMsgSetMarker / cMsgUseMarker).
class Sk8ChallengeSystem : public Sk8::IAttributeChangedNotifiable
{
    cChallengeEventBroadcaster EventBroadcaster;
    cChallengeAssetManager AssetManager;
    ChallengeRuntime::cChallengeSystem ChallengeRuntime;
    cActivityManager ActivityManager;
    cChallengeTimerManager TimerManager;
    ChallengePauseManager PauseManager;
    ChallengeOnlineManager OnlineManager;
    ChallengeAIManager AIManager;
    ChallengeAudioManager AudioManager;
    cChallengeStatus ChallengeStatus;
    ChallengeRealTimeStatsManager RealTimeStatsManager;
    cChallengeBoundaryManager BoundaryManager;
    InvisibleBoundaryManager InvisibleManager;
    cVisualIndicatorManager VisualIndicatorManager;
    eChallengeTypes chalType;
    unsigned __int64 activityKey;
    int intBoundaryState;
    Hermes::SmartHandle SetMarkerHandler;
    Hermes::SmartHandle UseMarkerHandler;

public:
    Sk8ChallengeSystem(ChallengeRuntime::ILuaStateUtility &luaStateUtility);

    virtual ~Sk8ChallengeSystem();

    void Update(float dT);

    void Reset();

    // 0x829B2728
    cActivityManager &GetActivityManager() { return ActivityManager; }
    // 0x82FC21E8
    const cActivityManager &GetActivityManager() const { return ActivityManager; }

    // 0x827F0390
    cChallengeEventBroadcaster &GetBroadcaster() { return EventBroadcaster; }
    const cChallengeEventBroadcaster &GetBroadcaster() const { return EventBroadcaster; }

    // 0x829B2738
    cChallengeTimerManager &GetTimerManager() { return TimerManager; }
    const cChallengeTimerManager &GetTimerManager() const { return TimerManager; }

    // 0x829B2748
    ChallengePauseManager &GetPauseManager() { return PauseManager; }
    const ChallengePauseManager &GetPauseManager() const { return PauseManager; }

    // 0x829E6F28
    ChallengeOnlineManager &GetOnlineManager() { return OnlineManager; }
    const ChallengeOnlineManager &GetOnlineManager() const { return OnlineManager; }

    // 0x827F03A0
    ChallengeAIManager &GetAIManager() { return AIManager; }
    const ChallengeAIManager &GetAIManager() const { return AIManager; }

    // 0x829B2758
    ChallengeAudioManager &GetAudioManager() { return AudioManager; }
    const ChallengeAudioManager &GetAudioManager() const { return AudioManager; }

    // 0x827F03B0
    cChallengeStatus &GetChallengeStatus() { return ChallengeStatus; }
    const cChallengeStatus &GetChallengeStatus() const { return ChallengeStatus; }

    // 0x82F9A448
    ChallengeRealTimeStatsManager &GetRealTimeStatsManager() { return RealTimeStatsManager; }
    const ChallengeRealTimeStatsManager &GetRealTimeStatsManager() const { return RealTimeStatsManager; }

    // 0x82F9A458
    cChallengeBoundaryManager &GetBoundaryManager() { return BoundaryManager; }
    const cChallengeBoundaryManager &GetBoundaryManager() const { return BoundaryManager; }

    // 0x82A3BF30
    InvisibleBoundaryManager &GetInvisibleBoundaryManager() { return InvisibleManager; }
    const InvisibleBoundaryManager &GetInvisibleBoundaryManager() const { return InvisibleManager; }

    // 0x82C1D368
    cChallengeAssetManager &GetAssetManager() { return AssetManager; }
    const cChallengeAssetManager &GetAssetManager() const { return AssetManager; }

    // 0x829B2768
    cVisualIndicatorManager &GetVisualIndicatorManager() { return VisualIndicatorManager; }
    const cVisualIndicatorManager &GetVisualIndicatorManager() const { return VisualIndicatorManager; }

    void AddTriggerVolume(const pegasus::tTriggerInstance *instance);

    void RemoveTriggerVolume(const pegasus::tTriggerInstance *instance);

    virtual void OnAttributeChangedNotify(unsigned __int64);

    void QuittingToFE();

    void GameLoad();

    void GameUnload();

    bool IsUnloaded();

    void UnloadUpdate();

    void ChallengeAccepted(ChallengeRuntime::cActivity *activity);

    void GameInit(Sk8::cLocationManager &locationManager);

    void GameDeInit();

    bool CanDropSessionPoint();

    bool CanUseSessionPoint();

    void ReceiveSetMarkerMessage(const cMsgSetMarker &msg);

    void ReceiveUseMarkerMessage(const cMsgUseMarker &msg);

    eChallengeTypes GetSessionPointType();

    unsigned __int64 GetSessionPointActivity();

    int GetSessionPointState();

    void ResetSessionPointData();

    void SetSessionPointData(eChallengeTypes challengeType, unsigned __int64 activity, int intChallengeState);

    void ResolveOTSMarkerTeleport(int intActorID);

    bool CheckSpecialSessionMarkerCases(ChallengeRuntime::cActivity *mainActivity);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_SK8CHALLENGESYSTEM_H
