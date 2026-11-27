// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::MissionBackEndManager: owns one back end per mission type, tracks the active mission
/// (type and challenge key), the trick patterns and trick type multipliers missions set, and ranks.

#include "be_missionmanager.h"

#include "be_besttrickmission.h"
#include "be_deathracemission.h"
#include "be_demomission.h"
#include "be_filmmission.h"
#include "be_followmemission.h"
#include "be_jammission.h"
#include "be_megarampmission.h"
#include "be_onlinefreeskatemission.h"
#include "be_ownthespotmission.h"
#include "be_photomission.h"
#include "be_promission.h"
#include "be_skatemission.h"
#include "be_spotracemission.h"
#include "be_streetskatingmission.h"
#include "be_tutorialmission.h"
#include "audio/audiosystem.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "sk8extern/challenge/challengetypes.h"

namespace Sk8 {
namespace BE {

Sk8::Challenge::eChallengeTypes MissionBackEndManager::mActiveChallenge = Sk8::Challenge::eChallengeTypes_Unknown;
bool MissionBackEndManager::mbActivateTrickPatterns[3];
int MissionBackEndManager::mTrickTypeMultipliers[12];
bool MissionBackEndManager::mbDeactivateActivateTrickPatterns[3];
bool MissionBackEndManager::mbTrickMultiplierReset;
bool MissionBackEndManager::mbLogbookReplayFlag;
BaseMissionBackEnd *MissionBackEndManager::mChallengeTypes[31];
unsigned __int64 MissionBackEndManager::mActiveChallengeKey;
unsigned __int64 MissionBackEndManager::mSignupChallengeKey;
#line 37
Sk8::Score::TrickPattern MissionBackEndManager::mTrickPatterns[3];








MissionObjectiveHelper MissionBackEndManager::mMissionObjectiveHelper;

/// Creates the back end of every mission type the game has and resets the mission state.
// 0x8388A668
void MissionBackEndManager::Init()
{
    for (unsigned int i = 0; i < Score::TrickPatternMatcherGroup::MAX_TRICK_PATTERNS_ACTIVE; i++)
    {
        mbActivateTrickPatterns[i] = false;
        mbDeactivateActivateTrickPatterns[i] = false;
    }

    mbTrickMultiplierReset = true;
    mbLogbookReplayFlag = false;

    mActiveChallenge = Sk8::Challenge::eChallengeTypes_Unknown;

    for (Sk8::Challenge::eChallengeTypes challenge = Sk8::Challenge::eChallengeTypes_Tutorial;
         challenge < Sk8::Challenge::eChallengeTypes_Count; challenge++)
    {
        mChallengeTypes[challenge] = NULL;
    }

    for (int i = 0; i < Score::eTrickTypeMax; i++)
    {
        mTrickTypeMultipliers[i] = 1;
    }

    mChallengeTypes[Sk8::Challenge::eChallengeTypes_Film] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) FilmMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_Photo] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) PhotoMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_OwnTheSpot] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) OwnTheSpotMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_DeathRace] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) DeathRaceMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_SKATE] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) SkateMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_BestTrick] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) BestTrickMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_Follow] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) FollowMeMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_Jam] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) JamMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_Demo] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) DemoMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_MegaRamp] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) MegaRampMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_StreetSkating] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) StreetSkatingMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_Tutorial] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) TutorialMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_SpotRace] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) SpotRaceMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_OnlineFreeSkate] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) OnlineFreeSkateMissionBackEnd();
    mChallengeTypes[Sk8::Challenge::eChallengeTypes_Pro] = new (kMemCategory_BE, "MissionBE", EA::Allocator::MEM_PERM) ProMissionBackEnd();
}

// 0x8388ACB0
void MissionBackEndManager::Purge()
{
    for (Sk8::Challenge::eChallengeTypes challenge = Sk8::Challenge::eChallengeTypes_Tutorial;
         challenge < Sk8::Challenge::eChallengeTypes_Count; challenge++)
    {
        delete mChallengeTypes[challenge];
        mChallengeTypes[challenge] = NULL;
    }
}
/// True when no mission runs: no challenge, or only the train station, skate shop or teleporter.
// 0x8388AD68
bool MissionBackEndManager::IsMissionInactive()
{
    if (mActiveChallenge == Sk8::Challenge::eChallengeTypes_Unknown ||
        mActiveChallenge == Sk8::Challenge::eChallengeTypes_TrainStation ||
        mActiveChallenge == Sk8::Challenge::eChallengeTypes_SkateShop ||
        mActiveChallenge == Sk8::Challenge::eChallengeTypes_Teleporter)
    {
        return true;
    }

    return false;
}

