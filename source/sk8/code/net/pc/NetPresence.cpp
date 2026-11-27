// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::PresenceManager (PC twin of net/xbox2/NetPresence.cpp). The Xbox 360 version queues every user's rich
/// presence (presence, game mode, district contexts) for a thread that sets them with XUserSetContext; Xbox LIVE
/// rich presence does not exist on PC, so no thread is started and SetPresence only logs. IsUserActive is the
/// platform-neutral rule of the Xbox version. The class is declared by net/xbox2/netpresence.h.

#include "net/xbox2/netpresence.h"

#include "be/be_game.h"
#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"

#include <xtl.h>

namespace Sk8 {
namespace Net {

typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;

/// Players of the players back end.
enum { kMaxPlayers = 7 };

/**
  \brief Whether a user plays: the one on the locked controller, a human player's, or (in party play
         before a controller is locked) anyone.
  \param userIndex  The user (controller) index.
*/
bool IsUserActive(int userIndex)
{
    if (userIndex == TheFrontEndManager::Get().GetControllerManager().GetLockedControllerPort())
        return true;

    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    for (int i = 0; i < kMaxPlayers; ++i)
    {
        if (players->GetPlayerType(i) == BE::PT_Human && players->GetPlayerControllerIndex(i) == userIndex)
            return true;
    }

    // In party play, before a controller is locked, every user plays.
    if (!TheBackEndStateManager::Instance().IsStackEmpty() && TheBackEndStateManager::Instance().GetState() == FE::eSk8HUDState_PartyPlay
        && TheFrontEndManager::Get().GetControllerManager().GetLockedControllerPort() < 0)
        return true;

    return false;
}

/**
  \brief No presence thread on PC (there is no rich presence service to update).
  \param broadcaster  The messenger events' broadcaster.
*/
PresenceManager::PresenceManager(IEventBroadcaster *broadcaster)
    : DefMessengerListener(broadcaster)
{
    mEvent = NULL;
}

/**
  \brief The rich presence of the local users: nothing to publish on PC.
*/
void PresenceManager::SetPresence(const NetPresence presence, const PresenceDistrict district)
{
    XCORE_SPAM("[Presence] PC: no rich presence (presence %d, district %d)\n", presence, district);
}

/**
  \brief The presence of other users is not read (as on the Xbox 360).
  \param user  The user.
  \param data  Its rich presence text is cleared.
*/
void PresenceManager::GetPresence(Fesl::PlasmaUser *user, NetUserData &data)
{
    data.richPresence[0] = '\0';
}

} // namespace Net
} // namespace Sk8
