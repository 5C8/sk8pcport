// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Simulation: builds the simulation's managers (its Workspace), loads the skater animation
/// systems, steps the managers every tick, registers the arenas' assets with them and answers the
/// Juice tool's requests on the simulation thread.

#include "sim.h"

#include "nismanager.h"
#include "transitionmanager.h"
#include "presentation/livingworld/livingworldpresentationtypes.h"
#include "animcmd/animcommandsystem.h"
#include "physics/iphysical.h"
#include "EASTL/map.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xless.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aiskatermanager.h"
#include "anim/animcmd/animsys.h"
#include "anim/animcsmanager.h"
#include "anim/animtree/animationevalparams.h"
#include "anim/animtree/clip.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "anim/playbackdata.h"
#include "anim/posebufferext.h"
#include "anim/skaternames.h"
#include "assets/gameassets.h"
#include "assman/asset.h"
#include "be/be_game.h"
#include "camera/cameramanager.h"
#include "challenge/activitymanager.h"
#include "challenge/challengestatus.h"
#include "challenge/locationmanager.h"
#include "challenge/sk8challengesystem.h"
#include "command/commandmanager.h"
#include "debug/debuggraph.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/entitymanager.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/challenges.h"
#include "generated/eventsys/messages/cmsgjuicetosim.h"
#include "generated/eventsys/messages/cmsgpresisinreplay.h"
#include "generated/eventsys/messages/cmsgsetsimrate.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "input/gameinputman.h"
#include "juice/juiceskatesimmanager.h"
#include "juice/skatejuicemessaging.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/livingworldrecipemanager.h"
#include "livingworld/meshman.h"
#include "livingworld/rainman.h"
#include "livingworld_ai/pathogen/meshstore.h"
#include "main/pauseman.h"
#include "main/sk8appman.h"
#include "main/sk8units.h"
#include "physics/collision/grinddata.h"
#include "physics/physicsworld.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/confman/consolevarman.h"
#include "script/luamanager.h"
#include "sim/unlockable/simunlockablemanager.h"
#include "singletons/thejuiceskatesimmanager.h"
#include "state/statecache.h"
#include "trigger/triggervolumemanager.h"
#include "util/Inventory.h"
#include "util/synclog.h"
#include "util/WorldPainter/layerman.h"
#include "xcore/impl/print.h"

#include <stdio.h>
#include <string.h>

/// The average numbers of fetch, set/replace SQT and other SQT commands of a skater's animation
/// (the skater anim command system's averages; the binary reads AverageFetchesPerSkaterSim from
/// memory and folds the others).
static const float AverageFetchesPerSkaterSim = 20.0f;
static const float AverageSetReplaceSQTNodesPerSkaterSim = 0.0f;
static const float AverageOtherSQTNodesPerSkaterSim = 10.0f;

namespace {

/// The debug graph channel of the simulation update time ("Sim Update Time"), made by the
/// Simulation constructor and fed by SimUpdate.
#line 99
Sk8::Debug::GraphHandle gGraphHandle;

}

/// The longest slow motion (ticks) cMsgSetSimRate gets when it does not say how long.
#line 110
static cVarIntRef kMaxTicksForSlowMotion("Simulation", "kMaxTicksForSlowMotion", "Max Ticks Of Slow Motion", 180, 1, 600, NULL);

namespace Sk8 {

typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheDataBaseManager;
typedef SingletonHolder<Debug::Graph, DynamicMemorySingletonTypeTraits<Debug::Graph> > TheDebugGraph;
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<LivingWorld::LivingWorldRecipeManager> > TheLivingWorldRecipeManager;
typedef SingletonHolder<Juice::JuiceMessaging::SkateJuiceMessaging, DynamicMemorySingletonTypeTraits<Juice::JuiceMessaging::SkateJuiceMessaging> > TheSkateJuiceMessaging;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

enum
{
    /// Skaters the simulation has animation data for (the skater manager holds up to 7 actors):
    /// one skater playback data each, and the hands' and face's anim command systems take as
    /// many characters.
    kMaxSkaters = 7,

    /// The skater anim command system: maxima of its commands per skater.
    kSkaterMaxFetchCommands = 100,
    kSkaterMaxTotalSQTCommands = 200,
    kSkaterMaxTotalMatrixCommands = 2,
    kSkaterMaxNBlendCommands = 4,

    /// The hand and face anim command systems: one poses clip each, one frame fetched at a time.
    kPosesMaxTotalSQTCommands = 200,
    kPosesMaxNBlendCommands = 4,

    /// The pool the hands' and face's poses clips are built in: bytes and elements.
    kHandsFaceTreeSize = 5000,
    kHandsFaceTreeElements = 40,

    /// The length of an animation database file name.
    kMaxFileNameLength = 256,

