// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Cheats: the cheats menu (cheat categories, cheat lists, pro skater cheats).

#include "bestate_cheats.h"

#include "be/be_game.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgcheatstate.h"
#include "generated/eventsys/messages/cmsgflushdefaultskaterpres.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "net/NetUtil.h"

namespace Sk8 {

enum
{
    // Buttons of the eSk8FEPopup_EnableCheatConfirmation popup.
    kCheatWarningButton_Enable = 1
};

BackEndState_Cheats::tMenuItem BackEndState_Cheats::mMenuItems[8] =
{
    { BackEndState_Cheats::eCheatsMenu_Start, BE::CheatsBackEnd::eCheatsCategory_Total, NULL, NULL, NULL },
    { BackEndState_Cheats::eCheatsMenu_ProSkaters, BE::CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEATS_MENU_PRO", "ID_CHEATS_MENU_PRO_TITLE", "ID_CHEATS_MENU_PRO_DESC" },
    { BackEndState_Cheats::eCheatsMenu_Characters, BE::CheatsBackEnd::eCheatsCategory_Character, "ID_CHEATS_MENU_CHARACTERS", "ID_CHEATS_MENU_CHARACTERS_TITLE", "ID_CHEATS_MENU_CHARACTERS_DESC" },
    { BackEndState_Cheats::eCheatsMenu_World, BE::CheatsBackEnd::eCheatsCategory_World, "ID_CHEATS_MENU_WORLD", "ID_CHEATS_MENU_WORLD_TITLE", "ID_CHEATS_MENU_WORLD_DESC" },
    { BackEndState_Cheats::eCheatsMenu_Audio, BE::CheatsBackEnd::eCheatsCategory_Audio, "ID_CHEATS_MENU_AUDIO", "ID_CHEATS_MENU_AUDIO_TITLE", "ID_CHEATS_MENU_AUDIO_DESC" },
    { BackEndState_Cheats::eCheatsMenu_Skating, BE::CheatsBackEnd::eCheatsCategory_Skating, "ID_CHEATS_MENU_SKATING", "ID_CHEATS_MENU_SKATING_TITLE", "ID_CHEATS_MENU_SKATING_DESC" },
    { BackEndState_Cheats::eCheatsMenu_Cameras, BE::CheatsBackEnd::eCheatsCategory_Camera, "ID_CHEATS_MENU_CAMERAS", "ID_CHEATS_MENU_CAMERAS_TITLE", "ID_CHEATS_MENU_CAMERAS_DESC" },
    { BackEndState_Cheats::eCheatsMenu_GamePlay, BE::CheatsBackEnd::eCheatsCategory_GamePlay, "ID_CHEATS_MENU_GAMEPLAY", "ID_CHEATS_MENU_GAMEPLAY_TITLE", "ID_CHEATS_MENU_GAMEPLAY_DESC" }
};

// 0x838BBAA0
/**
  \brief Formats the unlocked-cheats total and the "unlocked of total" line of every category,
         opens the cheats screen and sets the in-pause-menu presence.
*/
void BackEndState_Cheats::OnEnter()
{
    const BE::CheatsBackEnd *cheatsBackEnd = (const BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
    unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_CHEAT_UNLOCKED_TOTAL");
    EA::Localizer::LocalizerManager::FormatString(mCheatsUnlock, testHash, cheatsBackEnd->GetUnlockCount(), BE::CheatsBackEnd::eCheatItem_Total);

    for (int i = eCheatsMenu_ProSkaters; i < eCheatsMenu_Total; ++i)
    {
        testHash = EA::Localizer::LocalizerManager::StringHash(mMenuItems[i].mTextID);
        EA::Localizer::LocalizerManager::FormatString(mCheatsCategories[i], testHash,
                                                      cheatsBackEnd->GetUnlockCount(mMenuItems[i].mCategory),
                                                      cheatsBackEnd->GetItemCount(mMenuItems[i].mCategory));
    }

    OpenScreen(FE::eSk8FEScreenState_CheatsScreenOverlay, NULL);
    mPresenceHandler = Net::PushPresence("bestate_cheats");

    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(Net::NP_InPauseMenu);
    }
}

// 0x838BBC40
void BackEndState_Cheats::OnLoaded()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, mMenu);
}

// 0x838BBC80
void BackEndState_Cheats::OnLeave()
{
    mPresenceHandler = NULL;
    CloseScreen(false);
}

