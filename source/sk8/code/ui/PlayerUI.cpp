// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PlayerUI: the UI of a local player: passes the controller's input to the simulation as
/// commands, handles the simulation's spawn, teleport, pin and rumble messages, and lets the
/// player set and use the session marker.

#include "playerui.h"

#include "be/be_game.h"
#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "entity/actor.h"
#include "entity/breadcrumbmanager.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgclearsessionmarker.h"
#include "generated/eventsys/messages/cmsgoutofboundaryamount.h"
#include "generated/eventsys/messages/cmsgpinplayer.h"
#include "generated/eventsys/messages/cmsgrumble.h"
#include "generated/eventsys/messages/cmsgrumblechannel.h"
#include "generated/eventsys/messages/cmsgrumblereset.h"
#include "generated/eventsys/messages/cmsgrumblestate.h"
#include "generated/eventsys/messages/cmsgsetmanualcamstate.h"
#include "generated/eventsys/messages/cmsgsetmarker.h"
#include "generated/eventsys/messages/cmsgsetsessionmarker.h"
#include "generated/eventsys/messages/cmsgsetspawnstance.h"
#include "generated/eventsys/messages/cmsgspawnai.h"
#include "generated/eventsys/messages/cmsgspawnplayer.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "generated/eventsys/messages/cmsgunspawnai.h"
#include "generated/eventsys/messages/cmsgunspawnplayer.h"
#include "generated/eventsys/messages/cmsgusemarker.h"
#include "ghost/ghost.h"
#include "input/inputman.h"
#include "input/inputsk8.h"
#include "input/vibration.h"
#include "interfaces/icommandproxy.h"
#include "interfaces/ilocationspawner.h"
#include "interfaces/isessionmarker.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/pauseman.h"
#include "main/sk8appman.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/phystypes.h"
#include "presentation/presentation.h"
#include "scaffold/core/input/xenonpad.h"
#include "sim/sim.h"

#include <string.h>

// Holding the "use session marker" button teleports to the marker once it has been held for a
// time that grows with the distance to the marker: kMinTime... up to kMinDistance..., kMaxTime...
// from kMaxDistance... on, linear in between.
#line 64
static cVarFloatRef kMinTimeUseSessionMarkerHeld("Input", "kMinTimeUseSessionMarkerHeld", "Min Time Use Session Marker Held", 0.2f, 0.0f, 5.0f, NULL);
static cVarFloatRef kMaxTimeUseSessionMarkerHeld("Input", "kMaxTimeUseSessionMarkerHeld", "Max Time Use Session Marker Held", 1.0f, 0.0f, 5.0f, NULL);
static cVarFloatRef kMinDistanceForMinTimeUseSessionMarkerHeld("Input", "kMinDistanceForMinTimeUseSessionMarkerHeld", "Min Distance For Min Time Use Session Marker Held", 100.0f, 0.0f, 5000.0f, NULL);
static cVarFloatRef kMaxDistanceForMaxTimeUseSessionMarkerHeld("Input", "kMaxDistanceForMaxTimeUseSessionMarkerHeld", "Max Distance For Max Time Use Session Marker Held", 1000.0f, 0.0f, 5000.0f, NULL);
static cVarFloatRef kMinDistanceForTeleport("Input", "kMinDistanceForTeleport", "Min Distance for Teleport", 0.5f, 0.0f, 20.0f, NULL);
static cVarBoolRef kDebugSessionTeleport("Input", "kDebugSessionTeleport", "Always Allow Immediate Teleport", false, NULL);

namespace {

/**
  \brief The actor a player controls: the ghost when there is one, else the player's skater.
  \param playerIndex  The player.
  \return             The actor, or NULL.
*/
// 0x8309A138
#line 73
const Sk8::Actor *GetLocalActor(int playerIndex)
{
    const Sk8::Ghost *ghost = Sk8::TheSimulation::Get().GetSkaterManager().GetGhost();
    const Sk8::Actor *actor = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerIndex);

    if (ghost != NULL)
    {
        return ghost;
    }

    return actor;
}

} // namespace