// 0x8388ADC8
BaseMissionBackEnd *MissionBackEndManager::GetActiveMission()
{
    XCORE_ASSERT(mActiveChallenge != Sk8::Challenge::eChallengeTypes_Unknown);

    if (mActiveChallenge >= 0 && mActiveChallenge < Sk8::Challenge::eChallengeTypes_Count)
    {
        return mChallengeTypes[mActiveChallenge];
    }
    else
    {
        return NULL;
    }
}

// 0x8388AE68
void MissionBackEndManager::SetActiveMissionType(Sk8::Challenge::eChallengeTypes challenge)
{
    mActiveChallenge = challenge;
}





// 0x8388AE80
unsigned __int64 MissionBackEndManager::GetActiveMissionKey()
{
    return mActiveChallengeKey;
}
/// Sets the active mission type, but only while the mission with this key is still the active one.
// 0x8388AE90
void MissionBackEndManager::ResetActiveMissionType(unsigned __int64 key, Sk8::Challenge::eChallengeTypes challenge)
{
    if (mActiveChallengeKey == key)
    {
        mActiveChallenge = challenge;
    }
}

// 0x8388AEC8
void MissionBackEndManager::SetActiveMissionKey(unsigned __int64 key)
{

    mActiveChallengeKey = key;

    ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
    XCORE_ASSERT(pActivity);
    SetActiveMissionType(pActivity->ChallengeType());
    XCORE_ASSERT(mActiveChallenge != Sk8::Challenge::eChallengeTypes_Unknown);


    GetActiveMission()->GrabCommonData();


    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().AudioMissionKeyChanged(key);

}

// 0x8388AFC0
unsigned __int64 MissionBackEndManager::GetSignupMissionKey()
{
    return mSignupChallengeKey;
}

// 0x8388AFD0
void MissionBackEndManager::SetSignupMissionKey(unsigned __int64 key)
{
    mSignupChallengeKey = key;
}

// 0x8388AFE8
Sk8::Challenge::eChallengeTypes MissionBackEndManager::GetActiveMissionType()
{
    return mActiveChallenge;
}

// 0x8388AFF8
FilmMissionBackEnd *MissionBackEndManager::GetFilmMission()
{
    return static_cast<FilmMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_Film]);
}

// 0x8388B008
PhotoMissionBackEnd *MissionBackEndManager::GetPhotoMission()
{
    return static_cast<PhotoMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_Photo]);
}

// 0x8388B018
DeathRaceMissionBackEnd *MissionBackEndManager::GetDeathRaceMission()
{
    return static_cast<DeathRaceMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_DeathRace]);
}

// 0x8388B028
FollowMeMissionBackEnd *MissionBackEndManager::GetFollowMeMission()
{
    return static_cast<FollowMeMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_Follow]);
}

// 0x8388B038
OwnTheSpotMissionBackEnd *MissionBackEndManager::GetOwnTheSpotMission()
{
    return static_cast<OwnTheSpotMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_OwnTheSpot]);
}

// 0x8388B048
BestTrickMissionBackEnd *MissionBackEndManager::GetBestTrickMission()
{
    return static_cast<BestTrickMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_BestTrick]);
}

// 0x8388B058
JamMissionBackEnd *MissionBackEndManager::GetJamMission()
{
    return static_cast<JamMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_Jam]);
}

// 0x8388B068
DemoMissionBackEnd *MissionBackEndManager::GetDemoMission()
{
    return static_cast<DemoMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_Demo]);
}

// 0x8388B078
MegaRampMissionBackEnd *MissionBackEndManager::GetMegaRampMission()
{
    return static_cast<MegaRampMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_MegaRamp]);
}

// 0x8388B088
StreetSkatingMissionBackEnd *MissionBackEndManager::GetStreetSkatingMission()
{
    return static_cast<StreetSkatingMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_StreetSkating]);
}

// 0x8388B098
SkateMissionBackEnd *MissionBackEndManager::GetSkateMission()
{
    return static_cast<SkateMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_SKATE]);
}