    /// Bytes InitWorkspace may spend aligning the managers in the workspace block.
    kWorkspaceAlignmentSlack = 32,
};

/**
  \brief Builds the workspace and its managers, and subscribes to cMsgSetSimRate,
         cMsgPresIsInReplay and cMsgJuiceToSim on the simulation queue.
*/
// 0x82FCE200
Simulation::Simulation()
    : mTick(0),
      mVisualTick(0),
      mCurrentSimUpdateRate(kUpdateTime),
      mTicksUntilHardSimRateReset(0),
      mPresIsInReplay(false)
#line 120
{
    mWorkspace.InitWorkspace();

#line 128
    mRequestSimRateChangeHandle = mBroadcaster.AddHandler(this, &Simulation::OnRequestSetSimRate, 0);
    mPresIsInReplayHandle = mBroadcaster.AddHandler(this, &Simulation::OnPresIsInReplay, 0);

    gGraphHandle = TheDebugGraph::Instance().CreateChannel("Sim Update Time", xcore::tRGBA::kYellow);

#line 141
    mJuiceToSimHandle = mBroadcaster.AddHandler(this, &Simulation::ReceiveJuiceToSimMsg, 0);
}

/**
  \brief Destroys the managers and drops the message handlers.
*/
// 0x82FCEF08
Simulation::~Simulation()
#line 148
{
    mWorkspace.ShutWorkspace();

#line 152
    mJuiceToSimHandle.Release();
}

/**
  \brief cMsgSetSimRate: sets the tick length and the frame timer to it. A rate other than 1/60
         is slow (or fast) motion for the ticks the message gives (plus the current one), or
         kMaxTicksForSlowMotion when it gives none; SimUpdate counts them down.
  \param msg  The new tick length and the ticks it lasts.
*/
// 0x82FC2340
void Simulation::OnRequestSetSimRate(const cMsgSetSimRate &msg)
#line 156
{
#line 159
    if ((mCurrentSimUpdateRate = msg.GetSimTime()) != kUpdateTime)
    {
        const int ticksOfSlowMotion = msg.GetTicksOfSlowMotion();

        if (ticksOfSlowMotion > 0)
        {
            mTicksUntilHardSimRateReset = ticksOfSlowMotion + 1;
        }
        else
        {
            mTicksUntilHardSimRateReset = kMaxTicksForSlowMotion;
        }
    }
    else
    {
        mTicksUntilHardSimRateReset = 0;
    }

#line 178
    const int timerHz = static_cast<int>(1.0f / mCurrentSimUpdateRate + 0.5f);
    SK8App->SetTimerHz(timerHz);
    xcore::ConsolePrintFunction("Sim::OnRequestSetSimRate Set Timer hz %d\n", timerHz);
}

/**
  \brief cMsgPresIsInReplay: notes whether the presentation shows a replay.
  \param msg  The presentation's replay state.
*/
// 0x82FC2448
void Simulation::OnPresIsInReplay(const cMsgPresIsInReplay &msg)
#line 183
{
    mPresIsInReplay = msg.GetPresIsInReplay();
}

/**
  \brief Back to tick 0 with random seed 0: resets input, physics, challenges, skaters, the NIS
         and transition managers, the living world and the command manager, then dispatches
         the simulation queue.
*/
// 0x82FC43B0
void Simulation::Reset()
#line 190
{
    mTick = 0;
    mVisualTick = 0;
    mRandom.SetSeed(0);

    GetInputManager().Reset();
    GetPhysicsWorld().ResetGame();
    GetChallengeSys().Reset();
    GetSkaterManager().Reset();
    GetNISManager().Reset();
    GetTransitionManager().Reset();
    GetLivingWorldManager().Reset(false);
    GetCommandManager().Reset();

#line 205
    mBroadcaster.Dispatch();
}

/**
  \brief Initializes the managers for a game: the physics world, the unlockables, the skater
         animation systems (the skater database with one playback data per skater, the hand and
         face poses databases, whose poses are evaluated once and registered as fixed SQTs) and
         the living world, skater, NIS, transition, camera and trigger volume managers.
*/
// 0x82FCEFE8
void Simulation::Init()
#line 211
{
    GetPhysicsWorld().Initialize();
    GetUnlockableManager().Init();

    // The skater: one database, and per skater an anim command system and a playback data on it.
    {
        char fileName[kMaxFileNameLength];
        sprintf(fileName, "%s%s", "data\\", "anim/animationDB.abin");

        Anim::DataBase *animDB = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
        animDB->SetDBContent(fileName);

        const Anim::HierarchyData *skel = animDB->GetHierarchy();

        AnimCmdSys::ACSParams params;
        params.SetSQTMatrixMaximums(kSkaterMaxFetchCommands, 0, kSkaterMaxTotalSQTCommands, 0, kSkaterMaxTotalMatrixCommands);
        params.SetSQTMatrixAverages(AverageFetchesPerSkaterSim, AverageSetReplaceSQTNodesPerSkaterSim, AverageFetchesPerSkaterSim + AverageOtherSQTNodesPerSkaterSim, 0.0f, 2.0f);
        params.MaxNBlendCommandsPerAnimEntity = kSkaterMaxNBlendCommands;
        params.MaxRegisteredSQTBuffers = 0;
        params.MaxRegisteredMatrixBuffers = 0;
        params.mode = AnimCmdSys::CMDBUFFER;
        params.fetchmode = AnimCmdSys::FETCHBLEND;
        params.category = AnimCmdSys::JOB_CATEGORY_0;

        Anim::AnimCmd::FetchSys *fSys;
        for (int skaterIndex = 0; skaterIndex < kMaxSkaters; ++skaterIndex)
        {
            AnimCmdSys::AnimCommandSystem *acs = GetACSManager().NewACS(TheDataBaseManager::Get(), Skater::Names::szSkaterACS, skel, fSys, 1, params, 0.5f, true, skaterIndex);

            Anim::PlaybackData *playbackData = new Anim::PlaybackData(GetPlaybackDataManager(), Skater::Names::szSkaterPlaybackData, skaterIndex);
            playbackData->SetAnimCommandSystem(acs);
            playbackData->SetSkeleton(skel);
            playbackData->SetFetchSys(fSys);
            playbackData->GetDBList().push_back(animDB); SK8_MOD_offboard(Mods::OffBoard::AddSkaterAnimDatabases(*playbackData);)  // MOD(offboard): SkaterOffBoardDB after animationDB
        }
    }

    // The poses clips of the hands and the face are built in this pool.
    PoolStack<Anim::AnimTree::Animation> mHandsFaceTree(kHandsFaceTreeSize, kHandsFaceTreeElements, kMemCategory_Anim, EA::Allocator::MEM_TEMP, "BlendPoseTree");

    // The left hand: its poses database, an anim command system for kMaxSkaters characters and
    // the "Poses" clip, whose frames are evaluated once and registered as fixed SQTs.
    {
        char fileName[kMaxFileNameLength];
        sprintf(fileName, "%s%s", "data\\", "anim/SkaterLeftHand.abin");
        Anim::DataBase *animDB = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
        animDB->SetDBContent(fileName);

        const Anim::HierarchyData *skel = animDB->GetHierarchy();

        // One fetch per pose; one fixed SQT buffer per frame of the poses clip.
        AnimCmdSys::ACSParams params;
        params.SetSQTMatrixMaximums(1, 1, kPosesMaxTotalSQTCommands, 1, 1);
        params.SetSQTMatrixAverages(1.0f, 1.0f, 25.0f, 1.0f, 1.0f);
        params.MaxNBlendCommandsPerAnimEntity = kPosesMaxNBlendCommands;
        params.MaxRegisteredSQTBuffers = static_cast<unsigned int>(static_cast<const Anim::AnimationData *>(animDB->GetClipByName(Anim::Name("Poses"))->GetData())->GetNbFrames()) SK8_MOD_offboard(+ Mods::OffBoard::ExtraHandPoses(0));  // MOD(offboard) H54: room for the mod's hand poses
        params.mode = AnimCmdSys::CMDBUFFER;
        params.fetchmode = AnimCmdSys::FETCHFRAME;
        params.category = AnimCmdSys::JOB_CATEGORY_0;

        Anim::AnimCmd::FetchSys *fSys;
        AnimCmdSys::AnimCommandSystem *acs = GetACSManager().NewACS(TheDataBaseManager::Get(), Skater::Names::szSkaterLeftHandACS, skel, fSys, kMaxSkaters, params, 0.5f, false, 0);

        Anim::PlaybackData *playbackData = new Anim::PlaybackData(GetPlaybackDataManager(), Skater::Names::szSkaterLeftHandPlaybackData, 0);
        playbackData->SetAnimCommandSystem(acs);
        playbackData->SetSkeleton(skel);
        playbackData->SetFetchSys(fSys);
        playbackData->GetDBList().push_back(animDB);

        Anim::AnimTree::Clip *posesClip = static_cast<Anim::AnimTree::Clip *>(playbackData->GetAnimTree(mHandsFaceTree, Anim::Name("Poses"), NULL));
        const int nbFrames = posesClip->GetNbFrames();

        Anim::PoseBufferExt<AnimCmdSys::SQTExt> buffer;
        buffer.Init(skel, EA::Allocator::MEM_TEMP);
        AnimCmdSys::SQTExt *poseSQTs = buffer.GetBuffer();

        Anim::AnimTree::tAnimationEvalParams eparams;
        eparams.ACS = acs;
        eparams.FetchSystem = fSys;
        eparams.UpdateOldTime = false;
        eparams.BlendFrames = AnimCmdSys::FETCHFRAME;

        for (int frame = 0; frame < nbFrames; ++frame)
        {
            acs->BeginCommandSet();
            acs->BeginCommands();
            posesClip->SetFrame(frame);
            posesClip->Eval(eparams, true);
            acs->ExtractSQT(poseSQTs);
            acs->EndCommands();
            acs->EndCommandSet();
            acs->Sync();
            acs->RegisterFixedSQT(poseSQTs);
        }
        SK8_MOD_offboard(Mods::OffBoard::RegisterHandPoses(0, *playbackData, &mHandsFaceTree);)  // MOD(offboard) H54: Skate 3's hand poses past Skate 1's (pose ids 45..)
    }

    // The right hand, as the left one.
    {
        char fileName[kMaxFileNameLength];
        sprintf(fileName, "%s%s", "data\\", "anim/SkaterRightHand.abin");
        Anim::DataBase *animDB = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
        animDB->SetDBContent(fileName);

        const Anim::HierarchyData *skel = animDB->GetHierarchy();

        AnimCmdSys::ACSParams params;
        params.SetSQTMatrixMaximums(1, 1, kPosesMaxTotalSQTCommands, 1, 1);
        params.SetSQTMatrixAverages(1.0f, 1.0f, 25.0f, 1.0f, 1.0f);
        params.MaxNBlendCommandsPerAnimEntity = kPosesMaxNBlendCommands;
        params.MaxRegisteredSQTBuffers = static_cast<unsigned int>(static_cast<const Anim::AnimationData *>(animDB->GetClipByName(Anim::Name("Poses"))->GetData())->GetNbFrames()) SK8_MOD_offboard(+ Mods::OffBoard::ExtraHandPoses(1));  // MOD(offboard) H54: room for the mod's hand poses
        params.mode = AnimCmdSys::CMDBUFFER;
        params.fetchmode = AnimCmdSys::FETCHFRAME;
        params.category = AnimCmdSys::JOB_CATEGORY_0;

        Anim::AnimCmd::FetchSys *fSys;
        AnimCmdSys::AnimCommandSystem *acs = GetACSManager().NewACS(TheDataBaseManager::Get(), Skater::Names::szSkaterRightHandACS, skel, fSys, kMaxSkaters, params, 0.5f, false, 0);

        Anim::PlaybackData *playbackData = new Anim::PlaybackData(GetPlaybackDataManager(), Skater::Names::szSkaterRightHandPlaybackData, 0);
        playbackData->SetAnimCommandSystem(acs);
        playbackData->SetSkeleton(skel);
        playbackData->SetFetchSys(fSys);
        playbackData->GetDBList().push_back(animDB);

        Anim::AnimTree::Clip *posesClip = static_cast<Anim::AnimTree::Clip *>(playbackData->GetAnimTree(mHandsFaceTree, Anim::Name("Poses"), NULL));
        const int nbFrames = posesClip->GetNbFrames();

        Anim::PoseBufferExt<AnimCmdSys::SQTExt> buffer;
        buffer.Init(skel, EA::Allocator::MEM_TEMP);
        AnimCmdSys::SQTExt *poseSQTs = buffer.GetBuffer();

        Anim::AnimTree::tAnimationEvalParams eparams;
        eparams.ACS = acs;
        eparams.FetchSystem = fSys;
        eparams.UpdateOldTime = false;
        eparams.BlendFrames = AnimCmdSys::FETCHFRAME;

        for (int frame = 0; frame < nbFrames; ++frame)
        {
            acs->BeginCommandSet();
            acs->BeginCommands();
            posesClip->SetFrame(frame);
            posesClip->Eval(eparams, true);
            acs->ExtractSQT(poseSQTs);
            acs->EndCommands();
            acs->EndCommandSet();
            acs->Sync();
            acs->RegisterFixedSQT(poseSQTs);
        }
        SK8_MOD_offboard(Mods::OffBoard::RegisterHandPoses(1, *playbackData, &mHandsFaceTree);)  // MOD(offboard) H54: Skate 3's hand poses past Skate 1's (pose ids 45..)
    }

    // The face, as the hands.
    {
        char fileName[kMaxFileNameLength];
        sprintf(fileName, "%s%s", "data\\", "anim/SkaterFaceSim.abin");
        Anim::DataBase *animDB = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
        animDB->SetDBContent(fileName);

        const Anim::HierarchyData *skel = animDB->GetHierarchy();

        AnimCmdSys::ACSParams params;
        params.SetSQTMatrixMaximums(1, 1, kPosesMaxTotalSQTCommands, 1, 1);
        params.SetSQTMatrixAverages(1.0f, 1.0f, 25.0f, 1.0f, 1.0f);
        params.MaxNBlendCommandsPerAnimEntity = kPosesMaxNBlendCommands;
        params.MaxRegisteredSQTBuffers = static_cast<unsigned int>(static_cast<const Anim::AnimationData *>(animDB->GetClipByName(Anim::Name("Poses"))->GetData())->GetNbFrames());
        params.mode = AnimCmdSys::CMDBUFFER;
        params.fetchmode = AnimCmdSys::FETCHFRAME;
        params.category = AnimCmdSys::JOB_CATEGORY_0;

        Anim::AnimCmd::FetchSys *fSys;
        AnimCmdSys::AnimCommandSystem *acs = GetACSManager().NewACS(TheDataBaseManager::Get(), Skater::Names::szSkaterFaceACS, skel, fSys, kMaxSkaters, params, 0.5f, false, 0);

        Anim::PlaybackData *playbackData = new Anim::PlaybackData(GetPlaybackDataManager(), Skater::Names::szSkaterFacePlaybackData, 0);
        playbackData->SetAnimCommandSystem(acs);
        playbackData->SetSkeleton(skel);
        playbackData->SetFetchSys(fSys);
        playbackData->GetDBList().push_back(animDB);

        Anim::AnimTree::Clip *posesClip = static_cast<Anim::AnimTree::Clip *>(playbackData->GetAnimTree(mHandsFaceTree, Anim::Name("Poses"), NULL));
        const int nbFrames = posesClip->GetNbFrames();

        Anim::PoseBufferExt<AnimCmdSys::SQTExt> buffer;
        buffer.Init(skel, EA::Allocator::MEM_TEMP);
        AnimCmdSys::SQTExt *poseSQTs = buffer.GetBuffer();

        Anim::AnimTree::tAnimationEvalParams eparams;
        eparams.ACS = acs;
        eparams.FetchSystem = fSys;
        eparams.UpdateOldTime = false;
        eparams.BlendFrames = AnimCmdSys::FETCHFRAME;

        for (int frame = 0; frame < nbFrames; ++frame)
        {
            acs->BeginCommandSet();
            acs->BeginCommands();
            posesClip->SetFrame(frame);
            posesClip->Eval(eparams, true);
            acs->ExtractSQT(poseSQTs);
            acs->EndCommands();
            acs->EndCommandSet();
            acs->Sync();
            acs->RegisterFixedSQT(poseSQTs);
        }
    }

    GetLivingWorldManager().Init();
    GetSkaterManager().Init();
    GetNISManager().Init();
    GetTransitionManager().Init();
    GetCameraManager().Init();
    GetTriggerVolumeManager().Init();
}

/**
  \brief Releases what the managers hold for the current game: trigger volumes, cameras,
         skaters, the living world, the unlockable locations, physics, the anim command systems
         and playback data, the cached state graphs, the unreferenced resources and the input.
*/
// 0x82FC45C8
void Simulation::Purge()
#line 491
{
    GetTriggerVolumeManager().DeInit();
    GetCameraManager().Purge();
    GetTransitionManager().Purge();
    GetNISManager().Purge();
    GetSkaterManager().Purge();
    GetLivingWorldManager().DeInit();

    GetUnlockableManager().DeInit();
    GetPhysicsWorld().ShutDown();

    GetACSManager().DeleteAll();
    GetPlaybackDataManager().DeleteAll();

#line 506
    GetStateGraphCache().Flush();

#line 509
    GetInventory().FlushUnreferenced();

#line 512
    GetInputManager().Purge();
}

/**
  \brief Debug check that the skater manager and the physics world agree on the skaters: as
         many skaters as physicals, and each skater's IPhysical in the physical collection.
  \param updateMask  The ticks being run (unused).
  \return            true (the checks assert).
*/
// 0x82FC6288
bool Simulation::PreUpdate_DebugValidate(SimulationFlags updateMask)
#line 516
{
#line 520
    SkaterManager &skaterManager = GetSkaterManager();
    PhysicalCollection &physicals = GetPhysicsWorld().GetPhysicalCollection();

    const int numSkaters = skaterManager.GetCount();
    const int numPhysicals = physicals.GetNumElements();

#line 527
    XCORE_ASSERT_MSG(numSkaters == numPhysicals, "The Skater Manager and the Physics World don't agree on the number of Skaters! (SkaterMan = %d Physics World = %d)\n", numSkaters, numPhysicals);

#line 530
    for (int skaterIndex = 0; skaterIndex < numSkaters; ++skaterIndex)
    {
        Actor *actor = skaterManager.GetActor(skaterIndex);

        Physics::IPhysical *physical;
        if (actor->QueryInterface(&physical))
        {
            // Whether the collection holds the physical. A bool, so the "MORE than ONCE" assert
            // below can never fire (the count it reports is meant; binary behaviour, kept).
            bool found = false;
            for (PhysicalCollection::iterator it = physicals.begin(); it != physicals.end(); ++it)
            {
                if (*it == physical)
                {
                    found = true;
                }
            }

#line 549
            XCORE_ASSERT_MSG(found, "The actor with this physical couldn't be found in the Physical Collection! %x", physical);
            XCORE_ASSERT_MSG(found == 1, "The actor with this physical has been found MORE than ONCE! (found = %d addr = %x)", found, physical);
        }
        else
        {
#line 554
            XCORE_ASSERT_MSG(false, "The actor at index %d doesn't have an IPhysical component!", skaterIndex);
        }
    }

#line 563
    return true;
}

/**
  \brief Before a tick: unless the simulation is paused, waits for the physics line tests of
         the last tick; then dispatches the simulation queue.
*/
// 0x82FC64A0
void Simulation::PreUpdate()
#line 575
{
#line 577
    if (!ThePauseMan::Get().IsPaused(kPAUSE_FLAG_SIM))
    {
        GetPhysicsWorld().WaitOnLineTestBatches();
    }

#line 583
    mBroadcaster.Dispatch();
}

/**
  \brief Runs one tick: counts it (mTick for a simulation tick, mVisualTick for a visual one)
         and updates input, the AI paths and AI skaters, the skaters' animation, the living
         world, the skaters' physics, the physics world, the world painter, the challenges,
         locations, trigger volumes and scripts, the cameras (when the tick is submitted) and the
         skaters' post update; a simulation tick also counts slow motion down (back to 1/60 when
         it runs out) and updates the debug overlay.
  \param updateMask  The kinds of tick to run.
  \param submitMask  The kinds of tick whose results are submitted (the cameras update then).
*/
// 0x82FCA720
void Simulation::SimUpdate(SimulationFlags updateMask, SimulationFlags submitMask)
#line 589
{
    PROFILE_FUNCTION();

#line 596
    XCORE_ASSERT_MSG(PreUpdate_DebugValidate(updateMask), "Simulation Validation Has Failed!");

#line 599
    Debug::GraphTimer timergGraphHandle(gGraphHandle, updateMask == FLAG_Both);

#line 601
    Debug::DebugOverlayScope scopedOverLay(this, Debug::DebugOverlayScope::ET_Default);

#line 603
    XCORE_ASSERT(Sk8::ThePauseMan::Get().IsActive(Sk8::kPAUSE_FLAG_SIM));

    // Count the tick: a simulation tick, a visual tick or both.
    mTick += updateMask & FLAG_Simulation;
    mVisualTick += (updateMask & FLAG_Visual) != 0;

    {
#line 625
        PROFILE_SCOPE(Input);
        GetInputManager().Update(updateMask);
    }

    {
#line 630
        PROFILE_SCOPE(NISManager);
        GetNISManager().Update();
    }

    {
#line 635
        PROFILE_SCOPE(TransitionManager);
        GetTransitionManager().Update();
    }

#line 639
    if (updateMask & FLAG_Simulation)
    {
        {
#line 642
            PROFILE_SCOPE(AIPathManager);
            AIPath::ThePathManager::Get().DoUpdate();
        }

        {
#line 647
            PROFILE_SCOPE(AISkaterManager);
            AI::TheAISkaterManager::Get().Update();
        }
    }

    {
#line 654
        PROFILE_SCOPE(SkaterManager);
        GetSkaterManager().UpdateAnimation(updateMask);
    }

#line 660
    if (updateMask & FLAG_Simulation)
    {
#line 662
        PROFILE_SCOPE(LivingWorld);
        TheLivingWorldRecipeManager::Get().Update(kUpdateTime);
        GetLivingWorldManager().UpdateAIAnim(kUpdateTime);
    }

    {
#line 669
        PROFILE_SCOPE(SkaterManager);
        GetSkaterManager().UpdatePhysics(updateMask);
    }

    {
#line 676
        PROFILE_SCOPE(Physics);
        GetPhysicsWorld().Update(kUpdateTime, updateMask);
    }

#line 680
    if (updateMask & FLAG_Simulation)
    {
        {
#line 684
            PROFILE_SCOPE(LivingWorldSyncAnim);
            GetLivingWorldManager().UpdateSyncAnim(kUpdateTime);
        }

        {
#line 690
            PROFILE_SCOPE(WorldPainter);
            GetWorldPainter().Update();
        }

        {
#line 696
            PROFILE_SCOPE(Challenge);
            GetChallengeSys().Update(kUpdateTime);
        }

        {
#line 702
            PROFILE_SCOPE(LocationManager);
            GetLocationManager().Update(kUpdateTime);
        }

        {
#line 708
            PROFILE_SCOPE(TriggerVolumes);
            GetTriggerVolumeManager().Update(kUpdateTime);
        }

        {
#line 714
            PROFILE_SCOPE(Scripts);
            GetLuaManager().Update(kUpdateTime);
        }

        {
#line 720
            PROFILE_SCOPE(LivingWorldPostTransform);
            GetLivingWorldManager().UpdatePostTransforms(kUpdateTime);
        }
    }

#line 728
    if (updateMask & submitMask)
    {
#line 730
        PROFILE_SCOPE(CameraManager);
        GetCameraManager().Update(kUpdateTime);
        GetCameraManager().WaitForJobs();
    }

    {
#line 737
        PROFILE_SCOPE(PostUpdate);
        GetSkaterManager().PostUpdate(updateMask);
    }

#line 741
    if (updateMask & FLAG_Simulation)
    {
        // Slow motion ends: back to 1/60 second ticks. (At the normal rate the count goes on
        // below 0.)
        if (--mTicksUntilHardSimRateReset == 0)
        {
            mCurrentSimUpdateRate = kUpdateTime;
            SK8App->SetTimerHz(kUpdateHz);
        }

#line 753
        PROFILE_SCOPE(TheDebugOverlay);
        TheDebugOverlay::Get().Update();
    }
}

/**
  \brief After a tick: updates the challenge assets and the AI paths and, unless the challenges
         are paused, dispatches the challenge events.
  \param updateMask  The kinds of tick run (a simulation tick dispatches the timed events).
*/
// 0x82FCB1E8
void Simulation::PostUpdate(SimulationFlags updateMask)
#line 767
{
    GetChallengeSys().GetAssetManager().Update(kUpdateTime);
    AIPath::ThePathManager::Get().Update();

#line 771
    if (ThePauseMan::Get().IsActive(kPAUSE_FLAG_CHALLENGE))
    {
#line 773
        PROFILE_SCOPE(ChallengeQueueDispatch);
        SK8_ONLINE(Sk8Online::BeforeScriptDispatch();)
        GetChallengeSys().GetBroadcaster().Dispatch((updateMask & FLAG_Simulation) != 0);
        SK8_ONLINE(Sk8Online::AfterScriptDispatch();)
    }
}

/**
  \return  Whether this is an online game (the back end's game info).
*/
// 0x82FC2458
bool Simulation::IsNetworkGame() const
#line 781
{
#line 783
    return static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().isNetworkGame;
}

/**
  \return  The game quality of an online game; else QualityLevel_Med while the main challenge is
           a best trick or a jam, QualityLevel_High otherwise.
*/
// 0x82FC2470
Simulation::QualityLevel Simulation::GetQualityLevel() const
#line 789
{
#line 791
    if (IsNetworkGame())
    {
        return static_cast<QualityLevel>(static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameQuality);
    }

#line 796
    const ChallengeRuntime::cActivity *mainChallenge = GetChallengeSys().GetActivityManager().GetMainChallenge();
    if (mainChallenge != NULL)
    {
        const Challenge::eChallengeTypes challengeType = mainChallenge->ChallengeType();
        if (challengeType == Challenge::eChallengeTypes_BestTrick || challengeType == Challenge::eChallengeTypes_Jam)
        {
            return QualityLevel_Med;
        }
    }

#line 811
    return QualityLevel_High;
}

/**
  \return  Whether this game plays a replay back (the back end's game info).
*/
// 0x82FC25B0
bool Simulation::IsReplayGame() const
#line 817
{
#line 819
    return static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().isReplayGame;
}

/**
  \return  Whether more than one player plays: an online game or party play.
*/
// 0x82FC25C8
bool Simulation::IsMultiPlayerGame() const
#line 825
{
#line 827
    return IsNetworkGame() || static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay;
}

/**
  \return  Whether the living world may spawn peds: not in multiplayer games, nor while the ghost
           system runs.
*/
// 0x82FC2608
bool Simulation::IsLWSpawnEnabled() const
#line 833
{
#line 835
    return !IsMultiPlayerGame() && !static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGhostSystemEnabled();
}

/**
  \brief Writes the simulation's state to the sync log online peers compare: a "Sim::Simuation"
         table of the tick, the random seed and whether the game is online, then the command
         manager's log, an "Entities" table of every entity's log, and the physics world's log.
  \param log  The log to append to.
*/
// 0x82FCB388
void Simulation::GetSyncLog(SyncLog &log) const
#line 841
{
    PROFILE_FUNCTION();

#line 844
    log.AddToken(MakeTableToken(log, "Sim::Simuation", TableSyncToken::PUSH));

#line 846
    DoCRC(log, mTick);
    log.AddToken(MakeValueToken(log, "mTick", mTick));
    DoCRC(log, mRandom.GetSeed());
    log.AddToken(MakeValueToken(log, "mRandomSeed", mRandom.GetSeed()));
    DoCRC(log, IsNetworkGame());
    log.AddToken(MakeValueToken(log, "IsNetworkGame", IsNetworkGame()));

#line 851
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));

