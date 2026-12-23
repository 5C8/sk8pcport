// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::AudioSystem: the game's audio front: the big files and audio banks it loads (vehicles,
/// crowds, front end, loading screens, collisions, emitters), the dynamic mixer and its state managers,
/// the voice info of the speech channels, collision splices and volumes, mission and menu sounds,
/// crowds, NIS (cutscene) audio and the messages it trades with the presentation and mission code.

#include "audiosystem.h"

#include "aems_traffic.h"
#include "audioassetmanager.h"
#include "audiocore.h"
#include "emittersystem.h"
#include "microphone.hpp"
#include "registration.hpp"
#include "sk8_aems_crowds.h"
#include "sk8_aems_fe.h"
#include "sk8_aems_rolling.h"
#include "sk8_aems_skateboard.h"
#include "sk8_emitters_project.h"
#include "sk8speechsystem.h"
#include "audio/music/musicsystem.h"
#include "audio/SFXObj/sfxobj_announcer.hpp"
#include "audio/SFXObj/sfxobj_cameraman.hpp"
#include "audio/SFXObj/sfxobj_master.hpp"
#include "audio/SFXObj/SFXObj_Music.hpp"
#include "audio/SFXObj/sfxobj_nis.hpp"
#include "audio/SFXObj/sfxobj_pause.hpp"
#include "audio/StateManager/statemgr_pedestrian.hpp"
#include "audio/StateManager/statemgr_player.hpp"
#include "audio/States/state_collision.hpp"
#include "audio/materialinfo.h"
#include "attribsys/runtime/attribsys.h"
#include "rw/core/bigfile/handler.h"
#include "be/be.h"
#include "be/missions/be_missionmanager.h"
#include "generated/attribsys/classes/aud_collisions.h"
#include "generated/attribsys/classes/aud_volumemapping.h"
#include "generated/eventsys/messages/cmsgcameramanspeaking.h"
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
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/waypoint/iwaypointgroup.h"
#include "main/pauseman.h"
#include "presentation/interfaces/itimecontroller.h"
#include "presentation/presentation.h"
#include "snd/sndo.h"
#include "util/globalattributecollection.h"
#include "xcore/impl/bigfile.h"

#include <string.h>
#include <xmp.h>


// The prints and asserts report the original source lines (#line before each).

/// Attribute collection "default" (Attrib::StringToKey("default")).
#define AUDIO_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull
/// Frame of the presentation's time controller while it has no time (the game is not ticking).
#define AUDIO_NO_PRESENTATION_FRAME 0x1FFFFFF
/// Allocation flags of the audio system's raw buffers (swap block, big file headers).
#define AUDIO_BUFFER_MEM_FLAGS 0x10
/// The audio system's swap block: 4.5 MB of bank slots shared by the emitter system (the first part) and
/// the vehicle and crowd banks.
#define AUDIO_SWAP_BLOCK_SIZE 0x480000
#define AUDIO_BIG_HEADER_SIZE 512
/// The emitter system's part of the swap block: its size and its 5 slots.
#define EMITTER_SWAP_SIZE 0x232800
#define EMITTER_SWAP_SLOT_SIZE 0x70800
#define EMITTER_SWAP_SLOTS 5

/// The audio system's assets in the system sound bank (eBankID_System), by sfx ID.
enum
{
    kSystemAsset_FE = 0,
    kSystemAsset_PauseMenu = 1,
    kSystemAsset_StartScreen = 2,
    kSystemAsset_HUD = 3,
    kSystemAsset_LoadingScreenQuick = 5,
    kSystemAsset_CollisionsSkateBoard = 6,
    kSystemAsset_CollisionMetalRails = 7,
    kSystemAsset_CollisionsBodyfalls = 8,
    kSystemAsset_Cement = 9,
    kSystemAsset_CollisionsWood = 10,
    kSystemAsset_CollisionPlastic = 11,
    kSystemAsset_CollisionGlass = 12,
    kSystemAsset_CollisionMisc = 13,
    kSystemAsset_CollisionFoliage = 14,
    kSystemAsset_Grunts = 15,
    kSystemAsset_EmitterUtility = 16,
    kSystemAsset_FoleyCloth = 17,
    kSystemAsset_Whooshes = 18
};

namespace Sk8 {
namespace Audio {

tAudioSurfaceMapping AudioSystem::mAudioSurfaceMapping[83] = {
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_WOOD, 0xe9f82b0e558f4e89ull, false, false, false },
    { SPLICE_TYPE_WOOD, 0xe9f82b0e558f4e89ull, false, false, false },
    { SPLICE_TYPE_FOLIAGE, 0xea88176ffa352662ull, true, false, true },
    { SPLICE_TYPE_UNKNOWN, AUDIO_COLLECTION_DEFAULT, false, false, true },
    { SPLICE_TYPE_FOLIAGE, 0xea88176ffa352662ull, true, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_WOOD, 0xe9f82b0e558f4e89ull, false, false, false },
    { SPLICE_TYPE_WOOD, 0xe9f82b0e558f4e89ull, false, false, false },
    { SPLICE_TYPE_WOOD, 0xe9f82b0e558f4e89ull, false, false, false },
    { SPLICE_TYPE_WOOD, 0xe9f82b0e558f4e89ull, false, false, false },
    { SPLICE_TYPE_WOOD, 0xe9f82b0e558f4e89ull, false, false, false },
    { SPLICE_TYPE_WOOD, 0xe9f82b0e558f4e89ull, false, false, false },
    { SPLICE_TYPE_PLASTIC, 0x2060d5b1ad4aeecfull, false, false, true },
    { SPLICE_TYPE_PLASTIC, 0x2060d5b1ad4aeecfull, false, false, true },
    { SPLICE_TYPE_PLASTIC, 0x2060d5b1ad4aeecfull, false, false, true },
    { SPLICE_TYPE_PLASTIC, 0x2060d5b1ad4aeecfull, false, false, true },
    { SPLICE_TYPE_GLASS, 0xa180850c6843fb20ull, false, false, false },
    { SPLICE_TYPE_GLASS, 0xa180850c6843fb20ull, false, false, false },
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_FOLIAGE, 0xea88176ffa352662ull, true, false, true },
    { SPLICE_TYPE_FOLIAGE, 0xea88176ffa352662ull, true, false, true },
    { SPLICE_TYPE_MISC, 0x48a96b888309d71dull, false, false, false },
    { SPLICE_TYPE_MISC, 0x48a96b888309d71dull, true, true, false },
    { SPLICE_TYPE_MISC, 0x48a96b888309d71dull, false, false, false },
    { SPLICE_TYPE_MISC, 0x48a96b888309d71dull, true, true, false },
    { SPLICE_TYPE_MISC, 0x48a96b888309d71dull, true, true, false },
    { SPLICE_TYPE_MISC, 0x48a96b888309d71dull, false, false, false },
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_CONCRETE, 0x5d01e0ff4f3a217cull, false, false, false },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_METALRAILHITS, 0x1c9c52cc0e1cd4cfull, false, false, true },
    { SPLICE_TYPE_BOARDHITS, AUDIO_COLLECTION_DEFAULT, false, false, false },
    { SPLICE_TYPE_BOARDHITS, AUDIO_COLLECTION_DEFAULT, false, false, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, false, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, false, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, false, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, false, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, false, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, false, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, false, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, false, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, true, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, true, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, false, false },
    { SPLICE_TYPE_BODYFALLS, AUDIO_COLLECTION_DEFAULT, true, true, false }
};
AudioSystem::tShopSpeech AudioSystem::mShopSpeech[8] = { { kSPCHSK8_Main_Cast_Context_IP30_Joel, { 1, 14, 48, 192 } }, { kSPCHSK8_Main_Cast_Context_IP31_Fabio, { 1, 6, 24, 224 } }, { kSPCHSK8_Main_Cast_Context_IP32_eric, { 1, 6, 56, 192 } }, { kSPCHSK8_Main_Cast_Context_IP33_Shingo, { 5, 10, 48, 192 } }, { kSPCHSK8_Main_Cast_Context_IP35_Slappy, { 3, 96, 24, 132 } }, { kSPCHSK8_Main_Cast_Context_IP36_Freeway, { 5, 18, 72, 160 } }, { kSPCHSK8_Main_Cast_Context_IP37_Sammi, { 9, 36, 18, 192 } }, { kSPCHSK8_Main_Cast_Context_IP38_Mike, { 3, 40, 20, 192 } } };

} // namespace Audio
} // namespace Sk8

static const char *sEngineNames[9] = { "C00_heavy01.abk", "C01_family01.abk", "C02_minivan01.abk", "C03_sports01.abk", "C04_taxi01.abk", "C05_truck01.abk", "C06_sports02.abk", "C07_family02.abk", "C08_family03.abk" };
static Sk8::Audio::eTrafficCarEngineSFX sTrafficCarEngineTypes[9] = { Sk8::Audio::eC00_heavy01, Sk8::Audio::eC01_family01, Sk8::Audio::eC02_minivan01, Sk8::Audio::eC03_sports01, Sk8::Audio::eC04_taxi01, Sk8::Audio::eC05_truck01, Sk8::Audio::eC06_sports02, Sk8::Audio::eC07_family02, Sk8::Audio::eC08_family03 };
static Sk8::Audio::eCrowdSFX sCrowdTypes[6] = { Sk8::Audio::eCrowdAmbience, Sk8::Audio::eCrowdCheers, Sk8::Audio::eCrowdOhhs, Sk8::Audio::eCrowdNegativeReax, Sk8::Audio::eCrowdApplause, Sk8::Audio::eCrowdAnticipation };
static const char *sSmallCrowdNames[6] = { "crowds_threes_a.abk", "crowds_fives_a.abk", "crowds_tens_a.abk" };
static const char *sLargeCrowdNames[6] = { "large_ambience.abk", "large_cheers.abk", "large_ohhs.abk", "large_negative_reax.abk", "large_applause.abk" };
static const char *sArenaCrowdNames[6] = { "arena_ambience.abk", "arena_cheers.abk", "arena_ohhs.abk", "arena_negative_reax.abk" };

