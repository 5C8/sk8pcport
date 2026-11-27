// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::MusicSystem: the music modes and triggers (front end, environment, iPod), the music state
/// machine, the PathLib streams and their channel maps, play lists and song choice, the music volume and
/// the positional music of the world's music volumes (rock star zones).

#include "musicsystem.h"

#include "musicdspvoice.h"
#include "audio/audioassetmanager.h"
#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/emittersystem.h"
#include "audio/microphone.hpp"
#include "audio/SFXObj/SFXObj_Music.hpp"
#include "be/be.h"
#include "be/be_profile.h"
#include "fe/fe.h"
#include "generated/attribsys/classes/aud_emitter.h"
#include "generated/attribsys/classes/aud_fehud.h"
#include "juice/juicehookmanager.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/state/chasemanager.h"
#include "path/ipathtoreal.h"
#include "path/pathtorwaudiocore.h"
#include "presentation/presentation.h"
#include "presentation/visualdirector/vdpresentationstate.h"
#include "util/globalattributecollection.h"

#include <string.h>
#include <xtl.h>

// The prints and asserts report the original source lines (#line before each).

/// Map file load IDs (FileLoadComplete's loadID, the sfxID of the map load tasks).
#define MUSIC_FILE_WORLD 0
#define MUSIC_FILE_GAME 1
#define MUSIC_FILE_IPOD 2

/// PathLib pitch multiplier of normal speed (4096 = 1.0).
#define MUSIC_PITCHMULT_NORMAL 4096
/// PathLib full volume of a track or channel set.
#define MUSIC_PATH_VOLUME_FULL 127
/// PathLib channel set pan size covering all speakers.
#define MUSIC_PATH_PANSIZE_FULL 0x4000
/// PathLib channel set angle and distance scale (1.0 = 0x4000).
#define MUSIC_PATH_POSITION_SCALE 16384.0f
/// PathLib fade number the pitch fades use.
#define MUSIC_PITCH_FADE_NUM 1

/// PATH_setdebugchannels modes: the channels set at initialization, and changed by the console variables.
#define MUSIC_PATH_DEBUG_INIT 1
#define MUSIC_PATH_DEBUG_UPDATE 2
/// PathLib debug channels, named for the kDebug* console variables that select them.
#define MUSIC_PATH_DEBUG_OVERLAYS 0x1
#define MUSIC_PATH_DEBUG_STREAMS 0x2
#define MUSIC_PATH_DEBUG_CONTROLLER 0x4
#define MUSIC_PATH_DEBUG_VOLUMES 0x8
#define MUSIC_PATH_DEBUG_FADES 0x10
#define MUSIC_PATH_DEBUG_EVENTS 0x20
#define MUSIC_PATH_DEBUG_STATUS 0x40
#define MUSIC_PATH_DEBUG_ERRORS 0x100
#define MUSIC_PATH_DEBUG_FILES 0x200
#define MUSIC_PATH_DEBUG_FXBUS 0x400
#define MUSIC_PATH_DEBUG_TIMING 0x800
#define MUSIC_PATH_DEBUG_ROUTING 0x1000
#define MUSIC_PATH_DEBUG_POSITIONAL 0x2000
#define MUSIC_PATH_DEBUG_THREADS 0x4000

/// aud_playlists collections (Attrib::StringToKey of the names where known).
#define MUSIC_PLAYLIST_IPOD 0xE7CC11BB107155ECull               ///< "ipod_playlist": every iPod song
#define MUSIC_PLAYLIST_MAINMENU 0xDE63C26DA486B5C0ull           ///< "mainmenu_playlist"
#define MUSIC_PLAYLIST_CAC 0x82BE3BCC575FA538ull                ///< "cac_playlist" (create a skater)
#define MUSIC_PLAYLIST_SKATESHOP_HERO 0xBF6605BFC1406FD7ull     ///< the hero skate shop's (name unknown)
#define MUSIC_PLAYLIST_SKATESHOP_ANTIHERO 0xAF42B7020DA1B5EFull ///< the anti-hero skate shop's (name unknown)
#define MUSIC_PLAYLIST_ADIDAS_SHOP 0x3F6DD1C6BA2435A6ull        ///< "adidas_shop_playlist"
#define MUSIC_IPOD_RESUME_PLAYLIST_KEY 0xFB6F3EEEB355D7E6ull    ///< "replay_playlist" (film challenge replay)
#define MUSIC_PLAYLIST_XGAMES 0x6EDB3B681B356252ull             ///< "xgames_playlist": the X Games arena
#define MUSIC_PLAYLIST_WAREHOUSE 0xDD4A868619728EB1ull          ///< the warehouse's (name unknown)
/// aud_music collection "default": the music tweaks.
#define MUSIC_TWEAKS_DEFAULT_KEY 0xD7EDBD362D7D2152ull
/// Key of the aud_music collection "dsp_info" (Attrib::StringToKey("dsp_info")): the DSP settings a voice starts with.
#define MUSIC_DSP_INFO_KEY 0x0805BEC9C8BADDF4ull

