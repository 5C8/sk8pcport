// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SkaterManager: spawns, updates and destroys the skaters of the simulation (players, AI
/// skaters and the ghost) on the skater commands, and keeps track of the local skater.

#include "SkaterManager.h"

#include "breadcrumbmanager.h"
#include "entitymanager.h"
#include "iactiongraph.h"
#include "imotiongraph.h"
#include "ai/skater/aicontroller.h"
#include "anim/animcsmanager.h"
#include "anim/playbackdata.h"
#include "anim/skaternames.h"
#include "be/be.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "challenge/challengeeventbroadcaster.h"
#include "challenge/sk8challengesystem.h"
#include "command/commanddata.h"
#include "command/commandmanager.h"
#include "command/commandtypes.h"
#include "Command/Command.h"
#include "debug/debugoverlay.h"
#include "EASTL/algorithm.h"
#include "EASTL/functional.h"
#include "EASTL/sort.h"
#include "generated/eventsys/messages/cmsgplayerdisconnected.h"
#include "ghost/ghost.h"
#include "livingworld/livingworldmanager.h"
#include "net/NetUtil.h"
#include "netmessages.h"
#include "physics/output/data/physout.h"
#include "physics/physicsworld.h"
#include "physics/phystypes.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/profiling/Profile.h"
#include "scaffold/util/FastString.h"
#include "scaffold/util/singletonholder.h"
#include "scaffold/util/UCOM.h"
#include "sim/sim.h"
#include "state/statecache.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/colour.h"
#include "xcore/impl/print.h"
#include "xcore/impl/util.h"

// (#line: the functions sit on the lines of the original file; the asserts, prints and profile
// scopes report those lines.)

namespace {

/// The skater state graphs: Init loads them into the state graph cache, InitPlayer into each new
/// skater's action graph and motion graph controllers.
const char *kagFile = "state/ActionGraph_OnBoard.xml";
const char *kmgFile = "state/MotionGraph_OnBoard.xml";

/// eastl::find_if predicate: whether an actor (not NULL) has the given player index.
struct FindByPlayerIndex
{
private:
    int mIndex;

public:
    // 0x82A3BF40
#line 67
    FindByPlayerIndex(int index) : mIndex(index) {}

    // 0x82A3BF50
    bool operator()(const Sk8::Actor *actor) const
#line 69
    {
        return (actor != NULL) && (actor->GetPlayerID() == mIndex);
    }
};

/// eastl::quick_sort order of the skater list: by player index.
struct SortByIndex
{
    // 0x82A3BFC8
    bool operator()(const Sk8::Actor *actor1, const Sk8::Actor *actor2) const
#line 79
    {
        return actor1->GetPlayerID() < actor2->GetPlayerID();
    }
};

/// Name of the skater rig's T pose (nothing reads it).
#line 84
Util::FastString<36> kRigTPose("Skate_rig_TPose");

/// Console switch: whether AdjustSpawnPosition drops spawn points onto the ground (always done in a
/// network game).
#line 88
cVarBoolRef kbEnableAdjustSpawnPosition("Physics", "kbEnableAdjustSpawnPosition", "Enable Adjust Spawn Position", true, NULL);

/// The simulation and the debug overlay (SingletonHolder): some members reach the simulation's managers
/// through the singleton rather than through mSimulation, as the binary does.
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;

} // namespace

