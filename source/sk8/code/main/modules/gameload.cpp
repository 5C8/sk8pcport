// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game module's game load and unload (GameModule::GameLoad, GameUnload and the background load), with the
/// helpers that load the loose arenas, the ribbon arenas and the marquee (pro) skaters of a game.

#include "gamemodule.h"
#include "ai/skater/aiskatermanager.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "assman/asset.h"
#include "assman/assetloader.h"
#include "assman/assetutil.h"
#include "assmanex/assettypes.h"
#include "audio/audiosystem.h"
#include "be/be_players.h"
#include "challenge/locationmanager.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgpresgameunload.h"
#include "ghost/ghostproxy.h"
#include "input/gameinputman.h"
#include "interfaces/isessionmarker.h"
#include "juice/skatejuiceextension.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/livingworldrecipemanager.h"
#include "main/autoprofiler.h"
#include "main/bigfileman.h"
#include "main/hdcacheman.h"
#include "main/pauseman.h"
#include "main/simpres/presthreadmsgs.h"
#include "main/simpres/simthreadmsgs.h"
#include "net/net.h"
#include "net/NetUtil.h"
#include "physics/physicsworld.h"
#include "presentation/presentation.h"
#include "recipes/marqueeskaterloader.h"
#include "recipes/schemamanager.h"
#include "scaffold/attrib/attribsysutils.h"
#include "scaffold/core/confman/consolevarman.h"
#include "sim/recordedgameproxy.h"
#include "sim/simcontroller.h"
#include "sim/unlockable/SimUnlockableLocationMan.h"
#include "sim/unlockable/simunlockablemanager.h"
#include "state/statecache.h"
#include "state/StateState.h"
#include "ui/igameui.h"
#include "EASTL/fixed_vector.h"

#include <string.h>
#include <winnt.h>
#include <xtl.h>

namespace Sk8 {

/// The most loose (and ribbon) arenas a game load registers.
static const unsigned int kMaxGameLoadModuleAssets = 64;

/// The loose arenas of the game load (sky box, proxy world, cube map, location arenas): Add records a file (name,
/// asset id, whether the simulation thread is told of it), LoadAssets loads the ones not loaded yet (creating
/// their asset info when the registry lacks it), UnloadAssets releases them in reverse order.
class LooseAssetHelper
{
public:
    struct tLooseAssetInfo
    {
        char mFileName[256];
        assman::cAssetID mAssetID;
        bool loaded;
        bool notifySim;
    };

    typedef eastl::fixed_vector<LooseAssetHelper::tLooseAssetInfo,64,0,eastl::allocator> GameAssetVector_t;
private:
    eastl::fixed_vector<LooseAssetHelper::tLooseAssetInfo,64,0,eastl::allocator> mLooseAssets;

public:
    // 0x82C03820 (constructor), 0x82BF9478 (Reset)
#line 94
    LooseAssetHelper() {}

    void Reset() { mLooseAssets.clear(); }

    assman::cAssetID Add(const char *filename, bool notifySim);

    void LoadAssets();