namespace Sk8 {
namespace Audio {

const char *sPartNames_ipod[69] = {
    "IPOD_INVALID",
    "AgentOrange_NoSuchThing",
    "Airbourne_LetsRide",
    "BadBrains_IAgainstI",
    "BandOfHorses_TheFuneral",
    "BeatBeatBeat_SinkingSlow",
    "BlackFlag_SixPack",
    "BookerT_GreenOnions",
    "BookerT_GreenOnions_Looping",
    "Challenger_InputTheOutput",
    "CheapTrick_Surrender",
    "ChildrenOfBodom_HateCrewDeath",
    "DavidBowie_QueenBitch",
    "DeadPrez_HipHop",
    "Devo_GutFeeling",
    "EddieRapLife_PushinWood",
    "EricBRakim_Juice",
    "EricBRakim_JuiceDanRmx",
    "Escaleda_GoItAlone",
    "FilthyThievingBastards_DrugLord",
    "Gangstarr_NowYoureMine",
    "GangStarr_NowYoureMineRemix",
    "Hit_Drama",
    "MacMall_PerfectPoison",
    "Motorhead_WeAreMotorhead",
    "Nirvana_LoungeAct",
    "Nirvana_LoungeActZtripRmx",
    "Nwa_ExpressYourself",
    "ReneeRenee_StandUpTalkEnough",
    "RickJames_GiveItToMe",
    "RickRoss_Hustlin",
    "RickRoss_HustlinRmx",
    "RiverCityTanlines_BlackKnight",
    "STREETS_GeorgiaStreet",
    "SickerThanOthers_FaceAway",
    "SisterNancy_BamBam",
    "Slayer_ReignInBlood",
    "TheBriefs_PoorAndWeird",
    "TheCoup_RideTheFence",
    "TheDwarves_Massacre",
    "TheExplodingHearts_YourShadow",
    "TheFalcon_Blackout",
    "TheMagSeven_DickCemetery",
    "TheRamones_PsychoTherapy",
    "TheReturnables_TeenageImposter",
    "TheSexPistols_PrettyVacant",
    "TheStarsMisplaced_ProphetsAndKings",
    "TheWhiteStripes_GirlYouHaveNoFaith",
    "TommyG_CanIGetAPieceOfPeace",
    "TommyG_Diy",
    "TommyG_ElAltoElFuego",
    "TommyG_EveryoneUnderTheSun",
    "TommyG_FallRise",
    "TommyG_FollowNone",
    "TroubleAndrew_ChaseMoney",
    "ValiantThor_ManBehindTheCurtain",
    "XXXChange_EverythingsSpinning",
    "XXXChange_GrowANewBody",
    "XXXChange_MagicMagnetic",
    "XXXChange_WowDoubleWow",
    "Ztrip_3Piece",
    "Ztrip_808Method",
    "Ztrip_AddisonFaceplant",
    "Ztrip_Devastation",
    "Ztrip_DubRocks",
    "Ztrip_KingTaco",
    "Ztrip_SnakeEyes",
    "Ztrip_TillTheWheelsFallOff",
    "ZZTop_JustGotPaid"
};
const char *sPartNames_env6chan[5] = { "ENV6CHAN_INVALID", "Dan_pa", "TommyG_pa", "XXXChange_pa", "Ztrip_pa" };
unsigned int sPartIDs_ipod[69] = {
    0,
    0x85636edeu,
    0x43736d6cu,
    0x91ddfc88u,
    0xd048cb35u,
    0xcefc1a35u,
    0xe8898c73u,
    0x483c00e6u,
    0xb0cbc85du,
    0x38da0220u,
    0x85082061u,
    0x23d913b1u,
    0x817e9e4fu,
    0x570c37a0u,
    0xcac97f61u,
    0x5d94d717u,
    0xef6e7e32u,
    0x20180bdcu,
    0xb8023dddu,
    0x3e74136eu,
    0x27fe71a3u,
    0xefd8f048u,
    0x5dd9e273u,
    0x462beb81u,
    0x74c862c3u,
    0x367e8a9au,
    0x122290cau,
    0xc19ac612u,
    0x9365ceb8u,
    0xbb76b45fu,
    0x9ead6c0u,
    0x2f6dc5d7u,
    0x74fb7b6au,
    0xfce33c08u,
    0x48e0b4ebu,
    0xcc59f33cu,
    0x5052c5b5u,
    0x4103373u,
    0x27623ee7u,
    0xa873a735u,
    0xbddfbf10u,
    0xc115ca72u,
    0xf1c588b9u,
    0xe5350c72u,
    0xc69551du,
    0x3a5d974du,
    0xa87fcccdu,
    0xa5b59f2du,
    0xb9e7fedbu,
    0x556022ccu,
    0x4f00ff2eu,
    0x435694e8u,
    0x348df4b8u,
    0xe8a784e9u,
    0x94da5253u,
    0x61a26552u,
    0x33bb5835u,
    0xc793bbafu,
    0x96f219e0u,
    0xc07826acu,
    0xb415e65bu,
    0xeab28903u,
    0x80fb2b32u,
    0xbf6204c4u,
    0x3308f3ffu,
    0x28547b72u,
    0x93a3456au,
    0x8541c43au,
    0x98e4c19eu
};
unsigned int sPartIDs_env6chan[5] = { 0, 0xcf03a47au, 0x2b656c04u, 0x55a47635u, 0xaa808a40u };
const char *sPartNames_env3chan[37] = {
    "ENV3CHAN_INVALID",
    "AgentOrange",
    "Airbourne",
    "BadBrains",
    "BeatBeatBeat",
    "BlackFlag",
    "Challenger",
    "CheapTrick",
    "ChildrenOfBodom",
    "DavidBowie",
    "DeadPrez",
    "Devo",
    "EddieRapLife",
    "EricB",
    "FilthyThievingBastards",
    "GangStarr",
    "Motorhead",
    "Nirvana",
    "NWA",
    "RickJames",
    "RickRoss",
    "RiverCityTanlines",
    "STREETS",
    "SickerThanOthers",
    "SisterNancy",
    "Slayer",
    "TheCoup",
    "TheDwarves",
    "TheExplodingHearts",
    "TheFalcon",
    "TheMagSeven",
    "TheRamones",
    "TheReturnables",
    "TheSexPistols",
    "StarsMisplaced",
    "ValientThorr",
    "ZZTop"
};
unsigned int sPartIDs_env3chan[37] = {
    0,
    0xb4de04bfu,
    0x7954b3fbu,
    0x563e571au,
    0x5cdb1b48u,
    0x97fd0c8bu,
    0x80c7d049u,
    0xed74d352u,
    0xbd1a86a3u,
    0xbd044cf2u,
    0x6b9ce3u,
    0xe6326a42u,
    0x22571652u,
    0xac98b359u,
    0x842e9976u,
    0xaa3918fdu,
    0x312b7697u,
    0xd60df083u,
    0x2dc3a45au,
    0xc7878aedu,
    0x25183ec4u,
    0x91059713u,
    0x70909e9eu,
    0x61b3d035u,
    0x89de9907u,
    0x5fe6bf84u,
    0xa0a0c72cu,
    0x2813af31u,
    0x138830a6u,
    0x51ec48c8u,
    0xe960d94bu,
    0x2b48e2cau,
    0xa814b5bcu,
    0x81c49093u,
    0xa9fd3fb3u,
    0xeb6e0f96u,
    0xae19495bu
};
const char *sPartNames_garage_band[2] = { "GARAGE_BAND_INVALID", "garage_band" };
unsigned int sPartIDs_garage_band[2] = { 0, 0x9259e594u };
const char *sPartNames_quad[30] = {
    "QUAD_INVALID",
    "AgentOrange",
    "Airbourne",
    "BadBrains",
    "BlackFlag",
    "BookerT",
    "CheapTrick",
    "ChildrenOfBodom",
    "DavidBowie",
    "DeadPrez",
    "Devo",
    "EddieRapLife",
    "EricB",
    "GangStarr",
    "Hit",
    "Motorhead",
    "Nirvana",
    "NWA",
    "RickJames",
    "RickRoss",
    "RiverCityTanlines",
    "STREETS",
    "Slayer",
    "TheBriefs",
    "TheCoup",
    "TheExplodingHearts",
    "TheRamones",
    "TheSexPistols",
    "ValientThorr",
    "ZZTop"
};
unsigned int sPartIDs_quad[30] = {
    0,
    0x28f13e14u,
    0xb2f9410u,
    0xe819372fu,
    0x29d7eca0u,
    0xb01fa1ffu,
    0xbaabb607u,
    0x10246278u,
    0x8a3b2fa7u,
    0x69b04e58u,
    0x7a36a937u,
    0x18d17a47u,
    0xc124d0eeu,
    0x3c13f912u,
    0x78113d6eu,
    0xc30656acu,
    0x3e17c758u,
    0x781158afu,
    0x59626b02u,
    0x8e5cf039u,
    0xcdf5bc28u,
    0xd89a7573u,
    0x5f68fb9u,
    0xdba48925u,
    0x8aa9e01u,
    0xee7cf85bu,
    0xf87fc57fu,
    0x478b7328u,
    0xe1e8738bu,
    0xc2a566f0u
};

typedef SingletonHolder<MusicSystem, DynamicMemorySingletonTypeTraits<MusicSystem> > MusicSystemSingleton;
typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<MicrophoneMan, DynamicMemorySingletonTypeTraits<MicrophoneMan> > MicrophoneManSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > GlobalAttributeCollectionSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;


#line 61
static cVarBoolRef kEnableMusic("Audio_Music", "kEnableMusic", "Enable Music", true, NULL);
static cVarBoolRef kEnableEnvironment("Audio_Music", "kEnableEnvironment", "Enable Ambient Music", true, NULL);

static cVarBoolRef kEnableOnscreenPrints("Audio_Music", "kEnableOnscreenPrints", "Enable On-Screen Messages", false, NULL);
static cVarBoolRef kResetMusic("Audio_Music", "kResetMusic", "Reset Music State", false, NULL);
static cVarFloatRef kGainMultiply("Audio_Music", "kGainMultiply", "Multiply Nicotine Gain", 1.0, 0.0, 4.0, NULL);
static cVarEnumRef kUsePauseFX("Audio_Music", "kUsePauseFX", "Pause Effect", 0, "Pitch down, Pitch up", NULL);
static cVarBoolRef kApplyFakeQuad("Audio_Music", "kApplyFakeQuad", "Apply Fake Quad", true, NULL);
static cVarBoolRef kStraightToDac("Audio_Music", "kStraightToDac", "Straight To DAC", false, NULL);

static cVarBoolRef kSpewPositionalDebugs("Audio_Music_Environment", "kSpewPositionalDebugs", "Positional debug spew", false, NULL);
static cVarEnumRef kDSPChannels("Audio_Music_Environment", "kDSPChannels", "DSP Channels", 1, "Quad, 5.1", NULL);
static cVarBoolRef kGlobalReverb("Audio_Music_Environment", "kGlobalReverb", "Global Reverb", true, NULL);
static cVarBoolRef kApplyDSP("Audio_Music_Environment", "kApplyDSP", "Apply DSP", true, NULL);
static cVarBoolRef kStronglyPositional("Audio_Music_Environment", "kStronglyPositional", "Strongly Positional", true, NULL);

static cVarIntRef kPlayIPodSong("Audio_Music_iPod", "kPlayIPodSong", "Play IPod Song", -1, -1, 96, NULL);

static cVarBoolRef kTestChannelConfig("Audio_Music_Channels", "kTestChannelConfig", " Test Channels", false, NULL);
static cVarEnumRef kTestChannelSource("Audio_Music_Channels", "kTestChannelSource", "Test Source Channel", 0, "FrontLeft, FrontCentre, FrontRight, BackLeft, BackRight, LFE", NULL);
static cVarEnumRef kTestChannelDestination("Audio_Music_Channels", "kTestChannelDestination", "Test Destination Channel", 0, "FrontLeft, FrontCentre, FrontRight, BackLeft, BackRight, LFE", NULL);

static cVarBoolRef kUseRwacProcessor("Audio_Music_Pathfinder", "kUseRwacProcessor", "Use Rwac Processor", false, NULL);
static cVarBoolRef kDebugOverlays("Audio_Music_Pathfinder", "kDebugOverlays", "Debug prints: overlays", false, NULL);
static cVarBoolRef kDebugStreams("Audio_Music_Pathfinder", "kDebugStreams", "Debug prints: streams", true, NULL);
static cVarBoolRef kDebugController("Audio_Music_Pathfinder", "kDebugController", "Debug prints: controller ", false, NULL);
static cVarBoolRef kDebugVolumes("Audio_Music_Pathfinder", "kDebugVolumes", "Debug prints: volumes", false, NULL);
static cVarBoolRef kDebugFades("Audio_Music_Pathfinder", "kDebugFades", "Debug prints: fades", false, NULL);
static cVarBoolRef kDebugEvents("Audio_Music_Pathfinder", "kDebugEvents", "Debug prints: events", true, NULL);
static cVarBoolRef kDebugStatus("Audio_Music_Pathfinder", "kDebugStatus", "Debug prints: status", false, NULL);
static cVarBoolRef kDebugErrors("Audio_Music_Pathfinder", "kDebugErrors", "Debug prints: errors", true, NULL);
static cVarBoolRef kDebugFiles("Audio_Music_Pathfinder", "kDebugFiles", "Debug prints: files", true, NULL);
static cVarBoolRef kDebugFXBus("Audio_Music_Pathfinder", "kDebugFXBus", "Debug prints: fxbus", false, NULL);
static cVarBoolRef kDebugTiming("Audio_Music_Pathfinder", "kDebugTiming", "Debug prints: timing", false, NULL);
static cVarBoolRef kDebugRouting("Audio_Music_Pathfinder", "kDebugRouting", "Debug prints: routing", false, NULL);
static cVarBoolRef kDebugPositional("Audio_Music_Pathfinder", "kDebugPositional", "Debug prints: positioning", false, NULL);
static cVarBoolRef kDebugThreads("Audio_Music_Pathfinder", "kDebugThreads", "Debug prints: threads", false, NULL);


static cVarEnumRef kTestChaseSong("Audio_Music_Chase", "kTestChaseSong", "Test Chase Song", 0, "Guard, Granny, Jock, Guard X-Fade", NULL);
static cVarEnumRef kTestChaseEvent("Audio_Music_Chase", "kTestChaseEvent", "Test Chase Events", 0, "chase_begin, chase_rest, chase_almost_caught, chase_caught, chase_escape, chase_end", NULL);
static cVarBoolRef kTestChaseTrigger("Audio_Music_Chase", "kTestChaseTrigger", "Trigger Selected Event", false, NULL);
static cVarIntRef kShowNumChasers("Audio_Music_Chase", "kShowNumChasers", "num chasers", 0, 0, 32, NULL);
static cVarIntRef kShowNumResters("Audio_Music_Chase", "kShowNumResters", "num resting", 0, 0, 32, NULL);
static cVarIntRef kShowIntensity("Audio_Music_Chase", "kShowIntensity", "chase intensity", 0, 0, 127, NULL);


static cVarEnumRef kTestRaceEvent("Audio_Music_Race", "kTestRaceEvent", "Test Race Events", 0, "race_countdown, race_start, race_crash, race_recover, race_win, race_lose, race_abort", NULL);
static cVarBoolRef kTestRaceTrigger("Audio_Music_Race", "kTestRaceTrigger", "Trigger Selected Event", false, NULL);
static cVarIntRef kRaceIntensity("Audio_Music_Race", "kRaceIntensity", "Race intensity", 0, 0, 12, NULL);

static cVarBoolRef kUseFunMeterForRockstar("Audio_Music_FunMeter", "kUseFunMeterForRockstar", "Use Fun Meter For Rockstar", true, NULL);
static cVarBoolRef kRockstarDebugOutput("Audio_Music_FunMeter", "kRockstarDebugOutput", "Debug Printout For Rockstar", false, NULL);

/**
  \brief Takes the audio core system: now (lockNow) or later through Lock().
  \param lockNow  Whether to lock now.
*/
// 0x828D0138
#line 119
AudioCoreLock::AudioCoreLock(bool lockNow)
: pSystem(NULL)
{
    if (lockNow)
    {
        pSystem = rw::audio::core::System::GetInstance();
        pSystem->Lock();
    }
}

/**
  \brief Locks the audio core system unless it is locked already.
*/
// 0x828C3F68
#line 126
void AudioCoreLock::Lock()
{
    if (pSystem == NULL)
    {
        pSystem = rw::audio::core::System::GetInstance();
        pSystem->Lock();
    }
}

/**
  \brief Unlocks the audio core system if it was locked.
*/
// 0x828C3FB8
#line 134
AudioCoreLock::~AudioCoreLock()
{
    if (pSystem != NULL)
        pSystem->Unlock();
}

/**
  \brief Maps an attribute key to the key used at run time (no remapping in this build).
  \param inKey  The key.
  \return       The key unchanged.
*/
// 0x828C3FD8
#line 146
unsigned __int64 MusicSystem::RemapAttribKey(unsigned __int64 inKey)
{
    return inKey;
}

/**
  \brief The collection key a reference names.
  \param refSpec  The reference.
  \return         Its collection key.
*/
// 0x828C3FE0
#line 177
unsigned __int64 MusicSystem::ResolveRefSpecKey(Attrib::RefSpec &refSpec)
{
    return refSpec.GetCollectionKey();
}

/**
  \brief Makes the music system: no streams or map files, the music states in MUSIC_INIT, the environment as
         the default mode, the iPod song list, the music tweaks and the main menu play list selected, and the
         listener for the user's own (dashboard) music.
*/
// 0x828D9E90
#line 295
MusicSystem::MusicSystem()
: mpWorldMapfile(NULL),
  mpGameMapfile(NULL),
  mpIPodMapfile(NULL),
  mActiveStreamTrackID(0),
  mpStreamImp(NULL),
  mpMusicSFXObj(NULL),
  mCurrentPlayIndex(0),
  mVolume(1.0f),
  mRockStarLevel(0.0f),
  mEnableMusic(true),
  mEnableAmbience(true),
  mWorldSoundSource(),
  mPendingTasks(),
  mTargetState(MUSIC_INIT),
  mCurrentState(MUSIC_INIT),
  mMusicTrigger(ALL_READY),
  mStateReady(false),
  mSongOver(false),
  mCurrentNodeID(-1),
  mGameState(Sk8::FE::eFEMusicState_Ignore),
  mDefaultMode(MUSIC_ENVIRONMENT),
  mLastChaseEndTime(0.0),
  mLastInGameEntryTime(0.0),
  mLastInGameExitTime(0.0),
  mAllContestRoundsOver(true),
  mQuickLoadScreen(false),
  mIsNewProfile(false),
  mReturnState(MUSIC_INIT),
  mInGameReturnState(MUSIC_INIT),
  mbInCore(false),
  mbWasInCore(false),
  mbInNotifySphere(false),
  mCurRockstarLevel(0.0f),
  mRockstarDecreaseLevel(0.0f)
{
    mpMusicDspVoice[0] = NULL;
    mpMusicDspVoice[1] = NULL;

    mIPodAttrib.Change(MUSIC_PLAYLIST_IPOD);
    mMusicTweaks.Change(MUSIC_TWEAKS_DEFAULT_KEY);
    mCurrentPlayList.Change(MUSIC_PLAYLIST_MAINMENU);

    CreateUserMusicListener();
}

// 0x828DA0E8
#line 310
MusicSystem::~MusicSystem()
{
}

/**
  \brief Sets the music's default mode: MUSIC_NONE switches the music off, MUSIC_ENVIRONMENT resets the
         music and starts the DJ environment, MUSIC_IPOD stops the stream for the iPod.
  \param mode  The new default mode.
*/
// 0x828EDE00
#line 314
void MusicSystem::SetDefaultMode(MusicSystem::eMusicMode mode)
{
    static bool sFirstTime = true;

    if (!kEnableMusic)
        return;
    if (mDefaultMode == mode && !sFirstTime)
        return;

    sFirstTime = false;

    switch (mode)
    {
    case MUSIC_NONE:
        mMusicTrigger = ALL_PAUSE;
        break;
    case MUSIC_ENVIRONMENT:
        mEnableMusic = true;
        StopStream();
        mTargetState.mMode = MUSIC_NONE;
        mCurrentState.mMode = MUSIC_NONE;
        MusicTrigger(ALL_RESET);
        EnvironmentTrigger(ENV_DJ, 0, STEREO_NORMAL, 0, -1);
        break;
    case MUSIC_IPOD:
        mEnableMusic = true;
        StopStream();
        mTargetState.mMode = MUSIC_NONE;
        mCurrentState.mMode = MUSIC_NONE;
        break;
    default:
        break;
    }

    mDefaultMode = mode;
}

// 0x828C3FF0
#line 360
bool MusicSystem::MusicSystemEnabled()
{
    return kEnableMusic;
}

// 0x828C4010
#line 365
MusicSystem::MusicState MusicSystem::GetTargetState()
{
    return mTargetState;
}

// 0x828C4048
#line 370
MusicSystem::MusicState MusicSystem::GetCurrentState()
{
    return mCurrentState;
}

/**
  \brief Sets the music sound object and hands it the world sound source's position and direction.
  \param pSFXObj  The sound object, or NULL.
*/
// 0x828C4080
#line 375
void MusicSystem::SetSFXObj(SFXObj_Music *pSFXObj)
{
    mpMusicSFXObj = pSFXObj;
    if (pSFXObj != NULL)
    {
        pSFXObj->AssignPositionVector(&mWorldSoundSource.pos);
        mpMusicSFXObj->AssignDirectionVector(&mWorldSoundSource.dir);
    }
}

/**
  \brief The iPod song playing.
  \return  The song, or IPOD_INVALID when the iPod mode does not play.
*/
// 0x828C4100
#line 389
ePart_ipod MusicSystem::CurrentSongID()
{
    if (mCurrentState.mMode != MUSIC_IPOD)
        return IPOD_INVALID;
    return mCurrentState.mStateData.ipod.song;
}

/**
  \brief The localized artist, title and album of an iPod song ("#Unknown ..." where a string is missing).
  \param songID  The song.
  \param artist  Buffer for the artist.
  \param title   Buffer for the title.
  \param album   Buffer for the album.
*/
// 0x828D0198
#line 398
void MusicSystem::GetSongInfo(ePart_ipod songID, char *artist, char *title, char *album)
{
    strcpy(artist, "#Unknown Artist");
    strcpy(title, "#Unknown Title");
    strcpy(album, "#Unknown Album");

    const unsigned int artistID = FindIPodSongStringID(songID, "_ARTIST");
    if (EA::Localizer::LocalizerManager::DoesStringExist(artistID))
        EA::Localizer::LocalizerManager::FormatString(artist, artistID);

    const unsigned int titleID = FindIPodSongStringID(songID, "_TITLE");
    if (EA::Localizer::LocalizerManager::DoesStringExist(titleID))
        EA::Localizer::LocalizerManager::FormatString(title, titleID);

    const unsigned int albumID = FindIPodSongStringID(songID, "_ALBUM");
    if (EA::Localizer::LocalizerManager::DoesStringExist(albumID))
        EA::Localizer::LocalizerManager::FormatString(album, albumID);
}

// 0x828C4128 (no beat timing in this build)
#line 428
void MusicSystem::GetTimingInfo(int &msToNextBeat, int &msToNextBar, int &msToNextPhrase)
{
}

/**
  \brief Prints a message on the screen (debug overlay) for some frames, at most once per numFrames frames
         (45 frames per second) unless forced.
  \param x           Screen column.
  \param y           Screen row.
  \param numFrames   How long the message shows, and the minimum time between messages.
  \param forcePrint  Print even when the last message is more recent.
  \param format      printf format of the message.
  \return            Whether the message was printed.
*/
// 0x828DA150
#line 446
bool DebugOverlayPrint2D(int x, int y, int numFrames, bool forcePrint, const char *format, ...)
{
    static double sLastOverlayPrint2DTime;
    static char msgbuf[512];

    if (!kEnableOnscreenPrints)
        return false;

    const double now = rw::audio::core::System::GetInstance()->GetTime();
    if (!forcePrint && now - sLastOverlayPrint2DTime < static_cast<float>(numFrames) * (1.0f / 45.0f))
        return false;

    sLastOverlayPrint2DTime = rw::audio::core::System::GetInstance()->GetTime();

    va_list val;
    va_start(val, format);
    if (format != NULL)
        vsprintf(msgbuf, format, val);

    DebugOverlaySingleton::Get().DrawText2DPersistent(x, y, xcore::tRGBA(0.5f, 0.5f, 1.0f, 1.0f), true, numFrames, msgbuf);
    return true;
}

/**
  \brief Prints a message in the world (debug overlay) at a position, at most every tenth of a second.
  \param position   World position of the message.
  \param numFrames  How long the message shows.
  \param format     printf format of the message.
*/
// 0x828DA300
#line 481
void DebugOverlayPrint3D(rw::math::vpu::Vector3 position, int numFrames, const char *format, ...)
{
    static char msgbuf[512];
    static double sLastOverlayPrint3DTime;

    if (!kEnableOnscreenPrints)
        return;
    if (rw::audio::core::System::GetInstance()->GetTime() - sLastOverlayPrint3DTime < 0.1f)
        return;

    sLastOverlayPrint3DTime = rw::audio::core::System::GetInstance()->GetTime();

    va_list val;
    va_start(val, format);
    if (format != NULL)
        vsprintf(msgbuf, format, val);

    DebugOverlaySingleton::Get().DrawText3DPersistent(position, 1000.0f, xcore::tRGBA::kBlue, numFrames, "%s", msgbuf);
}

// 0x828C4130 (no beat timing in this build)
#line 509
void MusicSystem::UpdateBeatTimer(int trackhandle)
{
}

/**
  \brief PathLib's debug print function: prints the message on the AudioMusic channel.
  \param format  printf format of the message.
  \return        0.
*/
// 0x828C4138
#line 525
int MyPATHDebugPrintFunc(const char *format, ...)
{
    char msgbuf[512] = {0};

    va_list val;
    va_start(val, format);
    if (format != NULL)
        vsprintf(msgbuf, format, val);

#line 533
    XCORE_PRINT("AudioMusic", "[MUSIC] %s", msgbuf);
    return 0;
}

/**
  \brief PathLib's progress callback: hands the progress to the music system.
*/
// 0x828EDF40
#line 539
void MusicSystem::PathLibProgressCB(int projectID, int sectionID, int partID, int nodeID)
{
    MusicSystemSingleton::Get().ProgressCallback(projectID, sectionID, partID, nodeID);
}

/**
  \brief Takes PathLib's progress: remembers the node playing; a negative node after a playing one means the
         song ended.
  \param projectID  The project.
  \param sectionID  The section.
  \param partID     The part playing.
  \param nodeID     The node playing; negative when the song is over.
*/
// 0x828DA460
#line 545
void MusicSystem::ProgressCallback(int projectID, int sectionID, int partID, int nodeID)
{
    static int sLastPartID = -1;

    if (sLastPartID != partID)
    {
        sLastPartID = partID;
#line 551
        XCORE_PRINT("AudioMusic", "[MUSIC] PathLibProgressCB - starting projectID 0x%X, sectionID 0x%X, partID %d, nodeID %d\n", projectID, sectionID, partID, nodeID);
    }

    if (nodeID < 0 && mCurrentNodeID >= 0)
    {
#line 556
        XCORE_PRINT("AudioMusic", "[MUSIC] SongOver!\n");
        MusicSystemSingleton::Get().SongOver();
    }

    mCurrentNodeID = nodeID;
}

// 0x828C4218
#line 564
void PathLibEventReleaseCB(void *event, PATHEVENTRESULT result)
{
}

/**
  \brief PathLib's event action callback: prints the action.
*/
// 0x828C4220
#line 568
void PathLibEventActionCB(const int trackhandle, const int callbackID, const int callbackVal)
{
#line 569
    XCORE_PRINT("AudioMusic", "[MUSIC] PATH.lib trackhandle=0x%X, callback ID=%d, value=%d\n", trackhandle, callbackID, callbackVal);
}

/**
  \brief The index of a 6 channel (DJ) song in sPartIDs_env6chan.
  \param songID  The song.
  \return        Its index, -1 if it is not there.
*/
// 0x828C4290
#line 581
int MusicSystem::Find6ChannelSongPlayIndex(ePart_env6chan songID)
{
    for (int playIndex = 0; playIndex < static_cast<int>(sizeof(sPartIDs_env6chan) / sizeof(sPartIDs_env6chan[0])); ++playIndex)
    {
        if (sPartIDs_env6chan[playIndex] == static_cast<unsigned int>(songID))
            return playIndex;
    }
    return -1;
}

/**
  \brief The index of a 3 channel (location) song in sPartIDs_env3chan.
  \param songID  The song.
  \return        Its index, -1 if it is not there.
*/
// 0x828C42D8
#line 594
int MusicSystem::Find3ChannelSongPlayIndex(ePart_env3chan songID)
{
    for (int playIndex = 0; playIndex < static_cast<int>(sizeof(sPartIDs_env3chan) / sizeof(sPartIDs_env3chan[0])); ++playIndex)
    {
        if (sPartIDs_env3chan[playIndex] == static_cast<unsigned int>(songID))
            return playIndex;
    }
    return -1;
}

/**
  \brief The index of a mono (garage band) song in sPartIDs_garage_band.
  \param songID  The song.
  \return        Its index, -1 if it is not there.
*/
// 0x828C4320
#line 607
int MusicSystem::FindMonoSongPlayIndex(ePart_garage_band songID)
{
    for (int playIndex = 0; playIndex < static_cast<int>(sizeof(sPartIDs_garage_band) / sizeof(sPartIDs_garage_band[0])); ++playIndex)
    {
        if (sPartIDs_garage_band[playIndex] == static_cast<unsigned int>(songID))
            return playIndex;
    }
    return -1;
}

/**
  \brief The index of a quad song in sPartIDs_quad.
  \param songID  The song.
  \return        Its index, -1 if it is not there.
*/
// 0x828C4368
#line 620
int MusicSystem::FindQuadSongPlayIndex(ePart_quad songID)
{
    for (int playIndex = 0; playIndex < static_cast<int>(sizeof(sPartIDs_quad) / sizeof(sPartIDs_quad[0])); ++playIndex)
    {
        if (sPartIDs_quad[playIndex] == static_cast<unsigned int>(songID))
            return playIndex;
    }
    return -1;
}

/// Upper-cases a string identifier in place (ASCII letters only).
#define MUSIC_STRING_TO_UPPER(stringIdentifier)                                  \
    for (char *letter = (stringIdentifier); *letter != '\0'; ++letter)           \
    {                                                                            \
        if (*letter >= 'a' && *letter <= 'z')                                    \
            *letter -= 'a' - 'A';                                                \
    }

/**
  \brief The localizer string ID of a 6 channel song's text: "ENV6CHAN_<song><suffix>" in upper case.
  \param songID     The song.
  \param suffixStr  Suffix of the text (_ARTIST, _TITLE ...), or NULL.
  \return           The string ID, 0 for an unknown song.
*/
// 0x828C43B0
#line 633
unsigned int MusicSystem::Find6ChannelSongStringID(ePart_env6chan songID, const char *suffixStr)
{
    const int playIndex = Find6ChannelSongPlayIndex(songID);
    if (playIndex < 0)
        return 0;

    char stringIdentifier[256] = {0};
    strcat(stringIdentifier, "ENV6CHAN_");
    strcat(stringIdentifier, sPartNames_env6chan[playIndex]);
    if (suffixStr != NULL)
        strcat(stringIdentifier, suffixStr);
    MUSIC_STRING_TO_UPPER(stringIdentifier)

    return EA::Localizer::LocalizerManager::StringHash(stringIdentifier);
}

/**
  \brief The localizer string ID of a 3 channel song's text: "ENV3CHAN_<song><suffix>" in upper case.
  \param songID     The song.
  \param suffixStr  Suffix of the text, or NULL.
  \return           The string ID, 0 for an unknown song.
*/
// 0x828C4598
#line 658
unsigned int MusicSystem::Find3ChannelSongStringID(ePart_env3chan songID, const char *suffixStr)
{
    const int playIndex = Find3ChannelSongPlayIndex(songID);
    if (playIndex < 0)
        return 0;

    char stringIdentifier[256] = {0};
    strcat(stringIdentifier, "ENV3CHAN_");
    strcat(stringIdentifier, sPartNames_env3chan[playIndex]);
    if (suffixStr != NULL)
        strcat(stringIdentifier, suffixStr);
    MUSIC_STRING_TO_UPPER(stringIdentifier)

    return EA::Localizer::LocalizerManager::StringHash(stringIdentifier);
}

/**
  \brief The localizer string ID of a garage band song's text: "GARAGE_BAND_<song><suffix>" in upper case.
  \param songID     The song.
  \param suffixStr  Suffix of the text, or NULL.
  \return           The string ID, 0 for an unknown song.
*/
// 0x828C4780
#line 683
unsigned int MusicSystem::FindMonoSongStringID(ePart_garage_band songID, const char *suffixStr)
{
    const int playIndex = FindMonoSongPlayIndex(songID);
    if (playIndex < 0)
        return 0;

    char stringIdentifier[256] = {0};
    strcat(stringIdentifier, "ENV1CHAN_");      // sic: the binary uses the env1chan prefix here
    strcat(stringIdentifier, sPartNames_garage_band[playIndex]);
    if (suffixStr != NULL)
        strcat(stringIdentifier, suffixStr);
    MUSIC_STRING_TO_UPPER(stringIdentifier)

    return EA::Localizer::LocalizerManager::StringHash(stringIdentifier);
}

/**
  \brief The localizer string ID of a quad song's text: "QUAD_<song><suffix>" in upper case.
  \param songID     The song.
  \param suffixStr  Suffix of the text, or NULL.
  \return           The string ID, 0 for an unknown song.
*/
// 0x828C4968
#line 708
unsigned int MusicSystem::FindQuadSongStringID(ePart_quad songID, const char *suffixStr)
{
    const int playIndex = FindQuadSongPlayIndex(songID);
    if (playIndex < 0)
        return 0;

    char stringIdentifier[256] = {0};
    strcat(stringIdentifier, "QUAD_");
    strcat(stringIdentifier, sPartNames_quad[playIndex]);
    if (suffixStr != NULL)
        strcat(stringIdentifier, suffixStr);
    MUSIC_STRING_TO_UPPER(stringIdentifier)

    return EA::Localizer::LocalizerManager::StringHash(stringIdentifier);
}

/**
  \brief The number of iPod songs (sPartIDs_ipod), none while the music is disabled.
*/
// 0x828C4B50
#line 735
int MusicSystem::GetNumIPodSongs()
{
    if (!kEnableMusic)
        return 0;
    return sizeof(sPartIDs_ipod) / sizeof(sPartIDs_ipod[0]);
}

/**
  \brief The index of an iPod song in the "ipod_playlist" song list.
  \param songID  The song.
  \return        Its index, -1 if it is not there.
*/
// 0x828F9BF0
#line 744
int MusicSystem::FindIPodSongInfoIndex(ePart_ipod songID)
{
    const int numSongs = MusicSystemSingleton::Instance().GetNumIPodSongs();
    for (int songIndex = 0; songIndex < numSongs; ++songIndex)
    {
        const IPodSongInfo ipodSongInfo = mIPodAttrib.ipod_playlist(songIndex);
        if (ipodSongInfo.song == songID)
            return songIndex;
    }
    return -1;
}

/**
  \brief The index of an iPod song in sPartIDs_ipod.
  \param songID  The song.
  \return        Its index, -1 if it is not there.
*/
// 0x828C4B78
#line 762
int MusicSystem::FindIPodSongPlayIndex(ePart_ipod songID)
{
    const int numSongs = GetNumIPodSongs();
    for (int playIndex = 0; playIndex < numSongs; ++playIndex)
    {
        if (sPartIDs_ipod[playIndex] == static_cast<unsigned int>(songID))
            return playIndex;
    }
    return -1;
}

/**
  \brief The localizer string ID of an iPod song's text: "IPOD_<song><suffix>" in upper case.
  \param songID     The song.
  \param suffixStr  Suffix of the text (_ARTIST, _TITLE, _ALBUM), or NULL.
  \return           The string ID, 0 for an unknown song.
*/
// 0x828C4BE8
#line 777
unsigned int MusicSystem::FindIPodSongStringID(ePart_ipod songID, const char *suffixStr)
{
    const int playIndex = FindIPodSongPlayIndex(songID);
    if (playIndex < 0)
        return 0;

    char stringIdentifier[256] = {0};
    strcat(stringIdentifier, "IPOD_");
    strcat(stringIdentifier, sPartNames_ipod[playIndex]);
    if (suffixStr != NULL)
        strcat(stringIdentifier, suffixStr);
    MUSIC_STRING_TO_UPPER(stringIdentifier)

    return EA::Localizer::LocalizerManager::StringHash(stringIdentifier);
}

/**
  \brief The "ipod_playlist" entry of an iPod song (volume, duration, replay start node).
  \param songID  The song.
  \return        The entry; all zero when the song is not in the list.
*/
// 0x828F9D00
#line 804
IPodSongInfo MusicSystem::GetIPodSongInfo(ePart_ipod songID)
{
    IPodSongInfo ipodSongInfo;
    memset(&ipodSongInfo, 0, sizeof(ipodSongInfo));

    const int songIndex = FindIPodSongInfoIndex(songID);
    if (songIndex >= 0)
        ipodSongInfo = mIPodAttrib.ipod_playlist(songIndex);

    return ipodSongInfo;
}

/**
  \brief Logs the song that starts to Juice: "IPOD_<artist>_<title>_<album>" for an iPod song,
         "<song text>_<rendering>" for an environment song.
  \param assetType       MUSIC_ENVIRONMENT or MUSIC_IPOD (others are not logged).
  \param assetID         The song (iPod) or the localizer ID of the song's text (environment).
  \param assetCategory   Unused.
  \param assetVariant    The rendering of an environment song (normal, PA, boom box, subway).
  \param assetInstance   Unused.
*/
// 0x828DA590
#line 817
void MusicSystem::LogToJuice(MusicSystem::eMusicMode assetType, int assetID, int assetCategory, int assetVariant, int assetInstance)
{
    static const char *rendername[] =
    {
        "Normal",
        "PA",
        "Boombox",
        "Subway",
    };

    char juiceLogName[64];

    if (assetType == MUSIC_ENVIRONMENT)
    {
        char worldSongText[256] = {0};
        if (EA::Localizer::LocalizerManager::DoesStringExist(assetID))
            EA::Localizer::LocalizerManager::GetPackedString(worldSongText, sizeof(worldSongText), assetID, true);

        if (worldSongText[0] <= 0)
            return;

        rw::core::stdc::Snprintf(juiceLogName, sizeof(juiceLogName), "%s_%s", worldSongText, rendername[assetVariant]);
    }
    else if (assetType == MUSIC_IPOD)
    {
        char artist[256] = {0};
        char title[256] = {0};
        char album[256] = {0};
        GetSongInfo(static_cast<ePart_ipod>(assetID), artist, title, album);
        rw::core::stdc::Snprintf(juiceLogName, sizeof(juiceLogName), "IPOD_%s_%s_%s", artist, title, album);
    }
    else
    {
        return;
    }

    JuiceHookManagerSingleton::Get().MusicAssetLogging(juiceLogName);
}

/**
  \brief Sets PathLib up when the music is enabled: the audio core's allocator, the file system and audio core
         back ends (its own thread when kUseRwacProcessor), the debug channels of the kDebug* console
         variables, the debug print function, the callbacks, the random seed and no automatic file checks.
*/
// 0x828EDFC8
#line 870
void MusicSystem::Initialize()
{
    if (!kEnableMusic)
        return;

    PATH_setcoreallocator(AudioCoreSingleton::Get().GetAudioAllocator(), 1);

    if (kUseRwacProcessor)
    {
        // PathLib's file thread runs on the audio core's processor.
        EA::Thread::ThreadParameters threadParams;
        threadParams.mpName = "path_lib";
        threadParams.mnProcessor = rw::audio::core::System::GetInstance()->GetThreadProcessor();
        PATH_vectortorwfilesystem(&threadParams);
    }
    else
    {
        PATH_vectortorwfilesystem(NULL);
    }
    PATH_vectortorwaudiocore();

    PATH_setdebugchannels(MUSIC_PATH_DEBUG_INIT,
                          (kDebugOverlays ? MUSIC_PATH_DEBUG_OVERLAYS : 0) |
                          (kDebugStreams ? MUSIC_PATH_DEBUG_STREAMS : 0) |
                          (kDebugController ? MUSIC_PATH_DEBUG_CONTROLLER : 0) |
                          (kDebugVolumes ? MUSIC_PATH_DEBUG_VOLUMES : 0) |
                          (kDebugFades ? MUSIC_PATH_DEBUG_FADES : 0) |
                          (kDebugEvents ? MUSIC_PATH_DEBUG_EVENTS : 0) |
                          (kDebugStatus ? MUSIC_PATH_DEBUG_STATUS : 0) |
                          (kDebugErrors ? MUSIC_PATH_DEBUG_ERRORS : 0) |
                          (kDebugFiles ? MUSIC_PATH_DEBUG_FILES : 0) |
                          (kDebugFXBus ? MUSIC_PATH_DEBUG_FXBUS : 0) |
                          (kDebugTiming ? MUSIC_PATH_DEBUG_TIMING : 0) |
                          (kDebugRouting ? MUSIC_PATH_DEBUG_ROUTING : 0) |
                          (kDebugPositional ? MUSIC_PATH_DEBUG_POSITIONAL : 0) |
                          (kDebugThreads ? MUSIC_PATH_DEBUG_THREADS : 0));

    Path::IPathToReal::realimp->SetDebugPrintFunc(MyPATHDebugPrintFunc);
    PATH_callbacks(MusicSystem::PathLibProgressCB, PathLibEventReleaseCB, PathLibEventActionCB);
    PATH_seedrandom(rw::math::Random());
    PATH_setautoverify(0);
}

// 0x828C4DA0
#line 938
void MusicSystem::Shutdown()
{
}

/**
  \brief The simulation thread's update: shows the new iPod song's artist, title and album on the front end's
         chyron, and while a chase plays, follows the chase manager (glue mode, chase start and end).
*/
// 0x828EE310
#line 944
void MusicSystem::UpdateSimThread()
{
    static ePart_ipod songwas;

    if (mpMusicSFXObj == NULL || !mEnableMusic || !kEnableMusic)
        return;

    if (mCurrentState.mMode == MUSIC_IPOD)
    {
        const ePart_ipod song = mCurrentState.mStateData.ipod.song;
        if (song != IPOD_INVALID && song != songwas)
        {
            songwas = song;

            char artist[256] = {0};
            char title[256] = {0};
            char album[256] = {0};
            GetSongInfo(song, artist, title, album);
            FrontEndManagerSingleton::Instance().GetChyron().Display(artist, title, album);
        }
    }

    if (mTargetState.mMode != MUSIC_CHASE)
        return;

    LivingWorld::ChaseManager &chaseManager = SimulationSingleton::Get().GetLivingWorldManager().GetChaseManager();
    mTargetState.mStateData.chase.gluemode = chaseManager.IsChaseGlueActive();

    if (mTargetState.mStateData.chase.trigger == CHASE_BEGIN)
    {
        if (chaseManager.ChaseIsOn())
            ChaseTrigger(CHASE_CHASING, 1, NULL);
    }
    else if (mTargetState.mStateData.chase.trigger != CHASE_END)
    {
        if (!chaseManager.ChaseIsOn())
            ChaseTrigger(CHASE_END, 1, NULL);
    }

    if (!mCurrentState.mStateData.chase.Equals(mTargetState.mStateData.chase))
        mStateReady = false;
}

/**
  \brief The main thread's update: checks the console variables, takes the music trigger, pauses the
         streams in the pause menu and replays (unless dynamic volumes are edited), runs the pending tasks or
         moves the music state on, then updates the position, volume and DSP.
*/
// 0x829025C8
#line 1001
void MusicSystem::Update()
{
    static bool sPaused;

    if (mpMusicSFXObj == NULL)
        return;

    mTriggerChangedSinceUpdate = false;
    CheckConfigVars();

    if (!kEnableMusic)
        return;

    if (mMusicTrigger != ALL_READY)
        UpdateMusicState();

    if (mDefaultMode == MUSIC_NONE || !mEnableMusic)
        return;

    bool inReplay = false;
    if (Sk8::Presentation::Get() != NULL)
        inReplay = Sk8::Presentation::Get()->IsInReplay();

    bool paused = false;
    if (mGameState == Sk8::FE::eFEMusicState_Replay || mGameState == Sk8::FE::eFEMusicState_PauseMenu)
        paused = true;

    // A film challenge replay that has ended goes back to the music.
    if (!inReplay && mGameState == Sk8::FE::eFEMusicState_FilmChallengeReplay)
    {
        mGameState = Sk8::FE::eFEMusicState_Off;
        MusicTrigger(ALL_RESET);
    }

    // The ambience editor's dynamic volumes keep the music running.
    EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
    if (pEmitterSystem != NULL && pEmitterSystem->InDynamicMode())
        paused = false;

    if (sPaused != paused)
    {
        sPaused = paused;
        PATH_pause(kMusicAllPathTracks, paused != 0);
    }

    if (paused)
        return;

    bool updated = true;
    if (!CheckPendingTasks())
        updated = UpdateState();

    if (updated)
    {
        UpdatePosition(LAZY_UPDATE);
        UpdateVolume(LAZY_UPDATE);
        UpdateDsp(LAZY_UPDATE);
    }
}

/**
  \brief Applies the console variables that changed: PathLib debug channels, music enable, gain, straight to
         DAC, music reset, the test iPod song, test chase and race triggers, test channel routing, and the
         streamer latency (look-ahead of the interactive or the licensed music).
  \return  Whether the music is enabled.
*/
// 0x828EE718
#line 1107
bool MusicSystem::CheckConfigVars()
{
    static int pathdebugchannels;
    static bool sEnableMusic = true;
    static int sStreamerLatency = 1000;
    static float gainMultiply = 1.0f;
    static int sTestChannelDestination;
    static bool enableEnvironment = true;
    static bool sTestChannelConfig;
    static int playIPodSong = -1;
    static int sTestChannelSource;

    int channels = kDebugOverlays ? MUSIC_PATH_DEBUG_OVERLAYS : 0;
    if (kDebugStreams)
        channels += MUSIC_PATH_DEBUG_STREAMS;
    if (kDebugController)
        channels += MUSIC_PATH_DEBUG_CONTROLLER;
    if (kDebugVolumes)
        channels += MUSIC_PATH_DEBUG_VOLUMES;
    if (kDebugFades)
        channels += MUSIC_PATH_DEBUG_FADES;
    if (kDebugEvents)
        channels += MUSIC_PATH_DEBUG_EVENTS;
    if (kDebugStatus)
        channels += MUSIC_PATH_DEBUG_STATUS;
    if (kDebugErrors)
        channels += MUSIC_PATH_DEBUG_ERRORS;
    if (kDebugFiles)
        channels += MUSIC_PATH_DEBUG_FILES;
    if (kDebugFXBus)
        channels += MUSIC_PATH_DEBUG_FXBUS;
    if (kDebugTiming)
        channels += MUSIC_PATH_DEBUG_TIMING;
    if (kDebugRouting)
        channels += MUSIC_PATH_DEBUG_ROUTING;
    if (kDebugPositional)
        channels += MUSIC_PATH_DEBUG_POSITIONAL;
    if (kDebugThreads)
        channels += MUSIC_PATH_DEBUG_THREADS;
    if (channels != pathdebugchannels)
    {
        PATH_setdebugchannels(MUSIC_PATH_DEBUG_UPDATE, channels);
        pathdebugchannels = channels;
    }

    if (sEnableMusic != kEnableMusic)
    {
        const bool enableMusic = kEnableMusic;
        sEnableMusic = kEnableMusic;
        if (mActiveStreamTrackID != 0)
            PATH_pause(kMusicAllPathTracks, !mEnableMusic || !enableMusic);
    }

    if (!kEnableMusic || !mEnableMusic)
        return false;

    if (gainMultiply != kGainMultiply)
    {
        gainMultiply = kGainMultiply;
        UpdateVolume(ENSURE_UPDATE);
    }

    static bool sStraightToDac = kStraightToDac;
    if (sStraightToDac != kStraightToDac)
    {
        sStraightToDac = kStraightToDac;
        MapStreamChannels(mpStreamImp, CHANNELMAP_MAX);
    }

    if (kResetMusic)
    {
        kResetMusic.Set(false);
        StopStream();
        mTargetState.mMode = MUSIC_NONE;
        mCurrentState.mMode = MUSIC_NONE;
        MusicTrigger(ALL_RESET);
    }

    if (playIPodSong != kPlayIPodSong)
    {
        playIPodSong = kPlayIPodSong;
        if (playIPodSong >= 0)
        {
            const IPodSongInfo ipodSong = mIPodAttrib.ipod_playlist(playIPodSong);
            IPodTrigger(IPOD_START_PLAYLIST, ipodSong.song, mIPodAttrib.GetBase().GetCollection(), -1);
        }
        else
        {
            IPodTrigger(IPOD_STOP, IPOD_INVALID, 0, -1);
        }
    }

    if (enableEnvironment != kEnableEnvironment)
        enableEnvironment = kEnableEnvironment;

    if (kTestChaseTrigger)
    {
        // kTestChaseEvent lists the chase events from chase_begin (CHASE_CLOSEBEHIND) on.
        ChaseTrigger(static_cast<eChaseTrigger>(kTestChaseEvent + CHASE_CLOSEBEHIND), 1, NULL);
        kTestChaseTrigger.Set(false);
    }

    if (kTestRaceTrigger)
    {
        ChallengeTrigger(static_cast<eChallengeTrigger>(kTestRaceEvent + CHALLENGE_COUNTDOWN), 0, Sk8::Challenge::eChallengeTypes_Unknown);
        kTestRaceTrigger.Set(false);
    }

    const int testChannelSource = kTestChannelSource;
    const bool testConfigChanged = kTestChannelConfig != sTestChannelConfig;
    const bool testRouteChanged = sTestChannelSource != testChannelSource || sTestChannelDestination != kTestChannelDestination;
    if (testConfigChanged || testRouteChanged)
    {
        sTestChannelConfig = kTestChannelConfig;
        sTestChannelSource = testChannelSource;
        sTestChannelDestination = kTestChannelDestination;
        if (sTestChannelConfig)
        {
            MapStreamChannels(mpStreamImp, CHANNELMAP_MAX);
        }
        else
        {
            StopStream();
            mTargetState.mMode = MUSIC_NONE;
            mCurrentState.mMode = MUSIC_NONE;
            MusicTrigger(ALL_RESET);
        }
    }

    // The game map's interactive music looks further ahead than the licensed songs.
    float lookAhead;
    if (mActiveStreamTrackID == kMusicTrackGame)
        lookAhead = mMusicTweaks.musicTweaks().lookAheadInteractive;
    else
        lookAhead = mMusicTweaks.musicTweaks().lookAheadLicensed;

    const int streamerLatency = static_cast<int>(lookAhead * 1000.0f);
    if (sStreamerLatency != streamerLatency)
    {
        sStreamerLatency = static_cast<int>(lookAhead * 1000.0f);
        PATH_latency(kMusicAllPathTracks, streamerLatency);
    }

    return true;
}

/**
  \brief Stops the streams of all maps: clears their events, resets their pitch and stops them with every
         channel set at full volume.
*/
// 0x828C4DA8
#line 1276
void MusicSystem::StopStream()
{
    PATH_lock("MusicSystem::StopStream", kMusicPathLockWaitForever);
    PATH_clearallevents(kMusicTracksAll);
    PATH_pitchmult(kMusicTracksAll, MUSIC_PITCHMULT_NORMAL);
    PATH_stop(kMusicTracksAll);
    PATH_channelsvolume(kMusicTracksAll, 0, MUSIC_PATH_VOLUME_FULL);
    PATH_channelsvolume(kMusicTracksAll, 1, MUSIC_PATH_VOLUME_FULL);
    PATH_channelsvolume(kMusicTracksAll, 2, MUSIC_PATH_VOLUME_FULL);
    PATH_channelsvolume(kMusicTracksAll, 3, MUSIC_PATH_VOLUME_FULL);
    mSongOver = false;
    PATH_unlock();
}

/**
  \brief Resets the streams: the DSP voices back to their default settings, the pitch faded back to normal
         over the pitch ramp limit, and their events cleared.
*/
// 0x828DA748
#line 1292
void MusicSystem::ResetStream()
{
    PATH_lock("MusicSystem::ResetStream", kMusicPathLockWaitForever);

    float pitchramptime = 1.0f;
    mMusicTweaks.pitch_ramp_limit(pitchramptime);

    for (int voice = 0; voice < 2; ++voice)
    {
        if (mpMusicDspVoice[voice] != NULL)
        {
            mpMusicDspVoice[voice]->SetDspInfoKey(0);
            mpMusicDspVoice[voice]->SetReverbChannelSetGain(1.0f);
        }
    }

    PATH_pitchmultfade(kMusicTracksAll, MUSIC_PITCHMULT_NORMAL, static_cast<int>(pitchramptime * 1000.0f), MUSIC_PITCH_FADE_NUM);
    PATH_clearallevents(kMusicTracksAll);
    PATH_unlock();
}

/**
  \brief Runs the pending tasks: starts the ready ones and removes (deletes) the finished ones.
  \return  Whether tasks are still pending.
*/
// 0x828F9DE8
#line 1323
bool MusicSystem::CheckPendingTasks()
{
    int pendingCount = 0;

    eastl::vector<MusicTask *>::iterator it = mPendingTasks.begin();
    while (it < mPendingTasks.end())
    {
        MusicTask *task = *it;
        if (task == NULL)
            continue;   // as in the binary: a NULL entry is never passed

        if (task->GetStatus() == MusicTask::TASK_READY)
            task->OnTask(0.0f, NULL, 0);

        if (task->IsDone())
        {
            mPendingTasks.erase(it);
            delete task;
        }
        else
        {
            ++it;
            ++pendingCount;
        }
    }

    return pendingCount > 0;
}

/**
  \brief Makes the music system move to its target state again.
*/
// 0x828C4E90
#line 1366
void MusicSystem::StateChanged()
{
    mStateReady = false;
}

/**
  \brief The song ended: the music system moves on.
*/
// 0x828C4EA0
#line 1371
void MusicSystem::SongOver()
{
    mSongOver = true;
    mStateReady = false;
}

/**
  \brief Saves the current state as a return state, with the node the song plays at as its resume node; the
         mode's own return state (world, chase, challenge, iPod) keeps it too.
  \param returnState  The state to save into.
*/
// 0x828C4EC0
#line 1377
void MusicSystem::SaveReturnState(MusicSystem::MusicState &returnState)
{
    returnState = mCurrentState;

    switch (returnState.mMode)
    {
    case MUSIC_ENVIRONMENT:
        mWorldReturnState = mCurrentState.mStateData.world;
        mWorldReturnState.resumenode = mCurrentNodeID;
        returnState.mStateData.world = mWorldReturnState;
        break;
    case MUSIC_CHASE:
        mChaseReturnState = mCurrentState.mStateData.chase;
        mChaseReturnState.resumenode = mCurrentNodeID;
        returnState.mStateData.chase = mChaseReturnState;
        break;
    case MUSIC_CHALLENGE:
        mChallengeReturnState = mCurrentState.mStateData.challenge;
        mChallengeReturnState.resumenode = mCurrentNodeID;
        returnState.mStateData.challenge = mChallengeReturnState;
        break;
    case MUSIC_IPOD:
        mIPodReturnState = mCurrentState.mStateData.ipod;
        mIPodReturnState.resumenode = mCurrentNodeID;
        returnState.mStateData.ipod = mIPodReturnState;
        break;
    default:
        break;
    }
}

/**
  \brief Whether the stream of the target mode's map is the active one (always for the modes without
         music).
*/
// 0x828C50A0
#line 1413
bool MusicSystem::IsStateReallyReady()
{
    int trackID = 0;

    switch (mTargetState.mMode)
    {
    case MUSIC_INIT:
    case MUSIC_NONE:
    case MUSIC_LOAD:
        // No stream needed.
        trackID = mActiveStreamTrackID;
        break;
    case MUSIC_ENVIRONMENT:
        // The iPod channel maps of the environment play from the iPod map.
        if (mTargetState.mStateData.world.channelmaptype == QUAD_FROMIPOD || mTargetState.mStateData.world.channelmaptype == DJLOCATION_2CHAN)
            trackID = kMusicTrackIPod;
        else
            trackID = kMusicTrackWorld;
        break;
    case MUSIC_FE:
    case MUSIC_IPOD:
    case MUSIC_MAX:
        trackID = kMusicTrackIPod;
        break;
    case MUSIC_CHASE:
    case MUSIC_CHALLENGE:
        trackID = kMusicTrackGame;
        break;
    default:
        break;
    }

    return mActiveStreamTrackID == trackID;
}

/**
  \brief Moves the music towards the target state: a new mode (or a stream that is not the mode's) saves
         the return state and loads the mode's map and stream, then the mode's update runs. Once the state is
         ready (or the mode's update changed it) the current state becomes the target and the volume and DSP
         are updated.
  \return  Whether the state is ready.
*/
// 0x82901A48
#line 1452
bool MusicSystem::UpdateState()
{
    bool wasReady = mStateReady;
    bool updated = false;
    mStateReady = true;
    bool modeSwitch = mCurrentState.mMode != mTargetState.mMode;

    static MusicState currentStateWas = mCurrentState;
    static MusicState targetStateWas = mTargetState;

    if (currentStateWas.mMode != mCurrentState.mMode)
    {
#line 1469
        XCORE_PRINT("AudioMusic", "[MUSIC] mCurrentState.mMode changed: %s (%d) to %s (%d)\n", MusicState::GetModeName(currentStateWas.mMode), currentStateWas.mMode, MusicState::GetModeName(mCurrentState.mMode), mCurrentState.mMode);
    }

    if (!IsStateReallyReady())
    {
        wasReady = false;
        mStateReady = false;
        modeSwitch = true;
    }

    if (modeSwitch)
    {
        mStateReady = false;
        wasReady = false;
        SaveReturnState(mReturnState);
        mCurrentState.SetMode(mTargetState.mMode);
    }

    switch (mTargetState.mMode)
    {
    case MUSIC_INIT:
        if (mStateReady)
            updated = UpdateMusicState();
        break;
    case MUSIC_NONE:
        mStateReady = true;
        break;
    case MUSIC_FE:
        if (modeSwitch)
            mStateReady = LoadIPodData(modeSwitch, 0);
        if (mStateReady)
            updated = mTargetState.mStateData.fe.feState != mCurrentState.mStateData.fe.feState;
        break;
    case MUSIC_ENVIRONMENT:
        if (modeSwitch)
            mStateReady = LoadWorldData(modeSwitch, 0);
        if (mStateReady)
            updated = UpdateEnvironmentState();
        break;
    case MUSIC_CHASE:
        if (modeSwitch)
            mStateReady = LoadGameData(modeSwitch, 0);
        if (mStateReady)
            updated = UpdateChaseState();
        break;
    case MUSIC_CHALLENGE:
        if (modeSwitch)
            mStateReady = LoadGameData(modeSwitch, 0);
        if (mStateReady)
            updated = UpdateChallengeState();
        break;
    case MUSIC_IPOD:
        if (modeSwitch)
            mStateReady = LoadIPodData(modeSwitch, 0);
        if (mStateReady)
            updated = UpdateIPodState();
        break;
    default:
        break;
    }

    if ((mStateReady && !wasReady) || updated)
    {
        mCurrentState = mTargetState;
        UpdateVolume(ENSURE_UPDATE);
        UpdateDsp(ENSURE_UPDATE);
    }

    currentStateWas = mCurrentState;
    targetStateWas = mTargetState;
    return mStateReady;
}

/**
  \brief Records the last trigger taken (debugging); a second trigger before the update is reported.
  \param mode     Mode family of the trigger.
  \param trigger  The trigger.
*/
// 0x828C5178
#line 1552
void MusicSystem::RecordTrigger(MusicSystem::eMusicMode mode, int trigger)
{
    if (mTriggerChangedSinceUpdate)
    {
#line 1557
        XCORE_PRINT("AudioMusic", "[MUSIC] RecordTrigger: trigger overwrite! was %s:%d, now %s:%d\n", MusicState::GetModeName(mLastTriggerMode), mLastTrigger, MusicState::GetModeName(mode), trigger);
    }

    mLastTriggerMode = mode;
    mLastTrigger = trigger;
    mTriggerChangedSinceUpdate = true;
}

/**
  \brief Takes a trigger of all modes (init, reset, pause, resume, return, stop); the update applies it.
  \param trigger  The trigger.
*/
// 0x828C5228
#line 1569
void MusicSystem::MusicTrigger(MusicSystem::eMusicTrigger trigger)
{
    if (!kEnableMusic)
        return;

    RecordTrigger(MUSIC_NONE, trigger);
    mMusicTrigger = trigger;
}

/**
  \brief Applies the music trigger: ALL_INIT loads the map files (and the iPod stream when no stream exists),
         ALL_RESET restarts the default environment, ALL_PAUSE / ALL_RESUME fade the pitch down / back up,
         ALL_RETURN restores the return state and ALL_STOP stops the streams.
  \return  true.
*/
// 0x829014A0
#line 1587
bool MusicSystem::UpdateMusicState()
{
    float pitchramptime = 1.0f;
    mMusicTweaks.pitch_ramp_limit(pitchramptime);
    const int pitchFadeTime = static_cast<int>(pitchramptime * 1000.0f);

    switch (mMusicTrigger)
    {
    case ALL_INIT:
    {
        const bool noStream = mpStreamImp == NULL;
        LoadWorldData(false, 0);
        LoadIPodData(false, 0);
        LoadGameData(false, 0);
        if (noStream)
            SwitchStreamTrack(kMusicTrackIPod, true);
        break;
    }
    case ALL_RESET:
        if (!mEnableMusic)
            mEnableMusic = true;
        StopStream();
        PATH_pause(kMusicAllPathTracks, false);
        PATH_setvolume(kMusicTracksAll, MUSIC_PATH_VOLUME_FULL);
        mReturnState.mMode = MUSIC_INIT;
        mCurrentPlayList.Change(static_cast<unsigned __int64>(0));
        mCurrentPlayIndex = -1;
        EnvironmentTrigger(ENV_DJ, 0, STEREO_NORMAL, 0, -1);
        break;
    case ALL_PAUSE:
        if (mEnableMusic)
        {
            PATH_lock("MusicSystem::UpdateMusicState.PAUSE", kMusicPathLockWaitForever);
#line 1633
            XCORE_PRINT("AudioMusic", "[MUSIC] ALL_PAUSE - pitchmultfade to 0 over 450ms\n");
            PATH_pitchmultfade(kMusicTracksAll, 0, pitchFadeTime, MUSIC_PITCH_FADE_NUM);
            PATH_unlock();
        }
        mEnableMusic = false;
        break;
    case ALL_RESUME:
        if (!mEnableMusic && mDefaultMode != MUSIC_NONE)
        {
            PATH_lock("MusicSystem::UpdateMusicState.RESUME", kMusicPathLockWaitForever);
#line 1644
            XCORE_PRINT("AudioMusic", "[MUSIC] ALL_RESUME - pitchmultfade to 0x1000 over 450ms\n");
            PATH_pitchmultfade(kMusicTracksAll, MUSIC_PITCHMULT_NORMAL, pitchFadeTime, MUSIC_PITCH_FADE_NUM);
            PATH_unlock();
        }
        mEnableMusic = true;
        break;
    case ALL_RETURN:
        if (!mEnableMusic)
            mEnableMusic = true;
        RestoreState(mReturnState);
        break;
    case ALL_STOP:
        StopStream();
        mTargetState.mMode = MUSIC_NONE;
        break;
    default:
        break;
    }

    mMusicTrigger = ALL_READY;
    return true;
}

/**
  \brief Goes back to a saved state when the default mode allows it (environment, chase and challenges in the
         environment mode, the iPod in the iPod mode; not a challenge without id unless one plays).
  \param returnState  The saved state.
  \return             Whether the state was restored.
*/
// 0x828D02C8
#line 1674
bool MusicSystem::RestoreState(MusicSystem::MusicState &returnState)
{
    switch (returnState.mMode)
    {
    case MUSIC_NONE:
        return false;
    case MUSIC_CHALLENGE:
        if (returnState.mStateData.challenge.id == 0 &&
            (mCurrentState.mMode != MUSIC_CHALLENGE || mCurrentState.mStateData.challenge.id != 0))
        {
            return false;
        }
        // fall through
    case MUSIC_ENVIRONMENT:
    case MUSIC_CHASE:
        if (mDefaultMode != MUSIC_ENVIRONMENT)
            return false;
        break;
    case MUSIC_IPOD:
        if (mDefaultMode != MUSIC_IPOD)
            return false;
        break;
    default:
        break;
    }

#line 1706
    XCORE_PRINT("AudioMusic", "[MUSIC] RestoreState - from %s(%s) to %s\n", MusicState::GetModeName(mTargetState.mMode), MusicState::GetModeName(mCurrentState.mMode), MusicState::GetModeName(returnState.mMode));

    mTargetState.SetMode(returnState.mMode);
    mTargetState = returnState;
    mCurrentState.SetMode(mTargetState.mMode);
    mStateReady = false;
    return true;
}

/**
  \brief Selects a play list and its song: the DSP voices take the play list's DSP and auxiliary DSP
         settings.
  \param playListKey  The aud_playlists collection.
  \param playIndex    The song's index in the play list.
*/
// 0x828DA9C0
#line 1745
void MusicSystem::SetPlayList(unsigned __int64 playListKey, int playIndex)
{
    if (mCurrentPlayList.GetBase().GetCollection() == playListKey && mCurrentPlayIndex == playIndex)
        return;

    mCurrentPlayList.Change(playListKey);
    mCurrentPlayIndex = playIndex;

    unsigned __int64 dspKey = 0;
    unsigned __int64 auxDspKey = 0;
    Attrib::RefSpec dspRefSpec;
    if (mCurrentPlayList.dsp_info(dspRefSpec))
        dspKey = dspRefSpec.GetCollectionKey();
    if (mCurrentPlayList.aux_dsp_info(dspRefSpec))
        auxDspKey = dspRefSpec.GetCollectionKey();

    if (mpMusicDspVoice[0] != NULL)
    {
        mpMusicDspVoice[0]->SetDspInfoKey(dspKey);
        mpMusicDspVoice[0]->SetReverbChannelSetGain(1.0f);
    }
    if (mpMusicDspVoice[1] != NULL)
    {
        mpMusicDspVoice[1]->SetDspInfoKey(auxDspKey);
        mpMusicDspVoice[1]->SetReverbChannelSetGain(1.0f);
    }
}

/**
  \brief The song of the current play list's current entry (the song list of the play list's channel map).
  \return  The song, 0 for a channel map without songs.
*/
// 0x828C52A0
#line 1782
int MusicSystem::GetCurrentSongID()
{
    const int playIndex = mCurrentPlayIndex < 0 ? 0 : mCurrentPlayIndex;
    int songID = 0;

    switch (mCurrentPlayList.channelmaptype())
    {
    case STEREO_NORMAL:
    case QUAD_FROMIPOD:
    case DJLOCATION_2CHAN:
        songID = mCurrentPlayList.ipod_playlist(playIndex).song;
        break;
    case QUAD_NORMAL:
    case QUAD_FAKESURROUND:
        songID = mCurrentPlayList.quad_playlist(playIndex).song;
        break;
    case LOCATION_MONO:
        songID = mCurrentPlayList.garageband_playlist(playIndex).song;
        break;
    case DJLOCATION_3CHAN:
        songID = mCurrentPlayList.location_playlist(playIndex).song;
        break;
    case DJLOCATION_6CHAN:
        songID = mCurrentPlayList.dj_playlist(playIndex).song;
        break;
    default:
        break;
    }

    return songID;
}

// 0x828DABF0
#line 1817
int MusicSystem::ChooseStartSong(unsigned __int64 playListKey)
{
    return ChooseSong(playListKey, true);
}

// 0x828DAC00
#line 1822
int MusicSystem::ChooseNextSong(unsigned __int64 playListKey)
{
    return ChooseSong(playListKey, false);
}

/**
  \brief Chooses the next song of a play list from its songs not played yet (all again once every song was
         played): the next one in order (the current one for a starting song), a random one for a shuffled
         play list, or a random starting song for a play list that shuffles its start (not for a new
         profile). The play list's history keeps the choice.
  \param playListKey   The aud_playlists collection; 0 for the current play list.
  \param startingSong  Whether the song starts the play list.
  \return              The song's index in the play list.
*/
// 0x828D0470
#line 1828
int MusicSystem::ChooseSong(unsigned __int64 playListKey, bool startingSong)
{
    if (playListKey == 0)
        playListKey = mCurrentPlayList.GetBase().GetCollection();

    Attrib::Gen::aud_playlists playList(playListKey, 0);
    PlayListHistory *history = GetPlayHistory(playListKey, true);

    history->playListMode = PLAYLIST_ORDERED;
    playList.song_select(history->playListMode);

    const int playedFlags = history->playedFlags;
    int numSongs = GetNumSongsInPlayList(playList);

    // The played flags have a bit per song.
    int unplayed[32];
    memset(unplayed, 0xFF, sizeof(unplayed));
    if (numSongs > 32)
        numSongs = 32;

#line 1849
    XCORE_PRINT("AudioMusic", "[MUSIC] ChooseSong: playListKey=0x%X, current=%d, mCurrentPlayIndex=%d, flags=0x%X\n", playListKey, history->current, mCurrentPlayIndex, history->playedFlags);

    // The songs not played yet, starting at the current one.
    int playedCount = 0;
    int *nextUnplayed = unplayed;
    for (int i = 0; i < numSongs; ++i)
    {
        const int songIndex = (history->current + numSongs + i) % numSongs;
        if (playedFlags & (1 << songIndex))
            ++playedCount;
        else
            *nextUnplayed++ = songIndex;
    }

    int unplayedCount = numSongs - playedCount;
    if (unplayedCount == 0)
    {
        // Every song was played: start again.
        unplayedCount = numSongs;
        history->playedFlags = 0;
        for (int i = 0; i < numSongs; ++i)
            unplayed[i] = i;
    }

    int chosen = unplayed[0];
    switch (history->playListMode)
    {
    case PLAYLIST_ORDERED:
        if (!startingSong)
            chosen = (history->current + numSongs + 1) % numSongs;
        break;
    case PLAYLIST_SHUFFLESTART:
        if (mIsNewProfile || !startingSong)
            break;
        // fall through
    case PLAYLIST_SHUFFLE:
        chosen = unplayed[rw::math::Random() % unplayedCount];
        break;
    default:
        break;
    }

    history->current = chosen;
    history->playedFlags |= 1 << chosen;

    if (mCurrentPlayList.GetBase().GetCollection() == playListKey)
        mCurrentPlayIndex = chosen;

#line 1913
    XCORE_PRINT("AudioMusic", "[MUSIC] ChooseSong done: playListKey=0x%X, current=%d, mCurrentPlayIndex=%d, flags=0x%X\n", playListKey, history->current, mCurrentPlayIndex, history->playedFlags);

    return chosen;
}

/**
  \brief The history of a play list (current song, played songs): an existing entry, else a new one in the
         first free slot (the first slot when none is free).
  \param playListKey      The aud_playlists collection.
  \param createIfMissing  Whether to make the entry when there is none.
  \return                 The history, or NULL.
*/
// 0x828C5450
#line 1920
PlayListHistory *MusicSystem::GetPlayHistory(unsigned __int64 playListKey, bool createIfMissing)
{
    PlayListHistory *history = NULL;
    int historyIndex;
    for (historyIndex = 0; historyIndex < MAX_PLAYLIST_HISTORY; ++historyIndex)
    {
        history = &mPlayListHistory[historyIndex];
        if (history->playListKey == playListKey || history->playListKey == 0)
            break;
    }

    if (historyIndex >= MAX_PLAYLIST_HISTORY)
    {
        // All slots used: the first one is reused.
        if (!createIfMissing)
            return NULL;
        history = &mPlayListHistory[0];
        history->playListKey = 0;
    }

    if (history->playListKey == 0)
    {
        if (!createIfMissing)
            return NULL;
        memset(history, 0, sizeof(*history));
        history->playListKey = playListKey;
    }

    return history;
}

/**
  \brief The number of songs of a play list: the length of its first non-empty song list (iPod, quad, garage
         band, location, DJ; the binary checks quad and iPod again after them).
  \param playListAttrib  The play list.
  \return                The number of songs.
*/
// 0x828C5578
#line 1965
unsigned int MusicSystem::GetNumSongsInPlayList(Attrib::Gen::aud_playlists playListAttrib)
{
    unsigned int numSongs = playListAttrib.Num_ipod_playlist();
    if (numSongs == 0)
        numSongs = playListAttrib.Num_quad_playlist();
    if (numSongs == 0)
        numSongs = playListAttrib.Num_garageband_playlist();
    if (numSongs == 0)
        numSongs = playListAttrib.Num_location_playlist();
    if (numSongs == 0)
        numSongs = playListAttrib.Num_dj_playlist();
    if (numSongs == 0)
        numSongs = playListAttrib.Num_quad_playlist();
    if (numSongs == 0)
        numSongs = playListAttrib.Num_ipod_playlist();
    if (numSongs == 0)
        numSongs = playListAttrib.Num_ipod_playlist();
    return numSongs;
}

/**
  \brief The index of a song in a play list (the song list of the play list's channel map).
  \param songID       The song.
  \param playListKey  The aud_playlists collection; 0 for the current play list.
  \return             The index, -1 if the song is not there.
*/
// 0x828D0800
#line 2010
int MusicSystem::FindSongIndex(unsigned int songID, unsigned __int64 playListKey)
{
    if (playListKey == 0)
        playListKey = mCurrentPlayList.GetBase().GetCollection();

    Attrib::Gen::aud_playlists playList(playListKey, 0);

    switch (playList.channelmaptype())
    {
    case STEREO_NORMAL:
    case QUAD_FROMIPOD:
    case DJLOCATION_2CHAN:
        for (int songIndex = 0; songIndex < static_cast<int>(playList.Num_ipod_playlist()); ++songIndex)
        {
            if (static_cast<unsigned int>(playList.ipod_playlist(songIndex).song) == songID)
                return songIndex;
        }
        break;
    case QUAD_NORMAL:
    case QUAD_FAKESURROUND:
        for (int songIndex = 0; songIndex < static_cast<int>(playList.Num_quad_playlist()); ++songIndex)
        {
            if (static_cast<unsigned int>(playList.quad_playlist(songIndex).song) == songID)
                return songIndex;
        }
        break;
    case LOCATION_MONO:
        for (int songIndex = 0; songIndex < static_cast<int>(playList.Num_garageband_playlist()); ++songIndex)
        {
            if (static_cast<unsigned int>(playList.garageband_playlist(songIndex).song) == songID)
                return songIndex;
        }
        break;
    case DJLOCATION_3CHAN:
        for (int songIndex = 0; songIndex < static_cast<int>(playList.Num_location_playlist()); ++songIndex)
        {
            if (static_cast<unsigned int>(playList.location_playlist(songIndex).song) == songID)
                return songIndex;
        }
        break;
    case DJLOCATION_6CHAN:
        for (int songIndex = 0; songIndex < static_cast<int>(playList.Num_dj_playlist()); ++songIndex)
        {
            if (static_cast<unsigned int>(playList.dj_playlist(songIndex).song) == songID)
                return songIndex;
        }
        break;
    default:
        break;
    }

    return -1;
}

/**
  \brief Takes a front end trigger: the music of the front end screen (the screen's iPod play list, or the
         music player's song in the iPod mode), pause and resume around the pause menu and loading screens,
         the in-game return state, and the film challenge replay's play list.
  \param trigger  Front end trigger (recorded only).
  \param feState  The front end screen's music state; eFEMusicState_Ignore is ignored.
*/
// 0x828EEE50
#line 2069
void MusicSystem::FrontEndTrigger(MusicSystem::eFrontEndTrigger trigger, Sk8::FE::eFEMusicState feState)
{
    if (!kEnableMusic)
        return;

    RecordTrigger(MUSIC_FE, trigger);

    if (mDefaultMode == MUSIC_NONE)
        return;
    if (mGameState == feState || feState == Sk8::FE::eFEMusicState_Ignore)
        return;

    if (mGameState == Sk8::FE::eFEMusicState_InGame)
        mLastInGameExitTime = rw::audio::core::System::GetInstance()->GetTime();

    if (feState != Sk8::FE::eFEMusicState_InGame)
    {
        const bool pausing = feState == Sk8::FE::eFEMusicState_PauseMenu || feState == Sk8::FE::eFEMusicState_Loading;

        if (mGameState == Sk8::FE::eFEMusicState_InGame)
        {
            // Leaving the game: keep what played there.
            SaveReturnState(mInGameReturnState);
        }
        else if (mTargetState.mMode == MUSIC_NONE ||
                 ((mGameState == Sk8::FE::eFEMusicState_PauseMenu || mGameState == Sk8::FE::eFEMusicState_Loading ||
                   mGameState == Sk8::FE::eFEMusicState_Off) && !pausing))
        {
            MusicTrigger(ALL_RESUME);
        }
    }

    switch (feState)
    {
    case Sk8::FE::eFEMusicState_MainMenu:
        mInGameReturnState.mMode = MUSIC_NONE;
        if (mDefaultMode == MUSIC_IPOD)
        {
            // The iPod mode plays the music player's song.
            StopStream();
            mEnableMusic = true;
            IPodTrigger(IPOD_START, FrontEndManagerSingleton::Instance().GetMusicPlayerManager().GetCurrentSongID(), 0, -1);
        }
        else
        {
            IPodTrigger(IPOD_START_PLAYLIST, IPOD_INVALID, MUSIC_PLAYLIST_MAINMENU, -1);
        }
        break;
    case Sk8::FE::eFEMusicState_CAC:
        if (static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->IsNewProfile())
        {
            mIsNewProfile = true;
            if (mDefaultMode == MUSIC_IPOD)
            {
                StopStream();
                mEnableMusic = true;
                IPodTrigger(IPOD_START, FrontEndManagerSingleton::Instance().GetMusicPlayerManager().GetCurrentSongID(), 0, -1);
                break;
            }
        }
        IPodTrigger(IPOD_START_PLAYLIST, IPOD_INVALID, MUSIC_PLAYLIST_CAC, -1);
        break;
    case Sk8::FE::eFEMusicState_SkateShopHero:
        IPodTrigger(IPOD_START_PLAYLIST, IPOD_INVALID, MUSIC_PLAYLIST_SKATESHOP_HERO, -1);
        break;
    case Sk8::FE::eFEMusicState_SkateShopAntiHero:
        IPodTrigger(IPOD_START_PLAYLIST, IPOD_INVALID, MUSIC_PLAYLIST_SKATESHOP_ANTIHERO, -1);
        break;
    case Sk8::FE::eFEMusicState_SkateShopAdidas:
        IPodTrigger(IPOD_START_PLAYLIST, IPOD_INVALID, MUSIC_PLAYLIST_ADIDAS_SHOP, -1);
        break;
    case Sk8::FE::eFEMusicState_PauseMenu:
        MusicTrigger(ALL_PAUSE);
        break;
    case Sk8::FE::eFEMusicState_InGame:
    {
        mLastInGameEntryTime = rw::audio::core::System::GetInstance()->GetTime();
        MusicTrigger(ALL_RESUME);

        // Back in the game: restore what played there, or restart the music.
        const eMusicMode returnMode = mInGameReturnState.mMode;
        if (returnMode == MUSIC_INIT || returnMode == MUSIC_NONE || returnMode == mTargetState.mMode)
        {
            if (mCurrentState.mMode == MUSIC_NONE || returnMode == MUSIC_NONE)
                MusicTrigger(ALL_RESET);
        }
        else if (!RestoreState(mInGameReturnState) && mInGameReturnState.mMode == MUSIC_CHALLENGE)
        {
            MusicTrigger(ALL_RESET);
        }
        break;
    }
    case Sk8::FE::eFEMusicState_FilmChallengeReplay:
        IPodTrigger(IPOD_START_PLAYLIST, IPOD_INVALID, MUSIC_IPOD_RESUME_PLAYLIST_KEY, -1);
        break;
    case Sk8::FE::eFEMusicState_Loading:
        // A loading screen straight from the game is a quick one.
        mQuickLoadScreen = mGameState == Sk8::FE::eFEMusicState_InGame;
        MusicTrigger(ALL_PAUSE);
        break;
    case Sk8::FE::eFEMusicState_Off:
        MusicTrigger(ALL_STOP);
        break;
    case Sk8::FE::eFEMusicState_Backpack:
    case Sk8::FE::eFEMusicState_Replay:
    case Sk8::FE::eFEMusicState_Leaderboard:
    case Sk8::FE::eFEMusicState_JackedOverlay:
    default:
        break;
    }

    mGameState = feState;
}

/**
  \brief The front end mode's update.
  \return  Whether the front end music state changed.
*/
// 0x828C57E8
#line 2227
bool MusicSystem::UpdateFrontEndState()
{
    return mTargetState.mStateData.fe.feState != mCurrentState.mStateData.fe.feState;
}

// 0x828C5810
#line 2245
bool MusicSystem::UpdateLoadScreenState()
{
    return false;
}

/**
  \brief The volume type of the music playing (the music sound object has a volume per type).
  \return  The volume type.
*/
// 0x828C5820
#line 2254
eMusicVolType MusicSystem::GetMusicVolType()
{
    eMusicVolType volType = eMusicVolType_FrontEnd;

    switch (mCurrentState.mMode)
    {
    case MUSIC_FE:
    case MUSIC_IPOD:
        if (mDefaultMode == MUSIC_IPOD)
            volType = eMusicVolType_MusicPlayer;
        else if (mGameState == Sk8::FE::eFEMusicState_FilmChallengeReplay)
            volType = eMusicVolType_FilmReplay;
        else
            volType = eMusicVolType_FrontEnd;
        break;
    case MUSIC_ENVIRONMENT:
        switch (mCurrentPlayList.channelmaptype())
        {
        case QUAD_NORMAL:
        case QUAD_FAKESURROUND:
        case QUAD_FROMIPOD:
            volType = eMusicVolType_Contest;
            break;
        case LOCATION_MONO:
            volType = eMusicVolType_GarageBand;
            break;
        case DJLOCATION_3CHAN:
        case DJLOCATION_2CHAN:
            volType = eMusicVolType_SkatePark;
            break;
        case DJLOCATION_6CHAN:
            volType = eMusicVolType_DJ;
            break;
        default:
            break;
        }
        break;
    case MUSIC_CHASE:
        volType = eMusicVolType_Chase;
        break;
    case MUSIC_CHALLENGE:
        volType = eMusicVolType_Race;
        break;
    default:
        break;
    }

    return volType;
}

/**
  \brief The music volume: the music sound object's volume of the volume type (0..32767) times the song's
         volume, and for the DJ environment the volume of the music volume the camera is in. Without a sound
         object, the front end HUD's music volume (percent).
  \return  The volume (0..1).
*/
// 0x828DAC10
#line 2317
float MusicSystem::CalcVolume()
{
    if (mpMusicSFXObj == NULL)
        return GlobalAttributeCollectionSingleton::Get().aud_fehud_default->FEMusicVol() * 0.01f;

    float volume = 1.0f;

    if (mCurrentState.mMode == MUSIC_ENVIRONMENT)
    {
        if (mCurrentState.mStateData.world.type == ENV_DJ)
        {
            EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
            tMusicVolumeInfo *musicVolume = pEmitterSystem != NULL ? pEmitterSystem->GetCurrentMusicVolume() : NULL;
            volume = musicVolume != NULL ? musicVolume->volume : 0.0f;
        }

        switch (mCurrentPlayList.channelmaptype())
        {
        case QUAD_NORMAL:
        case QUAD_FAKESURROUND:
            volume *= mCurrentPlayList.quad_playlist(mCurrentPlayIndex).volume;
            break;
        case QUAD_FROMIPOD:
        case DJLOCATION_2CHAN:
            volume *= mCurrentPlayList.ipod_playlist(mCurrentPlayIndex).volume;
            break;
        case LOCATION_MONO:
            volume *= mCurrentPlayList.garageband_playlist(mCurrentPlayIndex).volume;
            break;
        case DJLOCATION_3CHAN:
            volume *= mCurrentPlayList.location_playlist(mCurrentPlayIndex).volume;
            break;
        case DJLOCATION_6CHAN:
            volume *= mCurrentPlayList.dj_playlist(mCurrentPlayIndex).volume;
            break;
        default:
            break;
        }
    }
    else if (mCurrentState.mMode == MUSIC_IPOD && mCurrentState.mStateData.ipod.song != IPOD_INVALID)
    {
        const IPodSongInfo &podSong = mCurrentPlayList.ipod_playlist(mCurrentPlayIndex);
        if (podSong.song != IPOD_INVALID)
            volume = podSong.volume;
    }

    // The sound object's volumes are 0..32767.
    return mpMusicSFXObj->GetVol(GetMusicVolType()) * (1.0f / 32767.0f) * volume;
}

/**
  \brief Sends the music volume (silent while the music is paused or the user plays their own music) to the
         streams, times the kGainMultiply console variable.
  \param updateRequired  ENSURE_UPDATE sends it even when it did not change.
*/
// 0x828DB030
#line 2414
void MusicSystem::UpdateVolume(MusicSystem::UpdateRequirement updateRequired)
{
    float volume = CalcVolume();
    if (!mEnableMusic || GameMusicDisabled())
        volume = 0.0f;

    // Changes below a thousandth are not sent.
    if (updateRequired == LAZY_UPDATE && static_cast<int>(volume * 1000.0f) == static_cast<int>(mVolume * 1000.0f))
        return;

    const float gain = kGainMultiply * volume;
    if (PATH_gain(kMusicTracksAll, gain) >= 0)
        mVolume = gain;
}

/**
  \brief Follows the camera (the first microphone): in the environment mode the stream is positioned in the
         music volume the camera is in (DJ music, or a notification sphere's play list); otherwise the world
         sound source moves with the camera.
  \param formal  Unused.
*/
// 0x828F69D8
#line 2467
void MusicSystem::UpdatePosition(MusicSystem::UpdateRequirement formal)
{
    if (!kEnableEnvironment || !MicrophoneManSingleton::IsValid())
        return;

    MicrophoneMan::Microphone &camera = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA);
    SoundSource newCameraSource;
    newCameraSource.pos = camera.v3CurPosition;
    newCameraSource.dir = camera.v3Direction;