#line 853
    GetCommandManager().GetSyncLog(log);

#line 856
    log.AddToken(MakeTableToken(log, "Entities", TableSyncToken::PUSH));

    const EntityManager &entityManager = GetEntityManager();
    const EntityManager::const_iterator end = entityManager.end();
    for (EntityManager::const_iterator it = entityManager.begin(); it != end; ++it)
    {
        (*it)->GetSyncLog(log);
    }

#line 862
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));

#line 865
    GetPhysicsWorld().GetSyncLog(log);
}

/**
  \return  The application's data system manager.
*/
// 0x82FC2678
DataSysMan &Simulation::GetDataSysMan() const
#line 871
{
    XCORE_ASSERT(Sk8::SK8App != NULL);
    return SK8App->GetDataSysMan();
}

/**
  \brief Registers an arena's assets with the managers that use them: the enviro instances
         (unlockable locations), the RAIN data, the navigation mesh tiles, the world painter
         layers, the grind splines, the trigger volumes (trigger volume manager and challenges),
         the locations, the AI paths and the waypoints.
  \param arena  The loaded arena.
*/
// 0x82FCB8B8
void Simulation::RegArena(cArena *arena)
#line 880
{
    PROFILE_FUNCTION();

    {
#line 884
        PROFILE_SCOPE(Unlockable);
        SimUnlockableLocationMan &unlockableLocationMan = GetUnlockableManager().GetUnlockableLocationMan();
        for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_EnviroInstance); it.Asset() != NULL; it.Next(kAssetType_EnviroInstance))
        {
            unlockableLocationMan.AddEnviroInstance(static_cast<pegasus::tInstance *>(it.Asset()->AssetDataPtr()));
        }
    }

    {
#line 893
        PROFILE_SCOPE(RainData);
        LivingWorld::RAINMan &rainMan = GetLivingWorldManager().GetRAINMan();
        for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_RAINData); it.Asset() != NULL; it.Next(kAssetType_RAINData))
        {
#line 897
            PROFILE_SCOPE(AddRAINData);
            rainMan.AddRAINData(it.Asset()->AssetID());
        }
    }

    {
#line 903
        PROFILE_SCOPE(NavMesh);
        Pathogen::MeshStore &meshStore = GetLivingWorldManager().GetMeshMan().GetMeshStore();
        for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_NavMesh); it.Asset() != NULL; it.Next(kAssetType_NavMesh))
        {
            meshStore.RegisterStreamedTile(it.Asset()->AssetID());
        }
    }

    {
#line 912
        PROFILE_SCOPE(WorldPainter);
        WorldPainter::LayerMan &layerMan = GetWorldPainter();
        for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_WorldPainterLayer); it.Asset() != NULL; it.Next(kAssetType_WorldPainterLayer))
        {
            layerMan.RegisterStreamedTile(it.Asset()->AssetID());
        }
    }

    {
#line 921
        PROFILE_SCOPE(GrindData);
        for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_SplineList); it.Asset() != NULL; it.Next(kAssetType_SplineList))
        {
            Physics::GrindData::AddSplineData(it.Asset()->AssetID());
        }
    }

    {
#line 929
        PROFILE_SCOPE(TriggerVolume);
        cTriggerVolumeManager &triggerVolumeManager = GetTriggerVolumeManager();
        Challenge::Sk8ChallengeSystem &challengeSystem = GetChallengeSys();
        for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_WorldTriggerFull); it.Asset() != NULL; it.Next(kAssetType_WorldTriggerFull))
        {
            const pegasus::tTriggerInstance *triggerInstance = static_cast<const pegasus::tTriggerInstance *>(it.Asset()->AssetDataPtr());
            triggerVolumeManager.AddTriggerVolume(triggerInstance);
            challengeSystem.AddTriggerVolume(triggerInstance);
        }
    }

    {
#line 953
        PROFILE_SCOPE(Location);
        cLocationManager &locationManager = GetLocationManager();
        for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_LocationList); it.Asset() != NULL; it.Next(kAssetType_LocationList))
        {
            locationManager.AddLocationData(it.Asset()->AssetID());
        }
    }

    {
#line 962
        PROFILE_SCOPE(AIPath);
        AIPath::PathManager &pathManager = AIPath::ThePathManager::Get();
        for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_AIPathData); it.Asset() != NULL; it.Next(kAssetType_AIPathData))
        {
            pathManager.AddAsset(it.Asset()->AssetID());
        }
    }

    {
#line 971
        PROFILE_SCOPE(AIPath);
        LivingWorld::Manager &livingWorldManager = GetLivingWorldManager();
        for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_WaypointData); it.Asset() != NULL; it.Next(kAssetType_WaypointData))
        {
            livingWorldManager.RegisterWaypointData(it.Asset()->AssetID(), true);
        }
    }
}

