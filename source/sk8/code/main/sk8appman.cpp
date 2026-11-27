// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8AppMan: the game's application manager. Boots the game's systems (InitBoot, InitBootDebug), initializes and
/// starts the application (InitApp, StartApp: the boot flow or the debug front end), purges them again, owns the
/// input, render, message, data system, flow, big file, hard disk cache and splash managers and reboots the title.

#include "sk8appman.h"

#include "bigfileman.h"
#include "hdcacheman.h"
#include "loadingman.h"
#include "sk8printchannelman.h"
#include "splashman.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aiskatermanager.h"
#include "assets/gameassetmanager.h"
#include "assets/loosetexturemanager.h"
#include "assman/assetregistry.h"
#include "audio/audioassetmanager.h"
#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/microphone.hpp"
#include "audio/music/musicsystem.h"
#include "audio/sk8speechsystem.h"
#include "be/be.h"
#include "be/be_online.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "challenge/progressionmanager.h"
#include "debug/debugoverlay.h"
#include "event/eventmanager.h"
#include "fe/fe.h"
#include "fe/localize/languagemanager.h"
#include "fe/subtitler/subtitlemanager.h"
#include "fe/systemhud.hpp"
#include "ICE/runtime/common/icemanager.h"
#include "input/inputman.h"
#include "input/vibration.h"
#include "job/jobmanager.h"
#include "job_manager/job_scheduler.h"
#include "juice/juiceskatefemanager.h"
#include "juice/juiceskatepresmanager.h"
#include "juice/juiceskatesimmanager.h"
#include "juice/skatejuiceextension.h"
#include "juice/skatejuicemessaging.h"
#include "livingworld/livingworldrecipemanager.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/modules/gamemodule.h"
#include "main/modules/installmodule.h"
#include "main/simpres/datasysman.h"
#include "main/simpres/presthreadmsgs.h"
#include "main/simpres/simthreadmsgs.h"
#include "net/net.h"
#include "netforwards.h"
#include "recipes/schemamanager.h"
#include "render/font/fontmanager.h"
#include "render/materials/gameshadermanager.h"
#include "render/renderman.h"
#include "render/RenderView.h"
#include "render/texturepackmanager.h"
#include "render/xbox2graphicsman.h"
#include "renderengine/device.h"
#include "rw/core/filesys/async.h"
#include "rw/math/random.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/core/confman/consolevarserializer.h"
#include "scaffold/singletons/thexallocator.h"
#include "scene/scenemanager.h"
#include "score/trickdatabase.h"
#include "tests/tests.h"
#include "util/arenasystem.h"
#include "util/asserthandler.h"
#include "util/globalattributecollection.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/thread.h"

#include <d3d9.h>
#include <string.h>
#include <winnt.h>
#include <xtl.h>

namespace Sk8 {

// The singletons the application manager makes and purges.
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > TheFileLoader;
typedef SingletonHolder<Events::cEventManager, DynamicMemorySingletonTypeTraits<Events::cEventManager> > TheEventManager;
typedef SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> > TheNetwork;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<cProcessTextureManager, DynamicMemorySingletonTypeTraits<cProcessTextureManager> > TheProcessTextureManager;
typedef SingletonHolder<cLooseTextureManager, DynamicMemorySingletonTypeTraits<cLooseTextureManager> > TheLooseTextureManager;
typedef SingletonHolder<cTexturePackManager, DynamicMemorySingletonTypeTraits<cTexturePackManager> > TheTexturePackManager;
typedef SingletonHolder<AttribSys, DynamicMemorySingletonTypeTraits<AttribSys> > TheAttribSys;
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Job::cJobManager, DynamicMemorySingletonTypeTraits<Job::cJobManager> > TheJobManager;
typedef SingletonHolder<cGameShaderMan, DynamicMemorySingletonTypeTraits<cGameShaderMan> > TheGameShaderMan;
typedef SingletonHolder<assman::cAssetRegistry, DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> > TheAssetRegistry;
typedef SingletonHolder<PrintChannelMan, DynamicMemorySingletonTypeTraits<PrintChannelMan> > ThePrintChannelMan;
typedef SingletonHolder<cVarMan, DynamicMemorySingletonTypeTraits<cVarMan> > TheCVarMan;
typedef SingletonHolder<Juice::SkateJuiceExtension, DynamicMemorySingletonTypeTraits<Juice::SkateJuiceExtension> > TheSkateJuiceExtension;
typedef SingletonHolder<Juice::JuiceMessaging::SkateJuiceMessaging, DynamicMemorySingletonTypeTraits<Juice::JuiceMessaging::SkateJuiceMessaging> > TheSkateJuiceMessaging;
typedef SingletonHolder<Juice::SkatePresManager::JuiceSkatePresManager, DynamicMemorySingletonTypeTraits<Juice::SkatePresManager::JuiceSkatePresManager> > TheJuiceSkatePresManager;
typedef SingletonHolder<Juice::SkateSimManager::JuiceSkateSimManager, DynamicMemorySingletonTypeTraits<Juice::SkateSimManager::JuiceSkateSimManager> > TheJuiceSkateSimManager;
typedef SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> > TheJuiceSkateFEManager;
typedef SingletonHolder<Render::cFontManager, DynamicMemorySingletonTypeTraits<Render::cFontManager> > TheFontManager;
typedef SingletonHolder<Audio::AudioCore, DynamicMemorySingletonTypeTraits<Audio::AudioCore> > TheAudioCore;
typedef SingletonHolder<Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Score::TrickDatabase> > TheTrickDatabase;
typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > TheSchemaManager;
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > TheProgressionManager;
typedef SingletonHolder<LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<LivingWorld::LivingWorldRecipeManager> > TheLivingWorldRecipeManager;
typedef SingletonHolder<Scene::SceneManager, DynamicMemorySingletonTypeTraits<Scene::SceneManager> > TheSceneManager;
typedef SingletonHolder<FE::SubtitleManager, DynamicMemorySingletonTypeTraits<FE::SubtitleManager> > TheSubtitleManager;
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<LoadingMan, DynamicMemorySingletonTypeTraits<LoadingMan> > TheLoadingMan;
typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;
typedef SingletonHolder<Audio::Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Audio::Sk8SpeechSystem> > TheSpeechSystem;
typedef SingletonHolder<Audio::MusicSystem, DynamicMemorySingletonTypeTraits<Audio::MusicSystem> > TheMusicSystem;
typedef SingletonHolder<Audio::AudioAssetManager, DynamicMemorySingletonTypeTraits<Audio::AudioAssetManager> > TheAudioAssetManager;
typedef SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> > TheAudioSystem;
typedef SingletonHolder<Audio::MicrophoneMan, DynamicMemorySingletonTypeTraits<Audio::MicrophoneMan> > TheMicrophoneMan;

/// The title's launch data (XGetLaunchData / XSetLaunchData, 96 bytes): whether the boot flow shows the splash
/// screen and the game invite to accept after a reboot (RebootTitle).
struct CustomLaunchData
{
    unsigned long dwId;             ///< kCustomLaunchDataId.
    bool bShowSplash;
    bool bValidInvite;              ///< gameInvite holds an invite.
    Net::GameInvite gameInvite;
};

/// The id of the game's own launch data ('Sk8 ').
static const unsigned long kCustomLaunchDataId = 0x536B3820;

} // namespace Sk8