    if (mCurrentState.mMode == MUSIC_ENVIRONMENT)
    {
        if ((mCurrentState.mStateData.world.type == ENV_DJ || mbInNotifySphere) && CheckEnvironmentZones(newCameraSource) != 0)
            UpdateTrackPosition(mpStreamImp, newCameraSource, newCameraSource);
    }
    else
    {
        mWorldSoundSource.pos = newCameraSource.pos;
        mWorldSoundSource.dir = newCameraSource.dir;
    }
}

/**
  \brief Whether the rock star music plays (its level is above 0).
*/
// 0x828D0C68
#line 2501
bool MusicSystem::IsInRockStar()
{
    return GetRockStarLevel() > 0.0f;
}

/**
  \brief Whether a song plays (the music is on and the stream is at a node).
*/
// 0x828C59A8
#line 2507
bool MusicSystem::IsMusicPlaying()
{
    return mEnableMusic && mCurrentNodeID >= 0;
}

// 0x828C59E0
#line 2514
void MusicSystem::SetRockStarLevel(float newlevel)
{
    mRockStarLevel = newlevel;
}

/**
  \brief The rock star level: that of the rock star zone while the DJ environment plays one (the fun meter's
         with kUseFunMeterForRockstar), or the music tweaks' rockStarTest when set.
  \return  The level (0..1).
*/
// 0x828C59F0
#line 2520
float MusicSystem::GetRockStarLevel()
{
    if (!kEnableMusic)
        return 0.0f;

    const bool inRockStar = mTargetState.mMode == MUSIC_ENVIRONMENT && mTargetState.mStateData.world.type == ENV_DJ &&
                            mTargetState.mStateData.world.rockStarBeginTime > 0.0 && mEnableMusic;
    float rockStarLevel = inRockStar ? mRockStarLevel : 0.0f;

    if (kUseFunMeterForRockstar)
        rockStarLevel = mCurRockstarLevel;

    float rockStarTest = 0.0f;
    if (mMusicTweaks.rockStarTest(rockStarTest) && rockStarTest != 0.0f)
        rockStarLevel = rockStarTest;

    return rockStarLevel;
}

/**
  \brief Positions and mixes a stream in the music volume the camera is in: the mono (centre) channels fade
         in towards the volume's middle, the surround (rear) channels with the distance from its surround
         sphere, and the rock star channels come in some time after the camera entered the rock star zone;
         the music volume's locational tweaks choose the zones, ramps and gains. Also sets the reverb gain of
         the DSP voices. In-game time spent in the front end does not count for the rock star transition.
  \param track         The stream track.
  \param source        Unused (the camera source is passed twice).
  \param cameraSource  Where the camera is.
*/
// 0x828DB148
#line 2546
void MusicSystem::UpdateTrackPosition(Path::IPathTrack *track, MusicSystem::SoundSource source, MusicSystem::SoundSource cameraSource)
{
    static double sLastSpewTime;

    if (track == NULL)
        return;

    tMusicVolumeInfo *musicVolume = AudioSystemSingleton::Get().GetEmitterSystem() != NULL ? AudioSystemSingleton::Get().GetEmitterSystem()->GetCurrentMusicVolume() : NULL;
    if (musicVolume == NULL)
    {
        mCurrentState.mStateData.world.rockStarBeginTime = 0.0;
        mTargetState.mStateData.world.rockStarBeginTime = 0.0;
        return;
    }

    // Time spent out of the game moves the rock star transition on by as much.
    if (mLastInGameEntryTime > 0.0 && mLastInGameExitTime > 0.0)
    {
        const double timeOutOfGame = mLastInGameEntryTime - mLastInGameExitTime;
        if (mTargetState.mStateData.world.rockStarBeginTime > 0.0)
            mTargetState.mStateData.world.rockStarBeginTime += timeOutOfGame;
        mCurrentState.mStateData.world.rockStarBeginTime = mTargetState.mStateData.world.rockStarBeginTime;
        mLastInGameExitTime = 0.0;
        mLastInGameEntryTime = 0.0;
    }

    Attrib::Gen::aud_emitter musicEmitter(AudioSystemSingleton::Get().GetEmitterSystem()->GetCurrentMusicVolumeKey(), 0);

    const float innerRadius = musicVolume->innerRadius;
    const float midRadius = musicVolume->midRadius;
    const float distance = musicVolume->distance;
    // The music sound object's azimuth is 16.16 fixed point.
    const float azimuth = mpMusicSFXObj->GetAzim() * (1.0f / 65536.0f);

    // The surround sphere lies between the inner sphere and the volume's edge.
    const float surroundRadius = (1.0f - innerRadius) * midRadius + innerRadius;
    float surroundDistance = (musicVolume->distanceNoInner - innerRadius) / (surroundRadius - innerRadius);
    if (surroundDistance > 1.0f)
        surroundDistance = 1.0f;
    else if (surroundDistance < 0.0f)
        surroundDistance = 0.0f;

    float rockStarDistance = 1.0f;
    switch (musicEmitter.locationalTweaks().rockStarZone)
    {
    case MID_SPHERE:
        rockStarDistance = (musicVolume->distanceNoInner - surroundRadius) / (1.0f - surroundRadius);
        break;
    case INNER_SPHERE:
        rockStarDistance = distance;
        break;
    case POINT_SOURCE:
        rockStarDistance = musicVolume->distanceNoInner;
        break;
    default:
        break;
    }

    float panDistance = 1.0f;
    float panSize = 0.0f;
    switch (musicEmitter.locationalTweaks().panFocus)
    {
    case MID_SPHERE:
        panSize = surroundRadius;
        panDistance = (musicVolume->distanceNoInner - surroundRadius) / (1.0f - surroundRadius);
        break;
    case INNER_SPHERE:
        panSize = innerRadius;
        panDistance = distance;
        break;
    case POINT_SOURCE:
        panDistance = musicVolume->distanceNoInner;
        panSize = 0.0f;
        break;
    default:
        break;
    }

    const double now = rw::audio::core::System::GetInstance()->GetTime();
    const float rockstarTransitionDelay = musicEmitter.locationalTweaks().rockstarTransitionDelay;
    const float rockstarTransitionTime = musicEmitter.locationalTweaks().rockstarTransitionTime;

    // Entering (or leaving) the rock star zone starts the transition after its delay.
    const bool inCore = rockStarDistance <= 0.0f;
    if (mbInCore != inCore)
    {
        mbInCore = inCore;
        if (mTargetState.mStateData.world.rockStarBeginTime <= 0.0)
            mTargetState.mStateData.world.rockStarBeginTime = rockstarTransitionDelay + now;
        mCurrentState.mStateData.world.rockStarBeginTime = mTargetState.mStateData.world.rockStarBeginTime;
    }

    float sinceRockStarBegin = 0.0f;
    if (mTargetState.mStateData.world.rockStarBeginTime > 0.0)
        sinceRockStarBegin = static_cast<float>(now - mTargetState.mStateData.world.rockStarBeginTime);

    float rockstarvol = sinceRockStarBegin / rockstarTransitionTime;
    if (rockstarvol < 0.0f)
        rockstarvol = 0.0f;
    else if (rockstarvol > 1.0f)
        rockstarvol = 1.0f;
    mRockStarLevel = rockstarvol;

    if (kUseFunMeterForRockstar)
        rockstarvol = GetRockStarLevel();

    float rearvol = 1.0f - surroundDistance;
    float ambientvol = 1.0f - rockstarvol;
    float monovol = 1.0f - distance;

    // Equal power and exponential ramps take the square root of the linear ones.
    if (musicEmitter.locationalTweaks().rockstarTransitionType == EQUAL_POWER)
    {
        ambientvol = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(ambientvol)).GetFloat();
        rockstarvol = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(rockstarvol)).GetFloat();
    }
    if (musicEmitter.locationalTweaks().monoRampType == EXPONENTIAL)
        monovol = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(monovol)).GetFloat();
    if (musicEmitter.locationalTweaks().surroundRampType == EXPONENTIAL)
        rearvol = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(rearvol)).GetFloat();

    float monoGain = musicEmitter.locationalTweaks().gainMonoChannel * ambientvol * monovol;
    float rearGain = musicEmitter.locationalTweaks().gainSurroundChannels * ambientvol * rearvol;
    float rockGain = musicEmitter.locationalTweaks().gainRockStarChannels * rockstarvol;

    // No channel set is louder than the mono ramp.
    if (monoGain > monovol)
        monoGain = monovol;
    if (rearGain > monovol)
        rearGain = monovol;
    if (rockGain > monovol)
        rockGain = monovol;

    float rearDistance;
    if (kStronglyPositional)
    {
        rearDistance = panDistance;
    }
    else
    {
        panDistance = distance;
        rearDistance = surroundDistance;
    }

    const int angle = static_cast<int>(azimuth * MUSIC_PATH_POSITION_SCALE) % MUSIC_PATH_PANSIZE_FULL;
    track->SetChannelsPosition(0, angle, static_cast<int>(panDistance * MUSIC_PATH_POSITION_SCALE), static_cast<int>(panSize * MUSIC_PATH_POSITION_SCALE), 0);
    track->SetChannelsPosition(1, angle, 0, static_cast<int>(rearDistance * MUSIC_PATH_POSITION_SCALE), 0);
    track->SetChannelsVolume(0, static_cast<int>(monoGain * 127.0f), -1, -1, -1);
    track->SetChannelsVolume(1, static_cast<int>(rearGain * 127.0f), -1, -1, -1);
    track->SetChannelsVolume(2, static_cast<int>(rockGain * 127.0f), -1, -1, -1);

    if (mpMusicDspVoice[0] != NULL)
        mpMusicDspVoice[0]->SetReverbChannelSetGain(monoGain);
    if (mpMusicDspVoice[1] != NULL)
        mpMusicDspVoice[1]->SetReverbChannelSetGain(monoGain);

    if (kSpewPositionalDebugs && now - sLastSpewTime > 0.5)
    {
        sLastSpewTime = now;
#line 2761
        XCORE_PRINT("AudioMusic", "[MUSIC]  RADIUS: inner   mid (surr)  DIST: centre inner  mid  focus   VOL: mono  rear  rock   PAN: azim  size twist reardist\n");
#line 2767
        XCORE_PRINT("AudioMusic", "[MUSIC]           %.2f  %.2f  %.2f           %.2f  %.2f  %.2f  %.2f        %.2f  %.2f  %.2f        %.2f  %.2f  %.2f\n", musicVolume->innerRadius, musicVolume->midRadius, surroundRadius, musicVolume->distanceNoInner, musicVolume->distance, surroundDistance, panDistance, monoGain, rearGain, rockGain, azimuth, panSize, 0.0, rearDistance);
    }
}

