// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AudioSystem: the game's audio manager (banks, Csis events, surface sounds, speech, music, crowds).

#ifndef AUDIO_AUDIOSYSTEM_H
#define AUDIO_AUDIOSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aud_eventbroadcaster.h"
#include "sk8_aems_foley.h"
#include "speechsystem.h"
#include "audio/StateManager/statemgr_crowd.hpp"
#include "generated/attribsys/classes/aud_fehud.h"
#include "generated/attribsys/classes/aud_materials.h"
#include "generated/attribsys/classes/aud_speech.h"
#include "generated/attribsys/classes/challenges.h"
#include "rw/math/random.h"
#include "sk8extern/scene/scenetypeids.h"
#include "xcore/impl/assert.h"
#include "be/be_profile.h"  // Sk8::BE::ProfileBackEnd::eProgressionRank (on a free line: asserts keep their lines)
#include "generated/eventsys/messages/cmsgenterfilmreplay.h"
#include "generated/eventsys/messages/cmsgfemusicstatechange.h"
#include "generated/eventsys/messages/cmsgfilmreplayfinished.h"
#include "generated/eventsys/messages/cmsgiscameramanspeaking.h"
#include "generated/eventsys/messages/cmsgmissionkeychange.h"
#include "generated/eventsys/messages/cmsgplaymenusound.h"
#include "generated/eventsys/messages/cmsgplaymissionsfx.h"
#include "generated/eventsys/messages/cmsgplaymissionspeech.h"
#include "generated/eventsys/messages/cmsgplayshoptalkspeech.h"
#include "generated/eventsys/messages/cmsgstopspeechbychannel.h"
#include "generated/eventsys/messages/cmsgtriggermissionmusic.h"
#include "audio/emittersystem.h"
#include "audio/SFXObj/sfxobj_announcer.hpp"
#include "audio/SFXObj/sfxobj_cameraman.hpp"
#include "audio/SFXObj/sfxobj_master.hpp"
#include "audio/SFXObj/sfxobj_nis.hpp"
#include "audio/SFXObj/sfxobj_pause.hpp"
#include "audio/sk8_aems_fe.h"
#line 25
namespace Csis {
class Play_Loading_Screen;
class Play_Start_Screen;
} // namespace Csis

namespace Sk8 {
namespace Audio {

class CSTATEMGR_Base;
class EmitterSystem;
class SFXObjBase;
class SFXObj_Announcer;
class SFXObj_CameraMan;
class SFXObj_Master;
class SFXObj_NIS;
class SFXObj_Pause;
struct tMusicVolumeInfo;

} // namespace Audio
} // namespace Sk8

class cMsgEnterFilmReplay;
class cMsgFEMusicStateChange;
class cMsgFilmReplayFinished;
class cMsgIsCameramanSpeaking;
class cMsgMissionKeyChange;
class cMsgPlayMenuSound;
class cMsgPlayMissionSFX;
class cMsgPlayMissionSpeech;
class cMsgPlayShoptalkSpeech;
class cMsgStopSpeechByChannel;
class cMsgTriggerMissionMusic;

static cVarBoolRef kRenderAudioSpheres("Audio_Debug", "kRenderAudioSpheres", "Render Audio Spheres", false, NULL);

static cVarBoolRef kRenderAudioSpheresAEMS("Audio_Debug", "kRenderAudioSpheresAEMS", "Render Audio Spheres - AEMS", true, NULL);
static cVarBoolRef kRenderAudioSpheresMusic("Audio_Debug", "kRenderAudioSpheresMusic", "Render Audio Spheres - MUSIC", true, NULL);
static cVarBoolRef kRenderAudioSpheresReverb("Audio_Debug", "kRenderAudioSpheresReverb", "Render Audio Spheres - REVERB", true, NULL);

static cVarBoolRef kRenderInnerRadius("Audio_Debug", "kRenderInnerRadius", "Render Audio Spheres - INNER RADIUS", false, NULL);
static cVarBoolRef kRenderMidRadius("Audio_Debug", "kRenderMidRadius", "Render Audio Spheres - MID RADIUS", false, NULL);

static cVarBoolRef kPlayImpactorCollision("Audio_Debug_Collisions", "kPlayImpactorCollision", "Play Impactor Collision", true, NULL);
static cVarBoolRef kPlayImpactedCollision("Audio_Debug_Collisions", "kPlayImpactedCollision", "Play Impacted Collision", true, NULL);

