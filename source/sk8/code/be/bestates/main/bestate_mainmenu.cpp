// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MainMenu: the main menu (career, online, free skate, party play, tutorial,
/// media, options, extras; the downloadable demo's reduced menu).

#include "bestate_mainmenu.h"

#include "be/be_eastereggs.h"
#include "be/be_game.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/fe_popup.h"
#include "fe/systemhud.hpp"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

namespace Sk8 {

enum
{
    // Main menu screen state set when a signed-in player arrives with a new profile.
    kMainMenuScreenState_NewProfile = 3
};

enum
{
    // The "yes" button of the confirmation popups.
    kPopupButton_Yes = 1
};

// 0x838B16E0
/**
  \brief Locks the controller port to the player's, opens the main menu screen and notes whether the
         profile is new.
*/
void BackEndState_MainMenu::OnEnter()
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get()
        .GetControllerManager().LockControllerPort();
    OpenScreen(FE::eSk8FEScreenState_MainMenu, NULL);
    mTransitionCompleted = false;
    const BE::ProfileBackEnd *profileBackEnd = static_cast<const BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
    mIsNewProfile = profileBackEnd->IsNewProfile();
    mIsProfileChanging = false;
    mLoadingMedia = false;
}

// 0x838B1770
void BackEndState_MainMenu::OnLeave()
{
    BE::EasterEggsBackEnd *easterEggsBackEnd = static_cast<BE::EasterEggsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS));
    easterEggsBackEnd->DeActivate();
    CloseScreen(false);
}

// 0x838B17C0
void BackEndState_MainMenu::OnIntroDone()
{
    mTransitionCompleted = true;
    BE::EasterEggsBackEnd *easterEggsBackEnd = static_cast<BE::EasterEggsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS));
    easterEggsBackEnd->Activate();
}

// 0x838B1800
/**
  \brief Shows the popup of a newly unlocked easter egg, and once per new profile moves the screen
         to its new profile state when a player is signed in.
*/
void BackEndState_MainMenu::OnUpdate(unsigned int dT)
{
    BE::EasterEggsBackEnd *easterEggsBackEnd = static_cast<BE::EasterEggsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS));
    if (easterEggsBackEnd->IsTimeForUnlockMessage())
    {
        FE::sPopupInfo popupInfo;
        popupInfo.SetDescription(easterEggsBackEnd->GetUnlockMessage());
        popupInfo.SetTitle(easterEggsBackEnd->GetUnlockTitle());
        popupInfo.SetNumOptions(1);
        popupInfo.SetOption(0, "ID_COMMON_OK");
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.OpenPopup(&popupInfo);
    }

    if (mIsNewProfile)
    {
        mIsNewProfile = false;
        if (XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.SetScreenState(mScreenId, kMainMenuScreenState_NewProfile);
        }
    }
}

// 0x838B1900
/**
  \brief Feeds the pad input to the easter egg codes; B asks to change the skater (profile). Not in
         the downloadable demo.
  \return  false: the input is never consumed.
*/
bool BackEndState_MainMenu::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (mLocalInputState == eInputState_Allow && !kbEnableDownloadableDEMO)
    {
        BE::EasterEggsBackEnd *easterEggsBackEnd = static_cast<BE::EasterEggsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS));
        easterEggsBackEnd->QueuePadInput(controller, static_cast<FE::eAptInput>(keycode));
        if (keycode == FE::eAptInput_AptPrevious)
        {
            AllowInput(false);
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.OpenPopup(FE::eSk8FEPopup_ChangeSkaterConfirmation, this, ChangeSkaterPopupCallback);
        }
    }

    return false;
}

// 0x838B19B8
void BackEndState_MainMenu::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    if (mLocalInputState == eInputState_Allow)
    {
        if (kbEnableDownloadableDEMO)
            OnMenuSelectDemo(menuId, index, pItemText);
        else
            OnMenuSelectGame(menuId, index, pItemText);
    }
}

// 0x838B1A38
/**
  \brief Career, online and media need a signed-in player (main menu only, not in the demo).
*/
bool BackEndState_MainMenu::OnMenuGetItemEnabled(int menuId, int index)
{
    if (!XenonSystemHudMonitor::IsCurrentUserSignedIn(false)
        && menuId == 0
        && !kbEnableDownloadableDEMO
        && (index == eMenu_SinglePlayer || index == eMenu_Online || index == eMenu_Media))
    {
        return false;
    }

    return true;
}