/**
  \brief Finds the music for the camera's place: the music volume the camera is in (its play list, channel map
         and DSP settings, DJ music), else a notification sphere (X Games arena, warehouse: quad play lists),
         else back to the DJ music after a sphere. A new play list or environment type remaps the stream's
         channels and triggers the environment music.
  \param cameraSource  Where the camera is; nothing is done at the origin.
  \return              The play list (0 for none).
*/
// 0x828EF910
#line 2779
unsigned __int64 MusicSystem::CheckEnvironmentZones(MusicSystem::SoundSource &cameraSource)
{
    const bool wasInNotifySphere = mbInNotifySphere;
    mbInNotifySphere = false;

    // The camera is not placed yet.
    if (cameraSource.pos.X() == rw::math::vpu::VecFloat(0.0f) && cameraSource.pos.Y() == rw::math::vpu::VecFloat(0.0f) &&
        cameraSource.pos.Z() == rw::math::vpu::VecFloat(0.0f))
    {
        return 0;
    }

    if (kUseFunMeterForRockstar)
        UpdateRockstarFromFunMeter();

    EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
    tMusicVolumeInfo *musicVolume = pEmitterSystem != NULL ? pEmitterSystem->GetCurrentMusicVolume() : NULL;
    pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
#line 2794
    XCORE_ASSERT(pEmitterSystem);

    unsigned __int64 playlist = 0;
    unsigned __int64 dspKey = 0;
    unsigned __int64 auxDspKey = 0;
    const unsigned __int64 currentPlayList = mCurrentPlayList.GetBase().GetCollection();
    eEnvironmentType environmentType = ENV_INVALID;
    eChannelMapPreset channelMapType = CHANNELMAP_MAX;
    unsigned int identifier = 0;

    if (musicVolume != NULL)
    {
        identifier = musicVolume->identifier;
        playlist = musicVolume->playlist;
        channelMapType = musicVolume->channelMapType;
        mWorldSoundSource.pos = musicVolume->pos;

        dspKey = MUSIC_DSP_INFO_KEY;
        Attrib::Gen::aud_emitter musicEmitter(pEmitterSystem->GetCurrentMusicVolumeKey(), 0);
        Attrib::RefSpec dspRefSpec;
        if (musicEmitter.dsp_info(dspRefSpec))
            dspKey = dspRefSpec.GetCollectionKey();
        environmentType = ENV_DJ;
    }
    else
    {
        if (mCurrentState.mStateData.world.type == ENV_DJ)
        {
            mCurrentState.mStateData.world.rockStarBeginTime = 0.0;
            mTargetState.mStateData.world.rockStarBeginTime = 0.0;
        }

        float notifyDistance;
        const eNotifyType notify = pEmitterSystem->CheckForNotification(static_cast<eNotifyType>(eNotifyType_XGamesArena | eNotifyType_Warehouse), notifyDistance);
        if (notify == eNotifyType_XGamesArena || notify == eNotifyType_Warehouse)
        {
            playlist = notify == eNotifyType_XGamesArena ? MUSIC_PLAYLIST_XGAMES : MUSIC_PLAYLIST_WAREHOUSE;
            channelMapType = QUAD_NORMAL;
            mbInNotifySphere = true;
            environmentType = ENV_QUAD;
        }
        else if (wasInNotifySphere)
        {
            // Left the sphere: back to the DJ music.
            environmentType = ENV_DJ;
            channelMapType = STEREO_NORMAL;
        }
    }

    if (playlist != 0)
    {
        Attrib::Gen::aud_playlists playList(playlist, 0);
        Attrib::RefSpec dspRefSpec;
        playList.channelmaptype(channelMapType);
        if (playList.dsp_info(dspRefSpec))
            dspKey = dspRefSpec.GetCollectionKey();
        if (playList.aux_dsp_info(dspRefSpec))
            auxDspKey = dspRefSpec.GetCollectionKey();
    }

    if (mpMusicDspVoice[0] != NULL)
        mpMusicDspVoice[0]->SetDspInfoKey(dspKey);
    if (mpMusicDspVoice[1] != NULL)
        mpMusicDspVoice[1]->SetDspInfoKey(auxDspKey);

#if defined(SK8_PC)
    // PC: not without a stream. The binary has no check here or in MapStreamChannels, whose first call
    // dereferences the stream (AddChannelSet). UpdatePosition runs while the music tasks are pending (Update's
    // `updated` stays true), and the stream is made by a task (MusicCreateStreamTask -> CreateStreamTrack, after
    // its map file): normally at boot, but a PC run under a saturated CPU once reached a music volume with
    // mpStreamImp still NULL (render thread, NULL read in MapStreamChannels). Waiting keeps the console's order:
    // the remap and the trigger run on the first update with a stream (the play list still differs then).
    if (mpStreamImp == NULL)
        return playlist;
#endif
    if ((playlist != currentPlayList || environmentType != mCurrentState.mStateData.world.type) && channelMapType != CHANNELMAP_MAX)
    {
        MapStreamChannels(mpStreamImp, channelMapType);
        EnvironmentTrigger(environmentType, playlist, channelMapType, identifier, -1);
    }

    return playlist;
}