#line 162
static cVarBoolRef kEnableRefreshAssetInfo("Asset", "kEnableRefreshAssetInfo", "Refresh AssetInfo", false, NULL);

#line 165
static cVarBoolRef kLoadAssetTOCFiles("Asset", "kLoadAssetTOCFiles", "Load AssetTOC files", true, NULL);

namespace Sk8 {

/// The application (set by InitBoot, cleared by Purge).
Sk8AppMan *SK8App;

#line 182
static Sk8AppMan sSk8App;

} // namespace Sk8

namespace {

#line 399
cVarBoolRef kbDebugFE("FE", "kbDebugFE", "Use the Debug FE", false, NULL);

}

namespace Sk8 {

/// Makes the application manager: no managers yet, not initialized or started.
// 0x82BEA458
#line 424
Sk8AppMan::Sk8AppMan()
{
    mbAppInitalized = false; mbAppStarted = false;
    mInputManager = NULL; mRenderMan = NULL; mLocalPlayerIndex = 0; mMemLog = NULL; mSimThreadMsgMan = NULL; mPresThreadMsgMan = NULL;
    mDataSysMan = NULL; mFlowMan = NULL; mBigFileMan = NULL; mHDCacheMan = NULL; mSplashMan = NULL; mSkateJuiceMessaging = NULL;
}

/**
  \brief Drops the cached input of every input group.
  \return  0.
*/
// 0x82BEA558
#line 432
int Sk8AppMan::Flush()
{
    if (mInputManager != NULL)
    {

        for (int inputGroup = Input::kINPUT_SIM; inputGroup < Input::kINPUT_GROUP_NUM; ++inputGroup)
        {
            mInputManager->FlushCache(static_cast<Input::eINPUT_GROUP>(inputGroup));
        }
    }
    return 0;
}

/**
  \brief Runs before each update: the network idles (once the application started); with new simulation input the
         texture and asset managers update and the flow manager and the vibration run.
  \return  Whether there was new simulation input (the application then updates).
*/
// 0x82C02D48
#line 445
bool Sk8AppMan::PreUpdate()
{
    PROFILE_FUNCTION();
#if defined(SK8_PC)
    Render::PcMsaaSync();   // the debug menu's MSAA mode = the msaa video setting (render/PostProcessor.cpp)
#endif

    if (mbAppStarted)
    {
        PROFILE_SCOPE(Net);
        TheNetwork::Get().Idle();
    }


    if (LastInput(Input::kINPUT_SIM))
    {
        TheLooseTextureManager::Get().Update();
        TheTexturePackManager::Get().Update();
        TheGameAssetManager::Get().Update();

        if (mbAppStarted)
        {
            mFlowMan->Update();
        }

        if (mInputManager != NULL)
        {
            mInputManager->UpdateVibration();
        }
#line 495
        return true;
    }

    return false;
}

/**
  \brief Moves to the next cached input of a group.
  \param input_group  The input group.
  \return             Whether there was one.
*/
// 0x82BEA5D0
#line 501
bool Sk8AppMan::NextInput(Input::eINPUT_GROUP input_group)
{
    if (mInputManager != NULL && mInputManager->NextInput(input_group))
    {
        return true;
    }
    return false;
}

/**
  \brief Moves to the last cached input of a group.
  \param input_group  The input group.
  \return             Whether there was one.
*/
// 0x82BEA628
#line 510
bool Sk8AppMan::LastInput(Input::eINPUT_GROUP input_group)
{
    if (mInputManager != NULL && mInputManager->LastInput(input_group))
    {
        return true;
    }
    return false;
}

} // namespace Sk8