namespace Sk8 {

/**
  \brief The UI of a player: subscribes to the simulation messages it handles.
  \param playerIndex      The player.
  \param controllerIndex  The player's controller.
  \param proxy            Where the player's commands go (not NULL).
  \param spawner          Where the player spawns.
  \param sessionMarker    The session marker, or NULL when the player cannot use one.
*/
// 0x8309D220
#line 88
PlayerUI::PlayerUI(int playerIndex, int controllerIndex, ICommandProxy *proxy, ILocationSpawner *spawner, ISessionMarker *sessionMarker)
    : mPlayerIndex(playerIndex),
      mControllerIndex(controllerIndex),
      mProxy(proxy),
      mSpawner(spawner),
      mSessionMarker(sessionMarker),
      mLastLocation(rw::math::vpu::GetMatrix44Affine_Identity()),
      mFootForward(Skater::FOOTFORWARD_RIGHT),
      mHasFocus(false),
      mResetPlayer(false),
      mUseLocationSpawner(true),
      mUseSessionMarker(false),
      mHasToldFESessionMarkerCantBeUsed(false),
      mGhostEnabled(false),
      mExtraFramesOfSnow(0),
      mUpdatesUseSessionMarkerHeld(0.0f)
{
    XCORE_ASSERT(proxy);

    Events::Queues::ThreadSafeSinglePortBroadcaster &broadcaster = TheSimulation::Get().GetBroadcaster();

    mTeleportHandle = broadcaster.AddHandler(this, &PlayerUI::ReceiveTeleportMsg, 0);
    mSpawnHandle = broadcaster.AddHandler(this, &PlayerUI::ReceiveSpawnMsg, 0);
    mUnSpawnHandle = broadcaster.AddHandler(this, &PlayerUI::ReceiveUnspawnMsg, 0);
    mSpawnAiHandle = broadcaster.AddHandler(this, &PlayerUI::ReceiveAiSpawnMsg, 0);
    mUnSpawnAiHandle = broadcaster.AddHandler(this, &PlayerUI::ReceiveAiUnspawnMsg, 0);
    mPinHandle = broadcaster.AddHandler(this, &PlayerUI::ReceivePinMsg, 0);
    mRumbleHandle = broadcaster.AddHandler(this, &PlayerUI::ReceiveRumbleMsg, 0);
    mRumbleHandleChannel = broadcaster.AddHandler(this, &PlayerUI::ReceiveRumbleChannelMsg, 0);
    mRumbleHandleState = broadcaster.AddHandler(this, &PlayerUI::ReceiveRumbleStateMsg, 0);
    mRumbleHandleReset = broadcaster.AddHandler(this, &PlayerUI::ReceiveRumbleResetMsg, 0);
    mSetSessionMarkerHandle = broadcaster.AddHandler(this, &PlayerUI::ReceiveSetSessionMarkerMsg, 0);
    mClearSessionMarkerHandle = broadcaster.AddHandler(this, &PlayerUI::ReceiveClearSessionMarkerMsg, 0);
    mSetSpawnStanceHandle = broadcaster.AddHandler(this, &PlayerUI::ReceiveSetSpawnStanceMsg, 0);


    mGhostEnabled = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGhostSystemEnabled();
}

/**
  \brief Sends the controller's input to the simulation, once per update.

  While the player has no focus, the buttons are sent released (with B held while the simulation
  is paused). A gained focus is sent as a command of its own; focus can only be lost while the
  simulation does not run. Also updates the session marker and spawns the player when a reset
  waits for the spawner.
  \param canSimulate  Whether the simulation runs this update.
  \param hasFocus     Whether the player's input counts.
*/
// 0x8309E6E0
#line 130
void PlayerUI::Update(bool canSimulate, bool hasFocus)
{
    if (canSimulate)
    {
        if (hasFocus != mHasFocus)
        {
            mHasFocus = hasFocus;
            if (hasFocus)
            {
                PlayerInputGainFocusData data;
                mProxy->DoCommand(Command(CommandID_GameInput_0 + mPlayerIndex, data));
            }
            else
            {
#line 146
                XCORE_SPAM("PlayerUI: Lost Focus\n");
            }
        }

        if (mSessionMarker != NULL && hasFocus)
        {
            UpdateSessionMarker();
        }

        PlayerInputData inputData;
        SK8App->GetInputManager()->GetRawInputCacheLine(&inputData.mCacheLine, mControllerIndex);

        if (!hasFocus)
        {
            for (int i = 0; i < InputDevices::kMaxButtons; ++i)
            {
                inputData.mCacheLine.Buttons[i] = 0.0f;
            }
            if (ThePauseMan::Instance().IsActive(kPAUSE_FLAG_SIM))
            {
                inputData.mCacheLine.Buttons[kXenonPad_B] = 1.0f;
            }
        }
        SK8_MOD_offboard(Mods::OffBoard::PlayerStickInput(mPlayerIndex, inputData.mCacheLine);)  // MOD(offboard): stick in the skater frame off board
        mProxy->DoCommand(Command(CommandID_GameInput_0 + mPlayerIndex, inputData));

#line 182
        XCORE_ASSERT(mSpawner);
        if (mResetPlayer && mSpawner->IsSpawnerReady())
        {
            ResetPlayer();
            mResetPlayer = false;
        }

        mProxy->Tick();
    }
    else if (!hasFocus)
    {
        if (mHasFocus)
        {
#line 200
            XCORE_SPAM("PlayerUI: Lost Focus\n");
        }

        mHasFocus = false;
    }
}

/**
  \brief The session marker buttons. "Set" puts the marker at the player's respawn position (when
         the rules allow it). "Use", held long enough, teleports the player to the marker (the
         longer the further away); while it is held the boundary snow effect shows the progress,
         and for a few frames after the teleport.
*/
// 0x8309DF68
#line 209
void PlayerUI::UpdateSessionMarker()
{
    XCORE_ASSERT(mSessionMarker != NULL);

    Input::InputSK8 *input = SK8App->GetSimInput(mControllerIndex);
    const Actor *actor = GetLocalActor(mPlayerIndex);

    if (input->getSessionMarkerSetState())
    {
        bool isSet = false;
        if (mSessionMarker->IsSetAllowed() && actor != NULL)
        {
            if (mSessionMarker->SetSessionMarker(SK8_MOD_offboard(::Mods::OffBoard::SessionMarkerTransform(*actor) ? *::Mods::OffBoard::SessionMarkerTransform(*actor) :) actor->CalcRespawnTransform(), actor->GetFootForwardWithFakie(), false))  // MOD(offboard) H48: off board the skater's place
            {
                isSet = true;
                cMsgSetMarker msg(mPlayerIndex);
                TheSimulation::Get().GetBroadcaster().SendMsg(msg);
            }
        }

        TheBackEndStateManager::Instance().OnTrySetSessionMarker(isSet);
    }

    if (input->getSessionMarkerUseState())
    {
        bool notifyFE = false;
        if (!mUseSessionMarker)
        {
            if ((kDebugSessionTeleport || mSessionMarker->IsUseAllowed()) && actor != NULL)
            {
                rw::math::vpu::Matrix44Affine teleportTransform;
                Skater::FootForward footForward;
                if (mSessionMarker->GetSessionMarker(teleportTransform, &footForward))
                {
                    mUpdatesUseSessionMarkerHeld += kUpdateTime;

                    const float distance = rw::math::vpu::Magnitude(GetPhysOutVar(actor->GetPhysOut(), SkateboardReckoning, DeckPosition) - teleportTransform.GetW());
                    if (distance > kMinDistanceForTeleport)
                    {
                        // The hold time grows linearly between the two distances.
                        float holdTime = kMinTimeUseSessionMarkerHeld;
                        const float slope = (kMaxTimeUseSessionMarkerHeld - kMinTimeUseSessionMarkerHeld) / (kMaxDistanceForMaxTimeUseSessionMarkerHeld - kMinDistanceForMinTimeUseSessionMarkerHeld);
                        if (distance > kMinDistanceForMinTimeUseSessionMarkerHeld)
                        {
                            holdTime = kMaxTimeUseSessionMarkerHeld;
                            if (distance < kMaxDistanceForMaxTimeUseSessionMarkerHeld)
                            {
                                holdTime = distance * slope + (kMinTimeUseSessionMarkerHeld - slope * kMinDistanceForMinTimeUseSessionMarkerHeld);
                            }
                        }

                        if (kDebugSessionTeleport || mUpdatesUseSessionMarkerHeld > holdTime)
                        {
                            mUseSessionMarker = true;
                            mExtraFramesOfSnow = 3;
                            notifyFE = true;

                            SK8_MOD_offboard(::Mods::OffBoard::SessionMarkerUsed(*actor, teleportTransform);)  // MOD(offboard) H48: a marker set off board respawns off board
                            SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "Flow::Teleport", 0) Flow::StateMessage_TeleportToPosition(teleportTransform, footForward));

                            cMsgUseMarker msg(mPlayerIndex);
                            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
                        }

                        cMsgOutOfBoundaryAmount msg(xcore::bracket(0.0f, mUpdatesUseSessionMarkerHeld / holdTime, 1.0f));
                        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
                    }
                }
            }
            else if (!mHasToldFESessionMarkerCantBeUsed)
            {
                // The front end hears once per press that the marker cannot be used.
                notifyFE = true;
                mHasToldFESessionMarkerCantBeUsed = true;
            }

            if (notifyFE)
            {
                StateManagerBackEnd &stateManager = TheBackEndStateManager::Instance();
                stateManager.OnTryUseSessionMarker(mUseSessionMarker);
            }
        }
    }
    else
    {
        mUseSessionMarker = false;
        mHasToldFESessionMarkerCantBeUsed = false;
        mUpdatesUseSessionMarkerHeld = 0.0f;
    }

    // Full snow for a few frames after the teleport.
    if (mExtraFramesOfSnow > 0)
    {
        cMsgOutOfBoundaryAmount msg(1.0f);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
        --mExtraFramesOfSnow;
    }
}