    void UnloadAssets();
};

/**
  \brief Records a loose arena file to load.
  \param filename   The arena file.
  \param notifySim  Whether the simulation thread is told when it loads (and unloads).
  \return           The asset id of the file.
*/
// 0x82C0B628
#line 115
assman::cAssetID LooseAssetHelper::Add(const char *filename, bool notifySim)
{
    XCORE_ASSERT(mLooseAssets.size() < kMaxGameLoadModuleAssets);
    tLooseAssetInfo assetInfo;
    strncpy(assetInfo.mFileName, filename, sizeof(assetInfo.mFileName));
    assetInfo.mAssetID = assman::FilenameToAssetID(filename);
    assetInfo.loaded = false;
    assetInfo.notifySim = notifySim;

    mLooseAssets.push_back(assetInfo);

    return assetInfo.mAssetID;
}

/** \brief Loads every recorded loose arena not loaded yet and tells the presentation (and, when asked, the
    simulation) thread of it. */
// 0x82BFF538
#line 129
void LooseAssetHelper::LoadAssets()
{
    for (unsigned int i = 0; i < mLooseAssets.size(); ++i)
    {
        if (!mLooseAssets[i].loaded)
        {

            const assman::cAssetID assetID = mLooseAssets[i].mAssetID;


            if (SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetAssetInfo(assetID) == NULL)
            {
                XCORE_PRINT("Asset", "Missing AssetInfo %s\n", mLooseAssets[i].mFileName);

                assman::cAssetInfo assetInfo;

                if (!assman::SyncCreateArenaAssetInfo(mLooseAssets[i].mFileName, assetInfo))
                    continue;

                SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().AddAssetInfo(assetID, assetInfo);

            }
            else
                SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().AddAssetInfoRef(assetID);






            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().LoadAsset(mLooseAssets[i].mFileName, assetID, assman::kAssetType_Arena, NULL, &SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetResourceAllocator(kMemCategory_Asset));
            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().SendPresRegArenaMsg(assetID);

            if (mLooseAssets[i].notifySim)
            {
                SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().SendSimRegArenaMsg(assetID);
            }


            mLooseAssets[i].loaded = true;
        }
    }
}

/** \brief Releases the loaded loose arenas, last first, telling the threads first; then forgets them all. */
// 0x82BF9488
#line 172
void LooseAssetHelper::UnloadAssets()
{

    for (int i = mLooseAssets.size() - 1; i >= 0; --i)
    {
        if (mLooseAssets[i].loaded)
        {
            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().SendPresDRegArenaMsg(mLooseAssets[i].mAssetID);
            if (mLooseAssets[i].notifySim)
            {
                SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().SendSimDRegArenaMsg(mLooseAssets[i].mAssetID);
            }

            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().UnloadAsset(mLooseAssets[i].mAssetID, NULL);
            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().RemoveAssetInfoRef(mLooseAssets[i].mAssetID);
        }
    }

    mLooseAssets.clear();
}

#line 193
LooseAssetHelper gLooseAssetHelper;

/// Asset request callback of the ribbon arenas: when an arena has loaded it re-types the arena's enviro instances as
/// ribbon assets and tells the presentation thread of the arena, then sets mComplete.
class cRibbonAssetsLoaded : public assman::cAssetRequestCallback
{
    volatile bool mComplete;

public:
    // 0x82BECDC8
#line 200
    cRibbonAssetsLoaded() : mComplete(false) {}

    bool IsDone() const;

private:
    // 0x82BF97A8
#line 205
    virtual void OnComplete(assman::cAssetID assetID)
    {

        assman::cAsset *asset = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryAsset(assetID);
        if (asset != NULL)
        {
            cArena *arena = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<cArena>(assetID);
            if (arena != NULL)
            {
                for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_EnviroInstance); it.Asset() != NULL; it.Next(kAssetType_EnviroInstance))
                    *it.Asset() = assman::cAsset(it.Asset()->AssetID(), kAssetType_Ribbon, it.Asset()->AssetDataPtr());

                SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().SendPresRegArenaMsg(assetID);
            }
        }


        mComplete = true;
    }
};

/// The ribbon arenas of the game load (visual treatments), kept like LooseAssetHelper's; they load with the
/// cRibbonAssetsLoaded callback.
class cRibbonAssetHelper
{
public:
    struct tRibbonAssetInfo
    {
        char mFileName[256];
        assman::cAssetID mAssetID;
        bool loaded;
    };

    typedef eastl::fixed_vector<cRibbonAssetHelper::tRibbonAssetInfo,64,0,eastl::allocator> RibbonAssetVector_t;
private:
    cRibbonAssetsLoaded callback;
    eastl::fixed_vector<cRibbonAssetHelper::tRibbonAssetInfo,64,0,eastl::allocator> mRibbonAssets;

public:
    // 0x82C03848 (constructor), 0x82BF99C8 (Reset)
#line 231
    cRibbonAssetHelper() {}

    void Reset() { mRibbonAssets.clear(); }

    assman::cAssetID Add(const char *filename);

    void LoadAssets();

    void UnloadAssets();
};

/**
  \brief Records a ribbon arena file to load.
  \param filename  The arena file.
  \return          The asset id of the file.
*/
// 0x82C0B770
#line 251
assman::cAssetID cRibbonAssetHelper::Add(const char *filename)
{
    XCORE_ASSERT(mRibbonAssets.size() < kMaxGameLoadModuleAssets);
    tRibbonAssetInfo assetInfo;
    strncpy(assetInfo.mFileName, filename, sizeof(assetInfo.mFileName));
    assetInfo.mAssetID = assman::FilenameToAssetID(filename);
    assetInfo.loaded = false;

    mRibbonAssets.push_back(assetInfo);

    return assetInfo.mAssetID;
}