/**
  \brief The EAThread assertion failure function: reports the failed expression as an xcore assert.
  \param pExpression  The failed expression.
  \param pContext     Unused.
*/
// 0x82BEA680
#line 519
void Sk8_EAThread_AssertionFailureFunction(const char *pExpression, void *pContext)
{
    XCORE_ASSERT_MSG(false, "EA Thread Assertion Trapped! (%s)", pExpression);
}

namespace Sk8 {

/**
  \brief Boots the game: the assert handlers, the file loader, event system, thread message managers, network,
         boot big files, arena system, asset and texture managers, the attribute system, the job manager, the
         graphics manager, input, language, splash and hard disk cache managers, the debug boot (InitBootDebug),
         and makes the install module the first module. The "boot line" prints show the time the boot took.
  \param argc  Command line argument count.
  \param argv  Command line arguments.
*/
// 0x82C198B8
#line 526
void Sk8AppMan::InitBoot(int argc, char **argv)
{


















    xcore::StopWatch load_timer(rw::core::timer::Stopwatch::UnitsSeconds);
    load_timer.Restart();
    xcore::ConsolePrintFunction("boot line=%d ld time =%6.4f\n", __LINE__, load_timer.GetElapsedTimeFloat());











    SK8App = this;
    mMemLog = NULL;
    EA::Thread::SetAssertionFailureFunction(Sk8_EAThread_AssertionFailureFunction, NULL);



    xcore::SetAssertCallback(AssertHandler::AssertCallback, NULL);



    TheFileLoader::CreateInstance();


    TheEventManager::Instance().InitEventSystem();


    mSimThreadMsgMan = new (kMemCategory_System, "SimThreadMsgMan", 1) SimThreadMsgMan();
    mPresThreadMsgMan = new (kMemCategory_System, "PresThreadMsgMan", 1) PresThreadMsgMan();


    TheNetwork::Instance();


    mBigFileMan = new (kMemCategory_System, "BigFileMan", 1) BigFileMan();

    mBigFileMan->MountBigFileGroup(BigFileMan::kMount_Group_Boot);


    ArenaSystem::InitInstance();

    TheGameAssetManager::CreateInstance();

    TheProcessTextureManager::CreateInstance();

    TheLooseTextureManager::CreateInstance();

    TheTexturePackManager::CreateInstance();


    TheAttribSys::Instance().LoadAttributeSystemVault("data\\db/skater.vlt");
    TheAttribSys::Instance().InitAttributeSystemSupport();
    SK8_MOD_offboard(Mods::OffBoard::OnBoot();)  // MOD(offboard): mods.ini, data overlay, offboard.vlt, graph classes
    SK8_MOD_highcam(Mods::HighCam::OnBoot();)  // MOD(highcam) HC1: mods.ini, data overlay

    TheGlobalAttributeCollection::Instance();


    EA::Jobs::SetAllocator(TheXAllocator::Get().GetResourceAllocator(kMemCategory_JobManager));
    TheJobManager::CreateInstance();
    TheJobManager::Get().Init();

    Render::tGraphicsManParameters gfxManParams;

    gfxManParams.shaderMan = &TheGameShaderMan::Instance();
    gfxManParams.assetRegistry = &TheAssetRegistry::Instance();
    gfxManParams.assetLoader = &TheGameAssetManager::Instance();
    gfxManParams.assetManager = &TheGameAssetManager::Instance();
    gfxManParams.missingTextureName = "missingtexture.Texture";
    Render::GraphicsManCreate(gfxManParams);
    Render::GfxMan->Init();


    Input::InputManager *inputManager = new (kMemCategory_System, "InputManager", 1) Input::InputManager();
    inputManager->Init();

    mInputManager = inputManager;

    FE::LanguageManager::Initialize();


    mSplashMan = new (kMemCategory_System, "SplashMan", 1) SplashMan();


    mHDCacheMan = new (kMemCategory_System, "HDCacheMan", 1) HDCacheMan();


    InitBootDebug(argc, argv);



    SetNextModule(new (kMemCategory_System, "InstallModule", 0) InstallModule());

    xcore::ConsolePrintFunction("boot line=%d ld time =%6.4f\n", __LINE__, load_timer.GetElapsedTimeFloat());

}

/**
  \brief The debug part of the boot: the print channel manager and its channels (Default and the Rw/EA asserts on),
         the console variables (data\startup.ini), Juice, the tests, the Juice messaging and the Juice managers.
  \param argc  Command line argument count.
  \param argv  Command line arguments.
*/
// 0x82C11928
#line 647
void Sk8AppMan::InitBootDebug(int argc, char **argv)
{
    xcore::StopWatch load_timer(rw::core::timer::Stopwatch::UnitsSeconds);
    load_timer.Restart();
    xcore::ConsolePrintFunction("boot debug=%d ld time =%6.4f\n", __LINE__, load_timer.GetElapsedTimeFloat());























    ThePrintChannelMan::CreateInstance();
    ThePrintChannelMan::Get().AddChannel("Default", true);
    ThePrintChannelMan::Get().AddChannel("AiPath", false);
    ThePrintChannelMan::Get().AddChannel("Anim", false);
    ThePrintChannelMan::Get().AddChannel("AnimCmd", false);
    ThePrintChannelMan::Get().AddChannel("Asset", false);
    ThePrintChannelMan::Get().AddChannel("Audio", false);
    ThePrintChannelMan::Get().AddChannel("AudioSim", false);
    ThePrintChannelMan::Get().AddChannel("AudioPresent", false);
    ThePrintChannelMan::Get().AddChannel("AudioMusic", false);
    ThePrintChannelMan::Get().AddChannel("AudioCrowds", false);
    ThePrintChannelMan::Get().AddChannel("AudioSFX", false);
    ThePrintChannelMan::Get().AddChannel("AudioSpeech", false);
    ThePrintChannelMan::Get().AddChannel("Camera", false);
    ThePrintChannelMan::Get().AddChannel("Challenge", false);
    ThePrintChannelMan::Get().AddChannel("ChallengePrereq", false);
    ThePrintChannelMan::Get().AddChannel("Compression", false);
    ThePrintChannelMan::Get().AddChannel("DataSys", false);
    ThePrintChannelMan::Get().AddChannel("Lua", false);
    ThePrintChannelMan::Get().AddChannel("Input", false);

    ThePrintChannelMan::Get().AddChannel("Juice", false);

    ThePrintChannelMan::Get().AddChannel("Physics", false);
    ThePrintChannelMan::Get().AddChannel("Plasma", false);
    ThePrintChannelMan::Get().AddChannel("Render", false);
    ThePrintChannelMan::Get().AddChannel("Materials", false);
    ThePrintChannelMan::Get().AddChannel("Schema", false);
    ThePrintChannelMan::Get().AddChannel("SchemaDebug", false);
    ThePrintChannelMan::Get().AddChannel("State", false);
    ThePrintChannelMan::Get().AddChannel("Traffic", false);
    ThePrintChannelMan::Get().AddChannel("Tests", false);
    ThePrintChannelMan::Get().AddChannel("APT", false);
    ThePrintChannelMan::Get().AddChannel("FE", false);
    ThePrintChannelMan::Get().AddChannel("LivingWorld", false);
    ThePrintChannelMan::Get().AddChannel("LivingWorldPresentation", false);
    ThePrintChannelMan::Get().AddChannel("Particle", false);
    ThePrintChannelMan::Get().AddChannel("Scoring", false);
    ThePrintChannelMan::Get().AddChannel("ROPA2", false);
    ThePrintChannelMan::Get().AddChannel("ICE", false);
    ThePrintChannelMan::Get().AddChannel("Scene", false);
    ThePrintChannelMan::Get().AddChannel("EventSys", false);
    ThePrintChannelMan::Get().AddChannel("RwMESSAGE", true);
    ThePrintChannelMan::Get().AddChannel("RwASSERT", true);
    ThePrintChannelMan::Get().AddChannel("EAASSERT", true);
    ThePrintChannelMan::Get().AddChannel("VisualDirector", false);
    ThePrintChannelMan::Get().AddChannel("LoadTime", false);
    ThePrintChannelMan::Get().AddChannel("BreadCrumbs", false);
    ThePrintChannelMan::Get().AddChannel("HDCache", false);

    xcore::SetCustomPrintManager(&ThePrintChannelMan::Instance());



    TheCVarMan::CreateInstance();
    cVarSerializer confManIni;
    confManIni.Deserialize("data\\startup.ini");













    TheSkateJuiceExtension::Instance().InitJuice(argc, argv);














    Tests::PerformTests(argc, argv);





    mSkateJuiceMessaging = new (kMemCategory_Juice, "SkateJuiceMessaging", 1) Juice::JuiceMessaging::SkateJuiceMessaging();
    TheSkateJuiceMessaging::Instance();
    TheJuiceSkatePresManager::CreateInstance();
    TheJuiceSkateSimManager::CreateInstance();
    TheJuiceSkateFEManager::CreateInstance();


    xcore::ConsolePrintFunction("boot debug=%d ld time =%6.4f\n", __LINE__, load_timer.GetElapsedTimeFloat());
}

/**
  \brief Initializes the application once: fonts, memory card manager, flow manager, audio core, data system,
         asset TOC files, trick database, render manager, schema manager, the language's big files, the back ends,
         progression, front end and its state manager, living world recipes, the pre-game textures, AI paths and
         skaters, scene, subtitles, debug overlay, loading manager, speech, music, audio and microphone; the hard
         disk cache install pauses meanwhile.
*/
// 0x82C0A980
#line 778
void Sk8AppMan::InitApp()
{
    XCORE_ASSERT(mbAppInitalized==false);

    xcore::StopWatch load_timer(rw::core::timer::Stopwatch::UnitsSeconds);
    load_timer.Restart();
    xcore::ConsolePrintFunction("initapp line=%d ld time =%6.4f\n", __LINE__, load_timer.GetElapsedTimeFloat());


    mHDCacheMan->PauseInstall(HDCacheMan::kInstallPause_InitApp, true);



    rw::math::SeedRandom(static_cast<unsigned int>(__mftb()));






    TheFontManager::Get().LoadAll();
























    EA::Memcard::MemcardManager::Init();


    mFlowMan = new (kMemCategory_System, "FlowMan", 1) Flow::Manager();


    TheAudioCore::Instance().InitializeAudioCore();



    mDataSysMan = new (kMemCategory_DataMan, "DataSysMan", 1) DataSysMan(TheJobManager::Get().GetJobScheduler());



    if (kEnableRefreshAssetInfo)
    {
        TheGameAssetManager::Get().EnableRefreshAssetInfo();
    }


    if (kLoadAssetTOCFiles)
    {
        TheGameAssetManager::Get().AddAssetTocFile("marquee_texture.toc");
        TheGameAssetManager::Get().AddAssetTocFile("marquee_model.toc");
        TheGameAssetManager::Get().AddAssetTocFile("livingworld_texture.toc");
        TheGameAssetManager::Get().AddAssetTocFile("livingworld_model.toc");
        TheGameAssetManager::Get().AddAssetTocFile("vehicle_texture.toc");
        TheGameAssetManager::Get().AddAssetTocFile("vehicle_model.toc");
        TheGameAssetManager::Get().AddAssetTocFile("cac_texture.toc");
        TheGameAssetManager::Get().AddAssetTocFile("cac_model.toc");
        TheGameAssetManager::Get().SyncLoadAssetToc();
    }

    TheTrickDatabase::Instance().ConstructFromAttribSys();


    mDataSysMan->Ready();


    mRenderMan = new (kMemCategory_Render, "RenderMan", 1) Render::RenderMan();



    TheSchemaManager::CreateInstance();

    // The localized big files of the current language.

    switch (FE::LanguageManager::GetCurrentLanguage())
    {


        case FE::LanguageManager::eLANGUAGE_ENGLISH:

            mBigFileMan->MountBigFileGroup(BigFileMan::kMount_Group_EnglishLanguage);

            break;

        case FE::LanguageManager::eLANGUAGE_FRENCH:

            mBigFileMan->MountBigFileGroup(BigFileMan::kMount_Group_FrenchLanguage);

            break;

        case FE::LanguageManager::eLANGUAGE_GERMAN:

            mBigFileMan->MountBigFileGroup(BigFileMan::kMount_Group_GermanLanguage);

            break;

        case FE::LanguageManager::eLANGUAGE_ITALIAN:

            mBigFileMan->MountBigFileGroup(BigFileMan::kMount_Group_ItalianLanguage);

            break;

        case FE::LanguageManager::eLANGUAGE_SPANISH:

            mBigFileMan->MountBigFileGroup(BigFileMan::kMount_Group_SpanishLanguage);

            break;

        default:

            XCORE_ASSERT(0);
            break;
    }

    FE::LanguageManager::LoadLanguage();

    if (mSplashMan != NULL)
    {
        mSplashMan->ShowLoad();
    }


    BE::BackEndManager::Init();

    TheProgressionManager::CreateInstance();


    TheBackEndStateManager::Instance().Initialize();


    TheLivingWorldRecipeManager::CreateInstance();

    TheTexturePackManager::Get().LoadPreGameTextures();
    TheTexturePackManager::Get().Update();


    AIPath::ThePathManager::Instance().Initialize();
    AI::TheAISkaterManager::Instance();


    TheSceneManager::CreateInstance();
    TheSceneManager::Get().Init();


    TheSubtitleManager::CreateInstance();
    TheSubtitleManager::Get().Init();


    TheDebugOverlay::CreateInstance();

    TheLoadingMan::CreateInstance();


    TheFrontEndManager::Instance().Initialize();


    TheSpeechSystem::CreateInstance();
    TheMusicSystem::CreateInstance();
    TheMusicSystem::Get().Initialize();
    TheAudioAssetManager::CreateInstance();
    TheAudioSystem::CreateInstance();
    TheAudioSystem::Get().Initialize();
    TheMicrophoneMan::CreateInstance();






    xcore::ConsolePrintFunction("initapp line=%d ld time =%6.4f\n", __LINE__, load_timer.GetElapsedTimeFloat());


    mHDCacheMan->PauseInstall(HDCacheMan::kInstallPause_InitApp, false);

    mbAppInitalized = true;
}

/**
  \brief Starts the application: the debug front end (kbDebugFE), or the boot flow, which shows the splash screen
         unless the title was rebooted with launch data that says otherwise (an accepted game invite then goes to
         the online back end); without a signed in user the splash always shows.
*/
// 0x82C0CEE8
#line 976
void Sk8AppMan::StartApp()
{
    XCORE_ASSERT(mbAppInitalized);
    XCORE_ASSERT(mbAppStarted==false);



    if (kbDebugFE)
    {
        SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "FlowMsg", 0) Flow::StateMessage_EnterDebugFE());
    }
    else
    {






        bool showSplash = true; DWORD dwLaunchDataSize = 0; if (XGetLaunchDataSize(&dwLaunchDataSize) == ERROR_SUCCESS)
        {
            CustomLaunchData data;
            if (dwLaunchDataSize == sizeof(data))
            {
                XCORE_ASSERT(XGetLaunchData(&data, sizeof(data) ) == 0L);
                XCORE_ASSERT(data.dwId == kCustomLaunchDataId);

                // A reboot to accept a game invite: the online back end takes the invite.
                showSplash = data.bShowSplash; if (data.bValidInvite)
                {

                    static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->mGameInvite = data.gameInvite;
                }

                if (!XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
                {
                    showSplash = true;
                }
            }
        }


        SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "FlowMsg", 0) Flow::StateMessage_EnterBootFlow(showSplash));
    }

    mbAppStarted = true;
}

