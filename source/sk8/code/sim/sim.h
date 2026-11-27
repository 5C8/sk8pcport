// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Simulation: the game simulation, which owns the managers of the simulated world (in its
/// Workspace) and steps them every tick. (The inline accessors sit on their original lines, so
/// the XCORE_ASSERT lines they report are those of the shipped binary.)

#ifndef SIM_SIM_H
#define SIM_SIM_H

#if defined _MSC_VER
    #pragma once
#endif
#include "entity/Entity.h"  // SimulationFlags (on the former blank line: asserts keep their lines).
#include "physics/phystypes.h"
#include "simbroadcaster.h"
#include "util/random.h"
#include "xcore/impl/assert.h"
#include "scaffold/util/singletonholder.h"  // The singleton typedef at the end (on a free line: asserts keep their lines).
#include "singletons/thesimulation.h"
#line 20
class cArena;
class cMsgJuiceToSim;
class cMsgPresIsInReplay;
class cMsgSetSimRate;

namespace Anim {
    class PlaybackDataManager;
    namespace AnimCmd { class AnimCommandSystemManager; }
}
namespace Lua { class Manager; }
namespace Schema { class CharacterSchema; }
namespace StateGraph { class Cache; }
namespace WorldPainter { class LayerMan; }

namespace Sk8 {

namespace Camera { class CameraManager; }
namespace Challenge { class Sk8ChallengeSystem; }
namespace Input { class GameInputManager; }
namespace LivingWorld { class Manager; }
namespace Physics { class World; }

class CommandManager;
class DataSysMan;
class EntityManager;
class Inventory;
class NISManager;
class SimUnlockableManager;
class SkaterManager;
class SyncLog;
class TransitionManager;
class cLocationManager;
class cTriggerVolumeManager;

/**
  \brief The game simulation: the tick counters, the deterministic random generator, the
         simulation event queue and the Workspace that holds every simulation manager (input,
         physics, skaters, living world, challenges, ...).

  A tick advances the simulation (SimulationFlags FLAG_Simulation, counted by mTick), the
  visuals (FLAG_Visual, counted by mVisualTick) or both. The game runs at 60 ticks a second;
  cMsgSetSimRate slows it down for a while (slow motion). There is one simulation, held by
  SingletonHolder (ThreadProtectedSingletonTraits). (The binary has only some of the const
  accessor overloads; the others are written as those.)
*/
class Simulation
{
public:
    /// The detail the game runs at (GetQualityLevel).
    enum QualityLevel
    {
        QualityLevel_High = 0,
        QualityLevel_Med = 1,
        QualityLevel_Low = 2,
    };

    /// Builds the workspace and subscribes to cMsgSetSimRate, cMsgPresIsInReplay and
    /// cMsgJuiceToSim on the simulation queue.
    Simulation();

    /// Shuts the workspace down and drops the message handlers.
    ~Simulation();

    /// Waits for the physics line tests of the last tick (unless the sim is paused) and
    /// dispatches the simulation queue.
    void PreUpdate();

    /// Debug check that the skater manager and the physics world agree on the skaters.
    /// \param updateMask  The ticks being run.
    /// \return            Whether they agree.
    bool PreUpdate_DebugValidate(SimulationFlags updateMask);

    /// Runs one tick: advances mTick and/or mVisualTick as the update mask asks, then updates
    /// input, the AI paths and AI skaters, the skaters, the living world, physics and the
    /// challenges; slow motion ends when mTicksUntilHardSimRateReset runs out.
    void SimUpdate(SimulationFlags updateMask, SimulationFlags submitMask);

    /// After a tick: updates the challenge assets and the AI paths and (unless paused)
    /// dispatches the challenge events.
    void PostUpdate(SimulationFlags updateMask);

    /// Back to tick 0 with random seed 0: resets input, physics, challenges, skaters, the
    /// living world and the command manager, then dispatches the simulation queue.
    void Reset();

    /// Initializes the managers for a game: the physics world, the animation databases and
    /// command systems, the skater, NIS, transition, camera and trigger volume managers.
    void Init();

    /// Releases what the managers hold for the current game (trigger volumes, cameras,
    /// skaters, living world, unlockables, physics, animation data).
    void Purge();

    /// \return  Whether this is an online game (the back end's game info).
    bool IsNetworkGame() const;