namespace Sk8 {
namespace Audio {

#line 60
static cVarBoolRef kOllieLandDebugOut("Audio_Debug", "kOllieLandDebugOut", "Ollie Land Debug Output", false, NULL);
static cVarBoolRef kCollisionDebugOut("Audio_Debug_Collisions", "kCollisionDebugOut", "Collision Debug Output", false, NULL);
static cVarBoolRef kFootCatchDebugOut("Audio_Debug", "kFootCatchDebugOut", "Foot Catch Debug Output", false, NULL);
static cVarBoolRef kRollingSurfaceDebugOut("Audio_Debug", "kRollingSurfaceDebugOut", "Rolling Surface Debug Output", false, NULL);
static cVarBoolRef kSurfacePatternDebugOut("Audio_Debug", "kSurfacePatternDebugOut", "Surface Pattern Debug Output", false, NULL);
static cVarBoolRef kAmbienceDebugOut("Audio_Debug", "kAmbienceDebugOut", "Ambience Debug Output", false, NULL);

static cVarEnumRef kForceHeroRank("Audio_Speech", "kForceHeroRank", "Force Hero Progression Rank", -1, "Disabled, HeroUnknown, HeroAmature, HeroPro, HeroIcon", NULL);
static cVarEnumRef kForceAntiHeroRank("Audio_Speech", "kForceAntiHeroRank", "Force AntiHero Progression Rank", -1, "Disabled, AntiHeroUnknown, AntiHeroAmature, AntiHeroPro, AnitHeroIcon", NULL);
static cVarBoolRef kConditionedScoreOutput("Audio_Score", "kConditionedScoreOutput", "Conditioned score output", false, NULL);
static cVarBoolRef kForceCMSpeechInFreeSkate("Audio_Speech", "kForceCMSpeechInFreeSkate", "Force Cm Speech in Freeskate", false, NULL);


static cVarBoolRef kAllowLoadScreen("Audio_Debug", "kAllowLoadScreen", "Allow Load Screen", true, NULL);


static cVarBoolRef kShowHardnessSurface("Audio_Debug", "kShowHardnessSurface", "Show Hardness Mapping", false, NULL);

static cVarFloatRef kReverbTime("Audio_Debug", "kReverbTime", "Reverb Time", 0.0, 0.0, 5.0, NULL);


typedef SingletonHolder<MusicSystem, DynamicMemorySingletonTypeTraits<MusicSystem> > MusicSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8SpeechSystem> > Sk8SpeechSystemSingleton;
typedef SingletonHolder<MicrophoneMan, DynamicMemorySingletonTypeTraits<MicrophoneMan> > MicrophoneManSingleton;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorSingleton;
typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > GlobalAttributeCollectionSingleton;
typedef SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> > PauseManSingleton;
/**
  \brief Makes the audio system: the swap block and big file headers, the big files of the audio banks, the
         sound effect mapping and front end HUD attributes, the emitter system, the voice infos and the
         handlers of the audio messages.
*/
// 0x82903398
#line 214
AudioSystem::AudioSystem()
: sfxMapping(),
  mMaterialsAttrib(),
  mFEHUDAttrib(),
  mSpeechAttrib(),
  mCurrentChallenge(),
  mSimCrowdAttrib()
{
    mpDynamicMixerFile = NULL;
    mbPauseMenuLoaded = false;
    mCrowdsLoadStatus = eModuleStatus_NoHeader;
    mVehiclesLoadStatus = eModuleStatus_NoHeader;
    mCrowdType = eNoCrowd;
    pAnnouncerSFXObj = NULL;
    pCameraManSFXObj = NULL;
    pMasterSFXObj = NULL;
    pNISSFXObj = NULL;
    pPauseSFXObj = NULL;
    mCurrentSong = 0;
    mpUtility = NULL;
    mpEmitterSystem = NULL;
    mbInOwnTheSpot = false;
    mbPausedForMovie = false;
    mCurrentSceneType = Sk8::Scene::SCENE_TYPE_NONE;
    mFadeTime = 0.0f;
    mbStateManagerInitialized = eStateManagerState_NotInitialized;
    mpStartScreenLoop = NULL;
    mbFirstLoad = true;
    mpLoadScreenLoop = NULL;
    mLoadLoopStatus = eLoadLoopStatus_NotLoaded;
    mStatusBeforeFade = eLoadLoopStatus_NotLoaded;
    mAssetHandle = -1;
    mbLoadScreenData = false;
    mbUnloadAfterFade = true;
    mCurLoadLoop = eMenuSound_Load_Enter5;
    mCurrentMenu = eCurrentMenu_None;
    mbIncomingCall = false;
    mbInReplay = false;
    mbIgnoreNextLoadIntro = false;
    mContestId = 0;
    mbPlayArenaOnLoad = false;
    mbTryToFadeOutLoading = false;
    mbTryToFadeOutUnload = false;
    mbInFilmReplayChallenge = false;

    mpBigFileSwapBlock = new (kMemCategory_Audio, "BigFile_AEMS_SwapBlock", AUDIO_BUFFER_MEM_FLAGS) char[AUDIO_SWAP_BLOCK_SIZE];
    mpEnginesBigFileHdr = new (kMemCategory_Audio, "BigFile_EnginesHdr", AUDIO_BUFFER_MEM_FLAGS) char[AUDIO_BIG_HEADER_SIZE];
    mpCrowdsBigFileHdr = new (kMemCategory_Audio, "BigFile_CrowdsHdr", AUDIO_BUFFER_MEM_FLAGS) char[AUDIO_BIG_HEADER_SIZE];
    mpSplicerSkateboardBigFile = new (kMemCategory_Audio, "BigFile_Splicer", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/splicerskateboard.big", false);
    mpSplicerCollisionBigFile = new (kMemCategory_Audio, "BigFile_Splicer", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/splicercollision.big", false);
    mpSkateboardBigFile = new (kMemCategory_Audio, "BigFile_AEMS", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/skateboard.big", false);
    mpFEHUDBigFile = new (kMemCategory_Audio, "BigFile_AEMS", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/fe.big", false);
    mpVehicleBigFile = new (kMemCategory_Audio, "BigFile_AEMS", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/vehicle.big", false);
    mpCrowdsBigFile = new (kMemCategory_Audio, "BigFile_AEMS", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/crowds.big", false);
    mpGrainBigFile = new (kMemCategory_Audio, "BigFile_Grain", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/grains.big", false);
    mpPedestrianBigFile = new (kMemCategory_Audio, "BigFile_Pedestrian", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/pedestrian.big", false);
    mpEmittersBigFile = new (kMemCategory_Audio, "BigFile_Emitters", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/emitters.big", false);
    mpEmitters2BigFile = new (kMemCategory_Audio, "BigFile_Emitters2", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/emitters2.big", false);
    mpRollingBigFile = new (kMemCategory_Audio, "BigFile_Rolling", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/rolling.big", false);
    mpAmbienceBigFile = new (kMemCategory_Audio, "BigFile_Ambience", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/ambience.big", false);

    for (int state = 0; state < eMM_MAX_MAIN_MIXSTATES; ++state)
        mStateManagers[state] = NULL;

    sfxMapping.Change(AUDIO_COLLECTION_DEFAULT);
    mFEHUDAttrib.Change(AUDIO_COLLECTION_DEFAULT);

    // The emitter system swaps its banks through slots at the start of the swap block.
    mpEmitterSystem = new (kMemCategory_Audio, "EmitterSystem", EA::Allocator::MEM_PERM) EmitterSystem(mpBigFileSwapBlock, EMITTER_SWAP_SIZE, EMITTER_SWAP_SLOT_SIZE, EMITTER_SWAP_SLOTS);

    PedestrianVoiceInfo.Init();
    AnnouncerVoiceInfo.Init();
    CameraManVoiceInfo.Init();
    DefaultVoiceInfo.Init();
    NISVoiceInfo.Init();
    NISPhotographerVoiceInfo.Init();
    CellPhoneVoiceInfo.Init();
    NISProVoiceInfo.Init();

    mEOCTimer = 0.0f;
    mChallengeType = Sk8::Challenge::eChallengeTypes_Unknown;
    mIdleTime = 0.0f;
    mAbsenceTime = 0.0f;
    mJustFinishedChallenge = false;
    mAnnouncerMinScore = 0;
    mbIsPlayerProvidingInput = false;
    mScore = 0;
    mPreviousScore = 0;
    mPreviousLineScore = 0;
    mLineScore = 0;
    mCondScore = 0;
    mCondPrevScore = 0;
    mLastLineScoreChange = 0;
    mLastCondScoreChange = 0;
    mbIsOnlineGame = false;
    mGameMode = Sk8::BE::CommonBackEnd::GM_TotalModes;
    bUseDefaultVoiceInfo = false;
    bUseDebugVoiceInfo = false;
    mbIsChallengeKeySet = false;
    mbShouldSendSpeakingMsg = false;
    mHeroProgressionRank = Sk8::BE::ProfileBackEnd::eProgressionRank_Unknown;
    mAntiHeroProgressionRank = Sk8::BE::ProfileBackEnd::eProgressionRank_Unknown;

    mPlayMenuSoundMsgHandle = AudioEventBroadcaster.AddHandler(this, &AudioSystem::PlayMenuSoundMsg, 0);
    mPlayMissionSpeechMsgHandle = AudioEventBroadcaster.AddHandler(this, &AudioSystem::PlayMissionSpeechMsg, 0);
    mPlayMissionSFXMsgHandle = AudioEventBroadcaster.AddHandler(this, &AudioSystem::PlayMissionSFXMsg, 0);
    mTriggerMissionMusicMsgHandle = AudioEventBroadcaster.AddHandler(this, &AudioSystem::TriggerMissionMusicMsg, 0);
    mPlayShopTalkSpeechMsgHandle = AudioEventBroadcaster.AddHandler(this, &AudioSystem::PlayShopTalkSpeechMsg, 0);
    mStopSpeechByChannelMsgHandle = AudioEventBroadcaster.AddHandler(this, &AudioSystem::StopSpeechByChannelMsg, 0);
    mIsCameramanSpeakingMsgHandle = AudioEventBroadcaster.AddHandler(this, &AudioSystem::MissionIsCameramanSpeakingMsg, 0);
    mMissionKeyChangeMsgHandle = AudioEventBroadcaster.AddHandler(this, &AudioSystem::AudioMissionKeyChangedMsg, 0);
    mFilmReplayMsgHandle = AudioEventBroadcaster.AddHandler(this, &AudioSystem::AudioFilmReplayFinishedMsg, 0);
}

/**
  \brief Unloads the speech, the pause menu banks, the emitter system, the state managers, the Csis event
         system, the vehicles and crowds, and frees the big files.
*/
// 0x82904FC8
#line 297
AudioSystem::~AudioSystem()
{
    Sk8SpeechSystemSingleton::Get().UnLoadAllSpeech();
    Sk8SpeechSystemSingleton::Get().Shutdown();

    if (mbPauseMenuLoaded)
    {
        AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_PauseMenu);
        AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_LoadingScreenQuick);
    }

    delete mpEmitterSystem;

    Shutdown();
    RestoreCsis();
    UnloadVehicleData();
    UnloadCrowdData();

    delete mpBigFileSwapBlock;
    delete mpSplicerSkateboardBigFile;
    delete mpSplicerCollisionBigFile;
    delete mpSkateboardBigFile;
    delete mpFEHUDBigFile;
    delete mpVehicleBigFile;
    delete mpCrowdsBigFile;
    delete mpGrainBigFile;
    delete mpPedestrianBigFile;
    delete mpEmittersBigFile;
    delete mpEmitters2BigFile;
    delete mpRollingBigFile;
    delete mpAmbienceBigFile;
}

/**
  \brief Sets the audio system up: the Csis event system, the sound effect, state and state manager
         registrations, the state managers, the dynamic mixer and its street mix map, the speech system and
         its banks, and the speech attributes.
*/
// 0x828F5678
#line 334
void AudioSystem::Initialize()
{
    LoadCsisEventSystem();
    RegisterSFX();
    RegisterStates();
    RegisterStateManagers();

    for (eMAINMAPSTATES state = eMM_MAIN; state < eMM_MAX_MAIN_MIXSTATES; state = static_cast<eMAINMAPSTATES>(state + 1))
        mStateManagers[state] = CSTATEMGR_Base::CreateStateMan(state);

    mStateManagers[eMM_MAIN]->EnterGamePlay();

    Nicotine::IDynamicMixer::MAP_CREATE_PARAMS createparams;
    createparams.MixerAllocator = NULL;
    createparams.mPrintSelect = 0;
    createparams.NumMixStates = eMM_MAX_MAIN_MIXSTATES;
    createparams.MixerAllocator = &XAllocatorSingleton::Get().GetResourceAllocator(kMemCategory_Audio);
    CreateInstance(createparams);

    AudioCore &audioCore = AudioCoreSingleton::Get();
    // PC: the mix map is little-endian on disk (the converter swaps its words: port/converter/src/fmt_aud_misc.cpp).
    mpDynamicMixerFile = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad("data\\audio/MixMapSTREET.mxb", NULL, 1, 16, audioCore.GetAudioAllocator()));
    InitMap(reinterpret_cast<int *>(mpDynamicMixerFile));

    Sk8SpeechSystemSingleton::Get().Initialize();
    Sk8SpeechSystemSingleton::Get().LoadSpeech(eSpeechInstance_Characters, eSpeechChannel_Main_Cast, "maincast");
    Sk8SpeechSystemSingleton::Get().LoadSpeech(eSpeechInstance_Characters, eSpeechChannel_Living_World, "livingworld");
    Sk8SpeechSystemSingleton::Get().LoadSpeech(eSpeechInstance_Voices, eSpeechChannel_CameraMan, "cameraman");
    Sk8SpeechSystemSingleton::Get().LoadSpeech(eSpeechInstance_Voices, eSpeechChannel_Announcer, "announcer");

    mSpeechAttrib.Change(AUDIO_COLLECTION_DEFAULT);
}

/**
  \brief Entering the game world: loads the in-game banks and listens for the front end's music states.
*/
// 0x82900918
#line 379
void AudioSystem::EnterWorld()
{
    LoadInGameData();
    AddFEStateChangeListener();
}

/**
  \brief Listens (once) for the presentation's front end music state and film replay messages.
*/
// 0x828F87C0
#line 386
void AudioSystem::AddFEStateChangeListener()
{
    static bool sFEMsgHandlerInited;

    if (sFEMsgHandlerInited || Sk8::Presentation::Get() == NULL)
        return;

    Sk8::Events::Queues::ThreadSafeSinglePortBroadcaster &broadcaster = Sk8::Presentation::Get()->GetBroadcaster();
    mReceiveFEStateChangeMsgHandle = broadcaster.AddHandler(this, &AudioSystem::ReceiveFEStateChangeMsg, 0);
    sFEMsgHandlerInited = true;
    mEnterFilmReplayHandle = broadcaster.AddHandler(this, &AudioSystem::ReceiveEnterFilmReplayMsg, 0);
}

/**
  \brief A front end music state change: hands it to the music system and remembers the menu (pause,
         backpack) and the replay.
  \param msg  The message.
*/
// 0x828F5998
#line 403
void AudioSystem::ReceiveFEStateChangeMsg(const cMsgFEMusicStateChange &msg)
{
    static Sk8::FE::eFEMusicState sCurrentFEMusicState = Sk8::FE::eFEMusicState_Off;

    const char *sStateNames[] =
    {
        "MainMenu",
        "CAC",
        "SkateShopHero",
        "SkateShopAntiHero",
        "SkateShopAdidas",
        "Backpack",
        "PauseMenu",
        "InGame",
        "Replay",
        "FilmChallengeReplay",
        "Loading",
        "Leaderboard",
        "JackedOverlay",
        "Ignore",
        "Off",
    };

    const Sk8::FE::eFEMusicState state = msg.GetFEMusicState();
#line 427
    XCORE_PRINT("Audio", "[AUDIO] ReceiveFEStateChangeMsg %s (was %s)\n", sStateNames[state], sStateNames[sCurrentFEMusicState]);
    sCurrentFEMusicState = state;

    mbInReplay = false;
    if (state == Sk8::FE::eFEMusicState_Replay)
        mbInReplay = true;

    MusicSystemSingleton::Get().FrontEndTrigger(MusicSystem::FE_BEGIN, state);

    if (state == Sk8::FE::eFEMusicState_PauseMenu)
        mCurrentMenu = eCurrentMenu_Pause;
    else if (state == Sk8::FE::eFEMusicState_Backpack)
        mCurrentMenu = eCurrentMenu_Backpack;
    else
        mCurrentMenu = eCurrentMenu_None;
}

/**
  \brief Entering a film challenge replay: the music system plays the replay's music.
*/
// 0x828F5B58
#line 471
void AudioSystem::ReceiveEnterFilmReplayMsg(const cMsgEnterFilmReplay &msg)
{
    MusicSystemSingleton::Get().FrontEndTrigger(MusicSystem::FE_BEGIN, Sk8::FE::eFEMusicState_FilmChallengeReplay);
    mbInFilmReplayChallenge = true;
}

/**
  \brief Entering the front end: loads its banks and listens for its music states.
*/
// 0x82900960
#line 479
void AudioSystem::EnterFE()
{
    LoadFEData();
    AddFEStateChangeListener();
}

/**
  \brief Leaving the game world: unloads the in-game banks.
*/
// 0x829009A8
#line 485
void AudioSystem::ExitWorld()
{
    // The binary only fetches the music system here (whatever it called on it compiled to nothing).
    MusicSystemSingleton::Get();
    UnloadInGameData();
}

/**
  \brief Leaving the front end: ends its music and unloads its banks.
*/
// 0x828FF798
#line 492
void AudioSystem::ExitFE()
{
    MusicSystemSingleton::Get().FrontEndTrigger(MusicSystem::FE_END, Sk8::FE::eFEMusicState_Ignore);
    UnloadFEData();
}

/**
  \brief Entering game play: the state managers (but the main one) and the emitter system enter it, with a
         fresh mix map; when the state managers were only being unloaded they stay.
*/
// 0x828F5BF0
#line 498
void AudioSystem::EnterGamePlay()
{
    MicrophoneManSingleton::Instance();

    if (mbStateManagerInitialized == eStateManagerState_Unload)
    {
        mbStateManagerInitialized = eStateManagerState_Initialized;
        return;
    }

    for (int state = eMM_MAIN + 1; state < eMM_MAX_MAIN_MIXSTATES; ++state)
    {
        if (mStateManagers[state] != NULL)
            mStateManagers[state]->EnterGamePlay();
    }

    DestroyMap();
    InitMap(reinterpret_cast<int *>(mpDynamicMixerFile));
    mbStateManagerInitialized = eStateManagerState_Initialized;

    if (mpEmitterSystem != NULL)
        mpEmitterSystem->EnterGamePlay();
}

/**
  \brief The game's audio update: asset loads and unloads, messages, music, loading screen, speech; while the
         presentation has no time only the main state manager and the mix map run, else the cameras, the
         state managers (entering and leaving game play), the voice infos, the emitters, the crowds and
         vehicles waiting to load, presentation data, end of challenge and idle speech, the arena crowds and
         the loading loop fade.
  \param delta_time  Frame time in seconds.
*/
// 0x82904930
#line 524
void AudioSystem::Update(float delta_time)
{
    AudioAssetManagerSingleton::Get().Update();

    AudioEventBroadcaster.Dispatch();
    SendOutGoingMessages();
    MusicSystemSingleton::Get().Update();
    UpdateLoadScreen(delta_time);
    Sk8SpeechSystemSingleton::Get().Update(delta_time);

    if (Sk8::Presentation::Get()->GetDataSys().GetTimeController()->GetTickCount()._frame == AUDIO_NO_PRESENTATION_FRAME)
    {
        if (mbStateManagerInitialized == eStateManagerState_Initialized)
        {
            if (mStateManagers[eMM_MAIN] != NULL)
                mStateManagers[eMM_MAIN]->UpdateParams(delta_time);
            ProcessMixMap(delta_time);
            for (int state = 0; state < eMM_MAX_MAIN_MIXSTATES; ++state)
            {
                if (mStateManagers[state] != NULL)
                    mStateManagers[state]->ProcessUpdate();
            }
        }
        return;
    }

    MicrophoneManSingleton::Get().UpdateCameras(delta_time);

    if (mbStateManagerInitialized == eStateManagerState_Initialized)
    {
        for (int state = 0; state < eMM_MAX_MAIN_MIXSTATES; ++state)
        {
            if (mStateManagers[state] != NULL)
                mStateManagers[state]->UpdateParams(delta_time);
        }
        ProcessMixMap(delta_time);
        for (int state = 0; state < eMM_MAX_MAIN_MIXSTATES; ++state)
        {
            if (mStateManagers[state] != NULL)
                mStateManagers[state]->ProcessUpdate();
        }
    }
    else if (mbStateManagerInitialized == eStateManagerState_Unload)
    {
        if (mpEmitterSystem != NULL)
            mpEmitterSystem->ExitGamePlay();
        for (int state = eMM_MAIN + 1; state < eMM_MAX_MAIN_MIXSTATES; ++state)
        {
            if (mStateManagers[state] != NULL)
                mStateManagers[state]->ExitGamePlay();
        }
        DestroyMap();
        InitMap(reinterpret_cast<int *>(mpDynamicMixerFile));
        mbStateManagerInitialized = eStateManagerState_NotInitialized;
    }

    UpdateVoiceInfo();

    if (mpEmitterSystem != NULL)
        mpEmitterSystem->Update(delta_time);

    // Waits for the audio core's update to finish.
    AudioCore &audioCore = AudioCoreSingleton::Get();
    audioCore.GetSystemPointer()->Lock();
    audioCore.GetSystemPointer()->Unlock();

    if (mCrowdsLoadStatus == eModuleStatus_WaitingToLoad)
        LoadCrowdsData(mCrowdType);
    if (mVehiclesLoadStatus == eModuleStatus_WaitingToLoad)
        LoadVehiclesData(false);

    UpdatePresentationData(delta_time);
    UpdateEndOfChallengeTimer(delta_time);
    CheckForCMIdleSpeech(delta_time);

    // The arena crowds of a contest start once the crowds are loaded.
    if (mbPlayArenaOnLoad && GetCrowdsLoadStatus() == eModuleStatus_Loaded)
    {
        CSTATEMGR_Crowd *crowdStateManager = static_cast<CSTATEMGR_Crowd *>(mStateManagers[eMM_CROWD]);
        if (crowdStateManager != NULL)
            crowdStateManager->StartCrowds(eArenaCrowd, mContestId);
        mContestId = 0;
        mbPlayArenaOnLoad = false;
    }

    if (mbTryToFadeOutLoading)
    {
        const eLoadLoopStatus loadLoopStatus = mLoadLoopStatus;
        const bool unloadAfterFade = mbTryToFadeOutUnload;
        mbTryToFadeOutLoading = false;

        if (loadLoopStatus == eLoadLoopStatus_WaitingToLoad || loadLoopStatus == eLoadLoopStatus_Loading)
        {
            // Try again once the loop is loaded.
            mbTryToFadeOutLoading = true;
        }
        else if (mpLoadScreenLoop != NULL)
        {
            mStatusBeforeFade = loadLoopStatus;
            mbUnloadAfterFade = unloadAfterFade;
            mFadeTime = 0.0f;
            mLoadLoopStatus = eLoadLoopStatus_Fading;
        }
    }
}

/**
  \brief The front end's audio update: asset loads and unloads, music, messages, the main state manager and
         mix map (while the state managers are not in game play), emitters and the start and loading screen
         loops.
  \param delta_time  Frame time in seconds.
*/
// 0x82904430
#line 635
void AudioSystem::UpdateFE(float delta_time)
{
    AddFEStateChangeListener();

    AudioAssetManagerSingleton::Get().Update();

    MusicSystemSingleton::Get().Update();
    AudioEventBroadcaster.Dispatch();

    if (mbStateManagerInitialized != eStateManagerState_Initialized)
    {
        if (mStateManagers[eMM_MAIN] != NULL)
            mStateManagers[eMM_MAIN]->UpdateParams(delta_time);
        ProcessMixMap(delta_time);
        if (mStateManagers[eMM_MAIN] != NULL)
            mStateManagers[eMM_MAIN]->ProcessUpdate();
    }

    if (mpEmitterSystem != NULL)
        mpEmitterSystem->Update(0.0f);

    UpdateStartScreenLoop();
    UpdateLoadScreen(delta_time);
}

/**
  \brief The front end's simulation thread update: the music system's.
*/
// 0x828F5CB8
#line 664
void AudioSystem::UpdateFESimThread()
{
    MusicSystemSingleton::Get().UpdateSimThread();
}

/**
  \brief Leaving game play: the next update unloads the state managers.
*/
// 0x828BFDA8
#line 669
void AudioSystem::ExitGamePlay()
{
    mbStateManagerInitialized = eStateManagerState_Unload;
}

/**
  \brief Destroys the state managers and the mix map.
*/
// 0x828BFDB8
#line 674
void AudioSystem::Shutdown()
{
    for (int state = 0; state < eMM_MAX_MAIN_MIXSTATES; ++state)
    {
        if (mStateManagers[state] != NULL)
        {
            mStateManagers[state]->ExitGamePlay();
            delete mStateManagers[state];
            mStateManagers[state] = NULL;
        }
    }

    DestroyMap();
    delete[] mpDynamicMixerFile;
    mpDynamicMixerFile = NULL;
}


/**
  \brief Connects a dynamic mixer input/output to the sound object it drives: the SFX (or SFX controller) object
         of the state object of its state manager. Unconnected ones have their mix output turned off.
  \param pdmio  The mixer input/output.
  \return       Whether it was connected.
*/
// 0x828D74B8
#line 691
bool AudioSystem::ConnectDMixIO(Nicotine::DMixIO *pdmio)
{
    bool connected = false;

    const int stateID = pdmio->GetStateID();
    if (AudioSystemSingleton::Get().mStateManagers[stateID] != NULL)
    {
        const int sfxID = pdmio->GetSFX_ID();
        const int instance = pdmio->GetInstanceNum();
        CSTATE_Base *stateObj = AudioSystemSingleton::Get().mStateManagers[stateID]->GetStateObj(instance);
        if (stateObj != NULL)
        {
            SndBase *sound = pdmio->IsSFXObj() ? stateObj->GetSFXObject(sfxID) : stateObj->GetSFXCTLObject(sfxID);
            if (sound != NULL)
            {
                connected = true;
                sound->m_pDMixIO = pdmio;
            }
        }
    }

    if (!connected)
    {
        pdmio->TurnOffMixOutput();
        return false;
    }
    return true;
}

/**
  \brief The number of state objects of a state manager (the dynamic mixer's state count).
  \param nstate  The state (eMAINMAPSTATES).
  \return        Its state object count, 0 when it has no state manager.
*/
// 0x828D7638
#line 728
int AudioSystem::GetStateCount(int nstate)
{
    if (AudioSystemSingleton::Get().mStateManagers[nstate] != NULL)
        return AudioSystemSingleton::Get().mStateManagers[nstate]->GetStateObjCount();
    return 0;
}

/**
  \brief Loads and subscribes the Csis event systems (skateboard, front end, foley, emitters, rolling, traffic
         and crowds) and caches their class handles.
*/
// 0x828D76F8
#line 744
void AudioSystem::LoadCsisEventSystem()
{
    mSkateBoardCsisEventSystem = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad("SK8_AEMS_skateboard.csi", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator()));
#line 748
    XCORE_ASSERT(mSkateBoardCsisEventSystem);
    Csis::System::Subscribe(mSkateBoardCsisEventSystem);
    Csis::CacheHandlesSK8_AEMS_skateboard();

    mFEHUDCsisEventSystem = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad("SK8_AEMS_FE.csi", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator()));
#line 754
    XCORE_ASSERT(mFEHUDCsisEventSystem);
    Csis::System::Subscribe(mFEHUDCsisEventSystem);
    Csis::CacheHandlesSK8_AEMS_FE();

    mCsisPedestrianSystem = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad("SK8_AEMS_Foley.csi", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator()));
#line 760
    XCORE_ASSERT(mCsisPedestrianSystem);
    Csis::System::Subscribe(mCsisPedestrianSystem);
    Csis::CacheHandlesSK8_AEMS_Foley();

    mEmittersCsisEventSystem = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad("Sk8_Emitters_Project.csi", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator()));
#line 766
    XCORE_ASSERT(mEmittersCsisEventSystem);
    Csis::System::Subscribe(mEmittersCsisEventSystem);
    Csis::CacheHandlesSk8_Emitters_Project();

    mRollingCsisEventSystem = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad("SK8_AEMS_rolling.csi", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator()));
#line 772
    XCORE_ASSERT(mRollingCsisEventSystem);
    Csis::System::Subscribe(mRollingCsisEventSystem);
    Csis::CacheHandlesSK8_AEMS_rolling();

    mCsisTrafficEngineSystem = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad("AEMS_TRAFFIC.csi", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator()));
#line 778
    XCORE_ASSERT(mCsisTrafficEngineSystem);
    Csis::System::Subscribe(mCsisTrafficEngineSystem);
    Csis::CacheHandlesAEMS_TRAFFIC();

    mCsisCrowdSystem = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad("SK8_AEMS_Crowds.csi", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator()));
#line 784
    XCORE_ASSERT(mCsisCrowdSystem);
    Csis::System::Subscribe(mCsisCrowdSystem);
    Csis::CacheHandlesSK8_AEMS_Crowds();
}

/**
  \brief Frees the Csis event systems LoadCsisEventSystem loaded.
*/
// 0x828BFE68
#line 789
void AudioSystem::RestoreCsis()
{
    if (mSkateBoardCsisEventSystem != NULL)
    {
        delete[] mSkateBoardCsisEventSystem;
        mSkateBoardCsisEventSystem = NULL;
    }
    if (mFEHUDCsisEventSystem != NULL)
    {
        delete[] mFEHUDCsisEventSystem;
        mFEHUDCsisEventSystem = NULL;
    }
    if (mCsisTrafficEngineSystem != NULL)
    {
        delete[] mCsisTrafficEngineSystem;
        mCsisTrafficEngineSystem = NULL;
    }
    if (mCsisCrowdSystem != NULL)
    {
        delete[] mCsisCrowdSystem;
        mCsisCrowdSystem = NULL;
    }
    if (mCsisPedestrianSystem != NULL)
    {
        delete[] mCsisPedestrianSystem;
        mCsisPedestrianSystem = NULL;
    }
    if (mEmittersCsisEventSystem != NULL)
    {
        delete[] mEmittersCsisEventSystem;
        mEmittersCsisEventSystem = NULL;
    }
    if (mRollingCsisEventSystem != NULL)
    {
        delete[] mRollingCsisEventSystem;
        mRollingCsisEventSystem = NULL;
    }
}

/// The SFX objects of the main state (eMM_MAIN) the audio system keeps (SetSFXObject's type).
enum
{
    kMainSFXObject_Announcer = 1,
    kMainSFXObject_Music = 2,
    kMainSFXObject_Master = 3,
    kMainSFXObject_CameraMan = 4,
    kMainSFXObject_NIS = 7,
    kMainSFXObject_Pause = 8
};

/**
  \brief Registers (or, with NULL, clears) one of the SFX objects of the main state the audio system and the
         music system talk to.
  \param pSFXObj  The SFX object, or NULL.
  \param state    Its state; only eMM_MAIN objects are kept.
  \param type     Which object it is (kMainSFXObject_*).
*/
// 0x828D7CA8
#line 846
void AudioSystem::SetSFXObject(SFXObjBase *pSFXObj, eMAINMAPSTATES state, int type)
{
    if (state != eMM_MAIN)
        return;

    switch (type)
    {
        case kMainSFXObject_Announcer:
            if (pSFXObj != NULL)
                pAnnouncerSFXObj = static_cast<SFXObj_Announcer *>(pSFXObj);
            else
                pAnnouncerSFXObj = NULL;
            break;

        case kMainSFXObject_Music:
            if (pSFXObj != NULL)
                MusicSystemSingleton::Get().SetSFXObj(static_cast<SFXObj_Music *>(pSFXObj));
            else
                MusicSystemSingleton::Get().SetSFXObj(NULL);
            break;

        case kMainSFXObject_Master:
            if (pSFXObj != NULL)
                pMasterSFXObj = static_cast<SFXObj_Master *>(pSFXObj);
            else
                pMasterSFXObj = NULL;
            break;

        case kMainSFXObject_CameraMan:
            if (pSFXObj != NULL)
                pCameraManSFXObj = static_cast<SFXObj_CameraMan *>(pSFXObj);
            else
                pCameraManSFXObj = NULL;
            break;

        case kMainSFXObject_NIS:
            if (pSFXObj != NULL)
                pNISSFXObj = static_cast<SFXObj_NIS *>(pSFXObj);
            else
                pNISSFXObj = NULL;
            break;

        case kMainSFXObject_Pause:
            if (pSFXObj != NULL)
                pPauseSFXObj = static_cast<SFXObj_Pause *>(pSFXObj);
            else
                pPauseSFXObj = NULL;
            break;

        default:
            break;
    }
}

/**
  \brief The character ID in a speech sample name: NIS samples start with it ("12_..."), other samples carry it
         after the first underscore ("xx_12...").
  \param ptr    The sample name.
  \param isNIS  Set when the name is an NIS sample's.
  \return       The character ID, -1 when the name has none.
*/
// 0x828BFF58
#line 937
int AudioSystem::GetCharacterIdFromEventName(const char *ptr, bool &isNIS)
{
    isNIS = false;
    if (ptr == NULL)
        return -1;

    char nisstr[3];
    nisstr[0] = ptr[0];
    nisstr[1] = ptr[1];
    nisstr[2] = '\0';
    if (nisstr[0] > '/' && nisstr[0] < ':' && nisstr[1] > '/' && nisstr[1] < ':')   // two digits
    {
        const int nisCharacterId = rw::core::stdc::ConvertAToI(nisstr);
        if (nisCharacterId >= 1 && nisCharacterId <= 99)
        {
            isNIS = true;
            return nisCharacterId;
        }
    }

    const char *underscore = rw::core::stdc::FindFirstCharInString(ptr, '_');
    if (underscore == NULL)
        return -1;

    char idstr[3];
    idstr[0] = underscore[1];
    idstr[1] = underscore[2];
    idstr[2] = '\0';
    const int characterId = rw::core::stdc::ConvertAToI(idstr);
    if (characterId < 1 || characterId > 98)
        return -1;
    return characterId;
}

/**
  \brief Binary search of the main cast character map (sorted by character) for a character.
  \param id  The character.
  \return    Its MC_Character_Map index, -1 when it is not there.
*/
// 0x828C0068
#line 986
int AudioSystem::FindMCSpeechIndex(eMCSpeechCharacter id) const
{
    int low = 0;
    int high = mSpeechAttrib.Num_MC_Character_Map() - 1;
    while (low <= high)
    {
        const int middle = (low + high) / 2;
        if (id > mSpeechAttrib.MC_Character_Map(middle).Character)
            low = middle + 1;
        else if (id < mSpeechAttrib.MC_Character_Map(middle).Character)
            high = middle - 1;
        else
            return middle;
    }
    return -1;
}

/**
  \brief Binary search of the living world character map (sorted by character) for a character.
  \param id  The character.
  \return    Its LW_Character_Map index, -1 when it is not there.
*/
// 0x828C01B0
#line 1013
int AudioSystem::FindLWSpeechIndex(eLWSpeechCharacter id) const
{
    int low = 0;
    int high = mSpeechAttrib.Num_LW_Character_Map() - 1;
    while (low <= high)
    {
        const int middle = (low + high) / 2;
        if (id > mSpeechAttrib.LW_Character_Map(middle).Character)
            low = middle + 1;
        else if (id < mSpeechAttrib.LW_Character_Map(middle).Character)
            high = middle - 1;
        else
            return middle;
    }
    return -1;
}

/**
  \brief The splicer grunt of a main cast character.
  \param context  The character (speech context).
  \return         Its Char_SplicerGruntIndex in the main cast character map, 0 when it is not there.
*/
// 0x828C02F8
#line 1041
int AudioSystem::GetMainCastGruntIndex(SPCHSK8Type_Main_Cast_Context context) const
{
    const int count = mSpeechAttrib.Num_MC_Character_Map();
    for (int index = 0; index < count; ++index)
    {
        if (mSpeechAttrib.MC_Character_Map(index).Mapping.Char_Type == context)
            return mSpeechAttrib.MC_Character_Map(index).Mapping.Char_SplicerGruntIndex;
    }
    return 0;
}

/**
  \brief The splicer grunt of a living world character type.
  \param context  The character type (speech context).
  \return         Its Char_SplicerGruntIndex in the living world character map, 0 when it is not there.
*/
// 0x828C0410
#line 1055
int AudioSystem::GetLivingWorldGruntIndex(SPCHLWType_CharType_Context context) const
{
    const int count = mSpeechAttrib.Num_LW_Character_Map();
    for (int index = 0; index < count; ++index)
    {
        if (mSpeechAttrib.LW_Character_Map(index).Mapping.Char_Type == context)
            return mSpeechAttrib.LW_Character_Map(index).Mapping.Char_SplicerGruntIndex;
    }
    return 0;
}

/**
  \brief The pro the player plays S.K.A.T.E. against.
  \return  The speaking character of the challenge's win speech in a S.K.A.T.E. challenge, else
           kSPCHSK8_Invalid_Main_Cast_Context.
*/
// 0x828C0528
#line 1069
SPCHSK8Type_Main_Cast_Context AudioSystem::GetCurrentSkateCompetitor()
{
    SPCHSK8Type_Main_Cast_Context competitor = kSPCHSK8_Invalid_Main_Cast_Context;
    if (mChallengeType == Sk8::Challenge::eChallengeTypes_SKATE)
        competitor = static_cast<SPCHSK8Type_Main_Cast_Context>(mCurrentChallenge.ChallengeWinSpeech().context);
    return competitor;
}

/**
  \brief The voice (volume, pan, pitch, filters) a speech sample plays with, by speech channel: the debug voice
         when asked for, else the main cast voice from the player state (NIS voices for NIS samples), the
         living world voice from the pedestrian state, the camera man or the announcer; an incoming call plays
         on the cell phone voice.
  \param channel    The speech channel (eSpeechChannels).
  \param eventId    The speech event.
  \param pFilename  The sample name.
  \param extraInfo  Set to the living world character type of the sample, -1 when none.
  \return           The voice, NULL when there is none.
*/
// 0x828D7EF8
#line 1090
VoiceInfo *AudioSystem::GetVoiceInfo(int channel, unsigned short eventId, char *pFilename, int &extraInfo)
{
    extraInfo = -1;
    VoiceInfo *voiceInfo = NULL;

    if (bUseDebugVoiceInfo)
    {
        bUseDebugVoiceInfo = false;
        return &DebugVoiceInfo;
    }

    switch (channel)
    {
        case eSpeechChannel_Main_Cast:
            if (bUseDefaultVoiceInfo)
            {
                // The next main cast sample is a pro's voice over.
                bUseDefaultVoiceInfo = false;
                voiceInfo = &NISProVoiceInfo;
                Sk8SpeechSystemSingleton::Get().SetIsProVoPlaying(true);
            }
            else
            {
                bool isnis = false;
                const int characterId = GetCharacterIdFromEventName(pFilename, isnis);
                if (characterId >= 1 && characterId <= 99)
                {
                    const int index = FindMCSpeechIndex(static_cast<eMCSpeechCharacter>(characterId));
                    if (index >= 0)
                    {
                        const SPCHSK8Type_Main_Cast_Context charType = GetMCCharType(index);
                        const SPCHSK8Type_Char_ID_Context charId = GetMCCharID(index);
                        CSTATEMGR_Player *playerStateManager = static_cast<CSTATEMGR_Player *>(AudioSystemSingleton::Get().mStateManagers[eMM_PLAYER]);
                        if (playerStateManager != NULL)
                            voiceInfo = playerStateManager->GetPlayerVoiceInfoFromState(static_cast<SPCHType_SK8_EventID>(eventId), charType, charId, Sk8SpeechSystemSingleton::Get().mSpeakingSkater);

                        if (voiceInfo == NULL)
                        {
                            if (isnis)
                            {
                                if (charType == kSPCHSK8_Main_Cast_Context_IP38_Mike || charType == kSPCHSK8_Main_Cast_Context_IP39_Photg1)
                                    voiceInfo = &NISPhotographerVoiceInfo;
                                else
                                    voiceInfo = &DefaultVoiceInfo;
                            }
                            else
                            {
#line 1157
                                XCORE_PRINT("AudioSpeech", "[AUDIOSPEECH] Failed to attach speechsample to a voice: %s\n", pFilename);
                            }
                        }
                    }
                    else if (isnis)
                    {
                        voiceInfo = &NISVoiceInfo;
                    }
                }
                else
                {
#line 1168
                    XCORE_PRINT("AudioSpeech", "[AUDIOSPEECH] Invalid MC Speech ID: %s\n", pFilename);
                }
            }
            break;

        case eSpeechChannel_Living_World:
            if (bUseDefaultVoiceInfo)
            {
                voiceInfo = &NISPhotographerVoiceInfo;
                bUseDefaultVoiceInfo = false;
            }
            else
            {
                bool whocares;
                const int characterId = GetCharacterIdFromEventName(pFilename, whocares);
                const int lastLWIndex = mSpeechAttrib.Num_LW_Character_Map() - 1;
                if (characterId >= mSpeechAttrib.LW_Character_Map(0).Mapping.Char_ValueFromSED
                    && characterId <= mSpeechAttrib.LW_Character_Map(lastLWIndex).Mapping.Char_ValueFromSED)
                {
                    const int index = FindLWSpeechIndex(static_cast<eLWSpeechCharacter>(characterId));
                    if (index >= 0)
                    {
                        const SPCHLWType_CharType_Context charType = mSpeechAttrib.LW_Character_Map(index).Mapping.Char_Type;
                        const SPCHLWType_Char_ID_Context charId = mSpeechAttrib.LW_Character_Map(index).Mapping.Char_ID;
                        extraInfo = charType;
                        CSTATEMGR_Pedestrian *pedestrianStateManager = static_cast<CSTATEMGR_Pedestrian *>(AudioSystemSingleton::Get().mStateManagers[eMM_PEDESTRIAN]);
                        if (pedestrianStateManager != NULL)
                            voiceInfo = Sk8SpeechSystemSingleton::Get().GetPedestrianVoiceInfo(static_cast<SPCHType_LW_EventID>(eventId), charType, charId, pedestrianStateManager, kSPCHLW_Invalid_Pro_ID_);
                    }
                }
                // A pro talking among the pedestrians (a crowd voice). The range check reads the main cast map
                // with the living world map's last index: binary bug, kept.
                else if (characterId >= mSpeechAttrib.MC_Character_Map(0).Mapping.Char_ValueFromSED
                         && characterId <= mSpeechAttrib.MC_Character_Map(lastLWIndex).Mapping.Char_ValueFromSED)
                {
                    const int index = FindMCSpeechIndex(static_cast<eMCSpeechCharacter>(characterId));
                    if (index >= 0)
                    {
                        extraInfo = kSPCHLW_CharType_Context_Crowd;
                        const SPCHLWType_Pro_ID_ proId = static_cast<SPCHLWType_Pro_ID_>(mSpeechAttrib.MC_Character_Map(index).Mapping.Char_Type);
                        CSTATEMGR_Pedestrian *pedestrianStateManager = static_cast<CSTATEMGR_Pedestrian *>(AudioSystemSingleton::Get().mStateManagers[eMM_PEDESTRIAN]);
                        if (pedestrianStateManager != NULL)
                            voiceInfo = Sk8SpeechSystemSingleton::Get().GetPedestrianVoiceInfo(static_cast<SPCHType_LW_EventID>(eventId), kSPCHLW_CharType_Context_Crowd, kSPCHLW_Invalid_Char_ID_Context, pedestrianStateManager, proId);
                    }
                }
                else
                {
#line 1241
                    XCORE_PRINT("Audio", "[AUDIOSPEECH] Invalid LW Speech Sample Name: %s\n", pFilename);
                }
            }
            break;

        case eSpeechChannel_CameraMan:
            if (bUseDefaultVoiceInfo)
            {
                voiceInfo = &DefaultVoiceInfo;
                bUseDefaultVoiceInfo = false;
            }
            else
            {
                voiceInfo = &CameraManVoiceInfo;
            }
            break;

        case eSpeechChannel_Announcer:
            voiceInfo = &AnnouncerVoiceInfo;
            break;

        default:
            break;
    }

    if (mbIncomingCall)
    {
        voiceInfo = &CellPhoneVoiceInfo;
        mbIncomingCall = false;
    }
    return voiceInfo;
}

/// Voice settings of the fixed voices: unchanged pitch, no low-pass filtering, full volume.
#define VOICE_PITCH_NORMAL 4096
#define VOICE_LOWPASS_OPEN 25000
#define VOICE_VOLUME_FULL 0x7FFF

/**
  \brief Copies the announcer's, camera man's and NIS object's mix (volume, pan, pitch, filters) into their
         voices, and resets the debug voice.
*/
// 0x828C05A8
#line 1279
void AudioSystem::UpdateVoiceInfo()
{
    if (pAnnouncerSFXObj != NULL)
    {
        AnnouncerVoiceInfo.azimuth = pAnnouncerSFXObj->GetAzimuth();
        AnnouncerVoiceInfo.pitch = pAnnouncerSFXObj->GetPitch();
        AnnouncerVoiceInfo.vol = pAnnouncerSFXObj->GetVol();
        AnnouncerVoiceInfo.highPass = pAnnouncerSFXObj->GetHighPass();
        AnnouncerVoiceInfo.lowPass = pAnnouncerSFXObj->GetLowPass();
        AnnouncerVoiceInfo.wetVol = pAnnouncerSFXObj->GetWetVol();
    }

    if (pCameraManSFXObj != NULL)
    {
        CameraManVoiceInfo.azimuth = pCameraManSFXObj->GetAzimuth();
        CameraManVoiceInfo.pitch = pCameraManSFXObj->GetPitch();
        CameraManVoiceInfo.vol = pCameraManSFXObj->GetVol();
        CameraManVoiceInfo.highPass = pCameraManSFXObj->GetHighPass();
        CameraManVoiceInfo.lowPass = pCameraManSFXObj->GetLowPass();
        CameraManVoiceInfo.wetVol = pCameraManSFXObj->GetWetVol();
    }

    if (pNISSFXObj != NULL)
    {
        DefaultVoiceInfo.azimuth = 0;
        DefaultVoiceInfo.pitch = pNISSFXObj->GetScriptedSpeechPitch();
        DefaultVoiceInfo.vol = pNISSFXObj->GetScriptedSpeechVol();
        DefaultVoiceInfo.highPass = 0;
        DefaultVoiceInfo.lowPass = VOICE_LOWPASS_OPEN;
        DefaultVoiceInfo.wetVol = 0;

        NISVoiceInfo.azimuth = 0;
        NISVoiceInfo.pitch = VOICE_PITCH_NORMAL;
        NISVoiceInfo.vol = pNISSFXObj->GetNISVol();
        NISVoiceInfo.highPass = 0;
        NISVoiceInfo.lowPass = VOICE_LOWPASS_OPEN;
        NISVoiceInfo.wetVol = 0;

        NISPhotographerVoiceInfo.azimuth = 0;
        NISPhotographerVoiceInfo.pitch = pNISSFXObj->GetScriptedSpeechPitch();
        NISPhotographerVoiceInfo.vol = pNISSFXObj->GetNISPhotographerVol();
        NISPhotographerVoiceInfo.highPass = 0;
        NISPhotographerVoiceInfo.lowPass = VOICE_LOWPASS_OPEN;
        NISPhotographerVoiceInfo.wetVol = 0;

        CellPhoneVoiceInfo.azimuth = 0;
        CellPhoneVoiceInfo.pitch = pNISSFXObj->GetScriptedSpeechPitch();
        CellPhoneVoiceInfo.vol = pNISSFXObj->GetCellPhoneVol();
        CellPhoneVoiceInfo.highPass = 0;
        CellPhoneVoiceInfo.lowPass = VOICE_LOWPASS_OPEN;
        CellPhoneVoiceInfo.wetVol = 0;

        NISProVoiceInfo.azimuth = 0;
        NISProVoiceInfo.pitch = pNISSFXObj->GetScriptedSpeechPitch();
        NISProVoiceInfo.vol = pNISSFXObj->GetNISProVol();
        NISProVoiceInfo.highPass = 0;
        NISProVoiceInfo.lowPass = VOICE_LOWPASS_OPEN;
        NISProVoiceInfo.wetVol = 0;
    }

    DebugVoiceInfo.azimuth = 0;
    DebugVoiceInfo.pitch = VOICE_PITCH_NORMAL;
    DebugVoiceInfo.highPass = 0;
    DebugVoiceInfo.lowPass = VOICE_LOWPASS_OPEN;
    DebugVoiceInfo.vol = VOICE_VOLUME_FULL;
}


/**
  \brief Loads the collision splice banks (board, rails, body falls, cement, wood, plastic, glass, misc, foliage).
*/
// 0x828FBE88
#line 1353
void AudioSystem::LoadCollisionData()
{
    AudioAssetManagerSingleton::Get().SyncLoad("Skate_Cement.bnk", eBankID_System, kSystemAsset_Cement, eAssetType_SplicerData, SPLICE_TYPE_CONCRETE);
    AudioAssetManagerSingleton::Get().SyncLoad("Skate_Collisions_bodyfalls.bnk", eBankID_System, kSystemAsset_CollisionsBodyfalls, eAssetType_SplicerData, SPLICE_TYPE_BODYFALLS);
    AudioAssetManagerSingleton::Get().SyncLoad("Skate_Collisions_SkateBoard.bnk", eBankID_System, kSystemAsset_CollisionsSkateBoard, eAssetType_SplicerData, SPLICE_TYPE_BOARDHITS);
    AudioAssetManagerSingleton::Get().SyncLoad("Skate_Collisions_Wood.bnk", eBankID_System, kSystemAsset_CollisionsWood, eAssetType_SplicerData, SPLICE_TYPE_WOOD);
    AudioAssetManagerSingleton::Get().SyncLoad("Skate_Collision_Foliage.bnk", eBankID_System, kSystemAsset_CollisionFoliage, eAssetType_SplicerData, SPLICE_TYPE_FOLIAGE);
    AudioAssetManagerSingleton::Get().SyncLoad("Skate_Collision_Glass.bnk", eBankID_System, kSystemAsset_CollisionGlass, eAssetType_SplicerData, SPLICE_TYPE_GLASS);
    AudioAssetManagerSingleton::Get().SyncLoad("Skate_Collision_Metal_Rails.bnk", eBankID_System, kSystemAsset_CollisionMetalRails, eAssetType_SplicerData, SPLICE_TYPE_METALRAILHITS);
    AudioAssetManagerSingleton::Get().SyncLoad("Skate_Collision_Misc.bnk", eBankID_System, kSystemAsset_CollisionMisc, eAssetType_SplicerData, SPLICE_TYPE_MISC);
    AudioAssetManagerSingleton::Get().SyncLoad("Skate_Collision_Plastic.bnk", eBankID_System, kSystemAsset_CollisionPlastic, eAssetType_SplicerData, SPLICE_TYPE_PLASTIC);
}

/**
  \brief Unloads the collision splice banks.
*/
// 0x828FD940
#line 1383
void AudioSystem::UnloadCollisionData()
{
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_CollisionsSkateBoard);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_CollisionMetalRails);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_CollisionsBodyfalls);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_Cement);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_CollisionsWood);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_CollisionPlastic);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_CollisionGlass);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_CollisionMisc);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_CollisionFoliage);
}