/**
  \brief AppMan's initialization: the boot (InitBoot).
  \param argc  Command line argument count.
  \param argv  Command line arguments.
*/
// 0x82C19E80
#line 1031
void Sk8AppMan::Init(int argc, char **argv)
{
    InitBoot(argc, argv);
}

/// The PS3 product code; none on this platform.
// 0x82BEA700
#line 1038
const char *Sk8AppMan::GetPS3ProductCode()
{



    return "00000";

}

/**
  \brief Purges the application: on a requested game exit only the audio and the job scheduler (the title is going
         away); otherwise the application (once initialized) and the boot, then clears SK8App.
*/
// 0x82C12910
#line 1050
void Sk8AppMan::Purge()
{
    if (IsRequestingGameExit())
    {

        xcore::ConsolePrintFunction("Disable Audio\n");
        if (TheAudioCore::IsValid())
        {
            TheAudioCore::Get().DisableAudio();
        }


        if (TheJobManager::IsValid() && TheJobManager::Get().IsJoSchedulerInited())
        {
            EA::Jobs::JobScheduler &jobScheduler = TheJobManager::Get().GetJobScheduler();
            xcore::ConsolePrintFunction("Waiting for Jobs to Complete\n");
            EA::Thread::ThreadSleep(1);
            jobScheduler.WaitOnAllJobs(NULL, NULL, -1);
            xcore::ConsolePrintFunction("Destroy the Job Manager\n");
            jobScheduler.Destroy();
            xcore::ConsolePrintFunction("Destroy the Job Manager DONE\n");
        }
    }
    else
    {
        if (mbAppInitalized)
        {
            PurgeApp();
        }

        PurgeBoot();


        xcore::ConsolePrintFunction("SK8App is Purged\n");
        SK8App = NULL;
    }
}