/**
  \brief Unregisters an arena's assets from the managers RegArena gave them to.
  \param arena  The arena being unloaded.
*/
// 0x82FC6588
void Simulation::DRegArena(cArena *arena)
#line 983
{
    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_LocationList); it.Asset() != NULL; it.Next(kAssetType_LocationList))
    {
        GetLocationManager().RemoveLocationData(it.Asset()->AssetID());
    }

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_WorldTriggerFull); it.Asset() != NULL; it.Next(kAssetType_WorldTriggerFull))
    {
        const pegasus::tTriggerInstance *triggerInstance = static_cast<const pegasus::tTriggerInstance *>(it.Asset()->AssetDataPtr());
        GetTriggerVolumeManager().RemoveTriggerVolume(triggerInstance);
        GetChallengeSys().RemoveTriggerVolume(triggerInstance);
    }

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_SplineList); it.Asset() != NULL; it.Next(kAssetType_SplineList))
    {
        Physics::GrindData::RemoveSplineData(it.Asset()->AssetID());
    }

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_RAINData); it.Asset() != NULL; it.Next(kAssetType_RAINData))
    {
        GetLivingWorldManager().GetRAINMan().RemoveRAINData(it.Asset()->AssetID());
    }

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_EnviroInstance); it.Asset() != NULL; it.Next(kAssetType_EnviroInstance))
    {
        GetUnlockableManager().GetUnlockableLocationMan().RemEnviroInstance(static_cast<pegasus::tInstance *>(it.Asset()->AssetDataPtr()));
    }

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_AIPathData); it.Asset() != NULL; it.Next(kAssetType_AIPathData))
    {
        AIPath::ThePathManager::Get().RemoveAsset(it.Asset()->AssetID());
    }

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_NavMesh); it.Asset() != NULL; it.Next(kAssetType_NavMesh))
    {
        GetLivingWorldManager().GetMeshMan().GetMeshStore().UnRegisterStreamedTile(it.Asset()->AssetID());
    }

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_WorldPainterLayer); it.Asset() != NULL; it.Next(kAssetType_WorldPainterLayer))
    {
        GetWorldPainter().UnRegisterStreamedTile(it.Asset()->AssetID());
    }

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_WaypointData); it.Asset() != NULL; it.Next(kAssetType_WaypointData))
    {
        GetLivingWorldManager().DeRegisterWaypointData(it.Asset()->AssetID(), true);
    }
}

