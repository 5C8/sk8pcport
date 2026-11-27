// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The singletons library's bulk-build unit (Singletons_lib.obj; its only source is singletons_lib.cpp).
/// It defines the debug names of the game's 40 core singletons (SingletonHolder::sName, game178: the map
/// puts them in Singletons_lib.obj, .data 0x844725DC..0x84472678 in this order). Its other compiler output
/// without a source line is the 23 atexit destructors (0x84331848..0x84331B08) of the console variables
/// defined in the headers its sources include (kRenderLivingWorld, kbEnablePostFX, kRenderAudioSpheres
/// and the like).

#include "singletons/theaipathmanager.h"
#include "singletons/theaiskatermanager.h"
#include "singletons/theaptintegration.h"
#include "singletons/theassetregistry.h"
#include "singletons/theattribsys.h"
#include "singletons/theaudioassetmanager.h"
#include "singletons/theaudiocore.h"
#include "singletons/theaudiosystem.h"
#include "singletons/thebackend.h"
#include "singletons/thecacmanager.h"
#include "singletons/thecacpartdatabase.h"
#include "singletons/thedebugmanager.h"
#include "singletons/thedebugoverlay.h"
#include "singletons/theeventmanager.h"
#include "singletons/thefontmanager.h"
#include "singletons/thefrontend.h"
#include "singletons/thegameassetmanager.h"
#include "singletons/theglobalattributecollection.h"
#include "singletons/thejobmanager.h"
#include "singletons/thejuiceskatefemanager.h"
#include "singletons/thejuiceskatepresmanager.h"
#include "singletons/thejuiceskatesimmanager.h"
#include "singletons/thelivingworldrecipemanager.h"
#include "singletons/theloadingmanager.h"
#include "singletons/themicrophoneman.h"
#include "singletons/themusicsystem.h"
#include "singletons/thenetworkingcore.h"
#include "singletons/thepausemanager.h"
#include "singletons/theprintchannelmanager.h"
#include "singletons/theprogressionmanager.h"
#include "singletons/thescenemanager.h"
#include "singletons/theschemamanager.h"
#include "singletons/theshadermanager.h"
#include "singletons/theshotparameterfactory.h"
#include "singletons/thesimpledraw.h"
#include "singletons/thesimulation.h"
#include "singletons/theskatejuiceextension.h"
#include "singletons/theskatejuicehookmanager.h"
#include "singletons/theskatejuiceinireader.h"
#include "singletons/theskatejuicemessaging.h"
#include "singletons/theskatejuicenetwork.h"
#include "singletons/theskatejuicescripting.h"
#include "singletons/thespeechsystem.h"
#include "singletons/thesubtitlemanager.h"
#include "singletons/thetexturepackmanager.h"
#include "singletons/thetrickdatabase.h"

#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aiskatermanager.h"
#include "audio/audioassetmanager.h"
#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/microphone.hpp"
#include "audio/music/musicsystem.h"
#include "audio/sk8speechsystem.h"
#include "be/bestates/bestate_manager.h"
#include "be/cac/cacpartdb.h"
#include "camera/controllers/game/shotparameterfactory.h"
#include "challenge/progressionmanager.h"
#include "debug/debugoverlay.h"
#include "debug/manager.h"
#include "event/eventmanager.h"
#include "fe/apt/aptintegration.h"
#include "fe/cac/cacmanager.h"
#include "fe/fe.h"
#include "fe/subtitler/subtitlemanager.h"
#include "job/jobmanager.h"
#include "juice/juicehookmanager.h"
#include "juice/juiceinireadermanager.h"
#include "juice/juicescriptingmanager.h"
#include "juice/juiceskatefemanager.h"
#include "juice/juiceskatepresmanager.h"
#include "juice/juiceskatesimmanager.h"
#include "juice/juicexnet.h"
#include "juice/skatejuiceextension.h"
#include "juice/skatejuicemessaging.h"
#include "main/loadingman.h"
#include "main/pauseman.h"
#include "main/sk8printchannelman.h"
#include "main/skater_attribsys.h"
#include "net/net.h"
#include "render/font/fontmanager.h"
#include "render/simpledraw.h"
#include "scene/scenemanager.h"
#include "score/trickdatabase.h"
#include "sim/sim.h"
#include "util/globalattributecollection.h"
#include "scaffold/util/singletonholder.h"

