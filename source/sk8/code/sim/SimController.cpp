// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SimController: runs the simulation's frames. Each Update collects the frame's commands
/// (ghost replay commands, then the network's commands for the next tick), runs them through the
/// command manager and steps the simulation; GenerateSyncCommand hands the local commands to the
/// network.

#include "simcontroller.h"

#include "sim.h"
#include "be/be_game.h"
#include "command/commandmanager.h"
#include "EASTL/internal/smart_ptr.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "juice/juicehookmanager.h"
#include "main/hdcacheman.h"
#include "main/pauseman.h"
#include "main/simpres/streamercontroller.h"
#include "main/sk8appman.h"
#include "net/Impl/netofflinenetwork.h"
#include "net/Impl/netonlinenetwork.h"
#include "rw/core/timer/detail/inlines.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/profiling/impl/profileimpl.h"

/// Seconds without a simulation tick after which an online game counts as stalled
/// (IsSimulationStalled).
#line 35
static cVarFloatRef kSimulationStallTime("Online", "kSimulationStallTime", "Simulation Stall Time", 1.0, 0.1f, 1000.0, NULL);

namespace Sk8 {

typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > TheJuiceHookManager;

enum
{
    /// Frames without a visual (or simulation) tick after which Update warns.
    kTicklessFramesWarning = 300,