// 0x82FC26E8
void Simulation::RegRecipe(Schema::CharacterSchema *recipe)
#line 1054
{
}

// 0x82FC26F0
void Simulation::DRegRecipe(Schema::CharacterSchema *recipe)
#line 1061
{
}

/**
  \brief All null: InitWorkspace builds the managers.
*/
// 0x82FC26F8
Simulation::Workspace::Workspace()
#line 1067
{
    memset(this, 0, sizeof(*this));
}

/**
  \brief The size of the workspace block: every manager, plus room for the alignment padding
         InitWorkspace puts between them (it asserts that the block is big enough).
*/
// 0x82FC48D8
unsigned int Simulation::Workspace::GetSize()
#line 1074
{
    return sizeof(Inventory)
        + sizeof(Lua::Manager)
        + sizeof(Camera::CameraManager)
        + sizeof(CommandManager)
        + sizeof(Input::GameInputManager)
        + sizeof(Physics::World)
        + sizeof(EntityManager)
        + sizeof(SkaterManager)
        + sizeof(NISManager)
        + sizeof(TransitionManager)
        + sizeof(LivingWorld::Manager)
        + sizeof(Challenge::Sk8ChallengeSystem)
        + sizeof(cLocationManager)
        + sizeof(cTriggerVolumeManager)
        + sizeof(StateGraph::Cache)
        + sizeof(WorldPainter::LayerMan)
        + sizeof(SimUnlockableManager)
        + sizeof(Anim::AnimCmd::AnimCommandSystemManager)
        + sizeof(Anim::PlaybackDataManager)
        + kWorkspaceAlignmentSlack;
}

