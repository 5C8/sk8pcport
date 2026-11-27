// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::IGameUI: the interface of a local player's or spectator's UI.

#ifndef UI_IGAMEUI_H
#define UI_IGAMEUI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"
#include "ghost/ghost.h"
namespace Sk8 {

/// The UI of one local controller: a player (PlayerUI, PartyPlayUI) or a spectator (SpectatorUI).
/// Update runs once per frame; OnReset asks for the player to be spawned again.
class IGameUI
{
public:
    // 0x83098310
    virtual ~IGameUI()
    {
    }

    virtual int GetControllerIndex() const = 0;

    virtual int GetPlayerIndex() const = 0;

    virtual void Update(bool, bool) = 0;

    virtual void OnReset(bool, int) = 0;

    virtual SimulationFlags GetSubmitFlags() const = 0;
};

} // namespace Sk8

#endif // UI_IGAMEUI_H