/**
  \brief Plays a collision: hands its description to a free state of the collision state manager (the state
         owns it from then on).
  \param material1  The material of the first object.
  \param material2  The material of the second object.
  \param severity1  How hard the first object hit.
  \param severity2  How hard the second object hit.
  \param position   Where.
  \param volume1    Volume of the first object's sound.
  \param volume2    Volume of the second object's sound.
*/
// 0x828CD950
#line 1396
void AudioSystem::PlayCollisionSound(eAudioMaterialTypes material1, eAudioMaterialTypes material2, eCollisionLevel severity1, eCollisionLevel severity2, rw::math::vpu::Vector3 position, int volume1, int volume2)
{
    tCollisionInfo *collisionInfo = new (kMemCategory_Audio, "tCollisionInfo", EA::Allocator::MEM_PERM) tCollisionInfo;
    collisionInfo->material1 = material1;
    collisionInfo->material2 = material2;
    collisionInfo->severity1 = severity1;
    collisionInfo->severity2 = severity2;
    collisionInfo->position = position;
    collisionInfo->volume1 = volume1;
    collisionInfo->volume2 = volume2;

    if (mStateManagers[eMM_COLLISION] != NULL)
    {
        CSTATE_Base *state = mStateManagers[eMM_COLLISION]->GetFreeState(collisionInfo);
        if (state != NULL)
            state->Attach(collisionInfo);
        else
            delete collisionInfo;
    }
}