/// Builds a Type (constructor arguments in parentheses after it, if any) at the next address of
/// the workspace block aligned for it, sets member to it and moves ptr past it.
#define WORKSPACE_NEW(member, Type, ...) \
    { \
        void *slot = reinterpret_cast<void *>((reinterpret_cast<uint32_t>(ptr) + (__alignof(Type) - 1)) & ~(__alignof(Type) - 1)); \
        ptr = static_cast<char *>(slot) + sizeof(Type); \
        member = new (slot) Type __VA_ARGS__; \
    }

/**
  \brief Allocates the workspace block (GetSize bytes of the simulation memory category) and
         builds every manager in it, each at its alignment.
*/
// 0x82FCD8A8
void Simulation::Workspace::InitWorkspace()
#line 1103
{
    XCORE_ASSERT(mWorkspace==NULL);
    const unsigned int size = GetSize();
    XCORE_SPAM("Simulation: Allocating %dKB for simulation workspace\n", size / 1024);
    mWorkspace = TheXAllocator::Get().GetCoreAllocator(kMemCategory_Sim).Alloc(size, "SimWorkspace", EA::Allocator::MEM_PERM, 128, 0);

    char *ptr = static_cast<char *>(mWorkspace);

#line 1112
    WORKSPACE_NEW(mInventory, Inventory);
    WORKSPACE_NEW(mLuaMan, Lua::Manager);
    WORKSPACE_NEW(mCameraMan, Camera::CameraManager);
    WORKSPACE_NEW(mCommandMan, CommandManager);
    WORKSPACE_NEW(mInputMan, Input::GameInputManager);
    WORKSPACE_NEW(mPhysicsWorld, Physics::World);
    WORKSPACE_NEW(mEntityMan, EntityManager);
    WORKSPACE_NEW(mSkaterMan, SkaterManager);
    WORKSPACE_NEW(mNISMan, NISManager);
    WORKSPACE_NEW(mTransitionMan, TransitionManager);
    WORKSPACE_NEW(mLivingMan, LivingWorld::Manager);
    WORKSPACE_NEW(mChallengeMan, Challenge::Sk8ChallengeSystem, (*mLuaMan));
    WORKSPACE_NEW(mLocationMan, cLocationManager);
    WORKSPACE_NEW(mTriggerVolumeManager, cTriggerVolumeManager);
    WORKSPACE_NEW(mStateCache, StateGraph::Cache);
    WORKSPACE_NEW(mLayerMan, WorldPainter::LayerMan);
    WORKSPACE_NEW(mUnlockableMan, SimUnlockableManager);
    WORKSPACE_NEW(mAnimCommandMan, Anim::AnimCmd::AnimCommandSystemManager);
    WORKSPACE_NEW(mAnimPlaybackMan, Anim::PlaybackDataManager);

#line 1153
    XCORE_ASSERT((uint32_t)ptr <= ( uint32_t(mWorkspace) + size ));

#line 1155
    mInitialized = true;
}