// 0x8388B0A8
TutorialMissionBackEnd *MissionBackEndManager::GetTutorialMission()
{
    return static_cast<TutorialMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_Tutorial]);
}

// 0x8388B0B8
SpotRaceMissionBackEnd *MissionBackEndManager::GetSpotRaceMission()
{
    return static_cast<SpotRaceMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_SpotRace]);
}

// 0x8388B0C8
MissionObjectiveHelper *MissionBackEndManager::GetObjectiveHelper()
{
    return &mMissionObjectiveHelper;
}

// 0x8388B0D8
OnlineFreeSkateMissionBackEnd *MissionBackEndManager::GetOnlineFreeSkateMission()
{
    return static_cast<OnlineFreeSkateMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_OnlineFreeSkate]);
}

// 0x8388B0E8
ProMissionBackEnd *MissionBackEndManager::GetProMission()
{
    return static_cast<ProMissionBackEnd *>(mChallengeTypes[Sk8::Challenge::eChallengeTypes_Pro]);
}

// 0x8388B0F8
bool MissionBackEndManager::IsScoreMultiplierActive()
{
    // Photo, best trick and mega ramp missions score without the multiplier; street skating uses it
    // only during the timed runs.
    bool isScoreMultiplierActive = mActiveChallenge != Sk8::Challenge::eChallengeTypes_Photo && mActiveChallenge != Sk8::Challenge::eChallengeTypes_BestTrick && mActiveChallenge != Sk8::Challenge::eChallengeTypes_MegaRamp;

    if (mActiveChallenge == Sk8::Challenge::eChallengeTypes_StreetSkating)
    {
        ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(mActiveChallengeKey);

        int intCurrentRound = GetActiveMission()->GetCurrentRound();
        int intMaxJamRounds = pActivity->StreetSkatingTimedRunNumber();

        if (intCurrentRound <= intMaxJamRounds)
            isScoreMultiplierActive = true;
        else
            isScoreMultiplierActive = false;
    }


    return isScoreMultiplierActive;
}

// 0x8388B208
void MissionBackEndManager::ActivateTrickPattern(unsigned int index)
{
    XCORE_ASSERT(index < Score::TrickPatternMatcherGroup::MAX_TRICK_PATTERNS_ACTIVE);

    mbActivateTrickPatterns[index] = true;
}
/// Returns whether trick pattern index was flagged for activation, and clears the flag.
// 0x8388B268
bool MissionBackEndManager::PopActivateTrickPattern(unsigned int index)
{
    XCORE_ASSERT(index < Score::TrickPatternMatcherGroup::MAX_TRICK_PATTERNS_ACTIVE);

    bool returnValue = mbActivateTrickPatterns[index];
    mbActivateTrickPatterns[index] = false;

    return returnValue;
}

// 0x8388B2E0
void MissionBackEndManager::DeactivateTrickPattern(unsigned int index)
{
    XCORE_ASSERT(index < Score::TrickPatternMatcherGroup::MAX_TRICK_PATTERNS_ACTIVE);

    mbDeactivateActivateTrickPatterns[index] = true;
}
/// Returns whether trick pattern index was flagged for deactivation, and clears the flag.
// 0x8388B340
bool MissionBackEndManager::PopDeactivateTrickPattern(unsigned int index)
{
    XCORE_ASSERT(index < Score::TrickPatternMatcherGroup::MAX_TRICK_PATTERNS_ACTIVE);

    bool returnValue = mbDeactivateActivateTrickPatterns[index];
    mbDeactivateActivateTrickPatterns[index] = false;

    return returnValue;
}
// 0x8388B3B8
void MissionBackEndManager::SetTrickPattern(unsigned int index, Sk8::Score::TrickPattern trickPattern)
{
    XCORE_ASSERT(index < Score::TrickPatternMatcherGroup::MAX_TRICK_PATTERNS_ACTIVE);
    mTrickPatterns[index] = trickPattern;
}

// 0x8388B468
Sk8::Score::TrickPattern &MissionBackEndManager::GetTrickPattern(unsigned int index)
{
    XCORE_ASSERT(index < Score::TrickPatternMatcherGroup::MAX_TRICK_PATTERNS_ACTIVE);
    return mTrickPatterns[index];
}

// 0x8388B4C8
void MissionBackEndManager::SetTrickMultiplierResetFlag(bool boolNewMultiplierResetFlag)
{
    mbTrickMultiplierReset = boolNewMultiplierResetFlag;
}