/**
  \brief Loads the emitters' utility bank.
*/
// 0x828FC168
#line 1430
void AudioSystem::LoadEmitterData()
{
    AudioAssetManagerSingleton::Get().SyncLoad("emitter_utility.abk", eBankID_System, kSystemAsset_EmitterUtility, eAssetType_AEMSBank, 0);
}

/**
  \brief Unloads the emitters' utility bank.
*/
// 0x828FDBC0
#line 1436
void AudioSystem::UnloadEmitterData()
{
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_EmitterUtility);
}

/// The debug console switches of the skateboard sounds.
// 0x828C0778
#line 1448
bool AudioSystem::GetOllieLandDebugOutput()
{
    return kOllieLandDebugOut;
}

// 0x828C0798
#line 1453
bool AudioSystem::GetCollisionDebugOutput()
{
    return kCollisionDebugOut;
}

// 0x828C07B8
#line 1458
bool AudioSystem::GetFootCatchDebugOutput()
{
    return kFootCatchDebugOut;
}

// 0x828C07D8
#line 1463
bool AudioSystem::GetRollingSurfaceDebugOutput()
{
    return kRollingSurfaceDebugOut;
}

// 0x828C07F8
#line 1468
bool AudioSystem::GetSurfacePatternDebugOutput()
{
    return kSurfacePatternDebugOut;
}

// 0x828C0818
#line 1473
bool AudioSystem::GetAmbienceDebugOutput()
{
    return kAmbienceDebugOut;
}

/// One case of GetSplicerInfo: the material's splice index from its aud_materials entry (by the hardness and
/// level), its volume clamped to [0, 0x7FFF] and its pitch.
#define AUDIO_MATERIAL_SPLICER_INFO(material, info) \
    case material: \
        index = GetSplicerIndex(mMaterialsAttrib.info(), hardness, level); \
        volume = mMaterialsAttrib.info().Volume; \
        if (volume < 0) \
            volume = 0; \
        else if (volume > 0x7FFF) \
            volume = 0x7FFF; \
        pitch = mMaterialsAttrib.info().Pitch; \
        break;

/**
  \brief The collision splice a material plays: its splice type, and from its aud_materials entry the splice
         index (by the hardness of the other material and the collision level), volume and pitch.
  \param material       The material.
  \param otherMaterial  The material it hit (its hardness picks the samples), eAudioMaterialType_Max when none.
  \param level          The collision level.
  \param splice     Set to the material's splice type.
  \param index    Set to the splice index, -1 when the material has no splice.
  \param pitch          Set to the pitch.
  \param volume         Set to the volume.
*/
// 0x828E8B98
#line 1485
void AudioSystem::GetSplicerInfo(eAudioMaterialTypes material, eAudioMaterialTypes otherMaterial, eCollisionLevel level, SPLICE_TYPE &splice, int &index, int &pitch, int &volume)
{
    XCORE_ASSERT(material != eAudioMaterialType_Max);

    splice = mAudioSurfaceMapping[material].splice;
    if (splice == SPLICE_TYPE_UNKNOWN)
    {
        index = -1;
        return;
    }

    eMaterialHardness hardness = eMaterialHardness_Soft;
    if (!mAudioSurfaceMapping[material].onlySoft && otherMaterial != eAudioMaterialType_Max)
        hardness = AudioSystemSingleton::Get().GetAdjustedHardness(otherMaterial);
    // Debug console override of the hardness of the world's materials (not the skater's).
    if (material < eAudioMaterialType_Board && kUseDebugImpactorHardness)
        hardness = static_cast<eMaterialHardness>(static_cast<int>(kDebugImpactorHardness));
    if (mAudioSurfaceMapping[material].onlyLow)
        level = eCollisionLevel_L1;

    mMaterialsAttrib.Change(mAudioSurfaceMapping[material].key);

    switch (material)
    {
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Asphalt_Smooth, curb)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Asphalt_Rough, curb)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Concrete_Polished, curb)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Concrete_Rough, curb)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Concrete_Aggregate, curb)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Wood_Ramp, wd2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Plywood, wd2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Dirt, dirt)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal, board)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Grass, grass)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Solid_Round_1, msr1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Solid_Round_1_Up, msr1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Solid_Round_2, msr2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Solid_Square_1, mss1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Solid_Square_2, mss2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Round_1, mhr1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Round_1_Dead, mhr1_dead)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Round_1_Dn, mhr1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Round_2, mhr2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Round_2_Dead, mhr2_dead)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Round_2_Dn, mhr2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Round_3, mhr3)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Round_4, mhr4)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Square_1, mhs1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Square_2, mhs2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Square_3, mhs3)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Square_3_Dead, mhs3_dead)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_Square_4, mhs4)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_1, mh1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Hollow_2, mh2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Sheet, shm)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Complex_1, cm1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Complex_2, cm2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Complex_3, cm3)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Complex_4, cm1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Complex_5, cm1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Complex_6, cm6)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Complex_7, cm7)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Complex_8, cm8)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Complex_Debris, cmd)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Wood_1, wd1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Wood_1_Up, wd1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Wood_2, wd2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Wood_3, wd3)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Wood_3_Up, wd3)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Wood_4, wd4)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Plastic_1, plastic1)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Plastic_2, plastic2)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Plastic_3, plastic3)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Plastic_4, plastic4)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Glass_Thick_Large, largeglass)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Glass_Thin_Small, smallglass)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Concrete_Curb, curb)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Concrete_Bench, concrete)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Leaves, leaves)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Bush, bush)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Pottery, pottery)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Paper, paper)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Cardboard, cardboard)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Garbage_Bag, garbage)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Garbage_Spill, garbageloose)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Bottle, pottery)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Tile_Ceramic, concrete)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Marble_or_Slate, concrete)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Brick_Smooth, curb)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Brick_Course, curb)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Manhole_Metal, mhr2_dead)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Grate_Sewer, mhr2_dead)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Metal_Grate_Planter, mhr2_dead)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Board, board)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Truck, truck)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Head, head)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Torso, torso)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Leg, leg)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Arm, arm)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Foot, foot)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Skin, skin)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Denim, denim)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_Cotton, cotton)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_BoneCrack, bonecrack)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_BoneSnap, bonesnap)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_FaceHit, facehit)
        AUDIO_MATERIAL_SPLICER_INFO(eAudioMaterialType_GroinHit, groinhit)
        default:
#line 1530
            XCORE_ASSERT(0);
            break;
    }
}

#undef AUDIO_MATERIAL_SPLICER_INFO

/**
  \brief Picks a random splice of a material's collision layer. The splices of the layers follow one another
         from SoftL1Index on, in the order soft L1, soft L3, medium L1, medium L3, hard L1, hard L3, L4; the
         *Rand fields hold the number of splices of each layer.
  \param info      The material's aud_materials entry.
  \param hardness  The hardness of what it hit.
  \param level     The collision level (L4 has one layer for all hardnesses).
  \return          The splice index, -1 when the layer has no splices.
*/
// 0x828C0858
#line 1538
int AudioSystem::GetSplicerIndex(tMaterialInfo info, eMaterialHardness hardness, eCollisionLevel level)
{
    int layer = 2 * hardness + level;
    if (level == eCollisionLevel_L4)
        layer = 6;

    int firstSplice = info.SoftL1Index;
    const int *layerSize = &info.SoftL1Rand;
    for (; layer > 0; --layer)
        firstSplice += *layerSize++;

    const int count = *layerSize;
    if (count == 0)
        return -1;
    return rw::math::Random() % count + firstSplice;
}

/**
  \brief The volume of a collision: interpolated from curValue between lowValue and highValue into the range the
         material's volume mapping gives for the collision severity and the hardness of what it hit, then scaled by
         the hardness table.
  \param material       The material.
  \param otherMaterial  The material it hit, eAudioMaterialType_Max when none.
  \param severity       The collision level.
  \param lowValue       The value that gives the range's minimum.
  \param highValue      The value that gives the range's maximum.
  \param curValue       The collision's value (capped at highValue).
  \return               The volume (0x7FFF without a material).
*/
// 0x828EC7C0
#line 1565
int AudioSystem::CalculateCollisionVolume(eAudioMaterialTypes material, eAudioMaterialTypes otherMaterial, eCollisionLevel severity, float lowValue, float highValue, float curValue)
{
    if (material == eAudioMaterialType_Max)
        return 0x7FFF;

    Attrib::Gen::aud_volumemapping volumeMapping(GetVolumeMappingKey(material), 0);
    if (curValue >= highValue)
        curValue = highValue;

    eMaterialHardness hardness = eMaterialHardness_Soft;
    if (material < eAudioMaterialType_Head && otherMaterial != eAudioMaterialType_Max)
        hardness = AudioSystemSingleton::Get().GetAdjustedHardness(otherMaterial);
    // Debug console override of the hardness of the world's materials (not the skater's).
    if (material < eAudioMaterialType_Board && kUseDebugImpactorHardness)
        hardness = static_cast<eMaterialHardness>(static_cast<int>(kDebugImpactorHardness));

    int minVolume = 0;
    int maxVolume = 0x7FFF;
    switch (severity)
    {
        case eCollisionLevel_L1:
            switch (hardness)
            {
                case eMaterialHardness_Soft:
                    minVolume = volumeMapping.SoftL1_Min();
                    maxVolume = volumeMapping.SoftL1_Max();
                    break;
                case eMaterialHardness_Medium:
                    minVolume = volumeMapping.MediumL1_Min();
                    maxVolume = volumeMapping.MediumL1_Max();
                    break;
                default:
                    minVolume = volumeMapping.HardL1_Min();
                    maxVolume = volumeMapping.HardL1_Max();
                    break;
            }
            break;

        case eCollisionLevel_L3:
            switch (hardness)
            {
                case eMaterialHardness_Soft:
                    minVolume = volumeMapping.SoftL3_Min();
                    maxVolume = volumeMapping.SoftL3_Max();
                    break;
                case eMaterialHardness_Medium:
                    minVolume = volumeMapping.MediumL3_Min();
                    maxVolume = volumeMapping.MediumL3_Max();
                    break;
                default:
                    minVolume = volumeMapping.HardL3_Min();
                    maxVolume = volumeMapping.HardL3_Max();
                    break;
            }
            break;

        case eCollisionLevel_L4:
            minVolume = volumeMapping.L4_Min();
            maxVolume = volumeMapping.L4_Max();
            break;

        default:
            break;
    }

    if (highValue > lowValue)
    {
        const float volume = static_cast<float>(maxVolume - minVolume) / (highValue - lowValue) * (curValue - lowValue) + static_cast<float>(minVolume);
        return static_cast<int>(AdjustVolumeBasedOnHardnessTable(volume, material, otherMaterial, hardness));
    }
    return maxVolume;
}

/**
  \brief Scales the volume of a collision with the skater (board, trucks or body) by the hardness table: the
         factor for the impactor's hardness against the material's.
  \param value          The volume.
  \param material       The material hit.
  \param otherMaterial  The impactor's material.
  \param otherHardness  The impactor's hardness.
  \return               The scaled volume (unchanged when the impactor is not the skater).
*/
// 0x828D8510
#line 1667
float AudioSystem::AdjustVolumeBasedOnHardnessTable(float value, eAudioMaterialTypes material, eAudioMaterialTypes otherMaterial, eMaterialHardness otherHardness)
{
    if (otherMaterial < eAudioMaterialType_Board || otherMaterial > eAudioMaterialType_Arm)
        return value;

    const eMaterialHardness hardness = GetMaterialHardness(material);
    if (otherHardness == eMaterialHardness_Soft)
    {
        if (hardness == eMaterialHardness_Soft)
            return GlobalAttributeCollectionSingleton::Get().aud_collisions_default->ImpactorSoftImpactedSoft() * value;
        else if (hardness == eMaterialHardness_Medium)
            return GlobalAttributeCollectionSingleton::Get().aud_collisions_default->ImpactorSoftImpactedMedium() * value;
        else
            return GlobalAttributeCollectionSingleton::Get().aud_collisions_default->ImpactorSoftImpactedHard() * value;
    }
    else if (otherHardness == eMaterialHardness_Medium)
    {
        if (hardness == eMaterialHardness_Soft)
            return GlobalAttributeCollectionSingleton::Get().aud_collisions_default->ImpactorMediumImpactedSoft() * value;
        else if (hardness == eMaterialHardness_Medium)
            return GlobalAttributeCollectionSingleton::Get().aud_collisions_default->ImpactorMediumImpactedMedium() * value;
        else
            return GlobalAttributeCollectionSingleton::Get().aud_collisions_default->ImpactorMediumImpactedHard() * value;
    }
    else
    {
        if (hardness == eMaterialHardness_Soft)
            return GlobalAttributeCollectionSingleton::Get().aud_collisions_default->ImpactorHardImpactedSoft() * value;
        else if (hardness == eMaterialHardness_Medium)
            return GlobalAttributeCollectionSingleton::Get().aud_collisions_default->ImpactorHardImpactedMedium() * value;
        else
            return GlobalAttributeCollectionSingleton::Get().aud_collisions_default->ImpactorHardImpactedHard() * value;
    }
}

/**
  \brief The volume mapping (aud_volumemapping collection) of a material's aud_materials entry.
  \param material  The material.
  \return          The collection key, 0 for an unknown material.
*/
// 0x828CDA48
#line 1719
unsigned __int64 AudioSystem::GetVolumeMappingKey(eAudioMaterialTypes material)
{
    XCORE_ASSERT(material != eAudioMaterialType_Max);
    mMaterialsAttrib.Change(mAudioSurfaceMapping[material].key);

    Attrib::RefSpec refSpec;
    switch (material)
    {
        case eAudioMaterialType_Asphalt_Smooth:
        case eAudioMaterialType_Asphalt_Rough:
        case eAudioMaterialType_Concrete_Polished:
        case eAudioMaterialType_Concrete_Rough:
        case eAudioMaterialType_Concrete_Aggregate:
        case eAudioMaterialType_Concrete_Curb:
        case eAudioMaterialType_Brick_Smooth:
        case eAudioMaterialType_Brick_Course:
            refSpec = mMaterialsAttrib.curb().VolumeMapping;
            break;
        case eAudioMaterialType_Wood_Ramp:
        case eAudioMaterialType_Plywood:
        case eAudioMaterialType_Wood_2:
            refSpec = mMaterialsAttrib.wd2().VolumeMapping;
            break;
        case eAudioMaterialType_Dirt:
            refSpec = mMaterialsAttrib.dirt().VolumeMapping;
            break;
        case eAudioMaterialType_Metal:
        case eAudioMaterialType_Board:
            refSpec = mMaterialsAttrib.board().VolumeMapping;
            break;
        case eAudioMaterialType_Grass:
            refSpec = mMaterialsAttrib.grass().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Solid_Round_1:
        case eAudioMaterialType_Metal_Solid_Round_1_Up:
            refSpec = mMaterialsAttrib.msr1().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Solid_Round_2:
            refSpec = mMaterialsAttrib.msr2().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Solid_Square_1:
            refSpec = mMaterialsAttrib.mss1().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Solid_Square_2:
            refSpec = mMaterialsAttrib.mss2().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Round_1:
        case eAudioMaterialType_Metal_Hollow_Round_1_Dn:
            refSpec = mMaterialsAttrib.mhr1().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Round_1_Dead:
            refSpec = mMaterialsAttrib.mhr1_dead().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Round_2:
        case eAudioMaterialType_Metal_Hollow_Round_2_Dn:
            refSpec = mMaterialsAttrib.mhr2().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Round_2_Dead:
        case eAudioMaterialType_Manhole_Metal:
        case eAudioMaterialType_Metal_Grate_Sewer:
        case eAudioMaterialType_Metal_Grate_Planter:
            refSpec = mMaterialsAttrib.mhr2_dead().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Round_3:
            refSpec = mMaterialsAttrib.mhr3().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Round_4:
            refSpec = mMaterialsAttrib.mhr4().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Square_1:
            refSpec = mMaterialsAttrib.mhs1().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Square_2:
            refSpec = mMaterialsAttrib.mhs2().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Square_3:
            refSpec = mMaterialsAttrib.mhs3().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Square_3_Dead:
            refSpec = mMaterialsAttrib.mhs3_dead().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_Square_4:
            refSpec = mMaterialsAttrib.mhs4().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_1:
            refSpec = mMaterialsAttrib.mh1().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Hollow_2:
            refSpec = mMaterialsAttrib.mh2().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Sheet:
            refSpec = mMaterialsAttrib.shm().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Complex_1:
        case eAudioMaterialType_Metal_Complex_4:
        case eAudioMaterialType_Metal_Complex_5:
            refSpec = mMaterialsAttrib.cm1().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Complex_2:
            refSpec = mMaterialsAttrib.cm2().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Complex_3:
            refSpec = mMaterialsAttrib.cm3().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Complex_6:
            refSpec = mMaterialsAttrib.cm6().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Complex_7:
            refSpec = mMaterialsAttrib.cm7().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Complex_8:
            refSpec = mMaterialsAttrib.cm8().VolumeMapping;
            break;
        case eAudioMaterialType_Metal_Complex_Debris:
            refSpec = mMaterialsAttrib.cmd().VolumeMapping;
            break;
        case eAudioMaterialType_Wood_1:
        case eAudioMaterialType_Wood_1_Up:
            refSpec = mMaterialsAttrib.wd1().VolumeMapping;
            break;
        case eAudioMaterialType_Wood_3:
        case eAudioMaterialType_Wood_3_Up:
            refSpec = mMaterialsAttrib.wd3().VolumeMapping;
            break;
        case eAudioMaterialType_Wood_4:
            refSpec = mMaterialsAttrib.wd4().VolumeMapping;
            break;
        case eAudioMaterialType_Plastic_1:
            refSpec = mMaterialsAttrib.plastic1().VolumeMapping;
            break;
        case eAudioMaterialType_Plastic_2:
            refSpec = mMaterialsAttrib.plastic2().VolumeMapping;
            break;
        case eAudioMaterialType_Plastic_3:
            refSpec = mMaterialsAttrib.plastic3().VolumeMapping;
            break;
        case eAudioMaterialType_Plastic_4:
            refSpec = mMaterialsAttrib.plastic4().VolumeMapping;
            break;
        case eAudioMaterialType_Glass_Thick_Large:
            refSpec = mMaterialsAttrib.largeglass().VolumeMapping;
            break;
        case eAudioMaterialType_Glass_Thin_Small:
            refSpec = mMaterialsAttrib.smallglass().VolumeMapping;
            break;
        case eAudioMaterialType_Concrete_Bench:
        case eAudioMaterialType_Tile_Ceramic:
        case eAudioMaterialType_Marble_or_Slate:
            refSpec = mMaterialsAttrib.concrete().VolumeMapping;
            break;
        case eAudioMaterialType_Leaves:
            refSpec = mMaterialsAttrib.leaves().VolumeMapping;
            break;
        case eAudioMaterialType_Bush:
            refSpec = mMaterialsAttrib.bush().VolumeMapping;
            break;
        case eAudioMaterialType_Pottery:
        case eAudioMaterialType_Bottle:
            refSpec = mMaterialsAttrib.pottery().VolumeMapping;
            break;
        case eAudioMaterialType_Paper:
            refSpec = mMaterialsAttrib.paper().VolumeMapping;
            break;
        case eAudioMaterialType_Cardboard:
            refSpec = mMaterialsAttrib.cardboard().VolumeMapping;
            break;
        case eAudioMaterialType_Garbage_Bag:
            refSpec = mMaterialsAttrib.garbage().VolumeMapping;
            break;
        case eAudioMaterialType_Garbage_Spill:
            refSpec = mMaterialsAttrib.garbageloose().VolumeMapping;
            break;
        case eAudioMaterialType_Truck:
            refSpec = mMaterialsAttrib.truck().VolumeMapping;
            break;
        case eAudioMaterialType_Head:
            refSpec = mMaterialsAttrib.head().VolumeMapping;
            break;
        case eAudioMaterialType_Torso:
            refSpec = mMaterialsAttrib.torso().VolumeMapping;
            break;
        case eAudioMaterialType_Leg:
            refSpec = mMaterialsAttrib.leg().VolumeMapping;
            break;
        case eAudioMaterialType_Arm:
            refSpec = mMaterialsAttrib.arm().VolumeMapping;
            break;
        case eAudioMaterialType_Foot:
            refSpec = mMaterialsAttrib.foot().VolumeMapping;
            break;
        case eAudioMaterialType_Skin:
            refSpec = mMaterialsAttrib.skin().VolumeMapping;
            break;
        case eAudioMaterialType_Denim:
            refSpec = mMaterialsAttrib.denim().VolumeMapping;
            break;
        case eAudioMaterialType_Cotton:
            refSpec = mMaterialsAttrib.cotton().VolumeMapping;
            break;
        case eAudioMaterialType_BoneCrack:
            refSpec = mMaterialsAttrib.bonecrack().VolumeMapping;
            break;
        case eAudioMaterialType_BoneSnap:
            refSpec = mMaterialsAttrib.bonesnap().VolumeMapping;
            break;
        case eAudioMaterialType_FaceHit:
            refSpec = mMaterialsAttrib.facehit().VolumeMapping;
            break;
        case eAudioMaterialType_GroinHit:
            refSpec = mMaterialsAttrib.groinhit().VolumeMapping;
            break;
        default:
#line 1736
            XCORE_ASSERT(0);
            break;
    }
    return refSpec.GetCollectionKey();
}