    /// \return  Whether this game plays a replay back.
    bool IsReplayGame() const;

    /// \return  The game quality of an online game, else QualityLevel_Med for the main
    ///          challenge types that need it and QualityLevel_High otherwise.
    Simulation::QualityLevel GetQualityLevel() const;

    /// \return  Whether more than one player plays (online or party play).
    bool IsMultiPlayerGame() const;

    /// \return  Whether the living world may spawn peds: not in multiplayer games, nor while
    ///          the ghost system runs.
    bool IsLWSpawnEnabled() const;

    /// Whether the workspace is built (InitWorkspace ran and ShutWorkspace has not).
    bool IsInitialized() const { return mWorkspace.mInitialized; }
    /// \return  Whether the presentation is showing a replay (cMsgPresIsInReplay).
    bool IsPresInReplay() const { return mPresIsInReplay; }

    /// The seconds a tick lasts: 1/60, more while cMsgSetSimRate has the game in slow motion
    /// (OnRequestSetSimRate); SimUpdate goes back to 1/60 when mTicksUntilHardSimRateReset
    /// runs out.
    float GetCurrentUpdateRate() const { return mCurrentSimUpdateRate; }
    /// The number of simulation ticks since Reset, and the same in seconds.
    unsigned int GetGameTick() const { return mTick; }
    float GetTime() const { return mTick * kUpdateTime; }

    /// The number of visual ticks since Reset.
    unsigned int GetVisualGameTick() const { return mVisualTick; }
    float GetVisualTime() const;            ///< (Not in the binary: nothing calls it.)

    /// A random number in [min, max) from the simulation's deterministic generator.
    float GetRandom(float min, float max);
    /// The generator's next 32-bit value.
    unsigned int GetRandomValue();

    /// Writes the state (tick, seed, entities, ...) to the sync log online peers compare.
    void GetSyncLog(SyncLog &log) const;
    /// \return  The application's data system manager.
    DataSysMan &GetDataSysMan() const;

    /// The simulation's message queue.
    GameSimulationBroadcaster &GetBroadcaster() const { return const_cast<GameSimulationBroadcaster &>(mBroadcaster); }

    /// The workspace's managers; each asserts that the workspace is built.
    SimUnlockableManager &GetUnlockableManager() { XCORE_ASSERT(mWorkspace.mUnlockableMan); return *mWorkspace.mUnlockableMan; }
    const SimUnlockableManager &GetUnlockableManager() const { XCORE_ASSERT(mWorkspace.mUnlockableMan); return *mWorkspace.mUnlockableMan; }

    /// The Lua scripting manager.
    Lua::Manager &GetLuaManager() { XCORE_ASSERT(mWorkspace.mLuaMan); return *mWorkspace.mLuaMan; }
    const Lua::Manager &GetLuaManager() const { XCORE_ASSERT(mWorkspace.mLuaMan); return *mWorkspace.mLuaMan; }

    /// The cameras.
    Camera::CameraManager &GetCameraManager() { XCORE_ASSERT(mWorkspace.mCameraMan); return *mWorkspace.mCameraMan; }
    const Camera::CameraManager &GetCameraManager() const { XCORE_ASSERT(mWorkspace.mCameraMan); return *mWorkspace.mCameraMan; }

    /// Runs the commands that systems send to the receivers registered for them.
    CommandManager &GetCommandManager() { XCORE_ASSERT(mWorkspace.mCommandMan); return *mWorkspace.mCommandMan; }
    const CommandManager &GetCommandManager() const { XCORE_ASSERT(mWorkspace.mCommandMan); return *mWorkspace.mCommandMan; }

    /// The animation command systems.
    Anim::AnimCmd::AnimCommandSystemManager &GetACSManager() { XCORE_ASSERT(mWorkspace.mAnimCommandMan); return *mWorkspace.mAnimCommandMan; }
    const Anim::AnimCmd::AnimCommandSystemManager &GetACSManager() const { XCORE_ASSERT(mWorkspace.mAnimCommandMan); return *mWorkspace.mAnimCommandMan; }

    /// The animation playback data.
    Anim::PlaybackDataManager &GetPlaybackDataManager() { XCORE_ASSERT(mWorkspace.mAnimPlaybackMan); return *mWorkspace.mAnimPlaybackMan; }
    const Anim::PlaybackDataManager &GetPlaybackDataManager() const { XCORE_ASSERT(mWorkspace.mAnimPlaybackMan); return *mWorkspace.mAnimPlaybackMan; }