/** \brief Loads every recorded ribbon arena not loaded yet; the callback finishes each one. */
// 0x82BFFA48
#line 264
void cRibbonAssetHelper::LoadAssets()
{
    for (unsigned int i = 0; i < mRibbonAssets.size(); ++i)
    {
        if (!mRibbonAssets[i].loaded)
        {

            const assman::cAssetID assetID = mRibbonAssets[i].mAssetID;


            if (SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetAssetInfo(assetID) == NULL)
            {
                XCORE_PRINT("Asset", "Missing AssetInfo %s\n", mRibbonAssets[i].mFileName);

                assman::cAssetInfo assetInfo;

                if (!assman::SyncCreateArenaAssetInfo(mRibbonAssets[i].mFileName, assetInfo))
                    continue;

                SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().AddAssetInfo(assetID, assetInfo);

            }
            else
                SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().AddAssetInfoRef(assetID);






            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().LoadAsset(mRibbonAssets[i].mFileName, assetID, assman::kAssetType_Arena, &callback, &SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetResourceAllocator(kMemCategory_Asset));

            mRibbonAssets[i].loaded = true;
        }
    }
}

/** \brief Releases the loaded ribbon arenas, last first; then forgets them all. */
// 0x82BF99D8
#line 300
void cRibbonAssetHelper::UnloadAssets()
{

    for (int i = mRibbonAssets.size() - 1; i >= 0; --i)
    {
        if (mRibbonAssets[i].loaded)
        {
            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().SendPresDRegArenaMsg(mRibbonAssets[i].mAssetID);

            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().UnloadAsset(mRibbonAssets[i].mAssetID, NULL);
            SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().RemoveAssetInfoRef(mRibbonAssets[i].mAssetID);
        }
    }

    mRibbonAssets.clear();
}

#line 316
cRibbonAssetHelper gRibbonAssetHelper;

// Party play: the players use the default character.
#line 319
static cVarBoolRef kbUseDebugModelForPartyPlay("Challenge_ActivityManager", "kbUseDebugModelForPartyPlay", "Use default character for party play", false, NULL);

/// The marquee (pro) skaters of the game load: LoadSkater loads one (blocking) and applies its attributes,
/// UnloadAll releases them all; at most 4.
class LooseMarqueeSkaterLoader
{
    typedef eastl::fixed_vector<Schema::MarqueeSkaterLoader *,4,1,eastl::allocator> MarqueeSkaterLoaders;
    eastl::fixed_vector<Schema::MarqueeSkaterLoader *,4,1,eastl::allocator> mLoaders;

public:
    // 0x82C03890 (constructor), 0x82C038C8 (destructor)
#line 324
    LooseMarqueeSkaterLoader() {}
    ~LooseMarqueeSkaterLoader() { XCORE_ASSERT(mLoaders.empty()); }

    // 0x82C13E68
#line 327
    void LoadSkater(Schema::eMarqueeRecipe recipe, __int64 id, int index)
    {
        Schema::MarqueeSkaterLoader *loader = new (kMemCategory_Recipe, "", 0) Schema::MarqueeSkaterLoader(recipe);
        loader->LoadAndRegister(id);
        loader->BlockOnLoad();
        loader->ApplyAttributes(index);
        mLoaders.push_back(loader);
    }

    // 0x82BF9C40
#line 336
    void UnloadAll()
    {
        for (MarqueeSkaterLoaders::iterator it = mLoaders.begin(), itEnd = mLoaders.end();
             it != itEnd; ++it)
        {
            Schema::MarqueeSkaterLoader *loader = *it;
            loader->Unload(NULL);
            loader->BlockOnUnload();
            delete loader;
        }
        mLoaders.clear();
    }
};

#line 354
LooseMarqueeSkaterLoader gLooseMarqueeSkaterLoader;

// The singletons the game load uses.
typedef SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> > TheNetwork;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> > TheAudioSystem;
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > TheProgressionManager;
typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > TheSchemaManager;
typedef SingletonHolder<LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<LivingWorld::LivingWorldRecipeManager> > TheLivingWorldRecipeManager;
typedef SingletonHolder<Juice::SkateJuiceExtension, DynamicMemorySingletonTypeTraits<Juice::SkateJuiceExtension> > TheSkateJuiceExtension;
typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;
typedef SingletonHolder<Debug::Graph, DynamicMemorySingletonTypeTraits<Debug::Graph> > TheDebugGraph;