/**
  \brief The simulation's cMsgTeleport: teleports the player (a zero translation is ignored),
         makes manuals connectors in an "own the spot" challenge, and leaves the manual camera.
  \param msg  Where to.
*/
// 0x8309B620
#line 336
void PlayerUI::ReceiveTeleportMsg(const cMsgTeleport &msg)
{
    PlayerTeleportData data;
    data.mPlayerIndex = mPlayerIndex;
    data.mFootForward = mFootForward;
    data.mWhere = msg.GetTransform();

    if (data.mWhere.GetW() != rw::math::vpu::GetVector3_Zero())
    {
        mProxy->DoCommand(Command(CommandID_SkaterManager, data));

        if (!BE::MissionBackEndManager::IsMissionInactive() && BE::MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_OwnTheSpot)
        {
            static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS))->SetManualsAreConnectors(mPlayerIndex, true);
        }

        ThePauseMan::Get().Pull(kPAUSE_STATE_MANUALCAM);

        Presentation *presentation = Presentation::Get();
#line 365
        XCORE_ASSERT(presentation);
        cMsgSetManualCamState mancam_msg(0);
        presentation->GetBroadcaster().SendMsg(mancam_msg);
    }
}

/// The simulation's cMsgSpawnPlayer: spawns the player at the spawner's location.
// 0x8309A260
#line 374
void PlayerUI::ReceiveSpawnMsg(const cMsgSpawnPlayer &msg)
{
    XCORE_ASSERT(mSpawner->IsSpawnerReady());

    PlayerSpawnData data;
    XCORE_ASSERT(mSpawner); // shipped as is: checked after the assert above called through it
    data.mWhere = mSpawner->GetSpawnLocation(mPlayerIndex);
    data.mPlayerIndex = mPlayerIndex;
    mProxy->DoCommand(Command(CommandID_SkaterManager, data));
}