/**
  \brief Purges what the boot made: console variables, hard disk cache and splash managers, input, the job manager
         (after its jobs complete), the texture managers, the arena system, the thread message managers and the file
         loader.
*/
// 0x82C07918
#line 1088
void Sk8AppMan::PurgeBoot()
{

    TheCVarMan::DestroyInstance();

    delete mHDCacheMan; mHDCacheMan = NULL;

    delete mSplashMan; mSplashMan = NULL;

    xcore::ConsolePrintFunction("Releasing Input\n");
    delete mInputManager; mInputManager = NULL;







    if (TheJobManager::IsValid() && TheJobManager::Get().IsJoSchedulerInited())
    {
        xcore::ConsolePrintFunction("Waiting for Jobs to Complete\n");
        TheJobManager::Get().GetJobScheduler().WaitOnAllJobs(NULL, NULL, -1);
        xcore::ConsolePrintFunction("Purging Job Manager\n");
        EA::Thread::ThreadSleep(2);
        TheJobManager::Get().Purge();
    }


    TheLooseTextureManager::DestroyInstance();
    TheProcessTextureManager::DestroyInstance();



    ArenaSystem::PurgeInstance();


    // The presentation thread's message manager is only let go, never deleted (shipped behavior, kept).


    mPresThreadMsgMan = NULL;
    delete mSimThreadMsgMan; mSimThreadMsgMan = NULL;


    TheFileLoader::DestroyInstance();
}