/**
  \brief Whether a material's aud_materials entry has L4 (heaviest collision) splices.
  \param material  The material.
  \return          Whether its L4 layer has splices (false without a material).
*/
// 0x828CE538
#line 1744
bool AudioSystem::HasL4Data(eAudioMaterialTypes material)
{
    if (material == eAudioMaterialType_Max)
        return false;
    mMaterialsAttrib.Change(mAudioSurfaceMapping[material].key);

    const tMaterialInfo *info;
    switch (material)
    {
        case eAudioMaterialType_Asphalt_Smooth:
        case eAudioMaterialType_Asphalt_Rough:
        case eAudioMaterialType_Concrete_Polished:
        case eAudioMaterialType_Concrete_Rough:
        case eAudioMaterialType_Concrete_Aggregate:
        case eAudioMaterialType_Concrete_Curb:
        case eAudioMaterialType_Brick_Smooth:
        case eAudioMaterialType_Brick_Course:
            info = &mMaterialsAttrib.curb();
            break;
        case eAudioMaterialType_Wood_Ramp:
        case eAudioMaterialType_Plywood:
        case eAudioMaterialType_Wood_2:
            info = &mMaterialsAttrib.wd2();
            break;
        case eAudioMaterialType_Dirt:
            info = &mMaterialsAttrib.dirt();
            break;
        case eAudioMaterialType_Metal:
        case eAudioMaterialType_Board:
            info = &mMaterialsAttrib.board();
            break;
        case eAudioMaterialType_Grass:
            info = &mMaterialsAttrib.grass();
            break;
        case eAudioMaterialType_Metal_Solid_Round_1:
        case eAudioMaterialType_Metal_Solid_Round_1_Up:
            info = &mMaterialsAttrib.msr1();
            break;
        case eAudioMaterialType_Metal_Solid_Round_2:
            info = &mMaterialsAttrib.msr2();
            break;
        case eAudioMaterialType_Metal_Solid_Square_1:
            info = &mMaterialsAttrib.mss1();
            break;
        case eAudioMaterialType_Metal_Solid_Square_2:
            info = &mMaterialsAttrib.mss2();
            break;
        case eAudioMaterialType_Metal_Hollow_Round_1:
        case eAudioMaterialType_Metal_Hollow_Round_1_Dn:
            info = &mMaterialsAttrib.mhr1();
            break;
        case eAudioMaterialType_Metal_Hollow_Round_1_Dead:
            info = &mMaterialsAttrib.mhr1_dead();
            break;
        case eAudioMaterialType_Metal_Hollow_Round_2:
        case eAudioMaterialType_Metal_Hollow_Round_2_Dn:
            info = &mMaterialsAttrib.mhr2();
            break;
        case eAudioMaterialType_Metal_Hollow_Round_2_Dead:
        case eAudioMaterialType_Manhole_Metal:
        case eAudioMaterialType_Metal_Grate_Sewer:
        case eAudioMaterialType_Metal_Grate_Planter:
            info = &mMaterialsAttrib.mhr2_dead();
            break;
        case eAudioMaterialType_Metal_Hollow_Round_3:
            info = &mMaterialsAttrib.mhr3();
            break;
        case eAudioMaterialType_Metal_Hollow_Round_4:
            info = &mMaterialsAttrib.mhr4();
            break;
        case eAudioMaterialType_Metal_Hollow_Square_1:
            info = &mMaterialsAttrib.mhs1();
            break;
        case eAudioMaterialType_Metal_Hollow_Square_2:
            info = &mMaterialsAttrib.mhs2();
            break;
        case eAudioMaterialType_Metal_Hollow_Square_3:
            info = &mMaterialsAttrib.mhs3();
            break;
        case eAudioMaterialType_Metal_Hollow_Square_3_Dead:
            info = &mMaterialsAttrib.mhs3_dead();
            break;
        case eAudioMaterialType_Metal_Hollow_Square_4:
            info = &mMaterialsAttrib.mhs4();
            break;
        case eAudioMaterialType_Metal_Hollow_1:
            info = &mMaterialsAttrib.mh1();
            break;
        case eAudioMaterialType_Metal_Hollow_2:
            info = &mMaterialsAttrib.mh2();
            break;
        case eAudioMaterialType_Metal_Sheet:
            info = &mMaterialsAttrib.shm();
            break;
        case eAudioMaterialType_Metal_Complex_1:
        case eAudioMaterialType_Metal_Complex_4:
        case eAudioMaterialType_Metal_Complex_5:
            info = &mMaterialsAttrib.cm1();
            break;
        case eAudioMaterialType_Metal_Complex_2:
            info = &mMaterialsAttrib.cm2();
            break;
        case eAudioMaterialType_Metal_Complex_3:
            info = &mMaterialsAttrib.cm3();
            break;
        case eAudioMaterialType_Metal_Complex_6:
            info = &mMaterialsAttrib.cm6();
            break;
        case eAudioMaterialType_Metal_Complex_7:
            info = &mMaterialsAttrib.cm7();
            break;
        case eAudioMaterialType_Metal_Complex_8:
            info = &mMaterialsAttrib.cm8();
            break;
        case eAudioMaterialType_Metal_Complex_Debris:
            info = &mMaterialsAttrib.cmd();
            break;
        case eAudioMaterialType_Wood_1:
        case eAudioMaterialType_Wood_1_Up:
            info = &mMaterialsAttrib.wd1();
            break;
        case eAudioMaterialType_Wood_3:
        case eAudioMaterialType_Wood_3_Up:
            info = &mMaterialsAttrib.wd3();
            break;
        case eAudioMaterialType_Wood_4:
            info = &mMaterialsAttrib.wd4();
            break;
        case eAudioMaterialType_Plastic_1:
            info = &mMaterialsAttrib.plastic1();
            break;
        case eAudioMaterialType_Plastic_2:
            info = &mMaterialsAttrib.plastic2();
            break;
        case eAudioMaterialType_Plastic_3:
            info = &mMaterialsAttrib.plastic3();
            break;
        case eAudioMaterialType_Plastic_4:
            info = &mMaterialsAttrib.plastic4();
            break;
        case eAudioMaterialType_Glass_Thick_Large:
            info = &mMaterialsAttrib.largeglass();
            break;
        case eAudioMaterialType_Glass_Thin_Small:
            info = &mMaterialsAttrib.smallglass();
            break;
        case eAudioMaterialType_Concrete_Bench:
        case eAudioMaterialType_Tile_Ceramic:
        case eAudioMaterialType_Marble_or_Slate:
            info = &mMaterialsAttrib.concrete();
            break;
        case eAudioMaterialType_Leaves:
            info = &mMaterialsAttrib.leaves();
            break;
        case eAudioMaterialType_Bush:
            info = &mMaterialsAttrib.bush();
            break;
        case eAudioMaterialType_Pottery:
        case eAudioMaterialType_Bottle:
            info = &mMaterialsAttrib.pottery();
            break;
        case eAudioMaterialType_Paper:
            info = &mMaterialsAttrib.paper();
            break;
        case eAudioMaterialType_Cardboard:
            info = &mMaterialsAttrib.cardboard();
            break;
        case eAudioMaterialType_Garbage_Bag:
            info = &mMaterialsAttrib.garbage();
            break;
        case eAudioMaterialType_Garbage_Spill:
            info = &mMaterialsAttrib.garbageloose();
            break;
        case eAudioMaterialType_Truck:
            info = &mMaterialsAttrib.truck();
            break;
        case eAudioMaterialType_Head:
            info = &mMaterialsAttrib.head();
            break;
        case eAudioMaterialType_Torso:
            info = &mMaterialsAttrib.torso();
            break;
        case eAudioMaterialType_Leg:
            info = &mMaterialsAttrib.leg();
            break;
        case eAudioMaterialType_Arm:
            info = &mMaterialsAttrib.arm();
            break;
        case eAudioMaterialType_Foot:
            info = &mMaterialsAttrib.foot();
            break;
        case eAudioMaterialType_Skin:
            info = &mMaterialsAttrib.skin();
            break;
        case eAudioMaterialType_Denim:
            info = &mMaterialsAttrib.denim();
            break;
        case eAudioMaterialType_Cotton:
            info = &mMaterialsAttrib.cotton();
            break;
        case eAudioMaterialType_BoneCrack:
            info = &mMaterialsAttrib.bonecrack();
            break;
        case eAudioMaterialType_BoneSnap:
            info = &mMaterialsAttrib.bonesnap();
            break;
        case eAudioMaterialType_FaceHit:
            info = &mMaterialsAttrib.facehit();
            break;
        case eAudioMaterialType_GroinHit:
            info = &mMaterialsAttrib.groinhit();
            break;
        default:
#line 1762
            XCORE_ASSERT(0);
            return false;
    }
    return info->L4Rand > 0;
}

/// The crowd pods (waypoint groups with enough pedestrians) CacheCrowdPodInfos looks for.
#define CROWD_POD_SEARCH_RADIUS 1000.0f
#define CROWD_POD_MAX 30
#define CROWD_POD_MIN_SPECTATORS 3

/**
  \brief Caches the crowd pods around a position: the waypoint groups (living world props) with at least 3
         locked waypoints (pedestrians watching), with their centroid and spectator count.
  \param nearPos      The position.
  \param maxDistance  Not used (the search radius is fixed).
*/
// 0x828D86E0
#line 1778
void AudioSystem::CacheCrowdPodInfos(rw::math::vpu::Vector3 nearPos, float maxDistance)
{
    unsigned int numGroups = 0;
    const rw::math::vpu::Vector2 posXZ(nearPos.X(), nearPos.Z());
    Sk8::ILivingEntity *pEntityList[CROWD_POD_MAX];
    for (int entity = 0; entity < CROWD_POD_MAX; ++entity)
        pEntityList[entity] = NULL;
    float fdistances[CROWD_POD_MAX];

    memset(mpCrowdPodInfos, 0, sizeof(mpCrowdPodInfos));
    TheSimulation::Get().GetLivingWorldManager().GetPropsWithinRange(posXZ, CROWD_POD_SEARCH_RADIUS, CROWD_POD_MAX, pEntityList, fdistances, numGroups);

    CrowdPodInfo *podInfo = mpCrowdPodInfos;
    for (unsigned int entity = 0; entity < numGroups; ++entity)
    {
        IWaypointGroup *waypointGroup = UCOM::QueryInterface<IWaypointGroup>(pEntityList[entity]);
        if (waypointGroup != NULL)
        {
            const rw::math::vpu::Vector3 pos = waypointGroup->GetCentroid();
            const unsigned int numSpectators = waypointGroup->GetNumLockedWaypoints();
            if (numSpectators >= CROWD_POD_MIN_SPECTATORS)
            {
                podInfo->podPos = pos;
                podInfo->numSpectators = numSpectators;
                ++podInfo;
            }
        }
    }
}

/**
  \brief The cached crowd pods nearest to a position (in the ground plane).
  \param nearPos       The position.
  \param podInfo       Receives the pods (in no particular order).
  \param numRequested  How many pods podInfo takes.
  \return              The number of pods found.
*/
// 0x828D88D8
#line 1809
unsigned int AudioSystem::GetNearestCrowdPodInfo(rw::math::vpu::Vector3 nearPos, CrowdPodInfo *podInfo, unsigned int numRequested)
{
    float podDistances[CROWD_POD_MAX];
    int podSelections[CROWD_POD_MAX];

    unsigned int numFound = 0;
    int farthest = 0;   // the selection slot of the farthest pod found so far
    const rw::math::vpu::Vector2 posXZ(nearPos.X(), nearPos.Z());
    for (unsigned int pod = 0; pod < CROWD_POD_MAX; ++pod)
    {
        // The pod's distance also goes into podDistances[pod], over selection slot pod: binary bug, kept.
        podDistances[pod] = -1.0f;
        if (mpCrowdPodInfos[pod].numSpectators == 0)
            continue;

        const rw::math::vpu::Vector3 podPos = mpCrowdPodInfos[pod].podPos;
        const float distance = Magnitude(posXZ - rw::math::vpu::Vector2(podPos.X(), podPos.Z()));
        podDistances[pod] = distance;

        int slot = -1;
        if (numFound < numRequested)
        {
            if (podDistances[farthest] < distance)
                farthest = numFound;
            slot = numFound++;
        }
        else
        {
            if (podDistances[farthest] <= distance)
                continue;

            // Replace the farthest pod, then find the farthest one again.
            slot = farthest;
            podDistances[slot] = distance;
            farthest = 0;
            for (unsigned int selection = 1; selection < numFound; ++selection)
            {
                if (podDistances[farthest] < podDistances[selection])
                    farthest = selection;
            }
        }

        if (slot >= 0)
        {
            podInfo[slot].podPos = podPos;
            podDistances[slot] = distance;
            podSelections[slot] = pod;
            podInfo[slot].numSpectators = mpCrowdPodInfos[pod].numSpectators;
        }
    }
    return numFound;
}

/**
  \brief Answers a mission's question whether the camera man is speaking (asked with
         MissionGetIsCameramanSpeaking): tells the challenge system whether a voice or character speaks.
*/
// 0x828ECAE0
#line 1880
void AudioSystem::SendOutGoingMessages()
{
    if (!mbShouldSendSpeakingMsg)
        return;

    Sk8SpeechSystem &speechSystem = Sk8SpeechSystemSingleton::Get();
    const bool isSpeaking = speechSystem.SpeechPlaying(eSpeechInstance_Voices) || speechSystem.SpeechPlaying(eSpeechInstance_Characters);
    cMsgCameramanSpeaking message(isSpeaking);
    TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(message);
    mbShouldSendSpeakingMsg = false;
}

/**
  \brief Whether a challenge plays crowds: not the train stations, skate shops, teleporters, go-tos and own the
         spots, nor no challenge.
  \param type  The challenge type.
  \return      Whether it plays crowds.
*/
// 0x828C0960
#line 1902
bool AudioSystem::IsValidCrowdChallenge(Sk8::Challenge::eChallengeTypes type)
{
    return !(type == Sk8::Challenge::eChallengeTypes_Unknown || type == Sk8::Challenge::eChallengeTypes_Goto
             || type == Sk8::Challenge::eChallengeTypes_Teleporter || type == Sk8::Challenge::eChallengeTypes_TrainStation
             || type == Sk8::Challenge::eChallengeTypes_SkateShop || type == Sk8::Challenge::eChallengeTypes_OwnTheSpot);
}

/**
  \brief The mission (challenge) changed: takes the crowd tuning of a crowd challenge for the simulated crowds
         and tells the audio thread (cMsgMissionKeyChange).
  \param id  The challenge's collection key.
*/
// 0x828ECC58
#line 1912
void AudioSystem::AudioMissionKeyChanged(unsigned __int64 id)
{
    Attrib::RefSpec crowdRefSpec;
    Attrib::Gen::challenges currentchallenge(id, 0);
    if (currentchallenge.IsValid())
    {
        if (IsValidCrowdChallenge(currentchallenge.ChallengeType()) && currentchallenge.CrowdTuning(crowdRefSpec) && crowdRefSpec.GetCollectionKey() != 0)
            mSimCrowdAttrib.Change(crowdRefSpec.GetCollectionKey());
    }

    cMsgMissionKeyChange message(id);
    AudioEventBroadcaster.SendMsg(message);
}

/**
  \brief The mission (challenge) changed (on the audio thread): the current challenge and, for the challenges
         the announcer scores (best trick, jam, mega ramp, street skating), its minimum trick score.
  \param msg  The message.
*/
// 0x828CEB60
#line 1936
void AudioSystem::AudioMissionKeyChangedMsg(const cMsgMissionKeyChange &msg)
{
    mCurrentChallenge.Change(msg.GetAttribKey());
    mbIsChallengeKeySet = true;
    mAnnouncerMinScore = 0;

    const Sk8::Challenge::eChallengeTypes type = mCurrentChallenge.ChallengeType();
    if (type == Sk8::Challenge::eChallengeTypes_BestTrick || type == Sk8::Challenge::eChallengeTypes_Jam
        || type == Sk8::Challenge::eChallengeTypes_MegaRamp || type == Sk8::Challenge::eChallengeTypes_StreetSkating)
    {
        mAnnouncerMinScore = mCurrentChallenge.AnnouncerMinTrickScore();
    }
}

/**
  \brief Plays a mission sound: sends it to the audio thread (cMsgPlayMissionSFX); a contest start first
         caches the crowd pods around the skater.
  \param sfx  The mission sound.
  \param id   The contest's collection key.
*/
// 0x828ECE00
#line 1953
void AudioSystem::PlayMissionSFX(eSk8MissionSFX sfx, unsigned __int64 id)
{
    if (sfx == eSk8MissionSFX_ContestStart)
        CacheCrowdPodInfos(Sk8::Presentation::Get()->GetAudioPresentation().GetLocalSkater()->skaterPos, CROWD_POD_SEARCH_RADIUS);

    cMsgPlayMissionSFX message(sfx, id);
    AudioEventBroadcaster.SendMsg(message);
}

/**
  \brief Plays a mission sound (on the audio thread): the photo shutter, own the spot, and the contests' crowds
         (small crowds for demos, best tricks and jams, the arena for mega ramp and street skating), with the
         vehicles and the challenge exit music once a contest unloads.
  \param sfx  The mission sound.
  \param id   The contest's collection key.
*/
// 0x82900A20
#line 1972
void AudioSystem::PlayMissionSFXImp(eSk8MissionSFX sfx, unsigned __int64 id)
{
    Attrib::Gen::challenges contestAttrib;
    contestAttrib.Change(id);
    const Sk8::Challenge::eChallengeTypes contestType = contestAttrib.ChallengeType();
    mContestId = id;

    eCrowdType crowdType = eNoCrowd;
    switch (contestType)
    {
        case Sk8::Challenge::eChallengeTypes_Demo:
        case Sk8::Challenge::eChallengeTypes_BestTrick:
        case Sk8::Challenge::eChallengeTypes_Jam:
            crowdType = eSmallCrowd;
            break;
        case Sk8::Challenge::eChallengeTypes_MegaRamp:
        case Sk8::Challenge::eChallengeTypes_StreetSkating:
            crowdType = eArenaCrowd;
            break;
        default:
            break;
    }

    switch (sfx)
    {
        case eSk8MissionSFX_CameraShutter:
            PlayMenuSound(eMenuSound_HUD_Photo_Celeb);
            break;

        case eSk8MissionSFX_OwnSpot:
            mbInOwnTheSpot = true;
            break;

        case eSk8MissionSFX_ContestLoad:
            if (crowdType != eNoCrowd)
                LoadCrowdsData(crowdType);
            break;

        case eSk8MissionSFX_ContestStart:
            if (crowdType != eNoCrowd)
            {
                static_cast<CSTATEMGR_Crowd *>(mStateManagers[eMM_CROWD])->StartCrowds(crowdType, id);
                PlayCrowdSound(0, 500, 0, true);
            }
            break;

        case eSk8MissionSFX_ContestUnload:
            if (crowdType != eNoCrowd)
                static_cast<CSTATEMGR_Crowd *>(mStateManagers[eMM_CROWD])->StopCrowds();
            LoadVehiclesData(false);
            // 666: no particular challenge id.
            MusicSystemSingleton::Get().ChallengeTrigger(MusicSystem::CHALLENGE_EXIT, 666, contestType);
            break;

        default:
            break;
    }
}

/**
  \brief Handler of cMsgPlayMissionSFX: PlayMissionSFXImp.
  \param msg  The message.
*/
// 0x82900D00
#line 2040
void AudioSystem::PlayMissionSFXMsg(const cMsgPlayMissionSFX &msg)
{
    PlayMissionSFXImp(static_cast<eSk8MissionSFX>(msg.GetSFX()), msg.GetID());
}

