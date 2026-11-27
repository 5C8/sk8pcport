// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_GameModeSelect: back-end state of the game mode select screen.

#ifndef BE_BESTATES_MAIN_BESTATE_GAMEMODESELECT_H
#define BE_BESTATES_MAIN_BESTATE_GAMEMODESELECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the game mode select screen (single player, online, party play, tutorial, free
/// skate, media): opens the screen, pops the state on keycode 3 (back), and on a selection sets the game
/// mode of the game back end, then goes on to the profile select (DoProfileSelect starts the memory
/// card flow; AskProfileSelect opens the load-profile popup first).
class BackEndState_GameModeSelect : public BackEndState
{
public:
    /// Entries of the game mode select menu (the menu index OnMenuSelect gets).
    enum eGameModeOptions
    {
        eGameModeOptions_SinglePlayer = 0,
        eGameModeOptions_Online = 1,
        eGameModeOptions_PartyPlay = 2,
        eGameModeOptions_Tutorial = 3,
        eGameModeOptions_FreeSkate = 4,
        eGameModeOptions_Media = 5,
    };

    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

private:
    void DoProfileSelect();

    void AskProfileSelect();

    static void ProfileSelectPopupCallback(int popupid, int index, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_GAMEMODESELECT_H