namespace Sk8 {

/**
  \brief Registers the manager as the receiver of the skater commands (CommandID_SkaterManager); no
         skater is local yet.
*/
// 0x82A4CCF0
SkaterManager::SkaterManager()
    : mSimulation(SimulationSingleton::Get())
    , mGhost(NULL)
    , mLocal(NULL)
    , mLocalIndex(PLAYER_INVALID)
#line 105
{
    mSimulation.GetCommandManager().RegisterReceiver(this);
}

/// Unregisters the manager from the command manager.
// 0x82A4AB18
SkaterManager::~SkaterManager()
#line 112
{
    mSimulation.GetCommandManager().UnregisterReceiver(this);
}

/**
  \brief Loads the skater state graphs into the state graph cache and sets up the animation data the
         skaters share from the skater playback data (playback 0, which must be registered).
*/
// 0x82A446A0
void SkaterManager::Init()
#line 119
{

    StateGraph::Cache &stateGraphCache = SimulationSingleton::Get().GetStateGraphCache();
    stateGraphCache.Load(kagFile, false);
    stateGraphCache.Load(kmgFile, false);

    const Anim::PlaybackData *playbackData = SimulationSingleton::Get().GetPlaybackDataManager().GetPlaybackData(Skater::Names::szSkaterPlaybackData, 0);
    XCORE_ASSERT_MSG(playbackData != NULL, "Skater playback 0 hasn't been registered");
    mSkaterAnimShared.Init(playbackData);
}

/// Destroys every skater (Reset).
// 0x82A5E3E0
void SkaterManager::Purge()
#line 133
{
    Reset();
}

/// Destroys the skater of every player slot, the ghost's included.
// 0x82A5DD48
void SkaterManager::Reset()
#line 140
{
    for (int playerIndex = PLAYER_0; playerIndex < PLAYER_COUNT; ++playerIndex)
    {
        DestroyPlayer(playerIndex);
    }
    XCORE_ASSERT(mSkaterList.empty());
}

/**
  \brief Finds the skater of a player slot.
  \param playerIndex  Player slot (PLAYER_GHOST for the ghost).
  \return             The skater, or NULL when the slot has none.
*/
// 0x82A41150
Actor *SkaterManager::FindByIndex(int playerIndex)
#line 151
{
    SkaterContainer::iterator it = eastl::find_if(mSkaterList.begin(), mSkaterList.end(), FindByPlayerIndex(playerIndex));
    return (it != mSkaterList.end()) ? *it : NULL;
}

/// \copydoc FindByIndex
// 0x82A411C8
const Actor *SkaterManager::FindByIndex(int playerIndex) const
#line 159
{
    SkaterContainer::const_iterator it = eastl::find_if(mSkaterList.begin(), mSkaterList.end(), FindByPlayerIndex(playerIndex));
    return (it != mSkaterList.end()) ? *it : NULL;
}

/**
  \brief The local player's slot in the simulation: while the local skater is the ghost, the slot of
         the player the ghost replays.
*/
// 0x82A3C070
int SkaterManager::GetLocalSimIndex() const
#line 167
{
    if ((mLocalIndex == PLAYER_GHOST) && (mGhost != NULL))
    {
        return mGhost->GetSimPlayerID();
    }

    return mLocalIndex;
}

/**
  \brief Animation step of the skaters the update mask covers: the ghost's pre-simulation, then each
         skater's action graph intents, animation setup and body animation, then the hand and face
         animation, dispatched by all the skaters into the shared hand and face animation systems.
  \param updateMask  What this tick updates (simulation, visuals or both).
*/
// 0x82A5AFA8
void SkaterManager::UpdateAnimation(SimulationFlags updateMask)
#line 178
{
    PROFILE_FUNCTION();

    if (mGhost != NULL)
    {
        mGhost->PreSim(updateMask);
    }



    const SkaterContainer::iterator itEnd = mSkaterList.end();
    {
        PROFILE_SCOPE(SkaterSimActMotGraphUpdate);

        for (SkaterContainer::iterator it = mSkaterList.begin(); it != itEnd; ++it)
        {

            Actor *actor = *it;
            if (actor->GetFlags() & updateMask)
            {
                actor->GenerateActionGraphIntents();
                actor->SetUpAnimation(kUpdateTime);
                actor->DispatchBodyAnim(kUpdateTime);
            }
        }
    }

    {
        PROFILE_SCOPE(SkaterSimAnimDispatch);

        // The hands and faces of all the skaters share one animation system each: every skater
        // dispatches into it between BeginCommandSet and EndCommandSet, at a level of detail that
        // follows the game's quality level.

        AnimCmdSys::AnimCommandSystem *leftHandACS = mSimulation.GetACSManager().GetACS(Skater::Names::szSkaterLeftHandACS, 0);
        AnimCmdSys::AnimCommandSystem *rightHandACS = mSimulation.GetACSManager().GetACS(Skater::Names::szSkaterRightHandACS, 0);
        AnimCmdSys::AnimCommandSystem *faceACS = mSimulation.GetACSManager().GetACS(Skater::Names::szSkaterFaceACS, 0);

        const Simulation::QualityLevel qualityLevel = SimulationSingleton::Get().GetQualityLevel();

        int handsFaceLod;

        switch (qualityLevel)
        {
        case Simulation::QualityLevel_High:
            handsFaceLod = 0;
            break;
        case Simulation::QualityLevel_Med:
            handsFaceLod = 1;
            break;
        case Simulation::QualityLevel_Low:
            handsFaceLod = 5;
            break;
        default:
            handsFaceLod = 6;
            break;
        }
        leftHandACS->BeginCommandSet();
        rightHandACS->BeginCommandSet();
        faceACS->BeginCommandSet();
        for (SkaterContainer::iterator it = mSkaterList.begin(); it != itEnd; ++it)
        {

            Actor *actor = *it;
            if (actor->GetFlags() & updateMask)
            {
                actor->DispatchHandsFaceAnim(kUpdateTime, handsFaceLod);
            }
        }
        {
            PROFILE_SCOPE(FaceHands_EndCommandSet);
            faceACS->EndCommandSet();
            rightHandACS->EndCommandSet();
            leftHandACS->EndCommandSet();
        }



    }

}

/**
  \brief Physics step: brings each skater's body animation up to date (its animation system's Sync),
         then sets up the physics of the skaters the update mask covers.
  \param updateMask  What this tick updates (simulation, visuals or both).
*/
// 0x82A5D670
void SkaterManager::UpdatePhysics(SimulationFlags updateMask)
#line 263
{
    PROFILE_FUNCTION();



    const SkaterContainer::iterator itEnd = mSkaterList.end();

    for (SkaterContainer::iterator it = mSkaterList.begin(); it != itEnd; ++it)
    {
        Actor *actor = *it;


        AnimCmdSys::AnimCommandSystem *skaterACS = mSimulation.GetACSManager().GetACS("Skater", actor->GetPlayerID());
        {
            PROFILE_SCOPE(SyncSkaterAnim);

            skaterACS->Sync();
        }

        if (actor->GetFlags() & updateMask)
        {
            actor->SetUpPhysics(kUpdateTime);
        }
    }

}

} // namespace Sk8