/**
  \brief Plays mission speech: sends it to the audio thread (cMsgPlayMissionSpeech).
  \param character  Who speaks.
  \param id         The speech.
  \param param      Extra parameter (MISSION_SPEECH_INCOMING_CALL: on the cell phone).
*/
// 0x828ECED8
#line 2048
void AudioSystem::PlayMissionSpeech(eSk8Characters character, int id, int param)
{
    cMsgPlayMissionSpeech message(character, id, param);
    AudioEventBroadcaster.SendMsg(message);
}

/// PlayMissionSpeech's extra parameter for speech heard over the cell phone.
#define MISSION_SPEECH_INCOMING_CALL -2

/**
  \brief Handler of cMsgPlayMissionSpeech: plays the mission speech (on the cell phone voice for calls).
  \param msg  The message.
*/
// 0x828FC1F8
#line 2054
void AudioSystem::PlayMissionSpeechMsg(const cMsgPlayMissionSpeech &msg)
{
    const int param = msg.GetAdditionalParameter();
    const eSk8Characters character = msg.GetCharacter();
    const int id = msg.GetID();
    if (param == MISSION_SPEECH_INCOMING_CALL)
        mbIncomingCall = true;
    Sk8SpeechSystemSingleton::Get().PlayMissionSpeech(character, id, param);
}

/**
  \brief Plays a skate shop owner's talk: sends it to the audio thread (cMsgPlayShoptalkSpeech).
  \param character  The shop owner.
  \param rank       The player's progression rank.
*/
// 0x828ECF88
#line 2068
void AudioSystem::PlayShopTalkSpeech(SPCHSK8Type_Main_Cast_Context character, Sk8::BE::ProfileBackEnd::eProgressionRank rank)
{
    cMsgPlayShoptalkSpeech message(character, rank);
    AudioEventBroadcaster.SendMsg(message);
}

/**
  \brief Handler of cMsgPlayShoptalkSpeech: plays the shop owner's talk for the rank (mShopSpeech).
  \param msg  The message.
*/
// 0x828F5D28
#line 2074
void AudioSystem::PlayShopTalkSpeechMsg(const cMsgPlayShoptalkSpeech &msg)
{
    const SPCHSK8Type_Main_Cast_Context character = msg.GetContext();
    const int rank = msg.GetRank();

    int shop = 0;   // Joel
    switch (character)
    {
        case kSPCHSK8_Main_Cast_Context_IP31_Fabio:
            shop = 1;
            break;
        case kSPCHSK8_Main_Cast_Context_IP32_eric:
            shop = 2;
            break;
        case kSPCHSK8_Main_Cast_Context_IP33_Shingo:
            shop = 3;
            break;
        case kSPCHSK8_Main_Cast_Context_IP35_Slappy:
            shop = 4;
            break;
        case kSPCHSK8_Main_Cast_Context_IP36_Freeway:
            shop = 5;
            break;
        case kSPCHSK8_Main_Cast_Context_IP37_Sammi:
            shop = 6;
            break;
        case kSPCHSK8_Main_Cast_Context_IP38_Mike:
            shop = 7;
            break;
        default:
            break;
    }
    Sk8SpeechSystemSingleton::Get().PlayShopTalkSpeech(character, static_cast<SPCHSK8Type_ShopTalklevel_Context>(mShopSpeech[shop].rank[rank]));
}

/**
  \brief Stops the speech of a channel: sends it to the audio thread (cMsgStopSpeechByChannel).
  \param channel  The speech channel.
*/
// 0x828ED030
#line 2100
void AudioSystem::StopSpeechByChannel(eSpeechChannels channel)
{
    cMsgStopSpeechByChannel message(channel);
    AudioEventBroadcaster.SendMsg(message);
}

/**
  \brief Handler of cMsgStopSpeechByChannel.
  \param msg  The message.
*/
// 0x828ED0D0
#line 2106
void AudioSystem::StopSpeechByChannelMsg(const cMsgStopSpeechByChannel &msg)
{
    Sk8SpeechSystemSingleton::Get().StopSpeechByChannel(msg.GetChannel());
}

/**
  \brief A mission asks whether the camera man is speaking: sends the question to the audio thread
         (cMsgIsCameramanSpeaking); SendOutGoingMessages answers.
*/
// 0x828ED158
#line 2111
void AudioSystem::MissionGetIsCameramanSpeaking()
{
    cMsgIsCameramanSpeaking message;
    AudioEventBroadcaster.SendMsg(message);
}

/**
  \brief Handler of cMsgIsCameramanSpeaking: the next update answers.
  \param msg  The message.
*/
// 0x828C09B0
#line 2118
void AudioSystem::MissionIsCameramanSpeakingMsg(const cMsgIsCameramanSpeaking &msg)
{
    mbShouldSendSpeakingMsg = true;
}

/**
  \brief Triggers mission music: sends it to the audio thread (cMsgTriggerMissionMusic).
  \param trigger  The music trigger.
  \param id       The challenge's collection key (0: none).
*/
// 0x828ED1F0
#line 2125
void AudioSystem::TriggerMissionMusic(eSk8MissionMusicTrigger trigger, unsigned __int64 id)
{
    cMsgTriggerMissionMusic message(trigger, id);
    AudioEventBroadcaster.SendMsg(message);
}

/**
  \brief Handler of cMsgTriggerMissionMusic: TriggerMissionMusicImp.
  \param msg  The message.
*/
// 0x828F5E70
#line 2132
void AudioSystem::TriggerMissionMusicMsg(const cMsgTriggerMissionMusic &msg)
{
    TriggerMissionMusicImp(static_cast<eSk8MissionMusicTrigger>(msg.GetTrigger()), msg.GetKey());
}

/// Music playlist of the challenges that name none (collection key).
#define MISSION_MUSIC_DEFAULT_PLAYLIST 0x27795B7EEA0F627Aull

/**
  \brief Triggers mission music (on the audio thread): the music system's challenge trigger, with the
         challenge's playlist for demos, best tricks, jams, mega ramp and street skating, without one for
         races, and nothing for other challenges.
  \param trigger  The music trigger.
  \param id       The challenge's collection key (0: no challenge).
*/
// 0x828ED298
#line 2139
void AudioSystem::TriggerMissionMusicImp(eSk8MissionMusicTrigger trigger, unsigned __int64 id)
{
    MusicSystem::eChallengeTrigger musicTrigger = MusicSystem::CHALLENGE_START;
    switch (trigger)
    {
        case eSk8MissionMusicTrigger_Countdown:
            musicTrigger = MusicSystem::CHALLENGE_COUNTDOWN;
            break;
        case eSk8MissionMusicTrigger_Start:
            musicTrigger = MusicSystem::CHALLENGE_START;
            break;
        case eSk8MissionMusicTrigger_Abort:
            musicTrigger = MusicSystem::CHALLENGE_ABORT;
            break;
        case eSk8MissionMusicTrigger_AlmostOver:
            musicTrigger = MusicSystem::CHALLENGE_ENDROUND;
            break;
        case eSk8MissionMusicTrigger_Over:
            musicTrigger = MusicSystem::CHALLENGE_OVER;
            break;
        case eSk8MissionMusicTrigger_Win:
            musicTrigger = MusicSystem::CHALLENGE_WIN;
            break;
        case eSk8MissionMusicTrigger_Lose:
            musicTrigger = MusicSystem::CHALLENGE_LOSE;
            break;
        case eSk8MissionMusicTrigger_Max:
            musicTrigger = MusicSystem::CHALLENGE_MAX;
            break;
        default:
            break;
    }

    if (id == 0)
    {
        MusicSystemSingleton::Get().ChallengeTrigger(musicTrigger, 0, Sk8::Challenge::eChallengeTypes_Unknown);
        return;
    }

    Attrib::Gen::challenges contestAttrib;
    contestAttrib.Change(id);
    const Sk8::Challenge::eChallengeTypes contestType = contestAttrib.ChallengeType();

    unsigned __int64 playlist = MISSION_MUSIC_DEFAULT_PLAYLIST;
    Attrib::RefSpec playListRefSpec;
    if (contestAttrib.MusicPlaylist(playListRefSpec))
        playlist = playListRefSpec.GetCollectionKey();

    switch (contestType)
    {
        case Sk8::Challenge::eChallengeTypes_Demo:
        case Sk8::Challenge::eChallengeTypes_BestTrick:
        case Sk8::Challenge::eChallengeTypes_Jam:
        case Sk8::Challenge::eChallengeTypes_MegaRamp:
        case Sk8::Challenge::eChallengeTypes_StreetSkating:
            MusicSystemSingleton::Get().ChallengeTrigger(musicTrigger, playlist, contestType);
            break;
        case Sk8::Challenge::eChallengeTypes_Point2PointRace:
        case Sk8::Challenge::eChallengeTypes_DeathRace:
            MusicSystemSingleton::Get().ChallengeTrigger(musicTrigger, 0, Sk8::Challenge::eChallengeTypes_Unknown);
            break;
        default:
            break;
    }
}

/**
  \brief Licensed music triggers: nothing in this version.
*/
// 0x828C09C0
#line 2216
void AudioSystem::TriggerLicensedMusic(eSk8LicensedMusicTrigger music, unsigned __int64 id)
{
}

/**
  \brief The crowd reaction thresholds of the active mission's crowd tuning.
  \param maxCheer     Set to the score at which the crowd cheers most (0 without crowds).
  \param maxOhh       Set to the score at which the crowd ohhs most (0 without crowds).
  \param npcHandicap  Set to the handicap of the computer skaters' scores (1 without crowds).
  \return             Whether the mission has crowds and a crowd tuning.
*/
// 0x828C09C8
#line 2221
bool AudioSystem::GetCrowdThresholds(int &maxCheer, unsigned int &maxOhh, float &npcHandicap)
{
    if (IsValidCrowdChallenge(Sk8::BE::MissionBackEndManager::GetActiveMissionType()) && mSimCrowdAttrib.IsValid())
    {
        mSimCrowdAttrib.maximum_cheer_score(maxCheer);
        mSimCrowdAttrib.maximum_ohh_score(maxOhh);
        mSimCrowdAttrib.npc_handicap(npcHandicap);
        return true;
    }

    maxCheer = 0;
    maxOhh = 0;
    npcHandicap = 1.0f;
    return false;
}

/**
  \brief Reads a file into a buffer now.
  \param filename   The file.
  \param user_data  The buffer.
  \param user_size  The buffer size (0: any size); set to the bytes read (0 when the file does not open).
*/
// 0x828C0AD8
#line 2262
void SyncLoadAt(const char *filename, void *user_data, unsigned int *user_size)
{
    rw::core::filesys::AsyncOp asyncop;
    asyncop.Open(filename, 0, NULL, NULL, 0);
    rw::core::filesys::Handle *handle = asyncop.GetResultHandle();
    if (handle == NULL)
    {
        *user_size = 0;
        return;
    }

    unsigned __int64 filesize = rw::core::filesys::GetSize(handle);
#line 2275
    XCORE_ASSERT(filesize < UINT_MAX);
    if (filesize > *user_size && *user_size != 0)
        filesize = *user_size;

    asyncop.Read(handle, user_data, 0, filesize, NULL, NULL, 0);
    asyncop.Wait();
    asyncop.Close(handle, NULL, NULL, 0);
    asyncop.Wait();
    *user_size = static_cast<unsigned int>(filesize);
}

/// Bank entries are loaded in whole 128-byte blocks, with one block to spare.
#define AUDIO_BANK_LOAD_SIZE(size) (((size) / 128 + 1) * 128)

/**
  \brief Loads the traffic car engine banks into the swap block (after the emitter system's part), once the
         crowds are unloaded; the first call reads the vehicle big file's header. With bForceLoadOnUpdate (or
         while the crowds still unload) the load waits for the update.
  \param bForceLoadOnUpdate  Leave the load to the update.
*/
// 0x828FF830
#line 2296
void AudioSystem::LoadVehiclesData(bool bForceLoadOnUpdate)
{
    UnloadCrowdData();

    if (mVehiclesLoadStatus == eModuleStatus_NoHeader)
    {
        unsigned int loadSize = AUDIO_BIG_HEADER_SIZE;
        SyncLoadAt("data\\audio/vehicle.big", mpEnginesBigFileHdr, &loadSize);
        mVehiclesLoadStatus = eModuleStatus_Empty;
    }

    rw::core::Big vehiclesBig(mpEnginesBigFileHdr, NULL);
#line 2318
    XCORE_ASSERT(vehiclesBig.GetHeaderType(mpEnginesBigFileHdr) != rw::core::Big::BFTYPE_UNKNOWN);
    mVehiclesLoadStatus = eModuleStatus_WaitingToLoad;

    if (!bForceLoadOnUpdate && GetCrowdsLoadStatus() <= eModuleStatus_Empty)
    {
        mVehiclesLoadStatus = eModuleStatus_Loading;
        int loadOffset = 0;
        for (int engine = 0; engine < 9; ++engine)
        {
            unsigned __int64 entryOffset = 0;
            unsigned __int64 entrySize = 0;
            if (vehiclesBig.LocateEntry(sEngineNames[engine], -1, &entryOffset, &entrySize, NULL, NULL) != NULL)
            {
                entrySize = AUDIO_BANK_LOAD_SIZE(entrySize);
                AudioAssetManagerSingleton::Get().AsyncLoadAt(sEngineNames[engine], &mpBigFileSwapBlock[EMITTER_SWAP_SIZE + loadOffset], static_cast<int>(entrySize), eBankID_TrafficEngine, sTrafficCarEngineTypes[engine], eAssetType_AEMSBank, 0, NULL);
                loadOffset += static_cast<int>(entrySize);
            }
        }
    }
}

/**
  \brief Unloads the traffic car engine banks.
*/
// 0x828FDC40
#line 2349
void AudioSystem::UnloadVehicleData()
{
    if (GetVehiclesLoadStatus() == eModuleStatus_NoHeader)
        return;

    mVehiclesLoadStatus = eModuleStatus_Unloading;
    for (int engine = 0; engine < 9; ++engine)
        AudioAssetManagerSingleton::Get().UnLoad(eBankID_TrafficEngine, sTrafficCarEngineTypes[engine]);
}

/**
  \brief The load status of the traffic car engine banks, from the furthest status of their assets.
  \return  The status.
*/
// 0x828D8BC0
#line 2367
eModuleLoadStatus AudioSystem::GetVehiclesLoadStatus()
{
    eAssetStatus assetStatus = eAssetStatus_Empty;
    for (int engine = 0; engine < 9; ++engine)
    {
        const eAssetStatus status = AudioAssetManagerSingleton::Get().AsyncStatus(eBankID_TrafficEngine, sTrafficCarEngineTypes[engine]);
        if (assetStatus < status)
            assetStatus = status;
    }

    switch (assetStatus)
    {
        case eAssetStatus_Empty:
            if (mVehiclesLoadStatus == eModuleStatus_Unloading)
            {
                mVehiclesLoadStatus = eModuleStatus_Empty;
                return eModuleStatus_Empty;
            }
            break;
        case eAssetStatus_Loading:
            mVehiclesLoadStatus = eModuleStatus_Loading;
            return eModuleStatus_Loading;
        case eAssetStatus_Loaded:
            mVehiclesLoadStatus = eModuleStatus_Loaded;
            return eModuleStatus_Loaded;
        case eAssetStatus_Unloading:
            mVehiclesLoadStatus = eModuleStatus_Unloading;
            break;
        default:
            break;
    }
    return mVehiclesLoadStatus;
}

/**
  \brief The load status of the crowd banks, from the furthest status of their assets.
  \return  The status.
*/
// 0x828D8D48
#line 2411
eModuleLoadStatus AudioSystem::GetCrowdsLoadStatus()
{
    eAssetStatus assetStatus = eAssetStatus_Empty;
    for (int crowd = 0; crowd < 6; ++crowd)
    {
        const eAssetStatus status = AudioAssetManagerSingleton::Get().AsyncStatus(eBankID_Crowd, sCrowdTypes[crowd]);
        if (assetStatus < status)
            assetStatus = status;
    }

    switch (assetStatus)
    {
        case eAssetStatus_Empty:
            if (mCrowdsLoadStatus == eModuleStatus_Unloading)
            {
                mCrowdsLoadStatus = eModuleStatus_Empty;
                return eModuleStatus_Empty;
            }
            break;
        case eAssetStatus_Loading:
            mCrowdsLoadStatus = eModuleStatus_Loading;
            return eModuleStatus_Loading;
        case eAssetStatus_Loaded:
            mCrowdsLoadStatus = eModuleStatus_Loaded;
            return eModuleStatus_Loaded;
        case eAssetStatus_Unloading:
            mCrowdsLoadStatus = eModuleStatus_Unloading;
            break;
        default:
            break;
    }
    return mCrowdsLoadStatus;
}

/**
  \brief Loads the banks of a crowd into the swap block: switches the emitter swap off and unloads the vehicles
         first, and loads once both are done (else the update retries); the first call reads the crowd big
         file's header. An arena crowd starts playing once loaded.
  \param crowdType  The crowd.
*/
// 0x828FDCF8
#line 2446
void AudioSystem::LoadCrowdsData(eCrowdType crowdType)
{
    if (GetCrowdsLoadStatus() == eModuleStatus_Loaded)
        return;

    mCrowdType = crowdType;
    EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
#line 2454
    XCORE_ASSERT(pEmitterSystem != NULL);
    pEmitterSystem->EnableEmitterSwap(false);
    UnloadVehicleData();

    if (mCrowdsLoadStatus == eModuleStatus_NoHeader)
    {
        unsigned int loadSize = AUDIO_BIG_HEADER_SIZE;
        SyncLoadAt("data\\audio/crowds.big", mpCrowdsBigFileHdr, &loadSize);
        mCrowdsLoadStatus = eModuleStatus_Empty;
    }

    rw::core::Big crowdsBig(mpCrowdsBigFileHdr, NULL);
#line 2474
    XCORE_ASSERT(crowdsBig.GetHeaderType(mpCrowdsBigFileHdr) != rw::core::Big::BFTYPE_UNKNOWN);
    mCrowdsLoadStatus = eModuleStatus_WaitingToLoad;

    if (pEmitterSystem->IsSwapEnabled() || GetVehiclesLoadStatus() > eModuleStatus_Empty)
        return;

    mCrowdType = crowdType;
    int loadOffset = 0;
    const char **crowdNames = NULL;
    mCrowdsLoadStatus = eModuleStatus_Loading;
    switch (crowdType)
    {
        case eSmallCrowd:
            crowdNames = sSmallCrowdNames;
            break;
        case eLargeCrowd:
            crowdNames = sLargeCrowdNames;
            break;
        case eArenaCrowd:
            crowdNames = sArenaCrowdNames;
            mbPlayArenaOnLoad = true;
            break;
        default:
            break;
    }
#line 2509
    XCORE_ASSERT(crowdNames != NULL);

    for (unsigned int crowd = 0; crowd < 6; ++crowd)
    {
        unsigned __int64 entryOffset = 0;
        unsigned __int64 entrySize = 0;
        if (crowdNames[crowd] != NULL && crowdsBig.LocateEntry(crowdNames[crowd], -1, &entryOffset, &entrySize, NULL, NULL) != NULL)
        {
            entrySize = AUDIO_BANK_LOAD_SIZE(entrySize);
            if (loadOffset + entrySize >= AUDIO_SWAP_BLOCK_SIZE)
                return;
            AudioAssetManagerSingleton::Get().AsyncLoadAt(crowdNames[crowd], &mpBigFileSwapBlock[loadOffset], static_cast<int>(entrySize), eBankID_Crowd, sCrowdTypes[crowd], eAssetType_AEMSBank, 0, NULL);
            loadOffset += static_cast<int>(entrySize);
        }
    }
}

/**
  \brief Unloads the crowd banks and, unless a loading screen loop is loaded, switches the emitter swap back on.
*/
// 0x828FDFE8
#line 2535
void AudioSystem::UnloadCrowdData()
{
    if (GetCrowdsLoadStatus() == eModuleStatus_NoHeader)
        return;

    mCrowdsLoadStatus = eModuleStatus_Unloading;
    mCrowdType = eNoCrowd;
    for (int crowd = 0; crowd < 6; ++crowd)
        AudioAssetManagerSingleton::Get().UnLoad(eBankID_Crowd, sCrowdTypes[crowd]);

    if (mLoadLoopStatus == eLoadLoopStatus_NotLoaded)
    {
        EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
#line 2556
        XCORE_ASSERT(pEmitterSystem != NULL);
        pEmitterSystem->EnableEmitterSwap(true);
    }
}

/**
  \brief Loads the front end banks: the pause menu and quick loading screen (once), the front end and start
         screen, the loading screen loop, and initializes the music.
*/
// 0x828FFA28
#line 2568
void AudioSystem::LoadFEData()
{
    if (!mbPauseMenuLoaded)
    {
        AudioAssetManagerSingleton::Get().SyncLoad("PAUSE_MENU.abk", eBankID_System, kSystemAsset_PauseMenu, eAssetType_AEMSBank, 0);
        AudioAssetManagerSingleton::Get().SyncLoad("Loading_Screen_Quick.abk", eBankID_System, kSystemAsset_LoadingScreenQuick, eAssetType_AEMSBank, 0);
        mbPauseMenuLoaded = true;
    }
    AudioAssetManagerSingleton::Get().SyncLoad("FE.abk", eBankID_System, kSystemAsset_FE, eAssetType_AEMSBank, 0);
    AudioAssetManagerSingleton::Get().SyncLoad("FE_Start_Screen.abk", eBankID_System, kSystemAsset_StartScreen, eAssetType_AEMSBank, 0);
    LoadLoadingScreenData();
    MusicSystemSingleton::Get().MusicTrigger(MusicSystem::ALL_INIT);
}