// 0x838BBCD8
/**
  \brief Back goes from a category page to the start page; on the start page it applies the
         pro skater cheats, broadcasts the cheat state and leaves the menu.
  \return Always false.
*/
bool BackEndState_Cheats::ReceiveInput(int screenid, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptPrevious)
    {
        if (mMenu == eCheatsMenu_Start)
        {
            UpdateProSkater();
            const BE::CheatsBackEnd *cheatsBackEnd = (const BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
            cMsgCheatState msg(cheatsBackEnd->AreThereCheatsActivated());
            SK8App->GetPresThreadBroadcaster().SendMsg(msg);
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
        }
        else
        {
            mMenu = eCheatsMenu_Start;
            SetupEnumerator();
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            fe.SetScreenState(mScreenId, mMenu);
        }
    }

    return false;
}

// 0x838BBDB8
/**
  \brief On the start page opens the selected category's page; on a category page toggles the
         selected cheat. Activating the first cheat asks for confirmation first.
*/
void BackEndState_Cheats::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    mIndex = index;
    if (mMenu == eCheatsMenu_Start)
    {
        mMenu = (eCheatsMenu)(mFirstItem + mIndex);
        SetupEnumerator();
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe.SetScreenState(mScreenId, mMenu);
    }
    else
    {
        BE::CheatsBackEnd *cheatsBackEnd = (BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
        if (cheatsBackEnd->IsCheatActivated((BE::CheatsBackEnd::eCheatItem)(mFirstItem + mIndex)))
        {
            cheatsBackEnd->DeactivateCheat((BE::CheatsBackEnd::eCheatItem)(mFirstItem + mIndex));
        }
        else if (!cheatsBackEnd->AreThereCheatsActivated())
        {
            // No cheat is on yet: warn first (CheatWarningPopupCallback activates it).
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
            fe.OpenPopup(FE::eSk8FEPopup_EnableCheatConfirmation, this, CheatWarningPopupCallback);
        }
        else
        {
            cheatsBackEnd->ActivateCheat((BE::CheatsBackEnd::eCheatItem)(mFirstItem + mIndex));
        }
    }
}