// 0x838B1AC8
/**
  \brief Starts what the selected main menu item stands for.
*/
void BackEndState_MainMenu::OnMenuSelectGame(int menuId, int index, const char *pItemText)
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    gameBackEnd->SetInitialLocation();
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    switch (index)
    {
    case eMenu_SinglePlayer:
    {
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_SinglePlayer);
        const BE::ProfileBackEnd *profileBackEnd = static_cast<const BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
        if (profileBackEnd->IsNewProfile())
        {
            // A new career starts where the first tutorial challenge is.
            unsigned __int64 key = Attrib::StringToKey("fp_u2_tutorial01");
            ChallengeRuntime::cActivity *activity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get()
                .GetChallengeSys().GetActivityManager().GetChallenge(key);
            gameBackEnd->SetLocationName(activity->Location().LocationName);
        }
        else
        {
            const char *location = profileBackEnd->GetStartingLocation();
            if (*location != '\0')
                gameBackEnd->SetLocationName(location);
        }

        gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_None);
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.StartGameModule();
        break;
    }
    case eMenu_Online:
    {
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_OnlineFreeSkate);
        Flow::StateMessage_OpenSmartPhone *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OpenSmartPhone();
        phone->mSmartPhoneState = BackEndState_Sidekick::eSidekick_Online;
        SK8App->GetFlowMan().SendMessage(phone);
        break;
    }
    case eMenu_FreeSkate:
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance()
            .SetState(FE::eSk8HUDState_FreeSkateOption, -1);
        break;
    case eMenu_PartyPlay:
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_PartyPlay);
        be.SetState(FE::eSk8HUDState_PartyPlay, -1);
        break;
    case eMenu_Tutorial:
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe.OpenPopup(FE::eSk8FEPopup_TutorialConfirmation, this, TutorialCallback);
        break;
    }
    case eMenu_Media:
    {
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_ProfileFreeSkate);
        Flow::StateMessage_OpenSmartPhone *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OpenSmartPhone();
        phone->mSmartPhoneState = BackEndState_Sidekick::eSidekick_Media;
        SK8App->GetFlowMan().SendMessage(phone);
        break;
    }
    case eMenu_Extras:
        be.SetState(FE::eSk8HUDState_ExtrasMenu, -1);
        break;
    case eMenu_Opttions:
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance()
            .SetState(FE::eSk8HUDState_MainMenuOptions, -1);
        break;
    }
}

// 0x838B1E28
/**
  \brief The downloadable demo's menu: play, or exit the demo after a confirmation.
*/
void BackEndState_MainMenu::OnMenuSelectDemo(int menuId, int index, const char *pItemText)
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    gameBackEnd->SetInitialLocation();
    switch (index)
    {
    case eMenu_DEMOSinglePlayer:
    {
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_SinglePlayer);
        BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
        profileBackEnd->ClearNewProfileFlag();
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.StartGameModule();
        break;
    }
    case eMenu_DEMOExitDemo:
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.OpenPopup(FE::eSk8FEPopup_ExitDemoConfirmation, QuitPopupCallback);
        break;
    }
    }
}

// 0x838B1EF8
void BackEndState_MainMenu::ChangingProfile()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mPopupId = fe.OpenPopup(FE::eSk8FEPopup_MemoryCard_ChangingProfile);
    mIsProfileChanging = true;
}

// 0x838B1F48
/**
  \brief A new profile was loaded: closes the changing profile popup (unless media files are still
         loading) and tells the progression manager and the easter eggs.
*/
void BackEndState_MainMenu::ProfileChanged()
{
    if (mPopupId != -1 && !mLoadingMedia)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.ClosePopup(mPopupId);
        mPopupId = -1;
    }

    mIsNewProfile = true;
    mIsProfileChanging = false;
    if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::IsValid() == true)
        SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().ProfileChanged();

    BE::EasterEggsBackEnd *easterEggsBackEnd = static_cast<BE::EasterEggsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS));
    if (easterEggsBackEnd != NULL)
        easterEggsBackEnd->ProfileChanged();
}

// 0x838B2008
void BackEndState_MainMenu::QuitPopupCallback(int popupid, int index, void *pObject)
{
    switch (index)
    {
    case kPopupButton_Yes:
        SK8App->RebootTitle(NULL);
        break;
    }
}

// 0x838B2060
/**
  \brief Change skater confirmation: yes asks the flow to change the profile and blocks the menu
         while it changes.
*/
void BackEndState_MainMenu::ChangeSkaterPopupCallback(int popupid, int index, void *pObject)
{
    switch (index)
    {
    case kPopupButton_Yes:
    {
        Flow::StateMessage *msg = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_ChangeSkaterProfile();
        SK8App->GetFlowMan().SendMessage(msg);
        BackEndState_MainMenu *me = static_cast<BackEndState_MainMenu *>(pObject);
        me->BlockInput();
        me->ChangingProfile();
        break;
    }
    }
}

// 0x838B2140
/**
  \brief Tutorial confirmation: yes starts the tutorial from its first challenge.
*/
void BackEndState_MainMenu::TutorialCallback(int popupid, int index, void *pObject)
{
    switch (index)
    {
    case kPopupButton_Yes:
    {
        BackEndState_MainMenu *me = static_cast<BackEndState_MainMenu *>(pObject);
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_Tutorial);
        BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
        profileBackEnd->ClearTutorialProgression();
        me->SetTutorialChallenge();
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.StartGameModule();
        break;
    }
    }
}

// 0x838B21D8
/**
  \brief Puts the game's start location at the first tutorial challenge.
*/
void BackEndState_MainMenu::SetTutorialChallenge()
{
    unsigned __int64 key = Attrib::StringToKey("fp_u2_tutorial01");
    ChallengeRuntime::cActivity *activity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get()
        .GetChallengeSys().GetActivityManager().GetChallenge(key);
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    gameBackEnd->SetLocationName(activity->Location().LocationName);
}

// 0x838B2268
void BackEndState_MainMenu::UnblockInput()
{
    mLocalInputState = eInputState_Allow;
    if (mPopupId != -1)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.ClosePopup(mPopupId);
        mPopupId = -1;
    }

    mLoadingMedia = false;
}

// 0x838B22D8
void BackEndState_MainMenu::LoadingMediaFiles()
{
    mLoadingMedia = true;
    if (mPopupId == -1)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        mPopupId = fe.OpenPopup(FE::eSk8FEPopup_MemoryCard_ChangingProfile);
    }
}

} // namespace Sk8