/// The simulation's cMsgUnspawnPlayer: removes the player.
// 0x8309A3D8
#line 388
void PlayerUI::ReceiveUnspawnMsg(const cMsgUnspawnPlayer &msg)
{
    PlayerUnSpawnData data;
    data.mPlayerIndex = mPlayerIndex;
    mProxy->DoCommand(Command(CommandID_SkaterManager, data));
}

/// The simulation's cMsgSpawnAi: spawns an AI skater (not in network games).
// 0x8309A468
#line 398
void PlayerUI::ReceiveAiSpawnMsg(const cMsgSpawnAi &msg)
{
    XCORE_ASSERT(Sk8::TheSimulation::Get().IsNetworkGame() == false);

    AiSpawnData data;
    data.mPlayerIndex = msg.GetAiIndex();
    data.mRecipeId = msg.GetRecipeId();
    data.mWhere = msg.GetSpawnMatrix();
    data.mClientType = static_cast<AI::AIClientType>(msg.GetClientType());

    const char *skaterProfileName = msg.GetSkaterProfileName();
#line 410
    XCORE_ASSERT(strlen( skaterProfileName ) < AiSpawnData::mSkaterProfileNameMaxLength);
    strcpy(data.mSkaterProfileName, msg.GetSkaterProfileName());

    mProxy->DoCommand(Command(CommandID_SkaterManager, data));
}