/**
  \brief Loads a game (run on the background load thread): audio, progression, the loose and ribbon arenas, the
         state graphs, the characters, the streamed world around the game's location (or the world file as loose
         arenas), the AI skaters and the simulation controller; then waits until every thread has dispatched once
         more. The "ld time" lines print the load time so far.
*/
// 0x82C13F50
#line 374
void GameModule::GameLoad()
{
    SK8App->MemLogLabel("GameModule::GameLoad");


    TheNetwork::Get().EnablePresentation(true);

    TheGameAssetManager::Get().CompleteCollectionLoads();

    // With the HD cache filled the schema syncs wait until the world has streamed in.
    bool deferSchema = SK8App->GetHDCacheMan().IsCacheDone();
    xcore::ConsolePrintFunction("ld time deferSchema %d\n", deferSchema);

    xcore::StopWatch load_timer(rw::core::timer::Stopwatch::UnitsSeconds);
    load_timer.Restart();
    xcore::ConsolePrintFunction("ld time =%6.4f\n", load_timer.GetElapsedTimeFloat());


    xcore::ConsolePrintFunction("ld time =%6.4f audio start (EnterWorld)\n", load_timer.GetElapsedTimeFloat());
    TheAudioSystem::Get().EnterWorld();
    xcore::ConsolePrintFunction("ld time =%6.4f audio (EnterGamePlay)\n", load_timer.GetElapsedTimeFloat());
    TheAudioSystem::Get().EnterGamePlay();
    xcore::ConsolePrintFunction("ld time =%6.4f audio stop (EnterGamePlay)\n", load_timer.GetElapsedTimeFloat());


    TheProgressionManager::Get().LoadBinaryData();


    TheSimulation::Get().GetUnlockableManager().GetUnlockableLocationMan().UpdateLocationsLocksStatus();


    Physics::World &physicsWorld = TheSimulation::Get().GetPhysicsWorld();
    physicsWorld.Reset();

    // The loose arenas: sky box, proxy world (when this module loads it) and cube map.
    gLooseAssetHelper.Reset();

    Render::RenderMan::Get()->GetPostFX().SetTexturePointers();

    gLooseAssetHelper.Add("data\\content/world/models/DIST_skybox_Textures" ASSMANEX_ARENA_EXT, false);
    gLooseAssetHelper.Add("data\\content/world/models/DIST_skybox" ASSMANEX_ARENA_EXT, false);

    if (mLoadProxyWorld)
        gLooseAssetHelper.Add("data\\content/world/models/DIST_ProxyWorld" ASSMANEX_ARENA_EXT, false);



    gLooseAssetHelper.Add("data\\content/textures/cubemap" ASSMANEX_ARENA_EXT, false);



    gLooseAssetHelper.LoadAssets();



    // The ribbon arenas: the visual treatments.
    gRibbonAssetHelper.Add("data\\content/world/models/visual_treatments_Textures" ASSMANEX_ARENA_EXT);
    gRibbonAssetHelper.Add("data\\content/world/models/visual_treatments" ASSMANEX_ARENA_EXT);

    gRibbonAssetHelper.LoadAssets();


    xcore::ConsolePrintFunction("ld time =%6.4f state graph start\n", load_timer.GetElapsedTimeFloat());
    TheSimulation::Get().GetStateGraphCache().Load("state/PluginBehaviours/actortracker_spectate.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("state/PluginBehaviours/livingentitygreet.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("state/PluginBehaviours/spectate.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("state/PluginBehaviours/lookat.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("state/ActionGraph_OnBoard.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("state/MotionGraph_OnBoard.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("script/camera/Default_cameragraph.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("script/camera/replay01_cameragraph.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("script/camera/replay02_cameragraph.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("script/camera/replay03_cameragraph.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("script/camera/replay04_cameragraph.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("state/livingworldentities/pedestrian/MotionGraph_Pedestrian.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("state/livingworldentities/pedestrian/Pedestrian.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("state/livingworldentities/pedestrian/motiongraph_test.xml", false);
    TheSimulation::Get().GetStateGraphCache().Load("state/Security.xml", false);
    xcore::ConsolePrintFunction("ld time =%6.4f state graph end\n", load_timer.GetElapsedTimeFloat());

    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

    // The characters: the marquee preview's viewer, or the living world recipes and the player's character.
    if (gameBackEnd->GetEnterMarqueePreviewMode())
    {
        Presentation::Get()->GetViewerPresentation().Load();
        TheSchemaManager::Get().SyncPendingRequests();
    }



    else if (!gameBackEnd->GetIsNetworkGame())
    {
        TheLivingWorldRecipeManager::Get().Init(true);

        if (!deferSchema)
        {

            xcore::ConsolePrintFunction("ld time =%6.4f schema start sync (LivingWorld)\n", load_timer.GetElapsedTimeFloat());
            TheSchemaManager::Get().SyncPendingRequests();
            xcore::ConsolePrintFunction("ld time =%6.4f schema end sync (LivingWorld)\n", load_timer.GetElapsedTimeFloat());


            while (TheLivingWorldRecipeManager::Get().IsLoadingModels())
            {
                EA::Thread::ThreadSleep(1);
            }
        }
    }




    eastl::string locationFileName;
    BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
    BE::PlayersBackEnd *playersBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    if (gameBackEnd->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay)
    {
        // Party play: each player's marquee skater.
        for (int i = 0; i < playersBackEnd->GetNumPlayers(); ++i)
        {
            gLooseMarqueeSkaterLoader.LoadSkater(playersBackEnd->GetPlayerCharacter(i), i, i);
        }
    }
    else if (!profileBackEnd->IsNewProfile() || gameBackEnd->GetGameInfo().gameMode != BE::CommonBackEnd::GM_SinglePlayer)
    {
        gameBackEnd->LoadCharacter();

        if (!deferSchema)
        {

            xcore::ConsolePrintFunction("ld time =%6.4f schema start sync\n", load_timer.GetElapsedTimeFloat());
            TheSchemaManager::Get().SyncPendingRequests();
            xcore::ConsolePrintFunction("ld time =%6.4f schema end sync\n", load_timer.GetElapsedTimeFloat());


            while (!gameBackEnd->IsCharacterLoaded())
            {
                EA::Thread::ThreadSleep(1);
            }

            if (!gameBackEnd->GetIsNetworkGame())
            {
                gameBackEnd->ApplyAttributes(0);
            }
        }
    }

    // The world: the streamer locations of the world file.
    cLocationManager::GenerateLocationFileName(locationFileName, gameBackEnd->GetGameInfo().worldFile);


    cLocationManager &locationManager = TheSimulation::Get().GetLocationManager();
    locationManager.LoadStreamerLocationData(locationFileName.c_str());

    if (gameBackEnd->GetWorldStreamingEnabled())
    {
        if (rw::core::stdc::StringLength(gameBackEnd->GetGameInfo().locationName) != 0)
        {
            locationManager.SetActiveLocation(gameBackEnd->GetGameInfo().locationName, true);
        }

        xcore::ConsolePrintFunction("ld time =%6.4f world stream init\n", load_timer.GetElapsedTimeFloat());

        // The stream focus: an online game streams around its challenge's stream XML (or its streamer position).
        if (gameBackEnd->GetIsNetworkGame())
        {
            TheGameAssetManager::Get().SetMemoryLimiting(false);

            unsigned __int64 challengeKey;
            AttribSysUtils::StringToKey(Net::GetAttributeValue(Net::Attribute_ChallengeKey), challengeKey);
            Attrib::Gen::challenges challenge(challengeKey, 0);
            if (challenge.IsValid())
            {
                TheGameAssetManager::Get().LoadStreamXMLFocus(challenge.Name());

                while (!TheGameAssetManager::Get().IsStreamXMLFocusLoaded())
                {
                    if (TheGameAssetManager::Get().IsStreamXMLFocusError())
                    {
                        TheGameAssetManager::Get().ClearStreamXMLFocusError();
                        TheGameAssetManager::Get().InitStreamFocus(Net::GetStreamerPosition(), true);
                        break;
                    }
                    EA::Thread::ThreadSleep(1);
                }
            }
            else
            {
                TheGameAssetManager::Get().InitStreamFocus(Net::GetStreamerPosition(), true);
            }
        }
        else
        {
            TheGameAssetManager::Get().QueueCollectionLoads();


            TheGameAssetManager::Get().SetMemoryLimiting(true);

            // A new profile's single player game starts elsewhere: the flow sets the stream focus.


            if (gameBackEnd->GetGameInfo().gameMode != BE::CommonBackEnd::GM_SinglePlayer || !profileBackEnd->IsNewProfile())
            {
                rw::math::vpu::Vector3 pos(0.0f, 0.0f, 0.0f);
                if (rw::core::stdc::StringLength(gameBackEnd->GetGameInfo().locationName) != 0)
                {
                    pos = locationManager.GetStreamerLocation(gameBackEnd->GetGameInfo().locationName).GetW();
                    XCORE_ASSERT_MSG(!(pos.GetX() == 0.0f && pos.GetY() == 0.0f && pos.GetZ() == 0.0f), "WorldFile: %s, Location name: %s", gameBackEnd->GetGameInfo().worldFile, gameBackEnd->GetGameInfo().locationName);
                }
                TheGameAssetManager::Get().InitStreamFocus(pos, false);
            }
        }


        TheSimulation::Get().GetChallengeSys().GameLoad();

        xcore::ConsolePrintFunction("ld time =%6.4f world stream begin wait\n", load_timer.GetElapsedTimeFloat());

        TheGameAssetManager::Get().InitProxyStreamCollections();

        if (!gameBackEnd->GetIsNetworkGame())
        {
            TheGameAssetManager::Get().EnableCollectionLoads();
        }







        // Stream the world in around the focus (updating the schemas meanwhile when their sync waits).
        EA::Thread::ThreadSleep(1);
        TheGameAssetManager::Get().UpdateAssetStreamManager();

        while (!TheGameAssetManager::Get().IsStreamFocusLoaded())
        {
            if (deferSchema)
            {
                TheSchemaManager::Get().Update();
            }

            TheGameAssetManager::Get().UpdateAssetStreamManager();

            if (TheGameAssetManager::Get().IsStreamFocusDirty())
                TheGameAssetManager::Get().UpdateAssetStreamSystem();

            EA::Thread::ThreadSleep(1);
        }
        xcore::ConsolePrintFunction("ld time =%6.4f world stream done wait\n", load_timer.GetElapsedTimeFloat());

        if (deferSchema)
        {

            xcore::ConsolePrintFunction("ld time =%6.4f schema start sync\n", load_timer.GetElapsedTimeFloat());
            TheSchemaManager::Get().SyncPendingRequests();
            xcore::ConsolePrintFunction("ld time =%6.4f schema end sync\n", load_timer.GetElapsedTimeFloat());


            while (TheLivingWorldRecipeManager::Get().IsLoadingModels())
            {
                EA::Thread::ThreadSleep(1);
            }


            while (!gameBackEnd->IsCharacterLoaded())
            {
                EA::Thread::ThreadSleep(1);
            }

            if (!gameBackEnd->GetIsNetworkGame())
            {
                gameBackEnd->ApplyAttributes(0);
            }
        }
    }
    else
    {
        // No streaming: the world file and its textures ("<world>_Textures.rx2") load as loose arenas.
        char fileName[256];
        sprintf(fileName, "%s%s", "data\\", gameBackEnd->GetGameInfo().worldFile);
        char *extension = strchr(fileName, '.');
        if (extension != NULL)
        {

            *extension = 0; strcat(fileName, "_Textures" ASSMANEX_ARENA_EXT);
            gLooseAssetHelper.Add(fileName, true);
        }

        sprintf(fileName, "%s%s", "data\\", gameBackEnd->GetGameInfo().worldFile);
        gLooseAssetHelper.Add(fileName, true);
    }



    cMsgPresGameLoad msgPresGameLoad;
    SK8App->GetPresThreadBroadcaster().SendMsg(msgPresGameLoad);

    Presentation::Get()->CreateStreamController();


    AI::TheAISkaterManager::Get().LoadGame();


    xcore::ConsolePrintFunction("ld time =%6.4f schema start sync (AI)\n", load_timer.GetElapsedTimeFloat());
    TheSchemaManager::Get().SyncPendingRequests();
    xcore::ConsolePrintFunction("ld time =%6.4f schema end sync (AI)\n", load_timer.GetElapsedTimeFloat());

    while (!AI::TheAISkaterManager::Get().AreAllAssetsLoaded())
    {
        EA::Thread::ThreadSleep(1);
    }

    TheGameAssetManager::Get().CompleteCollectionLoads();

    mSimController = new (kMemCategory_System, "SimController", 1) SimController(TheSimulation::Get(eSingletonThreadOwnerShipTransfer_TransferOwnership));


    XCORE_ASSERT(Presentation::Get());

    gRenderHandle = TheDebugGraph::Instance().CreateChannel("Render Time", xcore::tRGBA::kGreen);
    gIdealHandle = TheDebugGraph::Instance().CreateChannel("Max Update Time", xcore::tRGBA::kRed);

    gIdealHandle.Submit(kUpdateTime * 1000.0f);    // the update budget in milliseconds

    ResetGame(true);

    mDebugStringReplayBandwidth.Reset("Replay Bandwidth: ");

    // Let the simulation, presentation and game presentation broadcasters each dispatch once more, so every
    // message the load sent has been handled.
    SimThreadBroadcaster &simBroadcaster = SK8App->GetSimThreadBroadcaster();
    PresThreadBroadcaster &presBroadcaster = SK8App->GetPresThreadBroadcaster();
    GamePresentationBroadcaster &gamePresBroadcaster = Presentation::Get()->GetBroadcaster();

    const unsigned int simTick = simBroadcaster.GetDispatchTick();
    const unsigned int presTick = presBroadcaster.GetDispatchTick();
    const unsigned int gamePresTick = gamePresBroadcaster.GetDispatchTick();

    while (simBroadcaster.GetDispatchTick() <= simTick)
    {
        EA::Thread::ThreadSleep(1);
    }
    while (presBroadcaster.GetDispatchTick() <= presTick)
    {
        EA::Thread::ThreadSleep(1);
    }
    while (gamePresBroadcaster.GetDispatchTick() <= gamePresTick)
    {
        EA::Thread::ThreadSleep(1);
    }

    xcore::ConsolePrintFunction("ld time =%6.4f\n", load_timer.GetElapsedTimeFloat());
}










/**
  \brief Unloads the game (run on the background load thread): deletes the game objects, resets the simulation,
         releases the streamed world, the characters and the loose and ribbon arenas, waits until the threads
         have dispatched once more and the recipes, AI skaters, challenges and garbage are released.
*/
// 0x82BFFEF8
void GameModule::GameUnload()
{
    delete mGameUI; mGameUI = NULL;
    delete mGhostProxy; mGhostProxy = NULL;
    delete mSessionMarker; mSessionMarker = NULL;
    delete mRecordedGameProxy; mRecordedGameProxy = NULL;


    TheNetwork::Get().EnablePresentation(false);

    TheSimulation::Get().Reset();
    TheSimulation::Get().GetInputManager().Purge();

    TheSchemaManager::Get().SyncPendingRequests();

    Physics::World &physicsWorld = TheSimulation::Get().GetPhysicsWorld();
    physicsWorld.Reset();


    TheAudioSystem::Get().ExitGamePlay();
    TheAudioSystem::Get().ExitWorld();

    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

    if (gameBackEnd->GetWorldStreamingEnabled())
    {
        TheGameAssetManager::Get().PurgeProxyStreamCollections();
        TheGameAssetManager::Get().PurgeStreamFocus();

        TheGameAssetManager::Get().PurgeStreamRequests();
    }

    gameBackEnd->UnloadCharacter();


    gLooseMarqueeSkaterLoader.UnloadAll();


    gLooseAssetHelper.UnloadAssets();

    gRibbonAssetHelper.UnloadAssets();

    Challenge::Sk8ChallengeSystem &challengeSystem = TheSimulation::Get().GetChallengeSys();
    challengeSystem.GameUnload();

    TheSimulation::Get().GetLivingWorldManager().Reset(true);

    LivingWorld::LivingWorldRecipeManager &recipeManager = TheLivingWorldRecipeManager::Get();
    recipeManager.DeInit();

    AI::AISkaterManager &aiSkaterManager = AI::TheAISkaterManager::Get();
    aiSkaterManager.UnloadGame();



    cMsgPresGameUnload msgPresGameUnload;
    SK8App->GetPresThreadBroadcaster().SendMsg(msgPresGameUnload);


    TheSkateJuiceExtension::Get().Purge();


    TheProgressionManager::Get().UnloadBinaryData();


    Presentation::Get()->GetDataSys().ResetSystem();



    delete mSimController; mSimController = NULL;

    // Let every broadcaster dispatch once more (see GameLoad), then wait for the unloads to finish.
    SimThreadBroadcaster &simBroadcaster = SK8App->GetSimThreadBroadcaster();
    PresThreadBroadcaster &presBroadcaster = SK8App->GetPresThreadBroadcaster();
    GamePresentationBroadcaster &gamePresBroadcaster = Presentation::Get()->GetBroadcaster();

    const unsigned int simTick = simBroadcaster.GetDispatchTick();
    const unsigned int presTick = presBroadcaster.GetDispatchTick();
    const unsigned int gamePresTick = gamePresBroadcaster.GetDispatchTick();

    while (simBroadcaster.GetDispatchTick() <= simTick)
    {
        EA::Thread::ThreadSleep(1);
    }
    while (presBroadcaster.GetDispatchTick() <= presTick)
    {
        EA::Thread::ThreadSleep(1);
    }
    while (gamePresBroadcaster.GetDispatchTick() <= gamePresTick)
    {
        EA::Thread::ThreadSleep(1);
    }




    while (recipeManager.IsUnloadingModels())
    {
        EA::Thread::ThreadSleep(1);
    }

    while (!aiSkaterManager.AreAllAssetsUnloaded())
    {
        EA::Thread::ThreadSleep(1);
    }

    while (!challengeSystem.IsUnloaded())
    {
        challengeSystem.UnloadUpdate();
        EA::Thread::ThreadSleep(1);
    }

    // Wait until the garbage collector has released everything collected so far.
    const unsigned int garbageStamp = TheGameAssetManager::Get().GetGarbageCollectStamp();
    while (!TheGameAssetManager::Get().IsGargageCollected(garbageStamp))
    {
        EA::Thread::ThreadSleep(1);
    }


    static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS))->ResetPlayers();

    TheFrontEndManager::Get().GetControllerManager().ResetPulledControllers();

    TheSchemaManager::Get().SyncPendingRequests();

    SK8App->MemLogLabel("GameModule::GameUnload");

}

/** \brief Background load function of the game load: runs GameLoad. \param pContext The game module. */
// 0x82C16680
void GameModule::backgroundGameLoad(void *pContext)
{

    static_cast<GameModule *>(pContext)->GameLoad();
}

/** \brief Completion callback of the game load: leaves the loading pause. \param pContext The game module. */
// 0x82C0B8A8
void GameModule::backgroundGameLoadComplete(void *pContext)
{

    static_cast<GameModule *>(pContext)->mGameLoadState = eGameLoadState_Exit_Loading;

    ThePauseMan::Get().Pull(kPAUSE_STATE_GAMELOAD);
}

/** \brief Background load function of the game unload: runs GameUnload. \param pContext The game module. */
// 0x82C00A70
void GameModule::backgroundGameUnload(void *pContext)
{

    static_cast<GameModule *>(pContext)->GameUnload();
}

/** \brief Completion callback of the game unload: leaves the unloading pause. \param pContext The game module. */
// 0x82C0B928
void GameModule::backgroundGameUnloadComplete(void *pContext)
{

    static_cast<GameModule *>(pContext)->mGameLoadState = eGameLoadState_Exit_Unloading;

    ThePauseMan::Get().Pull(kPAUSE_STATE_GAMEUNLOAD);
}

/** \brief Advances the game load/unload states: starts the background load or unload once the app is idle. */
// 0x82C16688
void GameModule::UpdateGameLoad()
{
    if (mGameLoadState == eGameLoadState_Enter_Loading)
    {
        if (!SK8App->IsLoading())
        {
            mGameLoadState = eGameLoadState_In_Loading;

            ThePauseMan::Get().Push(kPAUSE_STATE_GAMELOAD);

            // The game's big files; the HD cache install pauses while the game loads.
            SK8App->GetBigFileMan().MountBigFileGroup(BigFileMan::kMount_Group_Game);
            SK8App->GetBigFileMan().MountBigFileGroup(BigFileMan::kMount_Group_Characters);
            SK8App->GetBigFileMan().MountBigFileGroup(BigFileMan::kMount_Group_CreateACharacter);


            SK8App->GetHDCacheMan().PauseInstall(HDCacheMan::kInstallPause_GameLoad, true);


            SK8App->StartBackgroundLoad(backgroundGameLoad, backgroundGameLoadComplete, this);
        }
    }
    else if (mGameLoadState == eGameLoadState_Enter_Unloading)
    {
        if (!SK8App->IsLoading())
        {
            mGameLoadState = eGameLoadState_In_Unloading;

            ThePauseMan::Get().Push(kPAUSE_STATE_GAMEUNLOAD);

            SK8App->StartBackgroundLoad(backgroundGameUnload, backgroundGameUnloadComplete, this);
        }
    }
    else if (mGameLoadState == eGameLoadState_Exit_Loading)
    {

        SK8App->GetHDCacheMan().PauseInstall(HDCacheMan::kInstallPause_GameLoad, false);

        mGameLoadState = eGameLoadState_In_Game;
    }

    if (mGameLoadState == eGameLoadState_Exit_Unloading)
    {
        mGameLoadState = eGameLoadState_None;
    }
}

} // namespace Sk8