#undef WORKSPACE_NEW

/**
  \brief Destroys the managers, in the reverse order of InitWorkspace (the anim command system
         and playback data managers just after the command manager), and frees the block.
*/
// 0x82FCE970
void Simulation::Workspace::ShutWorkspace()
#line 1161
{
    XCORE_ASSERT(mWorkspace);

#line 1167
    mInitialized = false;
    mUnlockableMan->~SimUnlockableManager();
    mUnlockableMan = NULL;
    mLayerMan->~LayerMan();
    mLayerMan = NULL;
    mStateCache->~Cache();
    mStateCache = NULL;
    mTriggerVolumeManager->~cTriggerVolumeManager();
    mTriggerVolumeManager = NULL;
    mLocationMan->~cLocationManager();
    mLocationMan = NULL;
    mChallengeMan->~Sk8ChallengeSystem();
    mChallengeMan = NULL;
    mLivingMan->~Manager();
    mLivingMan = NULL;
    mNISMan->~NISManager();
    mNISMan = NULL;
    mTransitionMan->~TransitionManager();
    mTransitionMan = NULL;
    mSkaterMan->~SkaterManager();
    mSkaterMan = NULL;
    mEntityMan->~EntityManager();
    mEntityMan = NULL;
    mPhysicsWorld->~World();
    mPhysicsWorld = NULL;
    mInputMan->~GameInputManager();
    mInputMan = NULL;
    mCommandMan->~CommandManager();
    mCommandMan = NULL;
    mAnimCommandMan->~AnimCommandSystemManager();
    mAnimCommandMan = NULL;
    mAnimPlaybackMan->~PlaybackDataManager();
    mAnimPlaybackMan = NULL;
    mCameraMan->~CameraManager();
    mCameraMan = NULL;
    mLuaMan->~Manager();
    mLuaMan = NULL;
    mInventory->~Inventory();
    mInventory = NULL;

#line 1189
    TheXAllocator::Get().GetCoreAllocator(kMemCategory_Sim).Free(mWorkspace, 0);
    mWorkspace = NULL;
}

