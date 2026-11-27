// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Backpack: the backpack overlay screen.

#include "bestate_backpack.h"

#include "be/be_game.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "net/NetUtil.h"

/// Screen states of the backpack overlay movie, chosen from the game mode.
enum
{
    kBackpackScreen_Default = 0,        ///< Single player and online modes.
    kBackpackScreen_FreeSkate = 1,      ///< Free skate, with or without a profile.
    kBackpackScreen_PartyPlay = 2       ///< Party play and the tutorial.
};

namespace Sk8 {

// 0x838D3350
BackEndState_Backpack::BackEndState_Backpack()
    : mPresenceHandler(NULL)
{
    mBackPackMode = eBackPack_DoNothing;
}

/// Reads the game mode, opens the backpack overlay and sets the network presence to "in backpack".
// 0x838D33A8
void BackEndState_Backpack::OnEnter()
{
    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    mGameMode = gameBackEnd->GetGameMode();

    if (mpBEStateInfo == NULL)
        mBackPackMode = eBackPack_DoNothing;

    OpenScreen(FE::eSk8FEScreenState_BackpackOverlay, NULL);
    // The mode is reset whether or not state info was passed.
    mBackPackMode = eBackPack_DoNothing;

    mPresenceHandler = Net::PushPresence("bestate_backpack");
    if (mPresenceHandler)
        mPresenceHandler->SetPresence(Net::NP_InBackpack);
}

/// Releases the presence handle and closes the overlay.
// 0x838D3498
void BackEndState_Backpack::OnLeave()
{
    mPresenceHandler = NULL;
    CloseScreen(false);
}

/// Shows the overlay's screen state for the current game mode.
// 0x838D34F0
void BackEndState_Backpack::OnLoaded()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    switch (mGameMode)
    {
        case BE::CommonBackEnd::GM_NoProfileFreeSkate:
        case BE::CommonBackEnd::GM_ProfileFreeSkate:
            fe.SetScreenState(mScreenId, kBackpackScreen_FreeSkate);
            break;

        case BE::CommonBackEnd::GM_PartyPlay:
        case BE::CommonBackEnd::GM_Tutorial:
            fe.SetScreenState(mScreenId, kBackpackScreen_PartyPlay);
            break;

        default:
            fe.SetScreenState(mScreenId, kBackpackScreen_Default);
            break;
    }
}

// 0x838D35B0
void BackEndState_Backpack::OnMenuSelect(int menuId, int index, const char *pItemText)
{
}

// 0x838D35C8
void BackEndState_Backpack::OnMenuHilight(int menuId, int index, const char *pItemText)
{
}

/// Previous (back) closes the backpack. Never consumes the input.
// 0x838D35E0
bool BackEndState_Backpack::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptPrevious)
    {
        StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
        be.PopState();
    }

    return false;
}

} // namespace Sk8