/// The simulation's cMsgUnspawnAi: removes an AI skater.
// 0x8309A630
#line 419
void PlayerUI::ReceiveAiUnspawnMsg(const cMsgUnspawnAi &msg)
{
    AiUnSpawnData data;
    data.mPlayerIndex = msg.GetAiIndex();
    mProxy->DoCommand(Command(CommandID_SkaterManager, data));
}

/// The simulation's cMsgPinPlayer: pins the player in place, or releases it.
// 0x8309A6C0
#line 429
void PlayerUI::ReceivePinMsg(const cMsgPinPlayer &msg)
{
    PlayerPinData data;
    data.mPlayerIndex = mPlayerIndex;
    data.mPin = msg.GetPin();
    mProxy->DoCommand(Command(CommandID_SkaterManager, data));
}

/// The simulation's cMsgRumble: the base rumble of the player's controller (with the ghost on, the
/// ghost's rumble).
// 0x830985E8
#line 440
void PlayerUI::ReceiveRumbleMsg(const cMsgRumble &msg)
{
    if ((mGhostEnabled && msg.GetPlayerId() == PLAYER_GHOST) || (!mGhostEnabled && msg.GetPlayerId() == mPlayerIndex))
    {
        Input::Vibration *vibration = SK8App->GetInputManager()->GetVibration(mControllerIndex);
#line 446
        XCORE_ASSERT_MSG(vibration != NULL, "No Vibration controler for contol index %d.", mControllerIndex);
        vibration->SetBaseRumble(msg.GetLowFrequency(), msg.GetHighFrequency(), msg.GetDecayRate());
    }
}

/// The simulation's cMsgRumbleChannel: a rumble on one channel of the player's controller.
// 0x830986B8
#line 454
void PlayerUI::ReceiveRumbleChannelMsg(const cMsgRumbleChannel &msg)
{
    if ((mGhostEnabled && msg.GetPlayerId() == PLAYER_GHOST) || (!mGhostEnabled && msg.GetPlayerId() == mPlayerIndex))
    {
        Input::Vibration *vibration = SK8App->GetInputManager()->GetVibration(mControllerIndex);
#line 460
        XCORE_ASSERT_MSG(vibration != NULL, "No Vibration controler for contol index %d.", mControllerIndex);
        vibration->SetRumble(msg.GetLowFrequency(), msg.GetHighFrequency(), msg.GetDecayRate(), msg.GetChannel());
    }
}

/// The simulation's cMsgRumbleState: turns the controller's rumble on or off.
// 0x83098790
#line 468
void PlayerUI::ReceiveRumbleStateMsg(const cMsgRumbleState &msg)
{
    Input::Vibration *vibration = SK8App->GetInputManager()->GetVibration(mControllerIndex);
#line 472
    XCORE_ASSERT_MSG(vibration != NULL, "No Vibration controler for contol index %d.", mControllerIndex);
    vibration->SetEnabledState(msg.GetEnabledState());
}

