// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PartyPlayUI: the player UI of party play, where several human players share the screen in turns.

#ifndef UI_PARTYPLAYUI_H
#define UI_PARTYPLAYUI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "playerui.h"
#include "generated/eventsys/messages/cmsgsetplayer.h"

namespace Sk8 {

class ICommandProxy;
class ILocationSpawner;

} // namespace Sk8

class cMsgSetPlayer;

namespace Sk8 {

/// PlayerUI of party play: keeps the controller of each of the four players (-1 for non-human players) and
/// switches the current player and controller, starting with the first human player and on every cMsgSetPlayer
/// message of the simulation's broadcaster.
class PartyPlayUI : public PlayerUI
{
    int mControllers[4];
    Hermes::SmartHandle mSetPlayerHandle;

public:
    PartyPlayUI(ICommandProxy *proxy, ILocationSpawner *spawner);

private:
    void SetPlayer(int player);

    void ReceiveSetPlayer(const cMsgSetPlayer &msg);
};

} // namespace Sk8

#endif // UI_PARTYPLAYUI_H