/// Purges what the debug boot made: the console variables.
// 0x82BF8898
#line 1134
void Sk8AppMan::PurgeBootDebug()
{


    TheCVarMan::DestroyInstance();








}

/**
  \brief Purges the application: audio off, fonts, texture managers, living world recipes, loading manager, debug
         overlay, scene, front end and its state manager, back ends, subtitles, memory card manager, data system,
         thread message managers, audio, language, ICE, AI paths and skaters, render manager and graphics manager
         (the render thread's D3D device is taken over first), the job manager, input, arena system, console
         variables, progression, hard disk cache and file loader; then clears SK8App.
*/
// 0x82C0D318
#line 1149
void Sk8AppMan::PurgeApp()
{

    xcore::ConsolePrintFunction("Disabling Audio\n");
    if (TheAudioCore::IsValid())
    {

        TheAudioCore::Get().DisableAudio();
    }


    if (TheFontManager::IsValid())
    {
        TheFontManager::Get().UnloadAll();
    }


    TheLooseTextureManager::DestroyInstance();
    TheProcessTextureManager::DestroyInstance();


    TheLivingWorldRecipeManager::DestroyInstance();


    TheLoadingMan::DestroyInstance();

    TheDebugOverlay::DestroyInstance();


    if (TheSceneManager::IsValid())
    {
        TheSceneManager::Get().Purge();
    }
    TheSceneManager::DestroyInstance();

    if (TheFrontEndManager::IsValid())
    {
        xcore::ConsolePrintFunction("Shutting down the FE\n");
        TheFrontEndManager::Get().Shutdown();
    }

    if (TheBackEndStateManager::IsValid())
    {

        TheBackEndStateManager::Instance().Shutdown();
    }


    BE::BackEndManager::Purge();


    TheSubtitleManager::Get().Purge();
    TheSubtitleManager::DestroyInstance();


    xcore::ConsolePrintFunction("Destroy the MemCard Manager\n");
    EA::Memcard::MemcardManager::Destroy();



    delete mDataSysMan; mDataSysMan = NULL;


    // As in PurgeBoot the presentation thread's message manager is only let go (shipped behavior, kept).
    mPresThreadMsgMan = NULL;

    delete mSimThreadMsgMan; mSimThreadMsgMan = NULL;



    if (TheAudioSystem::IsValid())
    {
        xcore::ConsolePrintFunction("Shutting Down Audio\n");
        TheAudioSystem::Get().ExitWorld();
        TheAudioSystem::Get().Shutdown();
    }
    TheAudioSystem::DestroyInstance();
    TheAudioAssetManager::DestroyInstance();
    TheMusicSystem::DestroyInstance();
    TheSpeechSystem::DestroyInstance();



    FE::LanguageManager::Shutdown();





    TheICEManager.Purge();


    if (AIPath::ThePathManager::IsValid())
    {
        AIPath::ThePathManager::Get().Shutdown();
    }
    if (AI::TheAISkaterManager::IsValid())
    {
        AI::TheAISkaterManager::Get().Shutdown();
    }

    // This thread releases the render manager: it takes the D3D device over from the render thread.

    D3DDevice *device = renderengine::Device::GetD3DDevice();
    XCORE_ASSERT(device);
    D3DDevice_AcquireThreadOwnership(device);




    delete mRenderMan; mRenderMan = NULL;



    Render::GfxMan->Purge();



    if (TheJobManager::IsValid() && TheJobManager::Get().IsJoSchedulerInited())
    {
        xcore::ConsolePrintFunction("Waiting for Jobs to Complete\n");
        TheJobManager::Get().GetJobScheduler().WaitOnAllJobs(NULL, NULL, -1);
        xcore::ConsolePrintFunction("Purging Job Manager\n");
        EA::Thread::ThreadSleep(2);
        TheJobManager::Get().Purge();
    }


    xcore::ConsolePrintFunction("Releasing Input\n");
    delete mInputManager;
    mInputManager = NULL;


    ArenaSystem::PurgeInstance();


    TheCVarMan::DestroyInstance();








    TheProgressionManager::DestroyInstance();

    delete mHDCacheMan; mHDCacheMan = NULL;


    TheFileLoader::DestroyInstance();

    xcore::ConsolePrintFunction("SK8App is Purged\n");
    SK8App = NULL;
}