// 0x838BBEF8
/// Start page items are always enabled; a cheat only once it is unlocked.
bool BackEndState_Cheats::OnMenuGetItemEnabled(int menuId, int index)
{
    if (mMenu == eCheatsMenu_Start)
    {
        return true;
    }
    else
    {
        const BE::CheatsBackEnd *cheatsBackEnd = (const BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
        BE::CheatsBackEnd::tCheatInfo *info = cheatsBackEnd->GetCheat((BE::CheatsBackEnd::eCheatItem)(mFirstItem + index));
        return info->mUnlocked;
    }
}

// 0x838BBF70
bool BackEndState_Cheats::OnMenuGetItemCheckBoxEnabled(int menuId, int index)
{
    if (mMenu == eCheatsMenu_Start)
    {
        return false;
    }
    else
    {
        return true;
    }
}

// 0x838BBFA0
/// A cheat's check box shows whether it is on; the start page has none.
bool BackEndState_Cheats::OnMenuGetItemCheckBoxState(int menuId, int index)
{
    if (mMenu == eCheatsMenu_Start)
    {
        return false;
    }
    else
    {
        const BE::CheatsBackEnd *cheatsBackEnd = (const BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
        BE::CheatsBackEnd::tCheatInfo *info = cheatsBackEnd->GetCheat((BE::CheatsBackEnd::eCheatItem)(mFirstItem + index));
        return info->mActivated;
    }
}

// 0x838BC018
bool BackEndState_Cheats::OnMenuRefresh(int menuId)
{
    if (mMenu == eCheatsMenu_Start)
    {
        return false;
    }
    else
    {
        return true;
    }
}

// 0x838BC048
/**
  \brief Sets the item range of the current page: the categories (mMenuItems 1 to 7) on the start
         page, else the category's cheats.
*/
void BackEndState_Cheats::SetupEnumerator()
{
    if (mMenu == eCheatsMenu_Start)
    {
        mItemCount = eCheatsMenu_Total - 1;
        mFirstItem = eCheatsMenu_ProSkaters;
    }
    else
    {
        const BE::CheatsBackEnd *cheatsBackEnd = (const BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
        mItemCount = cheatsBackEnd->GetItemCount(mMenuItems[mMenu].mCategory);
        mFirstItem = cheatsBackEnd->GetFirstItem(mMenuItems[mMenu].mCategory);
    }
}

// 0x838BC0F8
const char *BackEndState_Cheats::GetCheatDescText(int index) const
{
    if (mMenu == eCheatsMenu_Start)
    {
        return mMenuItems[index + 1].mDescID;
    }
    else
    {
        const BE::CheatsBackEnd *cheatsBackEnd = (const BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
        BE::CheatsBackEnd::tCheatInfo *info = cheatsBackEnd->GetCheat((BE::CheatsBackEnd::eCheatItem)(mFirstItem + index));
        return info->mDescID;
    }
}

// 0x838BC180
const char *BackEndState_Cheats::GetCheatDescTitleText(int index) const
{
    if (mMenu == eCheatsMenu_Start)
    {
        return mMenuItems[index + 1].mDescTitleID;
    }
    else
    {
        // A cheat has no description title of its own: its description is returned.
        const BE::CheatsBackEnd *cheatsBackEnd = (const BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
        BE::CheatsBackEnd::tCheatInfo *info = cheatsBackEnd->GetCheat((BE::CheatsBackEnd::eCheatItem)(mFirstItem + index));
        return info->mDescID;
    }
}

// 0x838BC208
/// The category line on the start page; a cheat's name once unlocked (when it has one), else its
/// locked text.
const char *BackEndState_Cheats::GetCheatItemText(int index) const
{
    if (mMenu == eCheatsMenu_Start)
    {
        return mCheatsCategories[mFirstItem + index];
    }
    else
    {
        const BE::CheatsBackEnd *cheatsBackEnd = (const BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
        BE::CheatsBackEnd::tCheatInfo *info = cheatsBackEnd->GetCheat((BE::CheatsBackEnd::eCheatItem)(mFirstItem + index));
        if (info->mUnlocked && info->mUnlockID != NULL)
            return info->mUnlockID;
        else
            return info->mLockID;
    }
}

// 0x838BC2C8
/**
  \brief When a pro skater cheat is on, flushes the default skater presentation and reloads the
         player character as the first active pro skater's marquee recipe.
*/
void BackEndState_Cheats::UpdateProSkater()
{
    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    const BE::CheatsBackEnd *cheatsBackEnd = (const BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
    bool isProSkaterUnlocked = false;
    BE::CheatsBackEnd::eCheatItem proSkater = BE::CheatsBackEnd::eCheatItem_ProSkater01;

    for (BE::CheatsBackEnd::eCheatItem i = BE::CheatsBackEnd::eCheatItem_ProSkater01; i <= BE::CheatsBackEnd::eCheatItem_ProSkater19;
         i = (BE::CheatsBackEnd::eCheatItem)(i + 1))
    {
        if (cheatsBackEnd->IsCheatActivated(i))
        {
            isProSkaterUnlocked = true;
            proSkater = i;
            break;
        }
    }

    if (isProSkaterUnlocked)
    {
        cMsgFlushDefaultSkaterPres msgFlushSkaterPres;
        SK8App->GetPresThreadBroadcaster().SendMsg(msgFlushSkaterPres);
        gameBackEnd->UnloadCharacter();
        switch (proSkater)
        {
            case BE::CheatsBackEnd::eCheatItem_ProSkater01:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_alex_chalmers);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater02:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_ali_boulala);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater03:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_chris_cole);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater04:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_chris_haslam);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater05:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_colin_mckay);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater06:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_danny_way);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater07:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_dennis_busenitz);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater08:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_jason_dill);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater09:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_jerry_hsu);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater10:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_john_rattray);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater11:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_mark_gonzales);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater12:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_mike_carroll);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater13:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_pat_duffy);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater14:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_paul_rodriguez);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater15:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_pj_ladd);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater16:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_rhyan_gallant);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater17:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_rob_dyrdek);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater18:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_ryan_smith);
                break;
            case BE::CheatsBackEnd::eCheatItem_ProSkater19:
                gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_terry_kennedy);
                break;
            default:
                break;
        }

        gameBackEnd->LoadCharacter();
    }
}

// 0x838BC5B0
/// eSk8FEPopup_EnableCheatConfirmation: "enable" turns on the cheat selected in OnMenuSelect.
void BackEndState_Cheats::CheatWarningPopupCallback(int popupid, int index, void *pObject)
{
    BackEndState_Cheats *me = (BackEndState_Cheats *)pObject;
    switch (index)
    {
        case kCheatWarningButton_Enable:
        {
            BE::CheatsBackEnd *cheatsBackEnd = (BE::CheatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS);
            cheatsBackEnd->ActivateCheat((BE::CheatsBackEnd::eCheatItem)(me->mFirstItem + me->mIndex));
            break;
        }
    }
}

} // namespace Sk8