    /// Ticks the streamer controller waits after a reset or a teleport.
    kStreamPauseTicks = 3,
};

/**
  \brief Creates the controller of a simulation, without a network (Reset makes one), and
         subscribes to cMsgTeleport.
  \param sim  The simulation.
*/
// 0x82FCCE00
SimController::SimController(Simulation &sim)
    : mSimulation(sim),
      mNetType(NT_None),
      mNextGenFrame(1),
      mValidGhostCommand(false),
      mTimeSinceLastUpdate(rw::core::timer::Stopwatch::UnitsSeconds),
      mStreamerController(NULL),
      mStreamPauseTick(0),
      mJuiceStopWatch(rw::core::timer::Stopwatch::UnitsSeconds)
#line 50
{
    mTeleportHandle = sim.GetBroadcaster().AddHandler(this, &SimController::ReceiveTeleportMsg, 0);
}

/**
  \brief Deletes the streamer controller (the network goes with mNetwork).
*/
// 0x82FC9418
SimController::~SimController()
#line 58
{
    if (mStreamerController != NULL)
    {
        delete mStreamerController;
    }
}

/**
  \return  Whether there is a frame to run: the network has one, or ghost commands wait.
*/
// 0x82FC4900
bool SimController::NeedsUpdate()
#line 68
{
    XCORE_ASSERT(mNetwork);
    return mNetwork->HasUpdate() || mValidGhostCommand;
}

/**
  \return  Whether the simulation (not paused) has had no tick for kSimulationStallTime seconds.
*/
// 0x82FC6BB0
bool SimController::IsSimulationStalled()
#line 76
{
    return ThePauseMan::Get().IsActive(kPAUSE_FLAG_SIM) && mTimeSinceLastUpdate.GetElapsedTimeFloat() >= kSimulationStallTime;
}

/**
  \return  Whether the streamer may update: past the pause after a reset or teleport, or online.
*/
// 0x82FC2740
bool SimController::IsAllowingStreamerUpdate()
#line 81
{
    return mSimulation.GetGameTick() > mStreamPauseTick || mSimulation.IsNetworkGame();
}

/**
  \brief Runs a frame of the simulation. Unless the simulation is paused: updates the streamer,
         runs the waiting ghost commands (a visual tick), runs the network's commands for the
         next tick (a simulation tick, each command with one draw of the random generator), steps
         the simulation and tells the network. Then the post update, whatever happened.
  \param submitMask  The kinds of tick whose results are submitted.
  \return            The kinds of tick run (FLAG_Invalid when none).
*/
// 0x82FCC140
SimulationFlags SimController::Update(SimulationFlags submitMask)
#line 88
{
    PROFILE_FUNCTION();

    // Frames since the last visual and the last simulation tick (for the warnings).
    static int sVisCounter = 0;
    static int sSimCounter = 0;

#line 96
    TheJuiceHookManager::Get().SimThreadTimeLoggingStart(&mJuiceStopWatch);

#line 98
    XCORE_ASSERT(mNetwork);

    // The kinds of tick run (SimulationFlags bits).
    unsigned int updateMask = FLAG_Invalid;
    mSimulation.PreUpdate();

#line 105
    mNetwork->Update();

#line 108
    if (ThePauseMan::Get().IsActive(kPAUSE_FLAG_SIM))
    {
        // No installing to the hard disk while the game runs.
        SK8App->GetHDCacheMan().PauseInstall(HDCacheMan::kInstallPause_Simulation, true);

        if (mStreamerController != NULL && mSimulation.GetGameTick() > mStreamPauseTick)
        {
            mStreamerController->UpdateStreamer();
        }

#line 120
        if (mValidGhostCommand)
        {
            // The ghost's commands make a visual tick; they may use the random generator.
            updateMask = FLAG_Visual;
            Random::Unlock();

            for (eastl::fixed_vector<Command,10,1,eastl::allocator>::iterator it = mExecGhostCommands.begin(), itEnd = mExecGhostCommands.end(); it != itEnd; ++it)
            {
                mSimulation.GetCommandManager().DoCommand(*it, false);
            }

            sVisCounter = 0;
            mExecGhostCommands.clear();
            mValidGhostCommand = false;
        }
        else if (++sVisCounter == kTicklessFramesWarning)
        {
#line 143
            XCORE_SPAM("Warning!: Haven't had a visual update in a while [%d]!\n", mSimulation.GetVisualGameTick());
        }

#line 149
        eastl::fixed_vector<Command,10,1,eastl::allocator> commands;
        if (mNetwork->GetCommands(mSimulation.GetGameTick() + 1, commands, (updateMask & FLAG_Visual) != 0))
        {
            // The network's commands make a simulation tick; each draws the random generator
            // once first, so all peers stay in step.
            updateMask |= FLAG_Simulation;
            Random::Unlock();

            for (eastl::fixed_vector<Command,10,1,eastl::allocator>::iterator it = commands.begin(), itEnd = commands.end(); it != itEnd; ++it)
            {
                mSimulation.GetRandomValue();
                mSimulation.GetCommandManager().DoCommand(*it, true);
            }

            sSimCounter = 0;
        }
        else if (++sSimCounter == kTicklessFramesWarning)
        {
#line 170
            XCORE_SPAM("Warning!: Haven't had a sim update in a while [%d]!\n", mSimulation.GetGameTick());
        }

#line 175
        if (updateMask != FLAG_Invalid)
        {
            mSimulation.SimUpdate(static_cast<SimulationFlags>(updateMask), submitMask);
        }

        Random::Lock();

        if (updateMask & FLAG_Simulation)
        {
            mNetwork->OnSimulate(mSimulation.GetGameTick());
            mTimeSinceLastUpdate.Restart();
        }
    }
    else
    {
        mTimeSinceLastUpdate.Restart();
        SK8App->GetHDCacheMan().PauseInstall(HDCacheMan::kInstallPause_Simulation, false);
    }

    {
#line 200
        PROFILE_SCOPE(mSimulation_PostUpdate);
        mSimulation.PostUpdate(static_cast<SimulationFlags>(updateMask));
    }

#line 206
    TheJuiceHookManager::Get().SimThreadTimeLoggingEnd(&mJuiceStopWatch);

#line 209
    return static_cast<SimulationFlags>(updateMask);
}

/**
  \brief Adds a local command to the frame's commands (GenerateSyncCommand sends them).
  \param command  The command.
*/
// 0x82FCD348
void SimController::DoCommand(const Command &command)
#line 215
{
    mCommands.push_back(command);
}

/**
  \brief Sends the frame's local commands to the network for frame mNextGenFrame, unless ghost
         commands still wait to run; on success the ghost commands collected meanwhile become
         the ones to run next.
  \return  Whether the commands were sent.
*/
// 0x82FCEC70
bool SimController::GenerateSyncCommand()
#line 222
{
    XCORE_ASSERT(mNetwork);

    if (!mValidGhostCommand && mNetwork->SendCommands(mNextGenFrame, mCommands))
    {
        ++mNextGenFrame;
        mCommands.clear();
        mExecGhostCommands = mGhostCommands;
        mGhostCommands.clear();
        mValidGhostCommand = true;
        return true;
    }

    return false;
}

/**
  \brief Starts the game over: clears the commands, resets the simulation, makes a new streamer
         controller (paused for kStreamPauseTicks), and the network for the game: online for an
         online game (not a playback), else offline, for a ghost or a single player game; the
         network stays when the kind of game is the same.
*/
// 0x82FC6C88
void SimController::Reset()
#line 242
{
    mCommands.clear();
    mGhostCommands.clear();
    mExecGhostCommands.clear();
    mValidGhostCommand = false;
    mNextGenFrame = 1;
    mSimulation.Reset();
    mStreamPauseTick = 0;

    if (mStreamerController != NULL)
    {
        delete mStreamerController;
        mStreamerController = NULL;
    }

    mStreamerController = CreateSimStreamerController();
    PauseStreamerController();

    const NetType oldNetType = mNetType;
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    const BE::CommonBackEnd::GameInfo &gameInfo = gameBackEnd->GetGameInfo();
    if (gameInfo.isNetworkGame && !gameInfo.playbackGame)
    {
        mNetType = NT_MP;
    }
    else
    {
        mNetType = gameBackEnd->GetGhostSystemEnabled() ? NT_Ghost : NT_SP;
    }

    if (mNetType == oldNetType)
    {
        mNetwork->OnReset();
    }
    else
    {
        switch (mNetType)
        {
        case NT_MP:
            SK8_ONLINE(if (Sk8Online::Enabled()) { mNetwork.reset(Sk8Online::CreateGameNetwork(gameInfo.syncLevel)); break; })
            mNetwork.reset(new (kMemCategory_Online, "Net::OnlineNetwork", EA::Allocator::MEM_PERM) Net::OnlineNetwork(gameInfo.syncLevel));
            break;
        case NT_SP:
        case NT_Ghost:
            mNetwork.reset(new (kMemCategory_Online, "Net::OfflineNetwork", EA::Allocator::MEM_PERM) Net::OfflineNetwork);
            break;
        default:
#line 297
            XCORE_ASSERT(xFAIL);
            break;
        }
    }

#line 301
    mTimeSinceLastUpdate.Restart();
}

/**
  \brief Keeps the streamer from updating for the next kStreamPauseTicks frames.
*/
// 0x82FC2788
void SimController::PauseStreamerController()
#line 309
{
    mStreamPauseTick = mNextGenFrame + kStreamPauseTicks;
}

} // namespace Sk8