// The singletons' debug names (their allocation names in DynamicMemorySingletonTypeTraits::Construct).
// 0x844725DC
template <>
const char *SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::sName = "Sk8::TheNetworkingCore";
// 0x844725E0
template <>
const char *SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > >::sName = "Sk8::TheSimulation";
// 0x844725E4
template <>
const char *SingletonHolder<Sk8::AttribSys, DynamicMemorySingletonTypeTraits<Sk8::AttribSys> >::sName = "Sk8::TheAttribSys";
// 0x844725E8
template <>
const char *SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> >::sName = "Sk8::TheGlobalAttributeCollection";
// 0x844725EC
template <>
const char *SingletonHolder<Sk8::Camera::ShotParameterFactory, DynamicMemorySingletonTypeTraits<Sk8::Camera::ShotParameterFactory> >::sName = "Sk8::Camera::TheShotParameterFactory";
// 0x844725F0
template <>
const char *SingletonHolder<Sk8::Render::cFontManager, DynamicMemorySingletonTypeTraits<Sk8::Render::cFontManager> >::sName = "Sk8::Render::TheFontManager";
// 0x844725F4
template <>
const char *SingletonHolder<Sk8::Render::SimpleDraw, DynamicMemorySingletonTypeTraits<Sk8::Render::SimpleDraw> >::sName = "Sk8::Render::TheSimpleDraw";
// 0x844725F8
template <>
const char *SingletonHolder<Sk8::Audio::AudioCore, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioCore> >::sName = "Sk8::Audio::TheAudioCore";
// 0x844725FC
template <>
const char *SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> >::sName = "Sk8::Audio::TheAudioSystem";
// 0x84472600
template <>
const char *SingletonHolder<Sk8::Audio::AudioAssetManager, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioAssetManager> >::sName = "Sk8::Audio::TheAudioAssetManager";
// 0x84472604
template <>
const char *SingletonHolder<Sk8::Audio::MicrophoneMan, DynamicMemorySingletonTypeTraits<Sk8::Audio::MicrophoneMan> >::sName = "Sk8::Audio::TheMicrophoneMan";
// 0x84472608
template <>
const char *SingletonHolder<Sk8::Audio::Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::Sk8SpeechSystem> >::sName = "Sk8::Audio::TheSpeechSystem";
// 0x8447260C
template <>
const char *SingletonHolder<Sk8::Audio::MusicSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::MusicSystem> >::sName = "Sk8::Audio::TheMusicSystem";
// 0x84472610
template <>
const char *SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::sName = "Sk8::TheProgressionManager";
// 0x84472614
template <>
const char *SingletonHolder<Sk8::Debug::Manager, DynamicMemorySingletonTypeTraits<Sk8::Debug::Manager> >::sName = "Sk8::Debug::TheManager";
// 0x84472618
template <>
const char *SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::sName = "Sk8::Debug::TheDebugOverlay";
// 0x8447261C
template <>
const char *SingletonHolder<Sk8::Events::cEventManager, DynamicMemorySingletonTypeTraits<Sk8::Events::cEventManager> >::sName = "Sk8::TheEventManager";
// 0x84472620
template <>
const char *SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> >::sName = "Sk8::Job::TheJobManager";
// 0x84472624
template <>
const char *SingletonHolder<Sk8::FE::AptIntegration, DynamicMemorySingletonTypeTraits<Sk8::FE::AptIntegration> >::sName = "Sk8::FE::TheAptIntegration";
// 0x84472628
template <>
const char *SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> >::sName = "Sk8::FE::TheFrontEnd";
// 0x8447262C
template <>
const char *SingletonHolder<Sk8::FE::CaCManager, DynamicMemorySingletonTypeTraits<Sk8::FE::CaCManager> >::sName = "Sk8::FE::TheCaCManager";
// 0x84472630
template <>
const char *SingletonHolder<Sk8::BE::CACPartDB, DynamicMemorySingletonTypeTraits<Sk8::BE::CACPartDB> >::sName = "Sk8::BE::TheCACPartDB";
// 0x84472634
template <>
const char *SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> >::sName = "Sk8::BE::TheBackEndStateManager";
// 0x84472638
template <>
const char *SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> >::sName = "Sk8::ThePauseMan";
// 0x8447263C
template <>
const char *SingletonHolder<Sk8::LoadingMan, DynamicMemorySingletonTypeTraits<Sk8::LoadingMan> >::sName = "Sk8::TheLoadingMan";
// 0x84472640
template <>
const char *SingletonHolder<Sk8::AIPath::PathManager, DynamicMemorySingletonTypeTraits<Sk8::AIPath::PathManager> >::sName = "Sk8::AIPath::ThePathManager";
// 0x84472644
template <>
const char *SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> >::sName = "Sk8::Scene::TheSceneManager";
// 0x84472648
template <>
const char *SingletonHolder<Sk8::FE::SubtitleManager, DynamicMemorySingletonTypeTraits<Sk8::FE::SubtitleManager> >::sName = "Sk8::FE::TheSubtitleManager";
// 0x8447264C
template <>
const char *SingletonHolder<Sk8::AI::AISkaterManager, DynamicMemorySingletonTypeTraits<Sk8::AI::AISkaterManager> >::sName = "Sk8::AI::TheAISkaterManager";
// 0x84472650
template <>
const char *SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> >::sName = "Sk8::Score::TheTrickDatabase";
// 0x84472654
template <>
const char *SingletonHolder<Sk8::PrintChannelMan, DynamicMemorySingletonTypeTraits<Sk8::PrintChannelMan> >::sName = "ThePrintChannelMan";
// 0x84472658
template <>
const char *SingletonHolder<Juice::SkateJuiceExtension, DynamicMemorySingletonTypeTraits<Juice::SkateJuiceExtension> >::sName = "Sk8::TheSkateJuiceExtension";
// 0x8447265C
template <>
const char *SingletonHolder<Juice::JuiceXNet, DynamicMemorySingletonTypeTraits<Juice::JuiceXNet> >::sName = "Sk8::TheSkateJuiceNetwork";
// 0x84472660
template <>
const char *SingletonHolder<Juice::Scripting::JuiceScriptingManager, DynamicMemorySingletonTypeTraits<Juice::Scripting::JuiceScriptingManager> >::sName = "Sk8::TheSkateJuiceScriptingManager";
// 0x84472664
template <>
const char *SingletonHolder<Juice::JuiceIniReaderManager, DynamicMemorySingletonTypeTraits<Juice::JuiceIniReaderManager> >::sName = "Sk8::TheSkateJuiceFileReader";
// 0x84472668
template <>
const char *SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::sName = "Sk8::TheSkateJuiceHookManager";
// 0x8447266C
template <>
const char *SingletonHolder<Juice::JuiceMessaging::SkateJuiceMessaging, DynamicMemorySingletonTypeTraits<Juice::JuiceMessaging::SkateJuiceMessaging> >::sName = "Sk8::TheSkateJuiceMessaging";
// 0x84472670
template <>
const char *SingletonHolder<Juice::SkatePresManager::JuiceSkatePresManager, DynamicMemorySingletonTypeTraits<Juice::SkatePresManager::JuiceSkatePresManager> >::sName = "Sk8::TheJuiceSkatePresManager";
// 0x84472674
template <>
const char *SingletonHolder<Juice::SkateSimManager::JuiceSkateSimManager, DynamicMemorySingletonTypeTraits<Juice::SkateSimManager::JuiceSkateSimManager> >::sName = "Sk8::TheJuiceSkateSimManager";
// 0x84472678
template <>
const char *SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> >::sName = "Sk8::TheJuiceSkateFEManager";
