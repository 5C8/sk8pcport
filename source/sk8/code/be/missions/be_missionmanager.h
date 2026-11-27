// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Back-end module that owns the mission (challenge) back ends and the active mission state.

#ifndef BE_MISSIONS_BE_MISSIONMANAGER_H
#define BE_MISSIONS_BE_MISSIONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_missionobjectivehelper.h"
#include "be/be.h"
#include "be/be_online.h"
#include "be/missions/be_mission_constants.h"
namespace Sk8 {
namespace BE {

class BaseMissionBackEnd;
class BestTrickMissionBackEnd;
class DeathRaceMissionBackEnd;
class DemoMissionBackEnd;
class FilmMissionBackEnd;
class FollowMeMissionBackEnd;
class JamMissionBackEnd;
class MegaRampMissionBackEnd;
class OnlineFreeSkateMissionBackEnd;
class OwnTheSpotMissionBackEnd;
class PhotoMissionBackEnd;
class ProMissionBackEnd;
class SkateMissionBackEnd;
class SpotRaceMissionBackEnd;
class StreetSkatingMissionBackEnd;
class TutorialMissionBackEnd;

/// Mission back-end module (BE_MODULE_MISSION): static state of the active and signed-up mission,
/// one back end per challenge type, the trick patterns and trick type multipliers of the mission.
class MissionBackEndManager : public IBackEndModule
{
    static Sk8::Challenge::eChallengeTypes mActiveChallenge;
    static unsigned __int64 mActiveChallengeKey;
    static unsigned __int64 mSignupChallengeKey;
    static BaseMissionBackEnd *mChallengeTypes[31];
    static Sk8::Score::TrickPattern mTrickPatterns[3];
    static bool mbActivateTrickPatterns[3];
    static bool mbDeactivateActivateTrickPatterns[3];
    static bool mbTrickMultiplierReset;
    static bool mbLogbookReplayFlag;
    static int mTrickTypeMultipliers[12];
    static MissionObjectiveHelper mMissionObjectiveHelper;

public:
    // 0x838E5598
    MissionBackEndManager() : IBackEndModule(BE_MODULE_MISSION)
    {
    }

    // 0x838E5620
    virtual ~MissionBackEndManager()
    {
    }

    virtual void Init();

    virtual void Purge();

    static bool IsMissionInactive();

    static Sk8::Challenge::eChallengeTypes GetActiveMissionType();

    static void SetActiveMissionType(Sk8::Challenge::eChallengeTypes challenge);

    static unsigned __int64 GetActiveMissionKey();

    static void SetActiveMissionKey(unsigned __int64 key);

    static unsigned __int64 GetSignupMissionKey();

    static void SetSignupMissionKey(unsigned __int64 key);

    static void ResetActiveMissionType(unsigned __int64 key, Sk8::Challenge::eChallengeTypes challenge);

    static BaseMissionBackEnd *GetActiveMission();

    static FilmMissionBackEnd *GetFilmMission();

    static PhotoMissionBackEnd *GetPhotoMission();

    static OwnTheSpotMissionBackEnd *GetOwnTheSpotMission();

    static DeathRaceMissionBackEnd *GetDeathRaceMission();

    static SkateMissionBackEnd *GetSkateMission();

    static BestTrickMissionBackEnd *GetBestTrickMission();

    static JamMissionBackEnd *GetJamMission();

    static DemoMissionBackEnd *GetDemoMission();

    static FollowMeMissionBackEnd *GetFollowMeMission();

    static MegaRampMissionBackEnd *GetMegaRampMission();

    static StreetSkatingMissionBackEnd *GetStreetSkatingMission();

    static SpotRaceMissionBackEnd *GetSpotRaceMission();

    static TutorialMissionBackEnd *GetTutorialMission();

    static OnlineFreeSkateMissionBackEnd *GetOnlineFreeSkateMission();

    static ProMissionBackEnd *GetProMission();

    static bool IsScoreMultiplierActive();

    static void ActivateTrickPattern(unsigned int index);

    static bool PopActivateTrickPattern(unsigned int index);

    static void DeactivateTrickPattern(unsigned int index);

    static bool PopDeactivateTrickPattern(unsigned int index);

    static void SetTrickPattern(unsigned int index, Sk8::Score::TrickPattern trickPattern);

    static Sk8::Score::TrickPattern &GetTrickPattern(unsigned int index);

    static void SetTrickMultiplierResetFlag(bool boolNewMultiplierResetFlag);

    static bool GetTrickMultiplierResetFlag();

    static void SetTrickTypeMultiplier(int intTrickType, int intNewMultiplier);

    static int GetTrickTypeMultiplier(int intTrickType);

    static bool IsSinglePlayerMission();

    static bool IsOnlineMission();

    static bool IsPartyPlayMission();

    static int GetPlayerOverallRank(int index);

    static int GetPlayerRoundRank(int index);

    static void SetLogbookReplayFlag(bool boolNewLogbookReplayFlag);

    static bool GetLogbookReplayFlag();

    static MissionObjectiveHelper *GetObjectiveHelper();

    static void ResetTimers();

    static MissionPathType GetMissionPathType(unsigned __int64 key);
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_MISSIONMANAGER_H