// 0x8388B4E0
bool MissionBackEndManager::GetTrickMultiplierResetFlag()
{
    return mbTrickMultiplierReset;
}

// 0x8388B4F0
void MissionBackEndManager::SetTrickTypeMultiplier(int intTrickType, int intNewMultiplier)
{
    mTrickTypeMultipliers[intTrickType] = intNewMultiplier;
}

// 0x8388B518
int MissionBackEndManager::GetTrickTypeMultiplier(int intTrickType)
{
    return mTrickTypeMultipliers[intTrickType];
}
// 0x8388B538
bool MissionBackEndManager::IsSinglePlayerMission()
{
    GameBackEnd *gameBackEnd = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));
    return gameBackEnd->GetGameMode() == CommonBackEnd::GM_SinglePlayer;
}

// 0x8388B578
bool MissionBackEndManager::IsOnlineMission()
{
    GameBackEnd *gameBackEnd = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));
    return gameBackEnd->GetGameMode() == CommonBackEnd::GM_OnlineChallenge || gameBackEnd->GetGameMode() == CommonBackEnd::GM_OnlineFreeSkate;
}

// 0x8388B5E0
bool MissionBackEndManager::IsPartyPlayMission()
{
    GameBackEnd *gameBackEnd = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));
    return gameBackEnd->GetGameMode() == CommonBackEnd::GM_PartyPlay;
}

// 0x8388B620
int MissionBackEndManager::GetPlayerRoundRank(int index)
{

    switch (mActiveChallenge)
    {
        case Sk8::Challenge::eChallengeTypes_DeathRace:
        case Sk8::Challenge::eChallengeTypes_SpotRace:
        {
            const Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
            const Challenge::SkaterInfo &skaterInfo = cs.GetSkaterInfo(index);
            return skaterInfo.GetRanking() + 1;
        }

        default:
        {
            const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
            return playerBackEnd->GetPlayerRank(index);
        }
    }
}
// 0x8388B6B8
int MissionBackEndManager::GetPlayerOverallRank(int index)
{

    switch (mActiveChallenge)
    {
        case Sk8::Challenge::eChallengeTypes_DeathRace:
        case Sk8::Challenge::eChallengeTypes_SpotRace:
        {
            const Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
            const Challenge::SkaterInfo &skaterInfo = cs.GetSkaterInfo(index);
            return skaterInfo.GetRanking() + 1;
        }

        case Sk8::Challenge::eChallengeTypes_BestTrick:
            return GetBestTrickMission()->GetOverallRank(index);


        case Sk8::Challenge::eChallengeTypes_Jam:
            return GetJamMission()->GetOverallRank(index);


        case Sk8::Challenge::eChallengeTypes_MegaRamp:
            return GetMegaRampMission()->GetOverallRank(index);


        case Sk8::Challenge::eChallengeTypes_StreetSkating:
            return GetStreetSkatingMission()->GetOverallRank(index);


        default:
        {
            const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
            return playerBackEnd->GetPlayerRank(index);
        }
    }
}

// 0x8388B810
void MissionBackEndManager::SetLogbookReplayFlag(bool boolNewLogbookReplayFlag)
{
    mbLogbookReplayFlag = boolNewLogbookReplayFlag;
}

// 0x8388B828
bool MissionBackEndManager::GetLogbookReplayFlag()
{
    return mbLogbookReplayFlag;
}

// 0x8388B838
void MissionBackEndManager::ResetTimers()
{
    for (int i = 0; i < Sk8::Challenge::eChallengeTypes_Count; i++)
    {
        if (mChallengeTypes[i] != NULL)
            mChallengeTypes[i]->SetCurrentTime(0.0f);
    }
}
/// Career path (hero or anti-hero) of the challenge with this key.
// 0x8388B8C0
MissionPathType MissionBackEndManager::GetMissionPathType(unsigned __int64 key)
{
    XCORE_ASSERT(key);

    bool isHero = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Instance().GetChallengePath(key) == eMapProgCategory_Hero;

    if (isHero)
    {
        return eMissionType_Hero;
    }

    bool isAntiHero = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Instance().GetChallengePath(key) == eMapProgCategory_AntiHero;

    if (isAntiHero)
    {
        return eMissionType_AntiHero;
    }

    return eMissionType_NoPath;
}

} // namespace BE
} // namespace Sk8