/**
  \brief Makes the task that loads a map file: synchronous while the music is initialized, else
         asynchronous.
  \param fileName  The map file.
  \param fileID    Which map (MUSIC_FILE_*).
  \return          The task.
*/
// 0x828EFEF0
#line 2923
MusicTask *MusicSystem::LoadMapFileTask(const char *fileName, int fileID)
{
    if (mCurrentState.mMode == MUSIC_INIT)
        return new (kMemCategory_Audio, "feMapFile", EA::Allocator::MEM_PERM) MusicSyncLoadTask(this, fileName, eBankID_Music, fileID);
    return new (kMemCategory_Audio, "feMapFile", EA::Allocator::MEM_PERM) MusicAsyncLoadTask(this, fileName, eBankID_Music, fileID, mpMusicSFXObj);
}

/**
  \brief Loads the game map (chase and challenge music) and makes its stream current.
  \param modeSwitch  Whether the music mode changes (stops the streams and switches the stream).
  \param subbank     Unused.
  \return            Whether nothing is pending any more.
*/
// 0x82900718
#line 2938
bool MusicSystem::LoadGameData(bool modeSwitch, int subbank)
{
    static char gameMapFileName[] = "data\\audio/music/game.mpf";

    char *mapFileName = (mpGameMapfile == NULL) ? gameMapFileName : NULL;
    if (modeSwitch)
        StopStream();
    return PrepareStream(modeSwitch, mapFileName, kMusicTrackGame, MUSIC_FILE_GAME, subbank);
}