// Defined outside namespace Sk8 (the binary's symbol has no namespace).
/// Console switch: whether PostUpdate shows the local skater's debug drawing.
#line 292
static cVarBoolRef kShowSkaterDebug("Debug", "kShowSkaterDebug", "Show Skater Debug", true, NULL);

namespace Sk8 {

/**
  \brief After the physics: the skaters' post-physics update (bread crumbs), the sync of the shared
         hand and face animation systems, the ghost's playback, the local skater's pad rumble and,
         on visual ticks, the debug drawing (the local skater's, and in a network game the remote
         players' names above their skaters).
  \param updateMask  What this tick updates (simulation, visuals or both).
*/
// 0x82A50700
void SkaterManager::PostUpdate(SimulationFlags updateMask)
#line 294
{
    {
        PROFILE_SCOPE(actors_PostPhysicsUpdate);

        SkaterContainer::iterator it = mSkaterList.begin();
        const SkaterContainer::iterator itEnd = mSkaterList.end();

        for (; it != itEnd; ++it)
        {
            Actor *actor = *it;
            if (actor->GetFlags() & updateMask)
            {
                actor->PostPhysicsUpdate();
            }
        }
    }

    // Sync the hand and face animation systems the skaters dispatched into during UpdateAnimation.

    {
        PROFILE_SCOPE(SkaterLeftHand_Sync);

        Anim::PlaybackData *leftHand = SimulationSingleton::Get().GetPlaybackDataManager().GetPlaybackData("SkaterLeftHand", 0);
        leftHand->GetAnimCommandSystem()->Sync();
    }
    {
        PROFILE_SCOPE(SkaterRightHand_Sync);

        Anim::PlaybackData *rightHand = SimulationSingleton::Get().GetPlaybackDataManager().GetPlaybackData("SkaterRightHand", 0);
        rightHand->GetAnimCommandSystem()->Sync();
    }
    {
        PROFILE_SCOPE(SkaterFace_Sync);

        Anim::PlaybackData *face = SimulationSingleton::Get().GetPlaybackDataManager().GetPlaybackData("SkaterFace", 0);
        face->GetAnimCommandSystem()->Sync();
    }

    // The ghost plays back on visual ticks and follows the simulation once it has been spawned.
    if (mGhost != NULL)
    {
        if (updateMask & FLAG_Visual)
        {
            mGhost->OnGhostSimulate(mSimulation.GetVisualGameTick());
        }

        if (updateMask & FLAG_Simulation)
        {
            if (mSimulation.GetGameTick() > mGhost->GetSpawnedTick())
            {
                mGhost->OnSimulate(mSimulation.GetGameTick(), FindByIndex(mGhost->GetSimPlayerID()));
            }
        }
    }

    // The pads rumble for the local human skater (not for an AI controlled one).
    if ((mLocal != NULL) && (mLocal->GetFlags() & updateMask) && (mLocal->GetAIController() == NULL))
    {
        PROFILE_SCOPE(mRumbleManager_Update);

        mRumbleManager.Update(mLocal->GetPhysOut(), mLocal->GetPlayerID());
    }




    if (updateMask & FLAG_Visual)
    {
        PROFILE_SCOPE(Debug_Rendering);

        if ((mLocal != NULL) && kShowSkaterDebug)
        {
            PROFILE_SCOPE(DebugDraw);
            mLocal->DebugDraw();
        }

        // In a network game, each remote player's name floats above his skater.
        if (SimulationSingleton::Get().IsNetworkGame())
        {
            BE::PlayersBackEnd *playersBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
            const int localIndex = GetLocalSimIndex();
            for (int playerIndex = 0; playerIndex < Net::MAX_GAME_PLAYERS; ++playerIndex)
            {
                const char *name = Net::GetPeerName(playersBackEnd->GetPlayerPeerID(playerIndex));
                if ((name != NULL) && (name[0] != '\0') && (playerIndex != localIndex) && (playerIndex != PLAYER_GHOST))
                {
                    const Actor *actor = FindByIndex(playerIndex);
                    if (actor != NULL)
                    {
                        const rw::math::vpu::Vector3 pos = actor->GetPosition();
                        DebugOverlaySingleton::Get().DrawText3D(pos + rw::math::vpu::Vector3(0.0f, 1.5f, 0.0f), 100.0f, xcore::tRGBA::kYellow, name);
                    }
                }
            }
        }
    }

}

/**
  \brief Carries out a skater command: spawns or removes a player's skater, the ghost or an AI skater,
         teleports a skater or sets its transform, makes it wipe out or pins it down; then updates
         the local skater.
  \param command  The command (its type is one of the skater commands).
*/
// 0x82A5E3E8
void SkaterManager::OnCommand(const Command &command)
#line 396
{
    switch (command.GetType())
    {
    case Command_PlayerSpawn:
        {
            PlayerSpawnData cmdData;
            command.GetData(cmdData);

            // (The x, y and z of the spawn position.)
            XCORE_SPAM("Received player spawn message: %d (%f,%f,%f)\n", cmdData.mPlayerIndex, static_cast<float>(cmdData.mWhere.GetW().GetX()), static_cast<float>(cmdData.mWhere.GetW().GetY()), static_cast<float>(cmdData.mWhere.GetW().GetZ()));

            const rw::math::vpu::Matrix44Affine where = AdjustSpawnPosition(cmdData.mWhere);

            DestroyPlayer(cmdData.mPlayerIndex);
            SpawnPlayer(cmdData.mPlayerIndex, where);
        }
        break;
    case Command_PlayerUnSpawn:
        {
            PlayerUnSpawnData unSpawnData;
            command.GetData(unSpawnData);

            XCORE_SPAM("Received player un-spawn message: %d\n", unSpawnData.mPlayerIndex);

            DestroyPlayer(unSpawnData.mPlayerIndex);

            if (unSpawnData.mDisconnected)
            {
                cMsgPlayerDisconnected msg(unSpawnData.mPlayerIndex);
                mSimulation.GetChallengeSys().GetBroadcaster().SendMsg(msg);
            }
        }
        break;
    case Command_GhostSpawn:
        {
            GhostSpawnData cmdData;
            command.GetData(cmdData);

            // (The x, y and z of the spawn position.)
            XCORE_SPAM("Received ghost spawn message: %d (%f,%f,%f)\n", cmdData.mSimPlayerIndex, static_cast<float>(cmdData.mWhere.GetW().GetX()), static_cast<float>(cmdData.mWhere.GetW().GetY()), static_cast<float>(cmdData.mWhere.GetW().GetZ()));

            const rw::math::vpu::Matrix44Affine where = AdjustSpawnPosition(cmdData.mWhere);

            DestroyPlayer(PLAYER_GHOST);
            SpawnGhost(cmdData.mSimPlayerIndex, where);
        }
        break;
    case Command_PlayerTeleport:
        {
            PlayerTeleportData teleportData;
            command.GetData(teleportData);

            // (Ticks, then the x, y and z of the destination.)
            XCORE_SPAM("Received teleport message: %d simtick: %d viztick: %d (%f,%f,%f)\n", teleportData.mPlayerIndex, mSimulation.GetGameTick(), mSimulation.GetVisualGameTick(), static_cast<float>(teleportData.mWhere.GetW().GetX()), static_cast<float>(teleportData.mWhere.GetW().GetY()), static_cast<float>(teleportData.mWhere.GetW().GetZ()));

            Actor *actor = FindByIndex(teleportData.mPlayerIndex);
            if (actor != NULL)
            {
                // Clear the living world's census around the destination (pedestrians, vehicles).
                rw::math::vpu::Matrix44Affine where(teleportData.mWhere);
                where = AdjustSpawnPosition(where);

                SimulationSingleton::Get().GetLivingWorldManager().GetCensusMan().ClearPoint(where.GetW());

                actor->SpawnFootForwardStance(teleportData.mFootForward);
                actor->Teleport(where);
            }
            else
            {
                XCORE_SPAM("Teleport failed, couldnt find actor %d\n", teleportData.mPlayerIndex);
            }
        }
        break;
    case Command_PlayerSetTransform:
        {
            PlayerSetTransformData transformData;
            command.GetData(transformData);

            // (Ticks, then the x, y and z of the new position.)
            XCORE_SPAM("Received settransform message: %d simtick: %d viztick: %d (%f,%f,%f)\n", transformData.mPlayerIndex, mSimulation.GetGameTick(), mSimulation.GetVisualGameTick(), static_cast<float>(transformData.mTransform.GetW().GetX()), static_cast<float>(transformData.mTransform.GetW().GetY()), static_cast<float>(transformData.mTransform.GetW().GetZ()));

            Actor *actor = FindByIndex(transformData.mPlayerIndex);
            if (actor != NULL)
            {

                rw::math::vpu::Matrix44Affine where(transformData.mTransform);
                where = AdjustSpawnPosition(where);

                actor->SetTransform(where);
            }
            else
            {

                XCORE_SPAM("SetTransform failed, couldnt find actor %d\n", transformData.mPlayerIndex);
            }
        }
        break;
    case Command_PlayerWipeout:
        {
            PlayerWipeoutData wipeoutData;
            command.GetData(wipeoutData);

            XCORE_SPAM("Received wipeout message: %d\n", wipeoutData.mPlayerIndex);

            Actor *actor = FindByIndex(wipeoutData.mPlayerIndex);
            if (actor != NULL)
            {
                actor->ManuallyWipeOut();
            }
        }
        break;
    case Command_PlayerPin:
        {
            PlayerPinData pinData;
            command.GetData(pinData);

            XCORE_SPAM("Received pindown message: playerIndex %d state %s\n", pinData.mPlayerIndex, pinData.mPin ? "true" : "false");

            Actor *actor = FindByIndex(pinData.mPlayerIndex);
            if (actor != NULL)
            {
                if (pinData.mPin)
                {
                    actor->ForceBrake();
                }
                else
                {
                    actor->ReleaseForceBrake();
                }
            }
        }
        break;
    case Command_AiSpawn:
        {
            AiSpawnData cmdData;
            command.GetData(cmdData);

            xcore::ConsolePrintFunction("[AI] Received AI spawn message: %d\n", cmdData.mPlayerIndex);

            DestroyPlayer(cmdData.mPlayerIndex);
            SpawnAi(cmdData.mPlayerIndex, cmdData.mRecipeId, cmdData.mWhere, cmdData.mClientType, cmdData.mSkaterProfileName);
        }
        break;
    case Command_AiUnSpawn:
        {
            AiUnSpawnData unSpawnData;
            command.GetData(unSpawnData);

            xcore::ConsolePrintFunction("[AI] Received AI un-spawn message: %d\n", unSpawnData.mPlayerIndex);

            DestroyPlayer(unSpawnData.mPlayerIndex);
        }
        break;
    default:
        // The manager receives only the skater commands.
        XCORE_ASSERT(0);
        break;
    }
    UpdateLocalPlayer();
}

/**
  \brief Drops a spawn transform onto the ground: a line test from 0.75 above its position down 500,
         the position moved 0.15 above the hit. Done in network games and while
         kbEnableAdjustSpawnPosition is on; without a hit the transform is kept (spawning in the air).
  \param pos     The spawn transform.
  \return        The adjusted transform.
*/
// 0x82A41240
rw::math::vpu::Matrix44Affine SkaterManager::AdjustSpawnPosition(const rw::math::vpu::Matrix44Affine &pos)
#line 560
{




    rw::math::vpu::Matrix44Affine adjusted(pos);
    const rw::math::vpu::Vector3 rayStartOffset(0.0f, 0.75f, 0.0f);
    const rw::math::vpu::Vector3 rayLength(0.0f, 500.0f, 0.0f);
    const rw::math::vpu::Vector3 groundClearance(0.0f, 0.15f, 0.0f);
    if (mSimulation.IsNetworkGame() || kbEnableAdjustSpawnPosition)
    {
        const rw::math::vpu::Vector3 rayStart = adjusted.GetW() + rayStartOffset;
        const rw::math::vpu::Vector3 rayEnd = rayStart - rayLength;

        const rw::collision::VolumeLineSegIntersectResult *hit = mSimulation.GetPhysicsWorld().LineCollisionTest(rayStart, rayEnd, 0.0f);
        if (hit != NULL)
        {
            adjusted.SetW(hit->position + groundClearance);
            XCORE_SPAM("AdjustSpawnPosition: (%f,%f,%f)\n", static_cast<float>(adjusted.GetW().GetX()), static_cast<float>(adjusted.GetW().GetY()), static_cast<float>(adjusted.GetW().GetZ()));
        }
        else
        {
            XCORE_SPAM("Warning: Spawning player in air!\n");
        }
    }

    return adjusted;
}

/**
  \brief Creates an AI skater, gives it its AI controller and recipe, adds it to the skaters and the
         simulation's entities and initializes it (InitPlayer).
  \param aiId               Player slot of the AI skater.
  \param recipeId           Its recipe (Schema::eMarqueeRecipe).
  \param pos                Spawn transform.
  \param clientType         What the AI skater is for (ambient, challenge, player, test).
  \param skaterProfileName  Name of its skater profile.
*/
// 0x82A5DDE0
void SkaterManager::SpawnAi(int aiId, int recipeId, const rw::math::vpu::Matrix44Affine &pos, AI::AIClientType clientType, const char *skaterProfileName)
#line 592
{



    const char *clientTypeName = (clientType == AI::AC_AMBIENT) ? "Ambient" : (clientType == AI::AC_CHALLENGE) ? "Challenge" : (clientType == AI::AC_PLAYER) ? "Player" : "Test";
    XCORE_PRINT("AiPath", "[AI] Spawning %s AI %d '%s' on frame %d\n", clientTypeName, aiId, skaterProfileName, mSimulation.GetGameTick());

    xcore::ConsolePrintFunction("[AI] Spawning AI %d '%s' on frame %d\n", aiId, skaterProfileName, mSimulation.GetGameTick());



    Actor *entity = new (kMemCategory_Sim, "Actor", EA::Allocator::MEM_PERM) Actor(pos, aiId, FLAG_Simulation);
    entity->CreateAiController(clientType, skaterProfileName);

    entity->GetAIController()->SetRecipeId(static_cast<Schema::eMarqueeRecipe>(recipeId));
    mSkaterList.push_back(entity);
    mSimulation.GetEntityManager().Add(entity);

    Sort();

    InitPlayer(entity);
}

/**
  \brief Creates a player's skater, adds it to the skaters and the simulation's entities and
         initializes it (InitPlayer).
  \param playerId  Player slot.
  \param pos       Spawn transform.
*/
// 0x82A5E028
void SkaterManager::SpawnPlayer(int playerId, const rw::math::vpu::Matrix44Affine &pos)
#line 618
{
    XCORE_SPAM("Spawning player %d on frame %d\n", playerId, mSimulation.GetGameTick());







    Actor *entity = new (kMemCategory_Sim, "Actor", EA::Allocator::MEM_PERM) Actor(pos, playerId, FLAG_Simulation);
    mSkaterList.push_back(entity);
    mSimulation.GetEntityManager().Add(entity);

    Sort();

    InitPlayer(entity);
}

/**
  \brief Creates the ghost (there must be none) for a player slot, adds it to the skaters and the
         simulation's entities and initializes it (InitPlayer); the skater of that slot is left to the
         simulation only.
  \param simplayerId  Player slot whose recorded skater the ghost replays.
  \param pos          Spawn transform.
*/
// 0x82A5E1E0
void SkaterManager::SpawnGhost(int simplayerId, const rw::math::vpu::Matrix44Affine &pos)
#line 639
{
    XCORE_SPAM("Spawning Ghost for player %d: ghost tick %d sim tick %d\n", simplayerId, mSimulation.GetVisualGameTick(), mSimulation.GetGameTick());
    XCORE_ASSERT(mGhost == NULL);
    mGhost = new (kMemCategory_Sim, "Ghost", EA::Allocator::MEM_PERM) Ghost(simplayerId, pos);
    mSkaterList.push_back(mGhost);
    mSimulation.GetEntityManager().Add(mGhost);


    Actor *simActor = FindByIndex(simplayerId);
    if (simActor != NULL)
    {
        simActor->SetFlags(FLAG_Simulation);
    }

    InitPlayer(mGhost);
}

/**
  \brief Destroys the skater of a player slot, if it has one: removes it from the simulation's
         entities and the skaters (forgetting the ghost if it was the ghost), updates the local
         skater, tells the observers and deletes it.
  \param playerId  Player slot (PLAYER_GHOST for the ghost).
*/
// 0x82A5D9A0
void SkaterManager::DestroyPlayer(int playerId)
#line 659
{
    SkaterContainer::iterator it = eastl::find_if(mSkaterList.begin(), mSkaterList.end(), FindByPlayerIndex(playerId));
    if (it != mSkaterList.end())
    {
        XCORE_SPAM("Destroying player %d\n", playerId);

        Actor *actor = *it;
        mSimulation.GetEntityManager().Remove(actor);
        xcore::vector_eraseback(mSkaterList, it);

        Sort();

        if (mGhost == actor)
        {
            mGhost = NULL;
        }



        UpdateLocalPlayer();


        Notify(eastl::bind2nd(eastl::mem_fun(&ISkaterObserver::OnSkaterDestroyed), actor));

        delete actor;
    }
}

/**
  \brief Loads the skater state graphs into a new skater's action graph and motion graph
         controllers, tells the observers about the skater and updates the local skater.
  \param entity  The new skater (an Actor or the Ghost).
*/
// 0x82A5DB30
void SkaterManager::InitPlayer(Entity *entity)
#line 689
{

    IActionGraph *actionGraph = UCOM::QueryInterface<IActionGraph>(entity);
    XCORE_ASSERT(actionGraph);
    actionGraph->GetController()->Load(kagFile);


    IMotionGraph *motionGraph = UCOM::QueryInterface<IMotionGraph>(entity);
    XCORE_ASSERT(motionGraph);
    motionGraph->GetController()->Load(kmgFile);




    Notify(eastl::bind2nd(eastl::mem_fun(&ISkaterObserver::OnSkaterCreated), static_cast<Actor *>(entity)));


    UpdateLocalPlayer();
}

/**
  \brief Sets the local player's slot and updates the local skater. With the ghost system on, the
         local player's own slot (in a network game the one of the local peer, otherwise slot 0) is
         replaced by the ghost's.
  \param idx  Player slot.
*/
// 0x82A5DC98
void SkaterManager::SetLocalIndex(int idx)
#line 712
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    if (gameBackEnd->GetGhostSystemEnabled() && (idx >= 0))
    {
        bool isLocalPlayer;
        if (gameBackEnd->GetGameInfo().isNetworkGame && !gameBackEnd->GetGameInfo().playbackGame)
        {
            BE::PlayersBackEnd *playersBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
            isLocalPlayer = (playersBackEnd->GetPlayerPeerID(idx) == Net::GetLocalPeerID());
        }
        else
        {
            isLocalPlayer = (idx == 0);
        }
        if (isLocalPlayer)
        {
            idx = PLAYER_GHOST;
        }
    }

    mLocalIndex = idx;
    UpdateLocalPlayer();
}

/// Looks up the skater of the local player's slot and tells the observers when it changed.
// 0x82A5D160
void SkaterManager::UpdateLocalPlayer()
#line 739
{
    XCORE_SPAM("Sk8::SkaterManager::Update Local Player %d\n", mLocalIndex);

    const Actor *previousLocal = mLocal;
    mLocal = FindByIndex(mLocalIndex);
    if (mLocal != previousLocal)
    {
        Notify(eastl::bind2nd(eastl::mem_fun(&ISkaterObserver::OnLocalSkaterChanged), mLocal));
    }
}

/// Sorts the skaters by player index.
// 0x82A55FD8
void SkaterManager::Sort()
#line 752
{
    eastl::quick_sort(mSkaterList.begin(), mSkaterList.end(), SortByIndex());
}

/// The id the command manager delivers the skater commands to.
// 0x82A3C0C0
unsigned int SkaterManager::GetReceiverID() const
#line 759
{
    return CommandID_SkaterManager;
}

} // namespace Sk8
