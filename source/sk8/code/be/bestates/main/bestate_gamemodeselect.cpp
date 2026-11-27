// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_GameModeSelect: the game mode select screen; sets the game mode, then goes on to
/// the profile select (memory card flow).

#include "bestate_gamemodeselect.h"

#include "be/be_game.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

namespace Sk8 {

enum
{
    // The "yes" (load a profile) button of the load-profile popup.
    kGameModeLoadProfilePopup_Yes = 1
};

// 0x838B2780
void BackEndState_GameModeSelect::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_GameModeSelect, NULL);
}

// 0x838B27C0
void BackEndState_GameModeSelect::OnLeave()
{
    CloseScreen(false);
}

// 0x838B2800
/**
  \brief Back pops this state.
  \return  false: the input is never consumed.
*/
bool BackEndState_GameModeSelect::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptPrevious)
    {
        StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
        be.PopState();
    }

    return false;
}

// 0x838B2850
/**
  \brief Starts the memory card flow that loads every save header of the active profile.
*/
void BackEndState_GameModeSelect::DoProfileSelect()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_Memcard_Start_Flow();
    msg->mEntryState = EA::Memcard::MEMCARD_LOAD_ALL_HEADERS;
    msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
    manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
}

// 0x838B2930
/**
  \brief Asks whether to load a profile first (ProfileSelectPopupCallback gets the answer).
*/
void BackEndState_GameModeSelect::AskProfileSelect()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.OpenPopup(FE::eSk8FEPopup_GameModeLoadProfile, this, BackEndState_GameModeSelect::ProfileSelectPopupCallback);
}

// 0x838B2978
/**
  \brief Sets the game mode of the selected entry, then selects the profile (directly, or after
         asking for party play, tutorial and free skate).
  \param index  The selected entry (eGameModeOptions).
*/
void BackEndState_GameModeSelect::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

    switch (index)
    {
    case eGameModeOptions_Online:
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_OnlineFreeSkate);
        DoProfileSelect();
        break;

    case eGameModeOptions_PartyPlay:
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_PartyPlay);
        AskProfileSelect();
        break;

    // Two cases with the same body (the binary keeps both blocks).
    case eGameModeOptions_FreeSkate:
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_NoProfileFreeSkate);
        AskProfileSelect();
        break;

    case eGameModeOptions_Tutorial:
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_NoProfileFreeSkate);
        AskProfileSelect();
        break;

    case eGameModeOptions_Media:
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_ProfileFreeSkate);
        DoProfileSelect();
        break;

    default: // eGameModeOptions_SinglePlayer
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_SinglePlayer);
        DoProfileSelect();
        break;
    }
}

// 0x838B2AA8
/**
  \brief Load-profile popup answer: yes selects the profile; otherwise party play goes to its HUD
         state and the other modes start the game without a profile.
  \param index    The chosen popup button.
  \param pObject  The BackEndState_GameModeSelect that opened the popup.
*/
void BackEndState_GameModeSelect::ProfileSelectPopupCallback(int popupid, int index, void *pObject)
{
    switch (index)
    {
    default:
        {
            BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
            if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_PartyPlay)
            {
                StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
                be.PushState(FE::eSk8HUDState_PartyPlay);
            }
            else
            {
                FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
                fe.StartGameModule();
            }
        }
        break;

    case kGameModeLoadProfilePopup_Yes:
        {
            BackEndState_GameModeSelect *me = static_cast<BackEndState_GameModeSelect *>(pObject);
            me->DoProfileSelect();
        }
        break;
    }
}

} // namespace Sk8