/**
  \brief cMsgJuiceToSim: runs a request of the Juice tool on the simulation thread. Most are
         answered by SkateJuiceMessaging (by message id); the matrix value carries vectors and
         numbers (its x axis a position, its y axis's x a radius, ...), the string value names.
  \param msg  The request.
*/
// 0x82FC86E8
void Simulation::ReceiveJuiceToSimMsg(const cMsgJuiceToSim &msg)
#line 1200
{
    switch (msg.GetMsgType())
    {
    case Juice::JuiceMessaging::kSET_SIM_FPS_EVENTS:
        TheSkateJuiceMessaging::Get().SetEnableFpsEvents(msg.GetMsgId(), msg.GetMsgType(), msg.GetIntValue(), msg.GetStringValue());
        break;
    case Juice::JuiceMessaging::kSET_FOLLOW_AI_PATH:
        TheSkateJuiceMessaging::Get().SetAiPathFollow(msg.GetMsgId(), msg.GetStringValue());
        break;
    case Juice::JuiceMessaging::kSET_UNFOLLOW_AI_PATH:
        TheSkateJuiceMessaging::Get().SetAiPathUnFollow(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_PLAYER_ID:
        TheSkateJuiceMessaging::Get().GetPlayerID(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_PLAYER_LOCATION:
        TheSkateJuiceMessaging::Get().GetLocalPlayerLocation(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kSET_PLAYER_LOCATION:
    {
        // Teleports the skater to the position in the matrix value's x axis.
        rw::math::vpu::Matrix44Affine transform(rw::math::vpu::GetMatrix44Affine_Identity());
        transform.wAxis = msg.GetMatrix44AffineValue().GetX();
        cMsgTeleport msg(transform);    // (the PDB's name; it hides the parameter from here on)
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
        break;
    }
    case Juice::JuiceMessaging::kGET_LOCATION_NAME:
        TheSkateJuiceMessaging::Get().GetLocationName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_WORLD_NAME:
        TheSkateJuiceMessaging::Get().GetWorldName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_GAME_MODE:
        TheSkateJuiceMessaging::Get().GetGameMode(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_PLAYER_TYPE:
        TheSkateJuiceMessaging::Get().GetPlayerType(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_CHARACTER_MODEL:
        TheSkateJuiceMessaging::Get().GetCharacterModel(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kPAUSE_GAMEPLAY:
        TheSkateJuiceMessaging::Get().PauseGameplay(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kUNPAUSE_GAMEPLAY:
        TheSkateJuiceMessaging::Get().UnPauseGameplay(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_PHYSICS_STATE:
        TheSkateJuiceMessaging::Get().GetPhysicsState(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SKATER_SPEED:
        TheSkateJuiceMessaging::Get().GetSkaterSpeed(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_CHALLENGE_NAME:
        TheSkateJuiceMessaging::Get().GetChallengeName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kIS_RIDING_SWITCH:
        TheSkateJuiceMessaging::Get().IsRidingSwitch(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_SKATEBOARD_DIRECTION:
        TheSkateJuiceMessaging::Get().GetSkateboardNoseDirection(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_HEAD_LOOK:
        TheSkateJuiceMessaging::Get().GetHeadDirection(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kSET_SPAWN_NPC:
        TheSkateJuiceMessaging::Get().SetSpawnNPC(msg.GetMsgId(), msg.GetStringValue());
        break;
    case Juice::JuiceMessaging::kGET_PED_LOCATION:
        TheSkateJuiceMessaging::Get().SetPedestrianLocation(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kSET_CULL_PED:
        TheSkateJuiceMessaging::Get().SetPedestrianCull(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kSHOW_SOME_RAILS:
        TheSkateJuiceMessaging::Get().ShowSomeRails(msg.GetMsgId(), msg.GetMatrix44AffineValue().GetX().GetX());
        break;
    case Juice::JuiceMessaging::kGET_NUM_RAILS_LOCAL:
        TheSkateJuiceMessaging::Get().GetNumRailsLocal(msg.GetMsgId(), msg.GetMatrix44AffineValue().GetX().GetX());
        break;
    case Juice::JuiceMessaging::kGET_NUM_RAILS:
        TheSkateJuiceMessaging::Get().GetNumRails(msg.GetMsgId(), msg.GetMatrix44AffineValue().GetX(), msg.GetMatrix44AffineValue().GetY().GetX());
        break;
    case Juice::JuiceMessaging::kGET_RAIL_FROM_INDEX:
        TheSkateJuiceMessaging::Get().GetRailFromIndex(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kGET_SURFACE_NORMAL:
        TheSkateJuiceMessaging::Get().GetSurfaceNormal(msg.GetMsgId(), msg.GetMatrix44AffineValue().GetX(), msg.GetMatrix44AffineValue().GetY());
        break;
    case Juice::JuiceMessaging::kGET_SURFACE_NORMAL_LOCAL:
        TheSkateJuiceMessaging::Get().GetSurfaceNormalLocal(msg.GetMsgId(), msg.GetMatrix44AffineValue().GetX());
        break;
    case Juice::JuiceMessaging::kGET_SURFACE_DETECTION:
        TheSkateJuiceMessaging::Get().GetSurfaceDetection(msg.GetMsgId(), msg.GetMatrix44AffineValue().GetX(), msg.GetMatrix44AffineValue().GetY());
        break;
    case Juice::JuiceMessaging::kGET_SURFACE_DETECTION_LOCAL:
        TheSkateJuiceMessaging::Get().GetSurfaceDetectionLocal(msg.GetMsgId(), msg.GetMatrix44AffineValue().GetX(), msg.GetMatrix44AffineValue().GetY().GetX());
        break;
    case Juice::JuiceMessaging::kGET_NUM_ENTITIES:
        TheSkateJuiceMessaging::Get().GetNumEntities(msg.GetMsgId(), msg.GetMatrix44AffineValue().GetX(), msg.GetMatrix44AffineValue().GetY().GetX(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kGET_ENTITY_FROM_INDEX:
        TheSkateJuiceMessaging::Get().GetEntityFromIndex(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kLOAD_AI_PATH:
        AIPath::ThePathManager::Get().LoadStaticTestPaths(msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kUNLOAD_AI_PATH:
        TheSkateJuiceMessaging::Get().UnloadAIPath(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kENABLE_T_POSE:
        TheSkateJuiceMessaging::Get().EnableTPose(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kDISABLE_T_POSE:
        TheSkateJuiceMessaging::Get().DisableTPose(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kENABLE_TRICK_BONUS:
        TheSkateJuiceMessaging::Get().EnableTrickBonus(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kDISABLE_TRICK_BONUS:
        TheSkateJuiceMessaging::Get().DisableTrickBonus(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kSET_TRICK_BONUS:
        TheJuiceSkateSimManager::Get().SetTrickBonusAmount(msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kSET_TRICK_PERFORM:
    {
        TheJuiceSkateSimManager::Get().SetEnableTrickPerform(true);

        // The trick name is passed as the format (binary behaviour, kept: a '%' in it would be
        // read as a conversion).
        char trickName[128];
        rw::core::stdc::Snprintf(trickName, sizeof(trickName), msg.GetStringValue().GetString());
        TheJuiceSkateSimManager::Get().SetTrickToPerform(trickName);
        break;
    }
    case Juice::JuiceMessaging::kSET_TRICK_HEIGHT:
    {
        // The height is the x of the matrix value's x axis.
        rw::math::vpu::Matrix44Affine matrix = msg.GetMatrix44AffineValue();
        TheJuiceSkateSimManager::Get().SetTrickHeight(matrix.GetX().GetX());
        break;
    }
    case Juice::JuiceMessaging::kGET_NUM_HOLES:
        TheSkateJuiceMessaging::Get().GetNumHoles(msg.GetMsgId(), msg.GetMatrix44AffineValue().GetX(), msg.GetMatrix44AffineValue().GetY().GetX(), msg.GetMatrix44AffineValue().GetY().GetY(), msg.GetMatrix44AffineValue().GetY().GetZ());
        break;
    case Juice::JuiceMessaging::kGET_GEOMETRYHOLE_FROM_INDEX:
        TheSkateJuiceMessaging::Get().GetGeometryHoleFromIndex(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kSET_INSTANT_WIN:
        TheSkateJuiceMessaging::Get().InstantWin(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kGET_CHALLENGE_SCORE:
        TheSkateJuiceMessaging::Get().GetChallengeScore(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kSET_CHALLENGE_SCORE:
        TheSkateJuiceMessaging::Get().SetChallengeScore(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kLOAD_PRO_SKATER:
        TheSkateJuiceMessaging::Get().LoadProSkaterData(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kFREE_PRO_SKATER:
        TheSkateJuiceMessaging::Get().FreeProSkaterData(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kSET_USE_PROGRESSION:
        TheSkateJuiceMessaging::Get().SetUseProgression(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kSET_RENDER_DEBUG_INFO:
        TheSkateJuiceMessaging::Get().SetRenderDebugInfo(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kGET_TRICK_NAME:
        TheSkateJuiceMessaging::Get().GetTrickName(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kENABLE_INGAME_INSTANT_WIN:
        TheSkateJuiceMessaging::Get().EnableChallengeCheat(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kDISABLE_INGAME_INSTANT_WIN:
        TheSkateJuiceMessaging::Get().DisableChallengeCheat(msg.GetMsgId());
        break;
    default:
        break;
    }
}

} // namespace Sk8
