// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PartyPlayUI: the player UI of party play, where the human players take turns.

#include "partyplayui.h"

#include "be/be_players.h"
#include "generated/eventsys/messages/cmsgsetplayer.h"
#include "interfaces/icommandproxy.h"
#include "interfaces/ilocationspawner.h"
#include "sim/sim.h"

namespace Sk8 {

/**
  \brief The party play UI: notes the controller of each human player (-1 for the others) and
         starts with the first human player.
  \param proxy    Where the player's commands go.
  \param spawner  Where players spawn.
*/
// 0x8309DC98
#line 19
PartyPlayUI::PartyPlayUI(ICommandProxy *proxy, ILocationSpawner *spawner)
    : PlayerUI(0, 0, proxy, spawner, NULL)
{
    mSetPlayerHandle = TheSimulation::Get().GetBroadcaster().AddHandler(this, &PartyPlayUI::ReceiveSetPlayer, 0);

    int starting = -1;
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

    for (int i = 0; i < MAX_PARTY_PLAYERS; ++i)
    {
        if (players->GetPlayerType(i) == BE::PT_Human)
        {
            mControllers[i] = players->GetPlayerControllerIndex(i);
#line 35
            XCORE_ASSERT(mControllers[i] != -1);

            if (starting == -1)
            {
                starting = i;
            }
        }
        else
        {
            mControllers[i] = -1;
        }
    }
#line 47
    XCORE_ASSERT(starting != -1);
    SetPlayer(starting);
}

/**
  \brief Makes player the current player, on its controller, with its stance.
  \param player  Index of a human player.
*/
// 0x83098958
#line 53
void PartyPlayUI::SetPlayer(int player)
{
    XCORE_SPAM("Party Play: Setting current player to %d on controller %d\n", player, mControllers[player]);
    mPlayerIndex = player;
    mControllerIndex = mControllers[player];
    XCORE_ASSERT(mControllerIndex != -1);
    mFootForward = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS))->IsPlayerStanceRegular(mPlayerIndex)
        ? Skater::FOOTFORWARD_LEFT : Skater::FOOTFORWARD_RIGHT;
}

/// The simulation's cMsgSetPlayer: switches to the player it names.
// 0x83098A30
#line 66
void PartyPlayUI::ReceiveSetPlayer(const cMsgSetPlayer &msg)
{
    SetPlayer(msg.GetPlayerIndex());
}

} // namespace Sk8