/// Starts logging the allocations to the memory log (when there is one).
// 0x82BF8900
#line 1307
void Sk8AppMan::MemLogStart()
{
    if (mMemLog != NULL)
    {
        TheXAllocator::Get().SetMemLog(mMemLog);
    }
}

/// Stops logging the allocations.
// 0x82BF8998
#line 1315
void Sk8AppMan::MemLogStop()
{
    TheXAllocator::Get().SetMemLog(NULL);
}

/// Flushes the memory log.
// 0x82BEA848
#line 1320
void Sk8AppMan::MemLogFlush()
{
    if (mMemLog != NULL)
        mMemLog->Flush();
}

/// A frame of the memory log: nothing to do on this platform.
// 0x82BEA878
#line 1328
void Sk8AppMan::MemLogTick()
{






}

/**
  \brief Puts a label into the memory log.
  \param label  The label.
*/
// 0x82BEA880
#line 1339
void Sk8AppMan::MemLogLabel(const char *label)
{
    if (mMemLog != NULL)
        mMemLog->LogLabel(label);
}

/// The timer thread's callback: polls the pads and caches the input of every input group.
// 0x82BEA8B0
#line 1351
void Sk8AppMan::TimerCallback()
{








    if (mInputManager != NULL)
    {
        mInputManager->PollHardwareForInput();

        for (int inputGroup = Input::kINPUT_SIM; inputGroup < Input::kINPUT_GROUP_NUM; ++inputGroup)
        {
            mInputManager->CacheInput(static_cast<Input::eINPUT_GROUP>(inputGroup));
        }
    }
}

/// The simulation input of controller idx (NULL without an input manager).
// 0x82BEA928
#line 1373
Input::InputSK8 *Sk8AppMan::GetSimInput(int idx)
{
    if (mInputManager != NULL)
        return mInputManager->GetInput(Input::kINPUT_SIM, idx);
    return NULL;
}

/// The presentation input of controller idx (NULL without an input manager).
// 0x82BEA958
#line 1381
Input::InputSK8 *Sk8AppMan::GetPresInput(int idx)
{
    if (mInputManager != NULL)
        return mInputManager->GetInput(Input::kINPUT_PRES, idx);
    return NULL;
}

/// The input of controller idx in an input group (NULL without an input manager).
// 0x82BEA988
#line 1389
Input::InputSK8 *Sk8AppMan::GetInput(Input::eINPUT_GROUP input_group, int idx)
{
    if (mInputManager != NULL)
        return mInputManager->GetInput(input_group, idx);
    return NULL;
}