/**
  \brief Unloads the game map: stops the streams and destroys the game track.
  \return  Whether nothing is pending any more.
*/
// 0x828FC668
#line 2956
bool MusicSystem::UnloadGameData()
{
    StopStream();
    PATH_destroy(kMusicTrackGame);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Music, MUSIC_FILE_GAME);
    mpGameMapfile = NULL;
    return !CheckPendingTasks();
}

/**
  \brief A map file was loaded: adds it to PathLib (once per map).
  \param fileData  The map file.
  \param loadID    Which map (MUSIC_FILE_*).
  \return          PathLib's map index, 0 if the map was loaded already.
*/
// 0x828C5BA8
#line 2970
int MusicSystem::FileLoadComplete(char *fileData, int loadID)
{
    int mapIndex = 0;

    switch (loadID)
    {
    case MUSIC_FILE_WORLD:
        if (mpWorldMapfile == NULL)
        {
            mapIndex = PATH_addmapfile(fileData);
            mpWorldMapfile = fileData;
        }
        break;
    case MUSIC_FILE_GAME:
        if (mpGameMapfile == NULL)
        {
            mapIndex = PATH_addmapfile(fileData);
            mpGameMapfile = fileData;
        }
        break;
    case MUSIC_FILE_IPOD:
        if (mpIPodMapfile == NULL)
        {
            mapIndex = PATH_addmapfile(fileData);
            mpIPodMapfile = fileData;
        }
        break;
    default:
        break;
    }

    if (mapIndex < 0)
    {
#line 3002
        XCORE_ASSERT(0);
    }
    return mapIndex;
}