    /// The game's view of the controllers.
    Input::GameInputManager &GetInputManager() { XCORE_ASSERT(mWorkspace.mInputMan); return *mWorkspace.mInputMan; }
    const Input::GameInputManager &GetInputManager() const { XCORE_ASSERT(mWorkspace.mInputMan); return *mWorkspace.mInputMan; }

    /// The physics world.
    Physics::World &GetPhysicsWorld() { XCORE_ASSERT(mWorkspace.mPhysicsWorld); return *mWorkspace.mPhysicsWorld; }
    const Physics::World &GetPhysicsWorld() const { XCORE_ASSERT(mWorkspace.mPhysicsWorld); return *mWorkspace.mPhysicsWorld; }

    /// The entities.
    EntityManager &GetEntityManager() { XCORE_ASSERT(mWorkspace.mEntityMan); return *mWorkspace.mEntityMan; }
    const EntityManager &GetEntityManager() const { XCORE_ASSERT(mWorkspace.mEntityMan); return *mWorkspace.mEntityMan; }

    /// The skaters (actors).
    SkaterManager &GetSkaterManager() { XCORE_ASSERT(mWorkspace.mSkaterMan); return *mWorkspace.mSkaterMan; }
    const SkaterManager &GetSkaterManager() const { XCORE_ASSERT(mWorkspace.mSkaterMan); return *mWorkspace.mSkaterMan; }

    /// The NIS (cut-scene) manager.
    NISManager &GetNISManager() { XCORE_ASSERT(mWorkspace.mNISMan); return *mWorkspace.mNISMan; }
    const NISManager &GetNISManager() const { XCORE_ASSERT(mWorkspace.mNISMan); return *mWorkspace.mNISMan; }

    /// The transitions (load screens) between game states.
    TransitionManager &GetTransitionManager() { XCORE_ASSERT(mWorkspace.mTransitionMan); return *mWorkspace.mTransitionMan; }
    const TransitionManager &GetTransitionManager() const { XCORE_ASSERT(mWorkspace.mTransitionMan); return *mWorkspace.mTransitionMan; }

    /// The living world (peds, traffic, security guards).
    LivingWorld::Manager &GetLivingWorldManager() { XCORE_ASSERT(mWorkspace.mLivingMan); return *mWorkspace.mLivingMan; }
    const LivingWorld::Manager &GetLivingWorldManager() const { XCORE_ASSERT(mWorkspace.mLivingMan); return *mWorkspace.mLivingMan; }

    /// The challenges (missions) and their events.
    Challenge::Sk8ChallengeSystem &GetChallengeSys() { XCORE_ASSERT(mWorkspace.mChallengeMan); return *mWorkspace.mChallengeMan; }
    const Challenge::Sk8ChallengeSystem &GetChallengeSys() const { XCORE_ASSERT(mWorkspace.mChallengeMan); return *mWorkspace.mChallengeMan; }

    /// The locations: spawn points and streamer positions.
    cLocationManager &GetLocationManager() { XCORE_ASSERT(mWorkspace.mLocationMan); return *mWorkspace.mLocationMan; }
    const cLocationManager &GetLocationManager() const { XCORE_ASSERT(mWorkspace.mLocationMan); return *mWorkspace.mLocationMan; }

    /// The trigger volumes.
    cTriggerVolumeManager &GetTriggerVolumeManager() { XCORE_ASSERT(mWorkspace.mTriggerVolumeManager); return *mWorkspace.mTriggerVolumeManager; }
    const cTriggerVolumeManager &GetTriggerVolumeManager() const { XCORE_ASSERT(mWorkspace.mTriggerVolumeManager); return *mWorkspace.mTriggerVolumeManager; }

    /// The loaded resources.
    Inventory &GetInventory() { XCORE_ASSERT(mWorkspace.mInventory); return *mWorkspace.mInventory; }
    const Inventory &GetInventory() const { XCORE_ASSERT(mWorkspace.mInventory); return *mWorkspace.mInventory; }