/**
  \brief Unloads the front end and start screen banks and ends the front end music.
*/
// 0x828FE120
#line 2586
void AudioSystem::UnloadFEData()
{
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_FE);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_StartScreen);
    MusicSystemSingleton::Get().FrontEndTrigger(MusicSystem::FE_END, Sk8::FE::eFEMusicState_Ignore);
}

/**
  \brief Loads the game play banks: the HUD, collisions, grunts, emitters, foley and vehicles, initializes the
         music, then the whooshes.
*/
// 0x828FFC28
#line 2594
void AudioSystem::LoadInGameData()
{
    AudioAssetManagerSingleton::Get().SyncLoad("HUD.abk", eBankID_System, kSystemAsset_HUD, eAssetType_AEMSBank, 0);
    LoadCollisionData();
    LoadGruntData();
    LoadEmitterData();
    LoadFoleyData();
    LoadVehiclesData(true);
    MusicSystemSingleton::Get().MusicTrigger(MusicSystem::ALL_INIT);
    LoadWhooshData();
}

/**
  \brief Unloads the game play banks, the vehicles and crowds, and stops all speech.
*/
// 0x828FFD60
#line 2609
void AudioSystem::UnloadInGameData()
{
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_HUD);
    UnloadCollisionData();
    UnloadGruntData();
    UnloadEmitterData();
    UnloadFoleyData();
    UnloadVehicleData();
    UnloadCrowdData();
    UnloadWhooshData();

    Sk8SpeechSystemSingleton::Get().ResetAllCachedEvents();
    SPCH_ClearEventQueue();
    Sk8SpeechSystemSingleton::Get().StopAllSpeech();
}

/**
  \brief Plays a menu or HUD sound: sends it to the audio thread (cMsgPlayMenuSound).
  \param sound  The sound.
*/
// 0x828ED5B8
#line 2629
void AudioSystem::PlayMenuSound(eMenuSound sound)
{
    cMsgPlayMenuSound message(sound);
    AudioEventBroadcaster.SendMsg(message);
}

/**
  \brief Handler of cMsgPlayMenuSound: PlayMenuSoundImp.
  \param msg  The message.
*/
// 0x82901A38
#line 2635
void AudioSystem::PlayMenuSoundMsg(const cMsgPlayMenuSound &msg)
{
    PlayMenuSoundImp(static_cast<eMenuSound>(msg.GetID()));
}

/// The menu sounds' volume tables (aud_fehud) are scaled by the master object's volumes (0 .. 0x7FFF).
#define AUDIO_VOLUME_SCALE 0.00003051851f
#define AUDIO_SAMPLE_PITCH_NORMAL 4096

/// The sample classes of the menu sounds: front end sounds (from 1), pause menu sounds (from 1000) and HUD
/// sounds (from 2000).
enum eMenuSampleType
{
    kMenuSample_FrontEnd,
    kMenuSample_PauseMenu,
    kMenuSample_Hud
};

/**
  \brief Plays a menu sound (on the audio thread): front end, pause menu and HUD samples at the volume of their
         aud_fehud table scaled by the master object's volume; the start screen loop begins and ends here and
         the loading screen events go to LoadScreenEvent (the first load intro plays the clothing sound once).
  \param sound  The sound.
*/
// 0x82900D10
#line 2641
void AudioSystem::PlayMenuSoundImp(eMenuSound sound)
{
    if (sound == eMenuSound_Not_Set || sound == eMenuSound_Max)
        return;

    eMenuSampleType sampleType;
    if (sound == eMenuSound_HUD_Spot_Owned)
    {
        mbInOwnTheSpot = false;
        sampleType = kMenuSample_Hud;
    }
    else if (sound == eMenuSound_FE_Start_Screen_Begin)
    {
        if (mpStartScreenLoop == NULL)
            mpStartScreenLoop = new Csis::Play_Start_Screen(0, 0, AUDIO_SAMPLE_PITCH_NORMAL, 0);
        return;
    }
    else if (sound == eMenuSound_FE_Start_Screen_End)
    {
        if (mpStartScreenLoop != NULL)
        {
            delete mpStartScreenLoop;
            mpStartScreenLoop = NULL;
        }
        sound = eMenuSound_FE_BootFlow_Xtra_2;
        sampleType = kMenuSample_FrontEnd;
    }
    else if (sound == eMenuSound_FE_MM_Transition_In)
    {
        if (mpStartScreenLoop != NULL)
        {
            delete mpStartScreenLoop;
            mpStartScreenLoop = NULL;
        }
        sampleType = kMenuSample_FrontEnd;
    }
    else if (sound >= eMenuSound_Load_Enter1)
    {
        LoadScreenEvent(sound);
        if (sound == eMenuSound_Load_Enter1)
        {
            sound = eMenuSound_Menu_BP_Clothing_Body_Less;
            mbIgnoreNextLoadIntro = true;
        }
        else if (sound == eMenuSound_Load_Enter2 || sound == eMenuSound_Load_Enter3)
        {
            if (mbIgnoreNextLoadIntro)
            {
                mbIgnoreNextLoadIntro = false;
                return;
            }
            sound = eMenuSound_Menu_BP_Clothing_Body_Less;
        }
        else
        {
            return;
        }
        sampleType = kMenuSample_PauseMenu;
    }
    else if (sound >= eMenuSound_HUD_Personal_Best)
    {
        sampleType = kMenuSample_Hud;
    }
    else if (sound < eMenuSound_Menu_BP_transition_in)
    {
        sampleType = kMenuSample_FrontEnd;
    }
    else
    {
        sampleType = kMenuSample_PauseMenu;
    }

    switch (sampleType)
    {
        case kMenuSample_FrontEnd:
        {
            const int sample = sound - eMenuSound_FE_MM_Transition_In;
            int vol = 0x7FFF;
            if (sample < mFEHUDAttrib.Num_FESFXVol())
                vol = mFEHUDAttrib.FESFXVol(sample);
            if (pMasterSFXObj != NULL && mpDynamicMixerFile != NULL)
                vol = static_cast<int>(static_cast<float>(vol) * AUDIO_VOLUME_SCALE * static_cast<float>(pMasterSFXObj->GetFESFXVol()));
            Csis::PlayFrontEndSample frontEndSample(sample, vol, AUDIO_SAMPLE_PITCH_NORMAL, 0);
            break;
        }

        case kMenuSample_PauseMenu:
        {
            const int sample = sound - eMenuSound_Menu_BP_transition_in;
            int vol = 0x7FFF;
            if (sample < mFEHUDAttrib.Num_PauseMenuVolume())
                vol = mFEHUDAttrib.PauseMenuVolume(sample);
            if (pMasterSFXObj != NULL && mpDynamicMixerFile != NULL)
            {
                // The slider sounds preview the speech and music slider volumes.
                int masterVol;
                if (sample == eMenuSound_Menu_BP_Boards - eMenuSound_Menu_BP_transition_in)
                    masterVol = pMasterSFXObj->GetPauseMenuSpeechSliderVol();
                else if (sample == eMenuSound_Menu_BP_Map_Up - eMenuSound_Menu_BP_transition_in)
                    masterVol = pMasterSFXObj->GetPauseMenuMusicSliderVol();
                else
                    masterVol = pMasterSFXObj->GetPauseMenuVol();
                vol = static_cast<int>(static_cast<float>(vol) * AUDIO_VOLUME_SCALE * static_cast<float>(masterVol));
            }
            Csis::PlayPauseMenuSample pauseMenuSample(sample, vol, AUDIO_SAMPLE_PITCH_NORMAL, 0);
            break;
        }

        case kMenuSample_Hud:
        {
            const int sample = sound - eMenuSound_HUD_Personal_Best;
            int vol = 0x7FFF;
            if (sample < mFEHUDAttrib.Num_HUDVolume())
                vol = mFEHUDAttrib.HUDVolume(sample);
            if (pMasterSFXObj != NULL && mpDynamicMixerFile != NULL)
                vol = static_cast<int>(static_cast<float>(vol) * AUDIO_VOLUME_SCALE * static_cast<float>(pMasterSFXObj->GetHudVol()));
            Csis::PlayHudSample hudSample(sample, vol, AUDIO_SAMPLE_PITCH_NORMAL, 0);
            break;
        }
    }
}

/**
  \brief Keeps the start screen loop at the front end's Press_Start_Loop_Volume.
*/
// 0x828C0CC8
#line 2767
void AudioSystem::UpdateStartScreenLoop()
{
    if (mpStartScreenLoop == NULL)
        return;

    mpStartScreenLoop->SetVolume(mFEHUDAttrib.Press_Start_Loop_Volume());
    mpStartScreenLoop->CommitMemberData();
}

/**
  \brief AEMS module bank allocation callback: the bank stays where it was loaded.
  \param pBank          The loaded bank.
  \param iResidentSize  Not used.
  \param iTotalSize     Not used.
  \return               pBank.
*/
// 0x828C0D98
#line 2776
void *_fnAudioBankMallocStayInPlace(void *pBank, int iResidentSize, int iTotalSize)
{
    return pBank;
}

/**
  \brief A loading screen event: Load_Exit fades the loop out (and unloads it after the fade, except after the
         intro, career and replay loops); the other events end the loop playing and start theirs, and stop
         the asynchronous loads while the loading screen bank is in the swap block.
  \param sound  The loading screen event (eMenuSound_Load_*).
*/
// 0x828FFF90
#line 2781
void AudioSystem::LoadScreenEvent(eMenuSound sound)
{
    if (sound == eMenuSound_Load_Exit)
    {
        bool bUnload = true;
        if (mCurLoadLoop == eMenuSound_Load_Enter1 || mCurLoadLoop == eMenuSound_Load_Enter4 || mCurLoadLoop == eMenuSound_Load_Enter5)
            bUnload = false;
        FadeOutLoadingScreen(bUnload);
        return;
    }

    if (mpLoadScreenLoop != NULL)
    {
        if (mLoadLoopStatus == eLoadLoopStatus_Fading)
        {
            if (mbUnloadAfterFade)
                UnloadLoadingScreenData();
            else
                mLoadLoopStatus = mStatusBeforeFade;
        }
        delete mpLoadScreenLoop;
        mpLoadScreenLoop = NULL;
    }

    mpLoadScreenLoop = new Csis::Play_Loading_Screen(sound - eMenuSound_Load_Enter1, 0, AUDIO_SAMPLE_PITCH_NORMAL, 0x7FFF);
    mCurLoadLoop = sound;
    if (mbLoadScreenData)
        AudioAssetManagerSingleton::Get().DisableAysncLoads();
}

/**
  \brief Steps the loading screen loop: loads its bank into the swap block once the emitter swap is off,
         registers it with AEMS once loaded, fades it out (then unloads it or goes back), and switches the
         emitter swap and the asynchronous loads back on once AEMS has removed it. The loop plays at
         Load_Screen_Volume (faded, scaled by the profile's music volume for the load intros, else by its
         sound effects volume, and silent while the user's own music plays).
  \param delta_time  Frame time in seconds.
*/
// 0x82900238
#line 2839
void AudioSystem::UpdateLoadScreen(float delta_time)
{
    switch (mLoadLoopStatus)
    {
        case eLoadLoopStatus_WaitingToLoad:
#line 2843
            XCORE_ASSERT(mpEmitterSystem);
            if (!mpEmitterSystem->IsSwapEnabled()
#if defined(SK8_PC)
                // PC: and no module bank is still in AEMS there (Snd9::Aems::IsMemoryFreeOfModuleBanks).
                && Snd9::Aems::IsMemoryFreeOfModuleBanks(mpBigFileSwapBlock, EMITTER_SWAP_SLOT_SIZE)
#endif
                )
            {
                mpLoadLoopLoadOp = FileLoaderSingleton::Get().ASyncLoadAt("Loading_Screens.abk", mpBigFileSwapBlock, EMITTER_SWAP_SLOT_SIZE, NULL, 0);
                mLoadLoopStatus = eLoadLoopStatus_Loading;
            }
            break;

        case eLoadLoopStatus_Loading:
            if (mpLoadLoopLoadOp->GetStatus() != xcore::kASyncLoadStatus_Busy)
            {
                void *temp;
                mpLoadLoopLoadOp->Release(&temp, NULL);
                mAssetHandle = SNDAEMS_addmodulebank(mpBigFileSwapBlock, NULL, 0, _fnAudioBankMallocStayInPlace);
                mLoadLoopStatus = eLoadLoopStatus_Loaded;
            }
            break;

        case eLoadLoopStatus_Fading:
            mFadeTime += delta_time;
            if (mFadeTime >= mFEHUDAttrib.Load_Screen_FadeOut())
            {
                if (mpLoadScreenLoop != NULL)
                {
                    delete mpLoadScreenLoop;
                    mpLoadScreenLoop = NULL;
                }
                if (mbUnloadAfterFade)
                    UnloadLoadingScreenData();
                else
                    mLoadLoopStatus = mStatusBeforeFade;
            }
            break;

        case eLoadLoopStatus_Unloading:
            if (Snd9::Aems::IsModuleBankRemoved(mAssetHandle))
            {
#line 2891
                XCORE_ASSERT(mpEmitterSystem);
                mpEmitterSystem->EnableEmitterSwap(true);
                mLoadLoopStatus = eLoadLoopStatus_NotLoaded;
                mbLoadScreenData = false;
                AudioAssetManagerSingleton::Get().EnableAsyncLoads();
            }
            break;

        default:
            break;
    }

    if (mpLoadScreenLoop != NULL)
    {
        int vol = mFEHUDAttrib.Load_Screen_Volume();
        if (mLoadLoopStatus == eLoadLoopStatus_Fading)
        {
            const float fadeOut = mFEHUDAttrib.Load_Screen_FadeOut();
            vol = static_cast<int>((fadeOut - mFadeTime) / fadeOut * static_cast<float>(vol));
        }

        Sk8::BE::ProfileBackEnd *profile = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
        if (mCurLoadLoop == eMenuSound_Load_Enter1 || mCurLoadLoop == eMenuSound_Load_Enter2 || mCurLoadLoop == eMenuSound_Load_Enter3)
        {
            if (profile != NULL)
                vol = static_cast<int>(profile->GetMusicVolume() * static_cast<float>(vol));
        }
        else if (profile != NULL)
        {
            vol = static_cast<int>(profile->GetSFXVolume() * static_cast<float>(vol));
        }

        if (MusicSystemSingleton::Get().GameMusicDisabled())
            vol = 0;
        mpLoadScreenLoop->SetVolume(vol);
        mpLoadScreenLoop->CommitMemberData();
    }
}

/// The swap block slot the loading screen bank loads into (the emitter system's slot size).
#define SWAPSIZE EMITTER_SWAP_SLOT_SIZE

/**
  \brief Gets the loading screen bank into the swap block (with the emitter swap off): the first time loads and
         registers it now, later the update loads it. Without the loading screen (debug switch) only the
         emitter swap goes off.
*/
// 0x828FE218
#line 2939
void AudioSystem::LoadLoadingScreenData()
{
    if (kAllowLoadScreen)
    {
        if (!mbLoadScreenData)
        {
#line 2945
            XCORE_ASSERT(mLoadLoopStatus == eLoadLoopStatus_NotLoaded);
            if (mbFirstLoad)
            {
                unsigned int size = 0;
                FileLoaderSingleton::Get().SyncLoadAt("Loading_Screens.abk", mpBigFileSwapBlock, &size);
#line 2951
                XCORE_ASSERT(size < SWAPSIZE);
                mAssetHandle = SNDAEMS_addmodulebank(mpBigFileSwapBlock, NULL, 0, _fnAudioBankMallocStayInPlace);
                mbFirstLoad = false;
                mbLoadScreenData = true;
                mLoadLoopStatus = eLoadLoopStatus_Loaded;
            }
            else
            {
#line 2961
                XCORE_ASSERT(mpEmitterSystem);
                mpEmitterSystem->EnableEmitterSwap(false);
                mLoadLoopStatus = eLoadLoopStatus_WaitingToLoad;
                mbLoadScreenData = true;
            }
        }
    }
    else
    {
#line 2974
        XCORE_ASSERT(mpEmitterSystem);
        mpEmitterSystem->EnableEmitterSwap(false);
        mLoadLoopStatus = eLoadLoopStatus_Loaded;
    }
}

/**
  \brief Removes the loading screen bank from AEMS (the update finishes the unload), or, when it was never
         loaded, switches the emitter swap back on.
*/
// 0x828FE3E8
#line 2981
void AudioSystem::UnloadLoadingScreenData()
{
    if (kAllowLoadScreen)
    {
        if (mbLoadScreenData)
        {
            Snd9::Aems::BeginRemoveModuleBank(mAssetHandle);
            mLoadLoopStatus = eLoadLoopStatus_Unloading;
        }
        else
        {
            mLoadLoopStatus = eLoadLoopStatus_NotLoaded;
            if (mbFirstLoad)
            {
#line 2999
                XCORE_ASSERT(mpEmitterSystem);
                mpEmitterSystem->EnableEmitterSwap(true);
                mbFirstLoad = false;
            }
        }
    }
    else
    {
        mLoadLoopStatus = eLoadLoopStatus_NotLoaded;
#line 3011
        XCORE_ASSERT(mpEmitterSystem);
        mpEmitterSystem->EnableEmitterSwap(true);
    }
}

/**
  \brief Fades the loading screen loop out (now, or once it has loaded).
  \param bUnload  Unload the loop after the fade (else go back to its status before the fade).
*/
// 0x828C0E18
#line 3016
void AudioSystem::FadeOutLoadingScreen(bool bUnload)
{
    if (mLoadLoopStatus == eLoadLoopStatus_WaitingToLoad || mLoadLoopStatus == eLoadLoopStatus_Loading)
    {
        // The update retries once the loop is loaded.
        mbTryToFadeOutUnload = bUnload;
        mbTryToFadeOutLoading = true;
    }
    else if (mpLoadScreenLoop != NULL)
    {
        mStatusBeforeFade = mLoadLoopStatus;
        mbUnloadAfterFade = bUnload;
        mFadeTime = 0.0f;
        mLoadLoopStatus = eLoadLoopStatus_Fading;
    }
}

/**
  \brief Whether a loading screen loop plays.
*/
// 0x828C0E80
#line 3035
bool AudioSystem::IsLoading()
{
    return mpLoadScreenLoop != NULL;
}

/**
  \brief The debug switch of the loading screen loop.
*/
// 0x828C0EA0
#line 3043
bool AudioSystem::AllowLoadScreen()
{
    return kAllowLoadScreen;
}

/**
  \brief Whether timed speech (idle remarks) may play: not while the simulation is paused, a replay plays,
         samples are captured or a loading screen shows.
*/
// 0x828D8ED0
#line 3052
bool AudioSystem::CanPlayTimedSpeechEvents()
{
    bool blocked = false;
    if (PauseManSingleton::IsValid() && Sk8::Presentation::Get() != NULL)
    {
        blocked = PauseManSingleton::Get().IsPaused(kPAUSE_FLAG_SIM) || Sk8::Presentation::Get()->IsInReplay()
                  || AudioCoreSingleton::Get().IsInSampleCapture() || IsLoading();
    }
    return !blocked;
}

/**
  \brief The camera man's idle remarks outside challenges: after AbsenceTime without the player's input once
         the player is back, and every IdleTime without input.
  \param t  Frame time in seconds.
*/
// 0x828ED658
#line 3065
void AudioSystem::CheckForCMIdleSpeech(float t)
{
    if (IsInChallenge())
        return;

    if (mbIsPlayerProvidingInput)
    {
        if (mAbsenceTime >= GlobalAttributeCollectionSingleton::Get().aud_cm_speechtuning_default->AbsenceTime()
            && !Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Voices) && CanPlayTimedSpeechEvents())
        {
            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0835_ProlongedGameAbsence, 0);
        }
        mAbsenceTime = 0.0f;
        mIdleTime = 0.0f;
        return;
    }

    mIdleTime += t;
    mAbsenceTime += t;
    if (mIdleTime >= GlobalAttributeCollectionSingleton::Get().aud_cm_speechtuning_default->IdleTime())
    {
        if (!Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Voices) && CanPlayTimedSpeechEvents())
            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0836_Gen_Idle, 0);
        mIdleTime = 0.0f;
    }
}