/**
  \brief Queues the tasks that prepare a stream: load the map file (if given) and create its stream track,
         then (on a mode switch) acquire the stream.
  \param modeSwitch  Whether the music mode changes.
  \param filePath    The map file to load, or NULL when it is loaded.
  \param trackID     The stream track.
  \param fileID      Which map (MUSIC_FILE_*).
  \param subbank     Unused.
  \return            Whether nothing is pending any more.
*/
// 0x828FE7D8
#line 3009
bool MusicSystem::PrepareStream(bool modeSwitch, const char *filePath, int trackID, int fileID, int subbank)
{
    MusicTask *headTask = NULL;
    MusicTask *createTask = NULL;

    if (filePath != NULL)
    {
        headTask = LoadMapFileTask(filePath, fileID);
        createTask = new (kMemCategory_Audio, "feCreateStream", EA::Allocator::MEM_PERM) MusicCreateStreamTask(this, trackID);
        headTask->AddFollowTask(createTask);
    }

    if (modeSwitch)
    {
        MusicTask *switchTask = SwitchStreamTask(trackID, mpStreamImp);
        if (switchTask != NULL)
        {
            if (headTask == NULL)
                headTask = switchTask;
            if (createTask != NULL)
                createTask->AddFollowTask(switchTask);
        }
    }

    if (headTask != NULL)
        mPendingTasks.push_back(headTask);

    return !CheckPendingTasks();
}

/**
  \brief Creates a map's stream track (its stream file and latency) and, for the first stream, the stream
         implementation (6 channels) that becomes the active stream.
  \param trackID  The stream track (kMusicTrack*).
  \return         PathLib's result, -8 when the stream implementation could not be made.
*/
// 0x828C5C80
#line 3042
int MusicSystem::CreateStreamTrack(int trackID)
{
    char filename[64] = {0};
    int latency = static_cast<int>(mMusicTweaks.musicTweaks().lookAheadLicensed * 1000.0f);

    // Only the first stream gets a stream implementation (buffer time in seconds).
    const float bufferTime = (mpStreamImp == NULL) ? 3.5f : 0.0f;

    switch (trackID)
    {
    case kMusicTrackWorld:
        strcpy(filename, "data\\audio/music/World_Stream.mus");
        break;
    case kMusicTrackGame:
        strcpy(filename, "data\\audio/music/Game_Stream.mus");
        latency = static_cast<int>(mMusicTweaks.musicTweaks().lookAheadInteractive * 1000.0f);
        break;
    case kMusicTrackIPod:
        strcpy(filename, "data\\audio/music/Ipod_Stream.mus");
        break;
    default:
        break;
    }

    const int result = PATH_createstreamtrack(trackID, filename, latency);
    if (result >= 0 && bufferTime > 0.0f)
    {
        Path::IPathTrack *streamImp = PATH_createstreamimp(trackID, 3, bufferTime);
        if (streamImp == NULL)
        {
#line 3072
            XCORE_ASSERT(streamImp);
            return -8;
        }

        mpStreamImp = streamImp;
        if (mActiveStreamTrackID == 0)
            mActiveStreamTrackID = trackID;
        static_cast<Path::PathTrackRWAudioCore *>(streamImp)->SetNumChannels(6);
    }

    return result;
}

// 0x828C5F08
#line 3089
void MusicSystem::SyncLoadNamFiles()
{
}

/**
  \brief Makes the task that acquires a stream track for the active stream (stops the streams first).
  \param trackhandle  The stream track.
  \param trackImp     The stream implementation (unused here).
  \return             The task, or NULL when the track is the active one.
*/
// 0x828F0030
#line 3138
MusicTask *MusicSystem::SwitchStreamTask(int trackhandle, Path::IPathTrack *&trackImp)
{
    if (trackhandle == mActiveStreamTrackID)
        return NULL;

    StopStream();
    return new (kMemCategory_Audio, "feAcquireStream", EA::Allocator::MEM_PERM) MusicAcquireStreamTask(this, trackhandle);
}