    /// The loaded state graphs.
    StateGraph::Cache &GetStateGraphCache() { XCORE_ASSERT(mWorkspace.mStateCache); return *mWorkspace.mStateCache; }
    const StateGraph::Cache &GetStateGraphCache() const { XCORE_ASSERT(mWorkspace.mStateCache); return *mWorkspace.mStateCache; }
    /// The world painter (the layers of keyed world regions: no-skate zones, ...).
    WorldPainter::LayerMan &GetWorldPainter() { XCORE_ASSERT(mWorkspace.mLayerMan); return *mWorkspace.mLayerMan; }
    const WorldPainter::LayerMan &GetWorldPainter() const { XCORE_ASSERT(mWorkspace.mLayerMan); return *mWorkspace.mLayerMan; }

    /// Registers an arena (a loaded world section) with the managers that use it, or
    /// unregisters it.
    void RegArena(cArena *arena);
    void DRegArena(cArena *arena);

    /// Do nothing in this build.
    void RegRecipe(Schema::CharacterSchema *recipe);
    void DRegRecipe(Schema::CharacterSchema *recipe);

    /**
      \brief The simulation's managers, all built in one block of GetSize() bytes from the core
             allocator (InitWorkspace) and destroyed in reverse order (ShutWorkspace).
    */
    class Workspace
    {
    public:
        bool mInitialized;
        Inventory *mInventory;
        Lua::Manager *mLuaMan;
        Camera::CameraManager *mCameraMan;
        Anim::AnimCmd::AnimCommandSystemManager *mAnimCommandMan;
        Anim::PlaybackDataManager *mAnimPlaybackMan;
        CommandManager *mCommandMan;
        Input::GameInputManager *mInputMan;
        Physics::World *mPhysicsWorld;
        EntityManager *mEntityMan;
        SkaterManager *mSkaterMan;
        NISManager *mNISMan;
        TransitionManager *mTransitionMan;
        LivingWorld::Manager *mLivingMan;
        Challenge::Sk8ChallengeSystem *mChallengeMan;
        cLocationManager *mLocationMan;
        cTriggerVolumeManager *mTriggerVolumeManager;
        StateGraph::Cache *mStateCache;
        WorldPainter::LayerMan *mLayerMan;
        SimUnlockableManager *mUnlockableMan;
    private:
        void *mWorkspace;                       ///< The block the managers live in.

    public:
        Workspace();                            ///< All null: InitWorkspace builds the managers.

        /// Allocates the block and builds every manager in it; ShutWorkspace destroys them
        /// and frees it.
        void InitWorkspace();
        void ShutWorkspace();

    private:
        unsigned int GetSize();                 ///< The size of the block.
    };

private:
    /// cMsgSetSimRate: sets the tick length (and the frame timer) and how long it lasts.
    void OnRequestSetSimRate(const cMsgSetSimRate &msg);
    /// cMsgPresIsInReplay: notes whether the presentation shows a replay.
    void OnPresIsInReplay(const cMsgPresIsInReplay &msg);

    unsigned int mTick;                         ///< Simulation ticks since Reset.
    unsigned int mVisualTick;                   ///< Visual ticks since Reset.
    Random mRandom;
    GameSimulationBroadcaster mBroadcaster;     ///< The simulation's message queue.
    Hermes::SmartHandle mRequestSimRateChangeHandle;
    float mCurrentSimUpdateRate;                ///< Seconds per tick.
    int mTicksUntilHardSimRateReset;            ///< Ticks until the rate goes back to 1/60 (0: at 1/60).
    Hermes::SmartHandle mPresIsInReplayHandle;
    bool mPresIsInReplay;

    void ReceiveJuiceToSimMsg(const cMsgJuiceToSim &msg);  ///< Requests from Juice (the debug tool).
    Hermes::SmartHandle mJuiceToSimHandle;
    Simulation::Workspace mWorkspace;
};

// 0x82AC7448
inline float Simulation::GetRandom(float min, float max)
{
    return (float)mRandom.RandValue() * (max - min) * (1.0f / 4294967296.0f) + min;
}

// 0x82B20220
inline unsigned int Simulation::GetRandomValue()
{
    return mRandom.RandValue();
}

/// The simulation singleton (the name the game's asserts use: Sk8::TheSimulation::Get()).
typedef SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > > TheSimulation;

} // namespace Sk8

#endif // SIM_SIM_H