/// The simulation's cMsgRumbleReset: stops the controller's rumble.
// 0x83098858
#line 479
void PlayerUI::ReceiveRumbleResetMsg(const cMsgRumbleReset &msg)
{
    Input::Vibration *vibration = SK8App->GetInputManager()->GetVibration(mControllerIndex);
#line 483
    XCORE_ASSERT_MSG(vibration != NULL, "No Vibration controler for contol index %d.", mControllerIndex);
    vibration->Reset();
}

/// The simulation's cMsgSetSessionMarker: puts the session marker there (forced).
// 0x83099370
#line 490
void PlayerUI::ReceiveSetSessionMarkerMsg(const cMsgSetSessionMarker &msg)
{
    if (mSessionMarker != NULL)
    {
        mSessionMarker->SetSessionMarker(msg.GetTransform(), msg.GetFootForward(), true);
    }
}

/// The simulation's cMsgClearSessionMarker: removes the session marker.
// 0x83098918
#line 500
void PlayerUI::ReceiveClearSessionMarkerMsg(const cMsgClearSessionMarker &msg)
{
    if (mSessionMarker != NULL)
    {
        mSessionMarker->ClearSessionMarker();
    }
}

/// The simulation's cMsgSetSpawnStance: the stance of the next spawn.
// 0x83098948
#line 510
void PlayerUI::ReceiveSetSpawnStanceMsg(const cMsgSetSpawnStance &msg)
{
    mFootForward = msg.GetFootForward();
}

/**
  \brief Asks for the player to be spawned again (on the next Update with the spawner ready): at
         the spawner's location, or where lastPlayerIndex's actor would respawn (the spawner
         when it has none).
  \param useLocationSpawner  Whether to spawn at the spawner's location.
  \param lastPlayerIndex     The player whose respawn position to use otherwise.
*/
// 0x8309A758
#line 517
void PlayerUI::OnReset(bool useLocationSpawner, int lastPlayerIndex)
{
    mUseLocationSpawner = useLocationSpawner;
    mResetPlayer = true;

    if (!useLocationSpawner)
    {
        const Actor *actor = GetLocalActor(lastPlayerIndex);
        if (actor != NULL)
        {
            mLastLocation = actor->GetBreadCrumbSystem()->GetSuggestedRespawnPosition().transform;
        }
        else
        {
            mUseLocationSpawner = true;
        }
    }
}

/// Spawns the player (see OnReset), with its stance, and puts the session marker there when it has
/// none yet.
// 0x8309B890
#line 538
void PlayerUI::ResetPlayer()
{

    XCORE_ASSERT(mSpawner);

    PlayerSpawnData data;
    data.mWhere = mUseLocationSpawner ? mSpawner->GetSpawnLocation(mPlayerIndex) : mLastLocation;
    data.mPlayerIndex = mPlayerIndex;
    mProxy->DoCommand(Command(CommandID_SkaterManager, data));

    mFootForward = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS))->IsPlayerStanceRegular(mPlayerIndex)
        ? Skater::FOOTFORWARD_LEFT : Skater::FOOTFORWARD_RIGHT;

    if (mSessionMarker != NULL && !mSessionMarker->IsSessionMarkerValid() && mSessionMarker->SetSessionMarker(data.mWhere, mFootForward, true))
    {
        cMsgSetMarker msg(mPlayerIndex);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief What the player's commands update: the visuals only when the player is the local
         simulation player with the ghost on (the ghost is simulated), else the simulation.
*/
// 0x8309A820
#line 565
SimulationFlags PlayerUI::GetSubmitFlags() const
{
    if (TheSimulation::Get().GetSkaterManager().GetLocalSimIndex() == mPlayerIndex && TheSimulation::Get().GetSkaterManager().GetGhost() != NULL)
    {
        return FLAG_Visual;
    }

    return FLAG_Simulation;
}

} // namespace Sk8