/**
  \brief Moves the stream implementation to another stream track at once (optionally caching its stream
         data), at normal pitch.
  \param newTrackID    The stream track.
  \param forceSnrLoad  Whether to cache the track's stream data now.
  \return              0.
*/
// 0x828C5F10
#line 3165
int MusicSystem::SwitchStreamTrack(int newTrackID, bool forceSnrLoad)
{
    if (newTrackID == mActiveStreamTrackID)
        return 0;

    PATH_lock("MusicSystem::SwitchStreamTrack", kMusicPathLockWaitForever);

    Path::IPathTrack *trackImp = PATH_detachstreamimp(mActiveStreamTrackID);
#if defined(SK8_PC)
    if (trackImp == NULL)
    {
        PATH_unlock();
        return -1;   // no stream implementation to move yet: MusicAcquireStreamTask asks again next update
    }
#endif
    if (PATH_attachstreamimp(newTrackID, trackImp) >= 0)
        mActiveStreamTrackID = newTrackID;

    if (forceSnrLoad)
    {
        // The binary sets the asynchronous mode before and after the load.
        Path::IPathToReal::realimp->SetSynchMode(Path::FILELOAD_ASYNC);
        PATH_cachestreamdata(newTrackID, NULL, 0);
        Path::IPathToReal::realimp->SetSynchMode(Path::FILELOAD_ASYNC);
    }

    trackImp->SetPitchMult(MUSIC_PITCHMULT_NORMAL);
    PATH_unlock();
    return 0;
}

/**
  \brief Routes the stream's channels for a channel map (STEREO_NORMAL ... DJLOCATION_2CHAN; CHANNELMAP_MAX
         applies the kTestChannel* routing again with the last preset's sets). The first call makes the
         two DSP voices (the main one with the reverb send, the auxiliary one with a delay) and the four
         channel sets (mono/centre, surround, rock star and reverb).
  \param trackimp  The stream implementation.
  \param preset    The channel map; CHANNELMAP_MAX keeps the last one.
*/
// 0x828DBC88
#line 3195
void MusicSystem::MapStreamChannels(Path::IPathTrack *trackimp, eChannelMapPreset preset)
{
    static eChannelMapPreset presetWas = CHANNELMAP_MAX;
    static rw::audio::core::PlugIn *dspSubMix;
    static rw::audio::core::PlugIn *auxDspSubMix;
    static rw::audio::core::PlugIn *destinationSubMix;

    if (presetWas == preset)
        return;

    AudioCoreLock lock(true);
    Path::PathToRWAudioCore *pathToSnd = static_cast<Path::PathToRWAudioCore *>(Path::IPathToSnd::sndimp);

    if (presetWas == CHANNELMAP_MAX)
    {
        mpMusicDspVoice[0] = new (kMemCategory_Audio, "mpMusicDspVoice0", EA::Allocator::MEM_PERM) MusicDspVoice;
        mpMusicDspVoice[0]->SetPathTrackID(-1);
        mpMusicDspVoice[0]->SetReverbChannelSet(3);
        dspSubMix = mpMusicDspVoice[0]->CreateDspSubMix(6, destinationSubMix);

        mpMusicDspVoice[1] = new (kMemCategory_Audio, "mpMusicDspVoice1", EA::Allocator::MEM_PERM) MusicDspVoice;
        mpMusicDspVoice[1]->EnableDelay(true, 0.15f);
        auxDspSubMix = mpMusicDspVoice[1]->CreateDspSubMix(6, destinationSubMix);

        // Channel sets 0..2: mono (centre), surround and rock star channels; 3: the reverb send.
        trackimp->AddChannelSet(0, 6, 45.0f, 135.0f, Path::CHANNELNORM_UNIT);
        trackimp->AddChannelSet(1, 6, 45.0f, 135.0f, Path::CHANNELNORM_UNIT);
        trackimp->AddChannelSet(2, 6, 45.0f, 135.0f, Path::CHANNELNORM_UNIT);
        trackimp->AddChannelSet(3, 1, 45.0f, 135.0f, Path::CHANNELNORM_UNIT);
    }

    if (preset == CHANNELMAP_MAX)
        preset = presetWas;
    else
        presetWas = preset;

#line 3285
    XCORE_PRINT("AudioMusic", "[MUSIC] RemoveChannelSet (all)\n");
    trackimp->RemoveChannelSet(0);
    trackimp->RemoveChannelSet(1);
    trackimp->RemoveChannelSet(2);
    trackimp->RemoveChannelSet(3);

    int dryLevel;
    if (kStraightToDac)
    {
        dryLevel = MUSIC_PATH_VOLUME_FULL;
    }
    else
    {
        if (kApplyDSP)
            destinationSubMix = dspSubMix;
        dryLevel = 0;
    }
    trackimp->SetDryLevel(dryLevel);

    if (kGlobalReverb && !kTestChannelConfig && !kStraightToDac)
    {
        // Channel set 3 feeds the environment's reverb send.
        pathToSnd->SetDrySubmixPlugin(AudioCoreSingleton::Get().GetReverbSubMix());
        trackimp->RouteChannels(3, 0, 0, -1);
        trackimp->SetChannelsVolume(3, 0, 0, 0, 0);
    }

    pathToSnd->SetDrySubmixPlugin(destinationSubMix);

    // RouteChannels takes the channel set, then pairs of source and destination channel, ended by -1.
    switch (preset)
    {
    case STEREO_NORMAL:
#line 3330
        XCORE_PRINT("AudioMusic", "[MUSIC] MapStreamChannels STEREO_NORMAL\n");
        trackimp->SetDryLevel(MUSIC_PATH_VOLUME_FULL);
        break;
    case STEREO_PAIRS:
#line 3340
        XCORE_PRINT("AudioMusic", "[MUSIC] MapStreamChannels STEREO_NORMAL\n");
        trackimp->RouteChannels(0, 0, 0, 1, 2, -1);
        trackimp->RouteChannels(1, 2, 0, 3, 2, -1);
        trackimp->RouteChannels(2, 4, 0, 5, 2, -1);
        trackimp->SetChannelsPosition(0, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        trackimp->SetChannelsPosition(1, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        trackimp->SetChannelsPosition(2, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        trackimp->SetChannelsVolume(0, 0, 0, 0, 0);
        trackimp->SetChannelsVolume(1, MUSIC_PATH_VOLUME_FULL, 0, 0, 0);
        trackimp->SetChannelsVolume(2, 0, 0, 0, 0);
        break;
    case QUAD_NORMAL:
#line 3361
        XCORE_PRINT("AudioMusic", "[MUSIC] MapStreamChannels QUAD_NORMAL\n");
        trackimp->SetDryLevel(MUSIC_PATH_VOLUME_FULL);
        break;
    case QUAD_FAKESURROUND:
    case QUAD_FROMIPOD:
#line 3367
        XCORE_PRINT("AudioMusic", "[MUSIC] MapStreamChannels QUAD_FAKESURROUND\n");
        trackimp->RouteChannels(2, 0, 0, 2, 2, -1);
        pathToSnd->SetDrySubmixPlugin(auxDspSubMix);
        trackimp->RouteChannels(1, 0, 3, 2, 4, -1);
        trackimp->SetChannelsVolume(2, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsVolume(1, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsPosition(2, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        trackimp->SetChannelsPosition(1, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        break;
    case DJLOCATION_6CHAN:
#line 3396
        XCORE_PRINT("AudioMusic", "[MUSIC] MapStreamChannels DJLOCATION_6CHAN\n");
        trackimp->RouteChannels(0, 0, 0, 0, 2, -1);
        trackimp->RouteChannels(1, 2, 3, 1, 4, -1);
        pathToSnd->SetDrySubmixPlugin(NULL);
        trackimp->RouteChannels(2, 3, 3, 3, 4, 4, 0, 5, 2, -1);
        trackimp->SetChannelsVolume(2, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsVolume(0, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsVolume(1, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsPosition(2, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        trackimp->SetChannelsPosition(0, 0, MUSIC_PATH_PANSIZE_FULL, 0, 0);
        trackimp->SetChannelsPosition(1, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        break;
    case DJLOCATION_3CHAN:
#line 3425
        XCORE_PRINT("AudioMusic", "[MUSIC] MapStreamChannels DJLOCATION_3CHAN\n");
        trackimp->RouteChannels(0, 0, 0, 0, 2, -1);
        trackimp->RouteChannels(1, 2, 3, 3, 4, -1);
        pathToSnd->SetDrySubmixPlugin(NULL);
        trackimp->RouteChannels(2, 0, 3, 0, 4, 2, 0, 3, 2, -1);
        trackimp->SetChannelsVolume(2, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsVolume(0, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsVolume(1, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsPosition(2, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        trackimp->SetChannelsPosition(0, 0, MUSIC_PATH_PANSIZE_FULL, 0, 0);
        trackimp->SetChannelsPosition(1, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        break;
    case LOCATION_MONO:
#line 3451
        XCORE_PRINT("AudioMusic", "[MUSIC] MapStreamChannels LOCATION_MONO\n");
        trackimp->RouteChannels(0, 1, 0, -1);
        trackimp->SetChannelsVolume(0, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsPosition(0, 0, MUSIC_PATH_PANSIZE_FULL, 0, 0);
        break;
    case DJLOCATION_2CHAN:
#line 3462
        XCORE_PRINT("AudioMusic", "[MUSIC] MapStreamChannels DJLOCATION_2CHAN\n");
        trackimp->RouteChannels(0, 0, 0, 2, 2, -1);
        pathToSnd->SetDrySubmixPlugin(auxDspSubMix);
        trackimp->RouteChannels(1, 0, 3, 2, 4, -1);
        pathToSnd->SetDrySubmixPlugin(NULL);
        trackimp->RouteChannels(2, 0, 0, 2, 2, 0, 3, 2, 4, -1);
        trackimp->SetChannelsVolume(2, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsVolume(0, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsVolume(1, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsPosition(2, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        trackimp->SetChannelsPosition(0, 0, MUSIC_PATH_PANSIZE_FULL, 0, 0);
        trackimp->SetChannelsPosition(1, 0, 0, MUSIC_PATH_PANSIZE_FULL, 0);
        break;
    case CHANNELMAP_MAX:
#line 3497
        XCORE_PRINT("AudioMusic", "[MUSIC] MapStreamChannels CHANNELMAP_MAX\n");
        trackimp->RouteChannels(0, static_cast<int>(kTestChannelSource), static_cast<int>(kTestChannelDestination), -1);
        trackimp->SetChannelsVolume(0, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL, MUSIC_PATH_VOLUME_FULL);
        trackimp->SetChannelsPosition(0, 0, MUSIC_PATH_PANSIZE_FULL, 0, 0);
        break;
    default:
        break;
    }

    pathToSnd->SetDrySubmixPlugin(destinationSubMix);
}

/**
  \brief The Nicotine low pass of the music playing (the music sound object's low pass of its volume type).
*/
// 0x828C6020
#line 3515
float MusicSystem::GetNicotineLPF()
{
    return static_cast<float>(mpMusicSFXObj->GetLPF(GetMusicVolType()));
}

/**
  \brief Updates the DSP voices with the current play list's settings.
  \param updateRequired  ENSURE_UPDATE sends every setting.
*/
// 0x828F00F8
#line 3523
void MusicSystem::UpdateDsp(MusicSystem::UpdateRequirement updateRequired)
{
    if (!kApplyDSP)
        return;

    SetPlayList(mCurrentPlayList.GetBase().GetCollection(), mCurrentPlayIndex);
    if (mpMusicDspVoice[0] != NULL)
        mpMusicDspVoice[0]->Update(updateRequired);
    if (mpMusicDspVoice[1] != NULL)
        mpMusicDspVoice[1]->Update(updateRequired);
}

/**
  \brief Listens for the user's own (dashboard) music: the game music is silent while it plays.
*/
// 0x828C60C0
#line 3543
void MusicSystem::CreateUserMusicListener()
{
    if (mNotificationListener != NULL)
        return;

    mNotificationListener = XNotifyCreateListener(XNOTIFY_XMP);

    BOOL titleHasControl;
    const DWORD result = XMPTitleHasPlaybackControl(&titleHasControl);
    mUserMusicActive = !titleHasControl;
#line 3555
    XCORE_ASSERT(result==ERROR_SUCCESS);
    XCORE_ASSERT(mNotificationListener);
}

/**
  \brief Takes the change of the playback control (user music started or stopped).
*/
// 0x828C6198
#line 3562
void MusicSystem::CheckXNotifyListener()
{
    if (mNotificationListener == NULL)
        return;

    DWORD dwMsgFilter;
    ULONG_PTR param;
    if (XNotifyGetNext(mNotificationListener, XN_XMP_PLAYBACKCONTROLLERCHANGED, &dwMsgFilter, &param) &&
        dwMsgFilter == XN_XMP_PLAYBACKCONTROLLERCHANGED)
    {
        // param is whether the title has the playback control (its low byte is tested).
        mUserMusicActive = static_cast<BYTE>(param) == 0;
    }
}

/**
  \brief Whether the user's own music plays (the game music is off then).
*/
// 0x828C6238
#line 3585
bool MusicSystem::GameMusicDisabled()
{
    CheckXNotifyListener();
    return mUserMusicActive;
}

/**
  \brief The rock star level from the visual director's fun meter while the camera is (or was) in a rock star
         zone: rises by at most Max_Increase_Per_Frame towards the meter's place between Adjusted_Min and
         Adjusted_Max, and falls by at most Max_Decrease_Per_Frame (faster on a bail).
*/
// 0x828DCD30
#line 3606
void MusicSystem::UpdateRockstarFromFunMeter()
{
    if (AudioSystemSingleton::Get().GetEmitterSystem()->GetCurrentMusicVolume() == NULL)
        mbWasInCore = false;

    if (mbInCore || mbWasInCore)
    {
        mbWasInCore = true;

        const VisualDirector::VDReaderData &vdData = Sk8::Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData();
        float funMeter = vdData.fFunMeter;
        if (funMeter < 0.007f)
            funMeter = 0.0f;

        const float adjustedMin = mMusicTweaks.Adjusted_Min();
        const float adjustedMax = mMusicTweaks.Adjusted_Max();
#line 3624
        XCORE_ASSERT(adjustedMin < adjustedMax);

        float level;
        if (funMeter <= adjustedMin)
            level = 0.0f;
        else if (funMeter < adjustedMax)
            level = (funMeter - adjustedMin) / (adjustedMax - adjustedMin);
        else
            level = 1.0f;

        if (vdData.bBail)
            level = 0.0f;

        if (level > mCurRockstarLevel)
        {
            if (!vdData.bBail)
            {
                mCurRockstarLevel += mMusicTweaks.Max_Increase_Per_Frame();
                if (mCurRockstarLevel > level)
                    mCurRockstarLevel = level;
                mRockstarDecreaseLevel = mMusicTweaks.Percentage_Fall_Before_Decrease() * mCurRockstarLevel;
            }
        }
        else if (level < mCurRockstarLevel)
        {
            mCurRockstarLevel -= vdData.bBail ? mMusicTweaks.Max_Decrease_Per_Frame_When_Bail() : mMusicTweaks.Max_Decrease_Per_Frame();
            if (mCurRockstarLevel < level)
                mCurRockstarLevel = level;
        }
    }
    else
    {
        mRockstarDecreaseLevel = 0.0f;
        mCurRockstarLevel = 0.0f;
    }

    if (kRockstarDebugOutput)
    {
#line 3673
        XCORE_PRINT("AudioMusic", "[MUSIC] Current Rockstar Level = %f\n", mCurRockstarLevel);
    }
}

} // namespace Audio
} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (audio_lib.cpp).
namespace Sk8 {
namespace Audio {

/// Names and ids of the game's music sections (song, chases, races, contest). No code or data
/// in the binary refers to them (0x8445D330, 0x8445D358).
const char *sSectionNames_game[10] = { "Song", "chase_security", "chase_granny", "chase_jock", "race_default", "race_invert", "race_roadrage", "race_nosegrind", "Race_Old", "contest_default" };
unsigned int sSectionIDs_game[10] = { 0x164e026fu, 0x8d166db3u, 0x75dc290au, 0x41efb282u, 0x32a47dd7u, 0xcfced78au, 0x691ee597u, 0x2639917bu, 0x7dcefcb1u, 0x70e3ff3cu };

} // namespace Audio
} // namespace Sk8

/// FX bus channel, by its name. No code or data in the binary refers to it (0x8451D084).
int g_FXBusChannel;
