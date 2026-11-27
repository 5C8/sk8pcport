// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SpectatorUI: the UI of a spectator of an online game: follows one of the human players with
/// the camera, switching with the spectator next/previous buttons.

#include "spectatorui.h"

#include "be/be_players.h"
#include "generated/eventsys/messages/cmsgallowobservercam.h"
#include "generated/eventsys/messages/cmsgsetmanualcamstate.h"
#include "input/inputsk8.h"
#include "main/sk8appman.h"
#include "net/net.h"
#include "net/netoutputevent.h"
#include "presentation/presentation.h"
#include "sim/sim.h"

namespace {

/// Player slots the spectator cycles through (0 to 5).
enum { kNumPlayerSlots = 6 };

/// Whether the simulation has a skater for playerId.
// 0x8309A950
#line 38
bool IsPlayerValid(int playerId)
{
    return Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerId) != NULL;
}

} // namespace

namespace Sk8 {

/**
  \brief A spectator on a controller, following defaultPlayerIndex (the next valid player when it
         has no skater); listens for players leaving and lets the presentation use the observer
         camera.
  \param controllerIndex     The spectator's controller.
  \param defaultPlayerIndex  The player to follow first.
*/
// 0x8309D9E8
#line 46
SpectatorUI::SpectatorUI(int controllerIndex, int defaultPlayerIndex)
    : mControllerIndex(controllerIndex),
      mSpectatingPlayer(defaultPlayerIndex),
      mInput(SK8App->GetSimInput(controllerIndex)),
      mDebugString("Spectator Cam:")
{
    SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().RegisterListener(this);

    XCORE_ASSERT(mInput);

    if (!IsPlayerValid(mSpectatingPlayer))
    {
        FollowNext();
    }

    cMsgAllowObserverCam msg(true);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}

/// Stops listening to the network and takes the observer camera away again.
// 0x8309BAC8
#line 67
SpectatorUI::~SpectatorUI()
{
    SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().UnregisterListener(this);

    cMsgAllowObserverCam msg(false);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}

/**
  \brief Follows the next player when the followed one has no skater (or there is none), or when
         "spectator next" is pressed; the previous one on "spectator previous". Without focus
         only an invalid player is replaced.
  \param canSimulate  Unused.
  \param hasFocus     Whether the spectator's input counts.
*/
// 0x8309DB78
#line 79
void SpectatorUI::Update(bool canSimulate, bool hasFocus)
{
    if (!hasFocus)
    {
        if (!IsPlayerValid(mSpectatingPlayer))
        {
            FollowNext();
        }
    }
    else if (mSpectatingPlayer == -1 || !IsPlayerValid(mSpectatingPlayer) || mInput->getSpectatorNextState())
    {
        FollowNext();
    }
    else if (mInput->getSpectatorPrevState())
    {
        FollowPrev();
    }
}

/// Follows the next human player that has a skater, after the followed one (no change when none).
// 0x8309C380
#line 124
void SpectatorUI::FollowNext()
{
    const BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

    for (int i = 1; i < kNumPlayerSlots; ++i)
    {
        const int player = (mSpectatingPlayer + i) % kNumPlayerSlots;
        if (players->GetPlayerType(player) == BE::PT_Human && IsPlayerValid(player))
        {
            mSpectatingPlayer = player;
            OnCamChange();
            return;
        }
    }
}

/// Follows the previous human player that has a skater, before the followed one (no change when
/// none).
// 0x8309C448
#line 143
void SpectatorUI::FollowPrev()
{
    const BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

    for (int i = 1; i < kNumPlayerSlots; ++i)
    {
        int player = (mSpectatingPlayer - i) % kNumPlayerSlots;
        if (player < 0)
        {
            player += kNumPlayerSlots;
        }

        if (players->GetPlayerType(player) == BE::PT_Human && IsPlayerValid(player))
        {
            mSpectatingPlayer = player;
            OnCamChange();
            return;
        }
    }
}

/// Follows no player: the free camera.
// 0x8309C520
#line 167
void SpectatorUI::FreeCam()
{
    mSpectatingPlayer = -1;
    OnCamChange();
}

/// Makes the followed player the local one, names it in the debug string and switches the manual
/// camera on (free camera) or off (following a player).
// 0x8309BC38
#line 175
void SpectatorUI::OnCamChange()
{
    TheSimulation::Get().GetSkaterManager().SetLocalIndex(mSpectatingPlayer);

    if (mSpectatingPlayer == -1)
    {
        mDebugString.SetValue("Free Cam");
        cMsgSetManualCamState msg(1);
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
    else
    {
        char buffer[256];
        rw::core::stdc::Snprintf(buffer, sizeof(buffer), "Player %d", mSpectatingPlayer);
        mDebugString.SetValue(buffer);
        cMsgSetManualCamState msg(0);
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}

/// A network event: when the followed player leaves the game, follows the next one.
// 0x8309C530
#line 198
void SpectatorUI::OnEvent(const Net::OutputEvent &event)
{
    if (event.mType == Net::OE_PlayerLeave
        && static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS))->GetActivePlayerIndexByPeerID(static_cast<const Net::OutputEvent_PlayerLeave &>(event).mPlayer.userId) == mSpectatingPlayer)
    {
        FollowNext();
    }
}

} // namespace Sk8