static cVarBoolRef kUseDebugImpactorHardness("Audio_Debug_Collisions", "kUseDebugImpactorHardness", "Debug Impactor Hardness - Use", false, NULL);
static cVarEnumRef kDebugImpactorHardness("Audio_Debug_Collisions", "kDebugImpactorHardness", "Debug Impactor Hardness - Value", 0, "Soft, Medium, Hard", NULL);

/// The fields of tAudioReflectedSurfaces (an audio material's row of the aud_mapping sfx_map
/// attribute) as (type, name) pairs; AudioSystem defines one Get<name>() accessor per field.
#define AUDIOSYSTEM_REFLECTED_SURFACES(FIELD) \
    FIELD(eSurfaceTypes, RollingMaterial) \
    FIELD(eOLMaterial, OllieAndLandMaterial) \
    FIELD(ePSMaterial, PowerSlideMaterial) \
    FIELD(eGrindMaterial, GrindMaterial) \
    FIELD(eFootDragSurface, StoppingMaterial) \
    FIELD(eFootStepSurface, FootStepMaterial) \
    FIELD(eMaterialHardness, MaterialHardness) \
    FIELD(eSeamType, SeamType) \
    FIELD(eTransitionType, TransitionType)

/// Get<Name>(material): field v<Name> of the material's sfx mapping row.
#define AUDIOSYSTEM_REFLECTED_SURFACE_ACCESSOR(ReturnType, Name) \
    ReturnType Get##Name(eAudioMaterialTypes material) const \
    { XCORE_ASSERT(material < eAudioMaterialType_Max); return sfxMapping.sfx_map(material).Type.v##Name; }

namespace Sk8 {
namespace Audio {

/// The game's audio system (Nicotine dynamic mixer client): loads the sound banks and Csis event
/// systems for front end and game play, maps materials and collisions to sounds, plays speech,
/// mission music and crowd reactions, and tracks the game state its sounds depend on.
class AudioSystem : public Nicotine::IDynamicMixer
{
public:
    /// Shop talk speech of one main cast character, by progression rank (mShopSpeech).
    struct tShopSpeech
    {
        SPCHSK8Type_Main_Cast_Context character;
        int rank[4];
    };

private:
    xcore::BigFile *mpSplicerSkateboardBigFile;
    xcore::BigFile *mpSplicerCollisionBigFile;
    xcore::BigFile *mpSkateboardBigFile;
    xcore::BigFile *mpFEHUDBigFile;
    xcore::BigFile *mpVehicleBigFile;
    xcore::BigFile *mpCrowdsBigFile;
    xcore::BigFile *mpGrainBigFile;
    xcore::BigFile *mpPedestrianBigFile;
    xcore::BigFile *mpEmittersBigFile;
    xcore::BigFile *mpEmitters2BigFile;
    xcore::BigFile *mpRollingBigFile;
    xcore::BigFile *mpAmbienceBigFile;
    char *mpDynamicMixerFile;
    char *mpEnginesBigFileHdr;
    char *mpCrowdsBigFileHdr;
    char *mpBigFileSwapBlock;
    bool mbPauseMenuLoaded;
    eModuleLoadStatus mCrowdsLoadStatus;
    eModuleLoadStatus mVehiclesLoadStatus;
    eCrowdType mCrowdType;
    CrowdPodInfo mpCrowdPodInfos[30];
    cAudioEventBroadcaster AudioEventBroadcaster;
    VoiceInfo AnnouncerVoiceInfo;
    SFXObj_Announcer *pAnnouncerSFXObj;
    VoiceInfo CameraManVoiceInfo;
    SFXObj_CameraMan *pCameraManSFXObj;
    VoiceInfo PedestrianVoiceInfo;
    VoiceInfo DefaultVoiceInfo;
    bool bUseDefaultVoiceInfo;
    VoiceInfo NISVoiceInfo;
    VoiceInfo NISPhotographerVoiceInfo;
    VoiceInfo CellPhoneVoiceInfo;
    VoiceInfo NISProVoiceInfo;
    SFXObj_Master *pMasterSFXObj;
    SFXObj_NIS *pNISSFXObj;
    SFXObj_Pause *pPauseSFXObj;
    VoiceInfo DebugVoiceInfo;
    bool bUseDebugVoiceInfo;
    int mCurrentSong;
    Attrib::Gen::aud_mapping sfxMapping;
    static tAudioSurfaceMapping mAudioSurfaceMapping[83];
    Attrib::Gen::aud_materials mMaterialsAttrib;
    Attrib::Gen::aud_fehud mFEHUDAttrib;
    CSTATEMGR_Base *mStateManagers[8];
    char *mSkateBoardCsisEventSystem;
    char *mFEHUDCsisEventSystem;
    char *mCsisTrafficEngineSystem;
    char *mCsisPedestrianSystem;
    char *mEmittersCsisEventSystem;
    char *mRollingCsisEventSystem;
    char *mCsisCrowdSystem;
    EmitterSystem *mpEmitterSystem;
    Csis::C_foley_utility *mpUtility;
    int mNISPost;
    Attrib::Gen::aud_speech mSpeechAttrib;
    bool mbInOwnTheSpot;
    bool mbPausedForMovie;
    Sk8::Challenge::eChallengeTypes mChallengeType;
    bool mJustFinishedChallenge;
    float mEOCTimer;
    int mAnnouncerMinScore;
    bool mbIsPlayerProvidingInput;
    Sk8::BE::ProfileBackEnd::eProgressionRank mHeroProgressionRank;
    Sk8::BE::ProfileBackEnd::eProgressionRank mAntiHeroProgressionRank;
    int mScore;
    int mPreviousScore;
    int mLineScore;
    int mPreviousLineScore;
    int mLastLineScoreChange;
    int mCondScore;
    int mCondPrevScore;
    int mLastCondScoreChange;
    Sk8::Scene::eSceneType mCurrentSceneType;
    Hermes::SmartHandle mPlayMenuSoundMsgHandle;
    Hermes::SmartHandle mPlayMissionSpeechMsgHandle;
    Hermes::SmartHandle mPlayMissionSFXMsgHandle;
    Hermes::SmartHandle mTriggerMissionMusicMsgHandle;
    Hermes::SmartHandle mPlayShopTalkSpeechMsgHandle;
    Hermes::SmartHandle mStopSpeechByChannelMsgHandle;
    Hermes::SmartHandle mReceiveFEStateChangeMsgHandle;
    Hermes::SmartHandle mIsCameramanSpeakingMsgHandle;
    Hermes::SmartHandle mMissionKeyChangeMsgHandle;
    Hermes::SmartHandle mEnterFilmReplayHandle;
    Hermes::SmartHandle mFilmReplayMsgHandle;
    bool mbShouldSendSpeakingMsg;
    eStateManagerState mbStateManagerInitialized;
    bool mbIsOnlineGame;
    Sk8::BE::CommonBackEnd::GameMode mGameMode;
    float mIdleTime;
    float mAbsenceTime;
    Csis::Play_Start_Screen *mpStartScreenLoop;
    bool mbFirstLoad;
    Csis::Play_Loading_Screen *mpLoadScreenLoop;
    eLoadLoopStatus mLoadLoopStatus;
    eLoadLoopStatus mStatusBeforeFade;
    xcore::ASyncLoadOp *mpLoadLoopLoadOp;
    int mAssetHandle;
    bool mbLoadScreenData;
    float mFadeTime;
    bool mbUnloadAfterFade;
    eMenuSound mCurLoadLoop;
    Attrib::Gen::challenges mCurrentChallenge;
    Attrib::Gen::aud_crowds mSimCrowdAttrib;
    bool mbIsChallengeKeySet;
    eCurrentMenu mCurrentMenu;
    bool mbIncomingCall;
    bool mbInReplay;
    bool mbIgnoreNextLoadIntro;
    unsigned __int64 mContestId;
    bool mbPlayArenaOnLoad;
    bool mbTryToFadeOutLoading;
    bool mbTryToFadeOutUnload;
    static AudioSystem::tShopSpeech mShopSpeech[];      // unknown bound, as in the PDB (8 in audiosystem.cpp)
    bool mbInFilmReplayChallenge;

    // The inline members below sit on their source lines as the PDB gives them (the asserts of
    // the sfx mapping accessors, GetMCCharType and GetMCCharID pass __LINE__), hence the uneven
    // spacing.



public:
    AudioSystem();

    virtual ~AudioSystem();

    void Initialize();

    void EnterWorld();

    void EnterFE();

    void EnterGamePlay();

    void Update(float delta_time);

    void ExitGamePlay();

    void ExitWorld();

    void ExitFE();

    void Shutdown();

    void UpdateFE(float delta_time);

    void UpdateFESimThread();

    void SetSFXObject(SFXObjBase *pSFXObj, eMAINMAPSTATES state, int type);

    VoiceInfo *GetVoiceInfo(int channel, unsigned short eventId, char *pFilename, int &extraInfo);

    void GetSplicerInfo(eAudioMaterialTypes material, eAudioMaterialTypes otherMaterial, eCollisionLevel level, SPLICE_TYPE &splice, int &index, int &pitch, int &volume);

    int GetSplicerIndex(tMaterialInfo info, eMaterialHardness hardness, eCollisionLevel level);

    int CalculateCollisionVolume(eAudioMaterialTypes material, eAudioMaterialTypes otherMaterial, eCollisionLevel severity, float lowValue, float highValue, float curValue);

    unsigned __int64 GetVolumeMappingKey(eAudioMaterialTypes material);

    float AdjustVolumeBasedOnHardnessTable(float value, eAudioMaterialTypes material, eAudioMaterialTypes otherMaterial, eMaterialHardness otherHardness);

    bool HasL4Data(eAudioMaterialTypes material);

    /// Whether the material plays a land sound (its mAudioSurfaceMapping row).
    bool HasLandSound(eAudioMaterialTypes material) { return material != eAudioMaterialType_Max && mAudioSurfaceMapping[material].playLand; }

    bool GetOllieLandDebugOutput();

    bool GetCollisionDebugOutput();

    bool GetFootCatchDebugOutput();

    bool GetRollingSurfaceDebugOutput();

    bool GetSurfacePatternDebugOutput();

    bool GetAmbienceDebugOutput();

    void PlayMenuSound(eMenuSound sound);

    void PlayMenuSoundImp(eMenuSound sound);

    void PlayMenuSoundMsg(const cMsgPlayMenuSound &msg);

    void PlayMissionSFX(eSk8MissionSFX sfx, unsigned __int64 id);

    void PlayMissionSFXImp(eSk8MissionSFX sfx, unsigned __int64 id);

    void PlayMissionSFXMsg(const cMsgPlayMissionSFX &msg);

    void AudioMissionKeyChanged(unsigned __int64 id);

    void AudioMissionKeyChangedMsg(const cMsgMissionKeyChange &msg);

    void PlayMissionSpeech(eSk8Characters character, int id, int param);

    void PlayMissionSpeechMsg(const cMsgPlayMissionSpeech &msg);

    void PlayShopTalkSpeech(SPCHSK8Type_Main_Cast_Context character, Sk8::BE::ProfileBackEnd::eProgressionRank rank);
    void PlayShopTalkSpeechMsg(const cMsgPlayShoptalkSpeech &msg);
    void TriggerMissionMusic(eSk8MissionMusicTrigger trigger, unsigned __int64 id);
    void TriggerMissionMusicMsg(const cMsgTriggerMissionMusic &msg);
    void TriggerMissionMusicImp(eSk8MissionMusicTrigger trigger, unsigned __int64 id);
    void TriggerLicensedMusic(eSk8LicensedMusicTrigger music, unsigned __int64 id);
    void StopSpeechByChannel(eSpeechChannels channel);
    void StopSpeechByChannelMsg(const cMsgStopSpeechByChannel &msg);
    void MissionGetIsCameramanSpeaking();
    void MissionIsCameramanSpeakingMsg(const cMsgIsCameramanSpeaking &msg);
    void PauseForMovie();
    void ResumeAfterMovie();
    void SendOutGoingMessages();
    void AudioFilmReplayFinishedMsg(const cMsgFilmReplayFinished &msg);

    cAudioEventBroadcaster &GetBroadcaster() { return AudioEventBroadcaster; }

    void LoadFEData();

    void UnloadFEData();
    void LoadInGameData();
    void UnloadInGameData();
    void LoadCollisionData();
    void UnloadCollisionData();
    void PlayCollisionSound(eAudioMaterialTypes material1, eAudioMaterialTypes material2, eCollisionLevel severity1, eCollisionLevel severity2, rw::math::vpu::Vector3 position, int volume1, int volume2);
    void LoadEmitterData();
    void UnloadEmitterData();
    void LoadGruntData();
    void UnloadGruntData();

    /// A random player grunt: Player_Grunt_Index plus a random offset below Player_Grunt_Num_Rands.
    int GetPlayerGruntIndex() const
    {
        const int &numRands = mSpeechAttrib.Player_Grunt_Num_Rands();
        const int &firstGrunt = mSpeechAttrib.Player_Grunt_Index();
        return rw::math::Random() % numRands + firstGrunt;
    }

    int GetMainCastGruntIndex(SPCHSK8Type_Main_Cast_Context context) const;

    int GetLivingWorldGruntIndex(SPCHLWType_CharType_Context context) const;

    void LoadFoleyData();

    void UnloadFoleyData();

    void LoadWhooshData();

    void UnloadWhooshData();

    void LoadVehiclesData(bool bForceLoadOnUpdate);

    void UnloadVehicleData();

    void LoadCrowdsData(eCrowdType crowdType);

    void UnloadCrowdData();

    eModuleLoadStatus GetCrowdsLoadStatus();
    eModuleLoadStatus GetVehiclesLoadStatus();

    /// GetRollingMaterial() ... GetTransitionType(): the material's sfx mapping (all on this line, as
    /// in the binary: their asserts pass line 370).
    AUDIOSYSTEM_REFLECTED_SURFACES(AUDIOSYSTEM_REFLECTED_SURFACE_ACCESSOR)









    eMaterialHardness GetAdjustedHardness(eAudioMaterialTypes material) const;

    eAudioMaterialTypes GetAudioMaterial(const pegasus::tAudioSurfaceType surface) const;

    CSTATEMGR_Base *GetStateManager(eMAINMAPSTATES state) { return mStateManagers[state]; }






    void NotifyNISLoadStart(Sk8::Scene::eSceneType sceneType);

    void NotifyNISPlaybackStart(Sk8::Scene::eSceneType sceneType);

    void NotifyNISPlaybackFinish();

    void NotifyNISUnloadFinish();

    void PlayNISSfx(int id);

    void QueueNISMusic(int id);

    void PlayNISMusic(int id);

    void QueueNISSpeech(eSk8Characters character, int id);

    void PlayNISSpeech(eSk8Characters character, int id);

    bool IsSpeechQueued(eSk8Characters character, int id);

    void QueueNISPost(int id);

    void PlayNISPost();

    bool IsPostQueued();

    void Render();

    void PlayCrowdSound(int skaterID, int score, int wipedOutScore, bool local);

    unsigned int GetNearestCrowdPodInfo(rw::math::vpu::Vector3 nearPos, CrowdPodInfo *podInfo, unsigned int numRequested);

    EmitterSystem *GetEmitterSystem() { return mpEmitterSystem; }

    tMusicVolumeInfo *GetCurrentMusicVolume();

    tEmitterVolumeStatus *GetCurrentReverbVolume(tEmitterVolumeStatus *pevs);

    unsigned __int64 SurfacePatternToKey(pegasus::tSurfacePatternType surfacePattern);
    eWheelType GetNPCWheelType();

    bool InOwnTheSpot() { return mbInOwnTheSpot; }
    /// Character type and ID of entry index of the MC_Character_Map speech attribute.
    SPCHSK8Type_Main_Cast_Context GetMCCharType(unsigned int index) { XCORE_ASSERT(index < mSpeechAttrib.Num_MC_Character_Map()); return mSpeechAttrib.MC_Character_Map(index).Mapping.Char_Type; }
    SPCHSK8Type_Char_ID_Context GetMCCharID(unsigned int index) { XCORE_ASSERT(index < mSpeechAttrib.Num_MC_Character_Map()); return mSpeechAttrib.MC_Character_Map(index).Mapping.Char_ID; }

    int FindMCSpeechIndex(eMCSpeechCharacter id) const;
    bool IsPausedForMovie() { return mbPausedForMovie; }

    /// The challenge being played (eChallengeTypes_Unknown when none).
    Sk8::Challenge::eChallengeTypes GetCurrentChallengeType() { return mChallengeType; }
    bool JustFinishedChallenge() { return mJustFinishedChallenge; }
    bool IsInChallenge() { return mChallengeType != Challenge::eChallengeTypes_Unknown && mChallengeType != Challenge::eChallengeTypes_TrainStation; }
    bool IsCommunityChallenge() { return mChallengeType == Challenge::eChallengeTypes_Jam || mChallengeType == Challenge::eChallengeTypes_BestTrick || mChallengeType == Challenge::eChallengeTypes_Demo; }
    bool IsXGamesChallenge() { return mChallengeType == Challenge::eChallengeTypes_MegaRamp || mChallengeType == Challenge::eChallengeTypes_StreetSkating; }
    bool UseLineScore() { return mChallengeType == Challenge::eChallengeTypes_MegaRamp || mChallengeType == Challenge::eChallengeTypes_StreetSkating
                                 || mChallengeType == Challenge::eChallengeTypes_Jam || mChallengeType == Challenge::eChallengeTypes_Unknown; }

    bool GetCrowdThresholds(int &maxCheer, unsigned int &maxOhh, float &npcHandicap);

    SPCHSK8Type_Main_Cast_Context GetCurrentSkateCompetitor();

    bool GetIsPlayerProvidingInput() { return mbIsPlayerProvidingInput; }

    int GetPlayerCurrentScore();
    int GetPlayerPreviousScore();

    int GetPlayerScoreChange() { return mCondScore - mCondPrevScore; }
    int GetPlayerLineScoreChange();
    int GetPlayerLastLineScoreChange() { return mLastLineScoreChange; }
    int GetPlayerLastScoreChange() { return mLastCondScoreChange; }

    int GetMinScoreForAnnouncer();

    Sk8::BE::ProfileBackEnd::eProgressionRank GetHeroRanking() { return mHeroProgressionRank; }
    Sk8::BE::ProfileBackEnd::eProgressionRank GetAntiHeroRanking() { return mAntiHeroProgressionRank; }


    Sk8::Scene::eSceneType GetCurrentSceneType() { return mCurrentSceneType; }
    bool IsInNis() { return mCurrentSceneType != Scene::SCENE_TYPE_NONE; }

    void SetUseDefaultVoiceInfo(bool value) { bUseDefaultVoiceInfo = value; }


    void SetUseDebugVoiceInfo(bool value) { bUseDebugVoiceInfo = value; }




    bool GetIsOnline() { return mbIsOnlineGame; }
    bool GetIsCareerMode() { return mGameMode == BE::CommonBackEnd::GM_SinglePlayer; }
    bool GetIsTutorialMode() { return mGameMode == BE::CommonBackEnd::GM_Tutorial; }

    bool IsInXGames();
    bool IsLoading();
    bool CanPlayTimedSpeechEvents();
    static bool IsRegularConditions();
    eCurrentMenu GetCurrentMenu() { return mCurrentMenu; }

    bool InReplayMode() { return mbInReplay; }

    bool GetInFilmChallengeReplay() { return mbInFilmReplayChallenge; }

private:
    virtual bool ConnectDMixIO(Nicotine::DMixIO *pdmio);

    virtual int GetStateCount(int nstate);

    virtual int DMixPrintf(const char *fmt, ...) { return 0; }

    void LoadCsisEventSystem();

    void RestoreCsis();

    void UpdateVoiceInfo();

    void AddFEStateChangeListener();

    void ReceiveFEStateChangeMsg(const cMsgFEMusicStateChange &msg);

    void ReceiveEnterFilmReplayMsg(const cMsgEnterFilmReplay &msg);

    void UpdateReverb();

    void CacheCrowdPodInfos(rw::math::vpu::Vector3 nearPos, float maxDistance);

    int FindLWSpeechIndex(eLWSpeechCharacter id) const;

    static int GetCharacterIdFromEventName(const char *ptr, bool &isNIS);

    void UpdatePresentationData(float dt);

    void UpdateEndOfChallengeTimer(float dt);

    void CheckForCMIdleSpeech(float t);

    void UpdateStartScreenLoop();

    void LoadScreenEvent(eMenuSound sound);

    void UpdateLoadScreen(float delta_time);

    void LoadLoadingScreenData();

    void FadeOutLoadingScreen(bool bUnload);

    void UnloadLoadingScreenData();

    bool IsValidCrowdChallenge(Sk8::Challenge::eChallengeTypes type);

    bool AllowLoadScreen();
};

void SyncLoadAt(const char *filename, void *user_data, unsigned int *user_size);

void *_fnAudioBankMallocStayInPlace(void *pBank, int iResidentSize, int iTotalSize);

} // namespace Audio
} // namespace Sk8

namespace Csis {

extern InterfaceId Class_rollingId;
extern InterfaceId TRAFFIC_CARId;
extern InterfaceId TRAFFIC_HORNId;
extern InterfaceId TRAFFIC_SKIDId;
extern InterfaceId C_crowd_ambienceId;
extern InterfaceId C_crowd_behaviourId;
extern InterfaceId PlayFrontEndSampleId;
extern InterfaceId Play_Start_ScreenId;
extern InterfaceId Play_Loading_ScreenId;
extern InterfaceId PlayHudSampleId;
extern InterfaceId PlayPauseMenuSampleId;
extern InterfaceId Arena_startId;

} // namespace Csis

#endif // AUDIO_AUDIOSYSTEM_H