/// The vibration of controller idx (NULL without an input manager).
// 0x82BEA9B0
#line 1397
Input::Vibration *Sk8AppMan::GetVibration(int idx)
{
    if (mInputManager != NULL)
        return mInputManager->GetVibration(idx);
    return NULL;
}

/// The simulation thread's message broadcaster.
// 0x82BEA9D8
#line 1406
SimThreadBroadcaster &Sk8AppMan::GetSimThreadBroadcaster() const
{
    XCORE_ASSERT(mSimThreadMsgMan);
    return mSimThreadMsgMan->GetBroadcaster();
}

/// The presentation thread's message broadcaster.
// 0x82BEAA48
#line 1413
PresThreadBroadcaster &Sk8AppMan::GetPresThreadBroadcaster() const
{
    XCORE_ASSERT(mPresThreadMsgMan);
    return mPresThreadMsgMan->GetBroadcaster();
}

/// The data system.
// 0x82BEAAB8
#line 1421
DataSysMan &Sk8AppMan::GetDataSysMan() const
{
    XCORE_ASSERT(mDataSysMan);
    return *mDataSysMan;
}

/// The flow manager.
// 0x82BEAB20
#line 1427
Flow::Manager &Sk8AppMan::GetFlowMan() const
{
    XCORE_ASSERT(mFlowMan);
    return *mFlowMan;
}

/// The hard disk cache manager.
// 0x82BEAB88
#line 1433
HDCacheMan &Sk8AppMan::GetHDCacheMan() const
{
    XCORE_ASSERT(mHDCacheMan);
    return *mHDCacheMan;
}

/// The big file manager.
// 0x82BEABF0
#line 1439
BigFileMan &Sk8AppMan::GetBigFileMan() const
{
    XCORE_ASSERT(mBigFileMan);
    return *mBigFileMan;
}

/// The splash screen manager.
// 0x82BEAC58
#line 1446
SplashMan &Sk8AppMan::GetSplashMan() const
{
    XCORE_ASSERT(mSplashMan);
    return *mSplashMan;
}

/// Goes to the main front end (loading it).
// 0x82C0DA08
#line 1453
void Sk8AppMan::EnterFE()
{
    GetFlowMan().SendMessage(new (kMemCategory_System, "FlowMsg", 0) Flow::StateMessage_EnterMainFE());
}

} // namespace Sk8

/**
  \brief The executable to reboot into: sk8_na_<config>.xex when it exists, else default.xex.
  \return  The executable's name.
*/
// 0x82BEACC0
#line 1480
const char *GetActiveTitle()
{
    static char exeName[32];
    const char *title = "default.xex";


















    rw::core::stdc::Snprintf(exeName, sizeof(exeName), "sk8_na_%s.xex", "zd");


    if (rw::core::filesys::Exists(exeName))
    {
        title = exeName;
    }

    return title;
}

namespace Sk8 {

/**
  \brief Reboots the title (GetActiveTitle) with launch data that skips the splash screen and carries the game
         invite to accept, if any. Does not return.
  \param invite  The game invite to accept after the reboot, or NULL.
*/
// 0x82BEAD48
#line 1515
void Sk8AppMan::RebootTitle(const Net::GameInvite *invite)
{
    CustomLaunchData data;

    data.dwId = kCustomLaunchDataId;
    data.bShowSplash = false;
    if (invite != NULL)
    {
        data.bValidInvite = true;
        data.gameInvite = *invite;
    }
    else
    {
        data.bValidInvite = false;
    }

    XSetLaunchData(&data, sizeof(data));

    const char *title = GetActiveTitle();
    xcore::ConsolePrintFunction("Rebooting Title to %s\n", title);
    XLaunchNewImage(title, 0);
}

/// A system event: nothing to do on this platform.
// 0x82BEAE00
#line 1545
void Sk8AppMan::SystemEvent(unsigned __int64, unsigned __int64 param)
{
#line 1601
}

/**
  \brief Whether the title may exit; PS3 only.
  \return  True.
*/
// 0x82BEAE08
#line 1607
bool Sk8AppMan::CanExit()
{
#if defined(SK8_PC)
    // PC: closing the window (or ExecutionMan::Exit) requests the exit (pcmain.cpp), and
    // AppMan::MainLoop asks this before leaving. The Xbox 360 title never exits through AppMan
    // (nothing calls RequestExitGame there), so it never reaches this PS3-only assert.
    return true;
#else
#line 1636
    XCORE_ASSERT_MSG(false, "Should not be calling this on a platform other than PS3!\n");
    return true;
#endif



}

/// Prepares a panic exit; PS3 only.
// 0x82BEAE68
#line 1646
void Sk8AppMan::PanicExitPrep()
{
#line 1683
    XCORE_ASSERT_MSG(false, "Should not be calling this on a platform other than PS3!\n");

}

/// Exits at once; PS3 only.
// 0x82BEAEC0
#line 1686
void Sk8AppMan::PanicExit()
{
#line 1760
    XCORE_ASSERT_MSG(false, "Should not be calling this on a platform other than PS3!\n");

}

} // namespace Sk8