/**
  \brief The audio material of a collision surface: the audio surface types are the materials, after Undefined.
  \param surface  The surface's audio type.
  \return         The material, eAudioMaterialType_Max for none.
*/
// 0x828C0EC0
#line 3106
eAudioMaterialTypes AudioSystem::GetAudioMaterial(const pegasus::tAudioSurfaceType surface) const
{
    if (surface == pegasus::eAudioSurfaceType_Undefined)
        return eAudioMaterialType_Max;

    const eAudioMaterialTypes material = static_cast<eAudioMaterialTypes>(surface - 1);
    if (material > eAudioMaterialType_Max)
        return eAudioMaterialType_Max;
    if (material < eAudioMaterialType_Asphalt_Smooth)
        return eAudioMaterialType_Max;
    return material;
}

/**
  \brief A movie plays: the system music player's background music is overridden.
*/
// 0x828C0EF0
#line 3124
void AudioSystem::PauseForMovie()
{
    XMPOverrideBackgroundMusic();
    mbPausedForMovie = true;
}

/**
  \brief The movie is over: the system music player's background music comes back.
*/
// 0x828C0F38
#line 3136
void AudioSystem::ResumeAfterMovie()
{
    XMPRestoreBackgroundMusic();
    mbPausedForMovie = false;
}

/**
  \brief Loads the whoosh-by splice bank.
*/
// 0x828FC288
#line 3152
void AudioSystem::LoadWhooshData()
{
    AudioAssetManagerSingleton::Get().SyncLoad("Sk8_Whsh_Bys.bnk", eBankID_System, kSystemAsset_Whooshes, eAssetType_SplicerData, SPLICE_TYPE_WHOOSHES);
}

/**
  \brief Unloads the whoosh-by splice bank.
*/
// 0x828FE518
#line 3158
void AudioSystem::UnloadWhooshData()
{
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_Whooshes);
}

/**
  \brief Loads the grunt splice bank.
*/
// 0x828FC318
#line 3168
void AudioSystem::LoadGruntData()
{
    AudioAssetManagerSingleton::Get().SyncLoad("Skate_Grunts.bnk", eBankID_System, kSystemAsset_Grunts, eAssetType_SplicerData, SPLICE_TYPE_GRUNTS);
}

/**
  \brief Unloads the grunt splice bank.
*/
// 0x828FE598
#line 3174
void AudioSystem::UnloadGruntData()
{
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_Grunts);
}

/**
  \brief Loads the cloth foley bank and makes the foley utility sound object.
*/
// 0x828FC3A8
#line 3186
void AudioSystem::LoadFoleyData()
{
    AudioAssetManagerSingleton::Get().SyncLoad("Foley_Cloth.abk", eBankID_System, kSystemAsset_FoleyCloth, eAssetType_AEMSBank, 0);
    mpUtility = new Csis::C_foley_utility;
}

/**
  \brief Frees the foley utility sound object and unloads the cloth foley bank.
*/
// 0x828FE618
#line 3192
void AudioSystem::UnloadFoleyData()
{
    if (mpUtility != NULL)
    {
        delete mpUtility;
        mpUtility = NULL;
    }
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_System, kSystemAsset_FoleyCloth);
}

/**
  \brief The hardness of a material against others: fixed for the skater's board and body, else its sfx
         mapping's (printed with the kShowHardnessSurface debug switch).
  \param material  The material.
  \return          Its hardness.
*/
// 0x828D8FC8
#line 3221
eMaterialHardness AudioSystem::GetAdjustedHardness(eAudioMaterialTypes material) const
{
    eMaterialHardness hardness;
    switch (material)
    {
        case eAudioMaterialType_Board:
        case eAudioMaterialType_Head:
        case eAudioMaterialType_Leg:
        case eAudioMaterialType_Arm:
        case eAudioMaterialType_Foot:
            hardness = eMaterialHardness_Medium;
            break;

        case eAudioMaterialType_Truck:
            hardness = eMaterialHardness_Hard;
            break;

        case eAudioMaterialType_Torso:
        case eAudioMaterialType_Skin:
        case eAudioMaterialType_Denim:
        case eAudioMaterialType_Cotton:
            hardness = eMaterialHardness_Soft;
            break;

        default:
            hardness = GetMaterialHardness(material);
            if (kShowHardnessSurface)
            {
                switch (hardness)
                {
                    case eMaterialHardness_Soft:
#line 3251
                        XCORE_PRINT("AudioSFX", "[AUDIOSFX] Surface mapped: From MaterialType: %d, to eMaterialHardness_Soft\n", material);
                        break;
                    case eMaterialHardness_Medium:
#line 3254
                        XCORE_PRINT("AudioSFX", "[AUDIOSFX] Surface mapped: From MaterialType: %d, to eMaterialHardness_Medium\n", material);
                        break;
                    case eMaterialHardness_Hard:
#line 3257
                        XCORE_PRINT("AudioSFX", "[AUDIOSFX] Surface mapped: From MaterialType: %d, to eMaterialHardness_Hard\n", material);
                        break;
                    case eMaterialHardness_Num:
#line 3260
                        XCORE_PRINT("AudioSFX", "[AUDIOSFX] Surface mapped: From MaterialType: %d, to eMaterialHardness_Num\n", material);
                        break;
                    default:
                        break;
                }
            }
            break;
    }
    return hardness;
}

/**
  \brief A cut scene (NIS) starts loading.
  \param sceneType  The scene.
*/
// 0x828C0FF8
#line 3277
void AudioSystem::NotifyNISLoadStart(Sk8::Scene::eSceneType sceneType)
{
    XCORE_PRINT("Scene", "[Scene] AudioSystem::NotifyNISLoadStart %d\n", sceneType);
}

/**
  \brief A cut scene (NIS) starts playing: the music pauses (not for the view mode).
  \param sceneType  The scene.
*/
// 0x828D91D0
#line 3284
void AudioSystem::NotifyNISPlaybackStart(Sk8::Scene::eSceneType sceneType)
{
    XCORE_PRINT("Scene", "[Scene] AudioSystem::NotifyNISPlaybackStart %d\n", sceneType);
    if (sceneType != Sk8::Scene::SCENE_TYPE_VIEW_MODE)
        MusicSystemSingleton::Get().MusicTrigger(MusicSystem::ALL_PAUSE);
    mCurrentSceneType = sceneType;
}

/**
  \brief The cut scene (NIS) is over: the music resumes and the NIS speech ends.
*/
// 0x828F5E80
#line 3301
void AudioSystem::NotifyNISPlaybackFinish()
{
    XCORE_PRINT("Scene", "[Scene] AudioSystem::NotifyNISPlaybackFinish\n");
    MusicSystemSingleton::Get().MusicTrigger(MusicSystem::ALL_RESUME);
    Sk8SpeechSystemSingleton::Get().FinishNIS();
    mCurrentSceneType = Sk8::Scene::SCENE_TYPE_NONE;
}

/**
  \brief The cut scene (NIS) is unloaded.
*/
// 0x828C1058
#line 3316
void AudioSystem::NotifyNISUnloadFinish()
{
    XCORE_PRINT("Scene", "[Scene] AudioSystem::NotifyNISUnloadFinish\n");
}

/**
  \brief NIS sound effects: nothing in this version.
*/
// 0x828C10B0
#line 3323
void AudioSystem::PlayNISSfx(int id)
{
}

/**
  \brief Queues an NIS speech sample (not in online or party play games).
  \param character  Who speaks.
  \param id         The sample.
*/
// 0x828F5F98
#line 3328
void AudioSystem::QueueNISSpeech(eSk8Characters character, int id)
{
    if (!mbIsOnlineGame && mGameMode != Sk8::BE::CommonBackEnd::GM_PartyPlay)
        Sk8SpeechSystemSingleton::Get().QueueNISSpeech(character, id);
}

/**
  \brief Plays a queued NIS speech sample (not in online or party play games).
  \param character  Who speaks.
  \param id         The sample.
*/
// 0x828F6028
#line 3336
void AudioSystem::PlayNISSpeech(eSk8Characters character, int id)
{
    if (!mbIsOnlineGame && mGameMode != Sk8::BE::CommonBackEnd::GM_PartyPlay)
        Sk8SpeechSystemSingleton::Get().PlayNISSpeech(character, id);
}

/**
  \brief Whether an NIS speech sample is queued (always true in online and party play games, where none is).
  \param character  Who speaks.
  \param id         The sample.
*/
// 0x828F60B8
#line 3344
bool AudioSystem::IsSpeechQueued(eSk8Characters character, int id)
{
    if (mbIsOnlineGame || mGameMode == Sk8::BE::CommonBackEnd::GM_PartyPlay)
        return true;
    return Sk8SpeechSystemSingleton::Get().IsNISSpeechQueued(character, id);
}

/**
  \brief NIS music: nothing in this version.
*/
// 0x828C10B8
#line 3353
void AudioSystem::QueueNISMusic(int id)
{
}

// 0x828C10C0
#line 3358
void AudioSystem::PlayNISMusic(int id)
{
}

/**
  \brief Queues the post's NIS speech sample.
  \param id  The sample.
*/
// 0x828F6158
#line 3363
void AudioSystem::QueueNISPost(int id)
{
    mNISPost = id;
    Sk8SpeechSystemSingleton::Get().QueueNISSpeech(eSk8Character_Post, id);
}

/**
  \brief Plays the queued post sample.
*/
// 0x828F61E8
#line 3369
void AudioSystem::PlayNISPost()
{
    Sk8SpeechSystemSingleton::Get().PlayNISSpeech(eSk8Character_Post, mNISPost);
}

/**
  \brief Whether the post sample is queued.
*/
// 0x828F6270
#line 3374
bool AudioSystem::IsPostQueued()
{
    return Sk8SpeechSystemSingleton::Get().IsNISSpeechQueued(eSk8Character_Post, mNISPost);
}

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

/**
  \brief Debug rendering: the audio volumes (spheres) of the emitter system, with the post effects off.
*/
// 0x828FE6E0
#line 3386
void AudioSystem::Render()
{
    if (!kRenderAudioSpheres)
        return;

    if (kbEnablePostFX)
        kbEnablePostFX.Set(false);
    if (mpEmitterSystem != NULL)
    {
        AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
        AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
        mpEmitterSystem->RenderAudioVolumes();
    }
}

/**
  \brief Whether the game runs at normal speed (not in slow or fast motion).
*/
// 0x828CEC98
#line 3411
bool AudioSystem::IsRegularConditions()
{
    const float gameSpeed = Sk8::Presentation::Get()->GetAudioPresentation().GetGameSpeed();
    return gameSpeed >= 1.0f && gameSpeed <= 1.0f;
}

/**
  \brief The attribute key of a surface pattern's name.
  \param surfacePattern  The pattern.
  \return                Its key, 0 for none.
*/
// 0x828C10C8
#line 3425
unsigned __int64 AudioSystem::SurfacePatternToKey(pegasus::tSurfacePatternType surfacePattern)
{
    unsigned __int64 key = 0;
    switch (surfacePattern)
    {
        case pegasus::eSurfacePatternType_SpiderCrack:
            key = Attrib::StringToKey("spidercrack");
            break;
        case pegasus::eSurfacePatternType_Square2x2:
            key = Attrib::StringToKey("square_2_x_2");
            break;
        case pegasus::eSurfacePatternType_Square4x4:
            key = Attrib::StringToKey("square_4_x_4");
            break;
        case pegasus::eSurfacePatternType_Square8x8:
            key = Attrib::StringToKey("square_8_x_8");
            break;
        case pegasus::eSurfacePatternType_Square12x12:
            key = Attrib::StringToKey("square_12_x_12");
            break;
        case pegasus::eSurfacePatternType_Square24x24:
            key = Attrib::StringToKey("square_24_x_24");
            break;
        case pegasus::eSurfacePatternType_IrregularSmall:
            key = Attrib::StringToKey("irregular_small");
            break;
        case pegasus::eSurfacePatternType_IrregularMedium:
            key = Attrib::StringToKey("irregular_medium");
            break;
        case pegasus::eSurfacePatternType_IrregularLarge:
            key = Attrib::StringToKey("irregular_large");
            break;
        case pegasus::eSurfacePatternType_Slats:
            key = Attrib::StringToKey("slats");
            break;
        case pegasus::eSurfacePatternType_Sidewalk:
            key = Attrib::StringToKey("sidewalk");
            break;
        case pegasus::eSurfacePatternType_BrickTileRandomSize:
            key = Attrib::StringToKey("brick_tile_random_size");
            break;
        case pegasus::eSurfacePatternType_MiniTile:
            key = Attrib::StringToKey("mini_tile");
            break;
        case pegasus::eSurfacePatternType_Special1:
            key = Attrib::StringToKey("special_1");
            break;
        case pegasus::eSurfacePatternType_Special2:
            key = Attrib::StringToKey("special_2");
            break;
        default:
            break;
    }
    return key;
}

/**
  \brief The wheels of the computer skaters (the player state manager's), hard without one.
*/
// 0x828C1278
#line 3488
eWheelType AudioSystem::GetNPCWheelType()
{
    CSTATEMGR_Player *playerStateManager = static_cast<CSTATEMGR_Player *>(mStateManagers[eMM_PLAYER]);
    if (playerStateManager != NULL)
        return playerStateManager->GetNPCWheelType();
    return eWheelType_Hard;
}

/**
  \brief Waits for the audio core's update to finish (what was the reverb update).
*/
// 0x828D92B8
#line 3506
void AudioSystem::UpdateReverb()
{
    AudioCore &audioCore = AudioCoreSingleton::Get();
    audioCore.GetSystemPointer()->Lock();
    audioCore.GetSystemPointer()->Unlock();
}

/**
  \brief The music volume the listener is in.
  \return  The volume, NULL when none.
*/
// 0x828CECE0
#line 3517
tMusicVolumeInfo *AudioSystem::GetCurrentMusicVolume()
{
    if (mpEmitterSystem != NULL)
        return mpEmitterSystem->GetCurrentMusicVolume();
    return NULL;
}

/**
  \brief The reverb volume the listener is in.
  \param pevs  Receives the volume's status.
  \return      pevs, NULL when there is none.
*/
// 0x828ED8D0
#line 3524
tEmitterVolumeStatus *AudioSystem::GetCurrentReverbVolume(tEmitterVolumeStatus *pevs)
{
    if (mpEmitterSystem != NULL)
        return mpEmitterSystem->GetCurrentReverbVolume(pevs);
    return NULL;
}

/**
  \brief Plays a crowd reaction to a skater's score.
  \param skaterID       The skater.
  \param score          The score.
  \param wipedOutScore  The score lost in a wipe out.
  \param local          Whether the skater is the local player.
*/
// 0x828C1298
#line 3532
void AudioSystem::PlayCrowdSound(int skaterID, int score, int wipedOutScore, bool local)
{
#line 3539
    XCORE_PRINT("AudioCrowds", "[CROWDS] PlayCrowdSound skaterID=%d, score=%d, wipedOutScore=%d\n", skaterID, score, wipedOutScore);
    static_cast<CSTATEMGR_Crowd *>(mStateManagers[eMM_CROWD])->PlayCrowdSound(skaterID, score, wipedOutScore, local);
}

/**
  \brief Takes the presentation's game state (challenge, input, progression ranks, online game, game mode) and
         the local skater's scores; a score gain makes the announcer (mega ramp, street skating, jams, best
         tricks, demos) or, outside challenges, the camera man react.
  \param dt  Frame time in seconds.
*/
// 0x828F62F8
#line 3551
void AudioSystem::UpdatePresentationData(float dt)
{
    const AudioPresentation &audioPresentation = Sk8::Presentation::Get()->GetAudioPresentation();
    const AudioPresentation::GlobalData *globalData = audioPresentation.GetGlobalData();
    if (globalData != NULL)
    {
        if (mChallengeType != Sk8::Challenge::eChallengeTypes_Unknown && globalData->challengeType == Sk8::Challenge::eChallengeTypes_Unknown)
            mJustFinishedChallenge = true;
        mChallengeType = globalData->challengeType;
        mbIsPlayerProvidingInput = globalData->isPlayerProvidingInput != 0;
        mHeroProgressionRank = static_cast<Sk8::BE::ProfileBackEnd::eProgressionRank>(globalData->heroRank);
        mAntiHeroProgressionRank = static_cast<Sk8::BE::ProfileBackEnd::eProgressionRank>(globalData->antiHeroRank);
        // Debug console overrides (0: off, else the rank + 1).
        if (kForceHeroRank > 0)
            mHeroProgressionRank = static_cast<Sk8::BE::ProfileBackEnd::eProgressionRank>(kForceHeroRank - 1);
        if (kForceAntiHeroRank > 0)
            mAntiHeroProgressionRank = static_cast<Sk8::BE::ProfileBackEnd::eProgressionRank>(kForceAntiHeroRank - 1);
        mbIsOnlineGame = globalData->isInOnlineGame != 0;
        mGameMode = static_cast<Sk8::BE::CommonBackEnd::GameMode>(globalData->gameMode);
        if (kForceCMSpeechInFreeSkate)
            mGameMode = Sk8::BE::CommonBackEnd::GM_SinglePlayer;
    }

    const AudioPresentation::SkaterData *localSkater = audioPresentation.GetLocalSkater();
    if (localSkater == NULL)
        return;

    mScore = localSkater->score;
    if (mScore != 0)
        mPreviousScore = mScore;
    mPreviousLineScore = mLineScore;
    mCondPrevScore = mCondScore;
    mLineScore = localSkater->linescore;
    mCondScore = localSkater->announcerscore;

    if (mCondScore != mCondPrevScore)
    {
        mLastCondScoreChange = mCondScore - mCondPrevScore;
        if (kConditionedScoreOutput)
        {
#line 3623
            XCORE_PRINT("Audio", "AUDIO: - CONDITIONED SCORE CHANGE: %d\n", mCondScore - mCondPrevScore);
        }
    }
    if (mLineScore != mPreviousLineScore)
    {
        mLastLineScoreChange = mLineScore - mPreviousLineScore;
        if (kConditionedScoreOutput)
        {
#line 3635
            XCORE_PRINT("Audio", "AUDIO: - LINE SCORE CHANGE: %d\n", mLineScore - mPreviousLineScore);
        }
    }

    const int scoreChange = AudioSystemSingleton::Get().UseLineScore() ? mLineScore - mPreviousLineScore : GetPlayerScoreChange();
    if (scoreChange <= 0)
        return;

    if (AudioSystemSingleton::Get().IsXGamesChallenge())
    {
        if (scoreChange > mAnnouncerMinScore)
            Sk8SpeechSystemSingleton::Get().PlayAnnouncerSpeech(kSPCH3_EventID_A0108_47_PositiveTrickResponse, kSPCH3_Invalid_Char_ID);
    }
    else if (AudioSystemSingleton::Get().IsCommunityChallenge())
    {
        if (scoreChange > mAnnouncerMinScore)
            Sk8SpeechSystemSingleton::Get().PlayAnnouncerSpeech(kSPCH3_EventID_A0409_46_PositiveReaction, kSPCH3_Invalid_Char_ID);
    }
    else if (!AudioSystemSingleton::Get().IsInChallenge())
    {
        // The camera man reacts to scores above the minimum for the player's higher progression rank.
        Sk8::BE::ProfileBackEnd::eProgressionRank rank = mHeroProgressionRank;
        if (rank <= mAntiHeroProgressionRank)
            rank = mAntiHeroProgressionRank;
        if (static_cast<float>(scoreChange) > Sk8SpeechSystemSingleton::Get().GetCMMinReactionScore(rank))
            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0943_GeneralAttaboys, 0);
    }
}

/**
  \brief After a challenge, the end of challenge greeting cooldown (EndOfChallengeGreetCooldown) runs while timed
         speech may play.
  \param dt  Frame time in seconds.
*/
// 0x828D9340
#line 3683
void AudioSystem::UpdateEndOfChallengeTimer(float dt)
{
    if (!mJustFinishedChallenge || !CanPlayTimedSpeechEvents())
        return;

    mEOCTimer += dt;
    if (mEOCTimer > GlobalAttributeCollectionSingleton::Get().aud_cm_speechtuning_default->EndOfChallengeGreetCooldown())
    {
        mEOCTimer = 0.0f;
        mJustFinishedChallenge = false;
    }
}

/**
  \brief Whether the listener is in the X Games arena (an emitter system notification volume).
*/
// 0x828ED8F0
#line 3696
bool AudioSystem::IsInXGames()
{
    if (mpEmitterSystem != NULL)
    {
        float notifyDistance;
        if (mpEmitterSystem->CheckForNotification(eNotifyType_XGamesArena, notifyDistance) == eNotifyType_XGamesArena)
            return true;
    }
    return false;
}

/**
  \brief Handler of cMsgFilmReplayFinished: the pause menu object hears of it; the film challenge replay is over.
  \param msg  The message.
*/
// 0x828C1330
#line 3709
void AudioSystem::AudioFilmReplayFinishedMsg(const cMsgFilmReplayFinished &msg)
{
    if (pPauseSFXObj != NULL)
        pPauseSFXObj->FilmReplayFinished();
    mbInFilmReplayChallenge = false;
}
} // namespace Audio
} // namespace Sk8
