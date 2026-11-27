// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMainMenu: the flow state of the main front end: loads the front end (and the game module behind
/// it), runs the skater profile prompts (create, load, delete) with their memory card flows, the online
/// sign in and the main menu screens, and unloads the game when the downloadable demo ends.

#include "statemainmenu.h"

#include "stategameunload.h"
#include "StateOnlineSignIn.h"

#include "be/be_fe.h"
#include "be/be_game.h"
#include "be/be_online.h"
#include "be/be_profile.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/sk8memcardinterface.hpp"
#include "be/bestates/main/bestate_bootflow.h"
#include "be/bestates/main/bestate_mainmenu.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "be/bestates/virtualkeyboard/bestate_virtualkeyboard.h"
#include "be/cac/be_cac.h"
#include "fe/fe.h"
#include "fe/fe_popup.h"
#include "fe/systemhud.hpp"
#include "Localizer/localizer.hpp"
#include "main/flow/FlowFactory.h"
#include "main/modules/bootflowmodule.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "net/NetUtil.h"
#include "net/xbox2/netutil.h"
#include "rw/core/stdc/string.h"

#include <string.h>

namespace {

/// Console variable FE / kbFESilentSignIn: the main menu's online sign in is silent.
#line 51
cVarBoolRef kbFESilentSignIn("FE", "kbFESilentSignIn", "Silently sign in", false, NULL);

/// Localized string of the delete prompt's last option (back to the profile list).
enum { kLocIdProfileDeleteBack = 0x9985FC79 };

/// The profile popups list at most six profiles (the popup has room for seven options).
static const int MAX_NUM_PROFILE_DISPLAYED = 6;

} // namespace

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization.
#line 58
static StateRegObject sRegStateMainMenu(STATE_MainFE, CreateHelper<StateMainMenu>);

/**
  \brief Makes the main menu state with no pending profile or sign in request.
  \param manager  The flow manager.
*/
// 0x82C35378
#line 69
StateMainMenu::StateMainMenu(Manager *manager)
    : StateOnlineBase(manager), mChangeProfile(false), mListSkateProfile(false), mDoSignin(false), mInFEState(false),
      mSignInFailedCallback(false), mSkipMemcard(false), mExitDemo(false)
{
}

/**
  \brief The main menu is entered through DoEnterMainFE only, never by a message.
  \param msg  The message.
  \return     False.
*/
// 0x82C20A48
#line 79
bool StateMainMenu::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/**
  \brief Handles the front end's requests and the results of the memory card flows the profile prompts
         start: each sets the request flag the current state function acts on, or starts the next flow.
  \param msg  The message.
  \return     FR_Filtered for those messages, else FR_NotFiltered.
*/
// 0x82C79448
#line 85
FilterResult StateMainMenu::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_ExitDemo:
#line 91
            mExitDemo = true;
            return FR_Filtered;

        case MESSAGE_ChallengeLeaveGame:
            // Nothing to leave in the front end.
            return FR_Filtered;

        case MESSAGE_ChangeSkaterProfile:
#line 109
            mChangeProfile = true;
            return FR_Filtered;

        case MESSAGE_Memcard_Operation_Complete:
        {
            const StateMessage_Memcard_Operation_Complete *complete = static_cast<const StateMessage_Memcard_Operation_Complete *>(msg.get());
#line 130
            StatePrintHelper(this).Print("-->MESSAGE_Memcard_Operation_Complete type:%d\n", complete->mFlowType);
            switch (complete->mFlowType)
            {
                case EA::Memcard::MEMCARD_LOAD_ALL_HEADERS:
                    // The profiles were listed: prompt for one.
#line 135
                    mListSkateProfile = true;
                    return FR_Filtered;

                case EA::Memcard::MEMCARD_LOAD_ALL_MEDIA_THUMB_CONVERSION:
                {
                    // The media thumbnails were converted: list the profile's replays next.
#line 141
                    Manager &flowMan = SK8App->GetFlowMan();
                    StateMessage_Memcard_Start_Flow *startFlow = new (kMemCategory_BE, "FlowMessage", 1) StateMessage_Memcard_Start_Flow();
                    startFlow->mEntryState = EA::Memcard::MEMCARD_LOAD_ALL_REPLAY_HEADERS;
                    startFlow->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveReplay();

                    eastl::string filename(static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->GetProfileName());
                    filename.append(EA::Memcard::MemcardManager::GetFilterForAllEntries());
                    startFlow->mMemcardFile->InitFilename(filename.c_str());
                    flowMan.SendMessage(startFlow);
#line 155
                    return FR_Filtered;
                }

                case EA::Memcard::MEMCARD_NEWSKATER_SAVE:
                    // A new skater starts with the tutorial skater's look, then signs in.
#line 177
                    static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->SetCharacter(Schema::eMarqueeRecipe_tutorial_skater);
                case EA::Memcard::MEMCARD_LOAD_ALL_REPLAY_HEADERS:
                    mDoSignin = true;
                    return FR_Filtered;

                case EA::Memcard::MEMCARD_SAVE:
                case EA::Memcard::MEMCARD_PHOTO_SAVE:
#line 186
                    mInFEState = true;
                    return FR_Filtered;

                case EA::Memcard::MEMCARD_LOAD:
                {
                    // A loaded profile skates its own character, unless it is new or has none yet.
                    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
#line 195
                    if (!static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->IsNewProfile() && BE::CACBackEnd::IsCharacterValid(BE::PLAYER1))
                    {
#line 198
                        gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_None);
                    }
                    else
                    {
#line 202
                        gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_tutorial_skater);
                    }

#line 205
                    mDoSignin = true;
                    return FR_Filtered;
                }

                case EA::Memcard::MEMCARD_REPLAY_SAVE:
#line 228
                    if (complete->mResult == EA::Memcard::MEMCARD_RESULT_SUCCESS)
                    {
                        Manager &flowMan = SK8App->GetFlowMan();

                        EA::Memcard::MemcardManager::Get()->RequestAutosave();

                        StateMessage_Memcard_Start_Flow *startFlow = new (kMemCategory_BE, "FlowMessage", 1) StateMessage_Memcard_Start_Flow();
                        startFlow->mEntryState = EA::Memcard::MEMCARD_AUTO_SAVE;
                        flowMan.SendMessage(startFlow);
                    }
#line 240
                    return FR_Filtered;

                case EA::Memcard::MEMCARD_DELETE_PROFILE_AND_DATA:
                    // A profile was deleted: list the profiles again.
#line 252
                    SendListSkaterProfilesMemcardMsg();
                    return FR_Filtered;

                case EA::Memcard::MEMCARD_CHANGE_SKATER:
#line 258
                    if (complete->mResult == EA::Memcard::MEMCARD_RESULT_FAIL)
                    {
                        mInFEState = true;

                        // Back to the main menu with the tutorial skater.
                        BackEndState_MainMenu *mainMenu = static_cast<BackEndState_MainMenu *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_MainMenu));
                        mainMenu->ProfileChanged();

                        static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->SetCharacter(Schema::eMarqueeRecipe_tutorial_skater);
                    }

#line 272
                    mListSkateProfile = true;
                    return FR_Filtered;
            }
            return FR_Filtered;
        }

        case MESSAGE_Memcard_Profile_List:
            mListSkateProfile = true;
            return FR_Filtered;

        case MESSAGE_SignInFailedCallback:
#line 283
            mSignInFailedCallback = true;
            return FR_Filtered;
    }

#line 290
    return FR_NotFiltered;
}

/** \brief The main menu is never entered by a message (AcceptImpl takes none): fails. */
// 0x82C52740
#line 296
void StateMainMenu::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(xFAIL);
    TransitionToFail();
}

/** \brief Entering the main menu: clears every request, sets the "in main menu" rich presence, renders
    the front end background and listens to the network. */
// 0x82C527B0
#line 303
void StateMainMenu::OnEnterState()
{
    // Unlike StateOnlineBase::OnEnterState this one first resets the menu's requests.
#line 309
    mMaxProfileCreateAttempt = false;
    mContinueLoadProfiles = false;
    mDeleteLoadProfiles = false;
    mChangeProfile = false;
    mListSkateProfile = false;
    mDoSignin = false;
    mInFEState = false;
    mSignInFailedCallback = false;
    mPresenceHandler = Sk8::Net::PushPresence("StateMainMenu");
    if (mPresenceHandler)
    {
#line 319
        mPresenceHandler->SetPresence(Sk8::Net::NP_InMainMenu);
    }

#line 322
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.EnableRenderBackground(true);

    StateOnlineBase::OnEnterState();
}

/** \brief Leaving the main menu: drops the rich presence, stops listening to the network and the front
    end background. */
// 0x82C52928
#line 328
void StateMainMenu::OnLeaveState()
{
    mPresenceHandler = NULL;
    StateOnlineBase::OnLeaveState();
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.EnableRenderBackground(false);
}

/**
  \brief Enters the main front end: loads it (LoadFEState).
  \param skipLoading  True to go straight to the skater profile prompt (no profile list from the memory card).
*/
// 0x82C99318
#line 336
void StateMainMenu::DoEnterMainFE(bool skipLoading)
{
    StatePrintHelper(this).Print("DoEnerMainFE\n");

    mSkipMemcard = skipLoading;
    TransitionTo(&StateMainMenu::LoadFEState);
}

/** \brief Enters the main front end straight into the main menu with the smart phone open on its
    online page (back from a replay). */
// 0x82C953B0
#line 343
void StateMainMenu::DoEnterMainFEOpenSmartPhone()
{
    StatePrintHelper(this).Print("DoEnterMainFEOpenSmartPhone\n");
    StateMessage_OpenSmartPhone *openSmartPhone = new (kMemCategory_System, "FlowMessage", 1) StateMessage_OpenSmartPhone();
    openSmartPhone->mSmartPhoneState = BackEndState_Sidekick::eSidekick_Online;

    SK8App->GetFlowMan().SendMessage(openSmartPhone);

    // The main menu music plays again.
    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    be.ChangeFEMusicState(FE::eFEMusicState_MainMenu);

    TransitionTo(&StateMainMenu::InFEState);
}

/** \brief Signs in to the online service (StateOnlineSignIn as the sub state) when the boot flow has not
    done so, the network cable is in, the user may play on Live and the profile signs in automatically;
    else goes to the main menu. */
// 0x82C97D48
#line 360
void StateMainMenu::DoSignIn()
{
    BE::FEBackEnd *feBackEnd = static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE));
    BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
    if (!feBackEnd->IsBootFlowExecuted()
        // (the boot flow signs in itself)
#line 370
        && Sk8::Net::IsNetworkCableConnected()
#line 375
        && XenonSystemHudMonitor::IsCurrentUserLiveEnabled()
#line 381
        && profileBackEnd->GetSilentSignIn())
    {
        // The sign in runs as the sub state; SignInState waits for it.
        StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
        XCORE_ASSERT(signIn);
        signIn->DoSignIn(kbFESilentSignIn, true);
        TransitionToSubState(&StateMainMenu::SignInState, signIn);
    }
    else
    {
        TransitionTo(&StateMainMenu::MainFEState);
    }
#line 394
}

/** \brief Starts the memory card flow that lists the skater profiles (or changes the skater, after
    MESSAGE_ChangeSkaterProfile); MemcardFlow waits for it. */
// 0x82C72968
#line 398
void StateMainMenu::SendListSkaterProfilesMemcardMsg()
{
    mListSkateProfile = false;
    Manager &flowMan = SK8App->GetFlowMan();
    StateMessage_Memcard_Start_Flow *startFlow = new (kMemCategory_BE, "FlowMessage", 1) StateMessage_Memcard_Start_Flow();
    if (mChangeProfile)
    {
        startFlow->mEntryState = EA::Memcard::MEMCARD_CHANGE_SKATER;
    }
    else
    {
#line 410
        startFlow->mEntryState = EA::Memcard::MEMCARD_LOAD_ALL_HEADERS;
    }
    startFlow->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
    flowMan.SendMessage(startFlow);
    TransitionTo(&StateMainMenu::MemcardFlow);
}

/**
  \brief State function that loads the front end: on entering, the game module loads (or, during the boot
         flow, may take over once loaded); once it is active the game pauses for the front end and the
         profile prompt, sign in or main menu follows.
  \param event  The flow event.
*/
// 0x82C97E98
#line 420
void StateMainMenu::LoadFEState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 426
            BootFlowModule *bootFlowModule = QueryModule<BootFlowModule>(SK8App->GetActiveModule());
            if (bootFlowModule != NULL && QueryModule<GameModule>(SK8App->GetNextModule()) != NULL)
            {
                // The game module is loading behind the boot flow: let it take over when loaded.
                bootFlowModule->AllowLoseFocus();
            }
            else if (QueryModule<GameModule>(SK8App->GetActiveModule()) == NULL)
            {
                SK8App->SetNextModule(new (kMemCategory_System, "GameModule", 1) GameModule());
            }
            break;
        }

        case Event_Update:
#line 443
            if (QueryModule<GameModule>(SK8App->GetActiveModule()) != NULL)
            {
                ThePauseMan::Get().Push(kPAUSE_STATE_FRONTEND);

                BackEndState_BootFlow *bootFlow = static_cast<BackEndState_BootFlow *>(TheBackEndStateManager::Instance()
                    .GetBackEndState(FE::eSk8HUDState_BootFlow));
                bootFlow->ClearInfoText();

                if (kbEnableDownloadableDEMO)
                {
                    // The demo has no profiles.

                    static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->ResetProfile();
                    TransitionTo(&StateMainMenu::MainFEState);
                }
                else if (mSkipMemcard)
                {
#line 460
                    TransitionTo(&StateMainMenu::DoSkaterMessage);
                }
                else if (!static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE))->IsBootFlowExecuted())
                {
                    // First time in the front end: list the profiles on the memory card.
#line 467
                    SendListSkaterProfilesMemcardMsg();
                }
                else
                {
#line 471
                    DoSignIn();
                }
            }
#line 476
            break;

        case Event_RequestExit:
#line 479
            TransitionToExit();
            break;
    }
#line 487
}

/**
  \brief State function of the main menu screen: shows the intro (first time) or the main menu, sends a
         game invite cached during the boot flow on to the flow, and moves on to InFEState once the main
         menu's transition is done.
  \param event  The flow event.
*/
// 0x82C95558
#line 492
void StateMainMenu::MainFEState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 498
        {
            StatePrintHelper(this).Print("Enter MainFEState\n");
            BE::FEBackEnd *feBackEnd = static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE));

            if (feBackEnd->GetFEState() != BE::FEBackEnd::eFE_STATE_IN_FE)
            {
                feBackEnd->SetFEState(BE::FEBackEnd::eFE_STATE_ENTER_FE);
            }
            if (feBackEnd->IsBootFlowExecuted())
            {
                // Back from the game or a sub state: the main menu again (unless it is up).
#line 511
                if (TheBackEndStateManager::Get().GetState() != FE::eSk8HUDState_MainMenu)
                {
                    TheBackEndStateManager::Get().SetState(FE::eSk8HUDState_MainMenu, -1);
                }
            }
            else
            {
                feBackEnd->SetBootFlowExecuted(true);
#line 521
                if (Sk8::Net::IsPendingGameInviteCachedByBE())
                {
                    TheBackEndStateManager::Get().SetState(FE::eSk8HUDState_MainMenu, -1);
                }
                else
                {
                    // First time: the intro screen.

                    TheBackEndStateManager::Get().SetState(FE::eSk8HUDState_Intro, -1);
                }
            }
            break;
        }

        case Event_Update:
#line 539
            if (Sk8::Net::IsPendingGameInviteCachedByBE())
            {
                // A game invite accepted during the boot flow: ask for its confirmation now.
                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                GetManager().SendMessage(new StateMessage_FE_ConfirmGameInvite(onlineBackEnd->mGameInvite));
            }
            else
            {
                // Into the menu once its screen has come in.
#line 548
                BackEndState_MainMenu *mainMenu = static_cast<BackEndState_MainMenu *>(TheBackEndStateManager::Get().GetBackEndState(FE::eSk8HUDState_MainMenu));
                if (mainMenu->IsTransitionCompleted())
                {
                    TransitionTo(&StateMainMenu::InFEState);
                }
            }
            break;

        case Event_RequestExit:
#line 559
            TransitionToExit();
            break;

        case Event_Exit:
#line 564
            StatePrintHelper(this).Print("Exit MainFEState\n");
            break;
    }
#line 568
}

/**
  \brief State function while the main menu runs: the boot flow is complete and the menu takes input;
         acts on the requests FilterImpl and the profile callbacks set (unload for the demo's end, the
         profile list, a profile change).
  \param event  The flow event.
*/
// 0x82C8D0E0
#line 572
void StateMainMenu::InFEState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 578
            StatePrintHelper(this).Print("Enter InFEState\n");
            Sk8::Net::SetBootFlowCompleted(true);

            BackEndState_MainMenu *mainMenu = static_cast<BackEndState_MainMenu *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_MainMenu));
            mainMenu->UnblockInput();
            break;
        }

        case Event_Update:
#line 591
            EA::Thread::ThreadSleep(1);
            if (mExitDemo)
            {
                StateGameUnload *unload = GetState<StateGameUnload>();
                XCORE_ASSERT(unload);
                unload->DoUnloadGame();
                TransitionToSubState(&StateMainMenu::UnloadGameState, unload);
            }
#line 599
            if (mListSkateProfile)
            {
                mListSkateProfile = false;
                TransitionTo(&StateMainMenu::DoSkaterMessage);
            }
            else if (mChangeProfile)
            {
                // Pick another profile from the memory card.
                SendListSkaterProfilesMemcardMsg();
#line 610
                mChangeProfile = false;
            }
            break;

        case Event_RequestExit:
#line 617
            TransitionToExit();
            break;

        case Event_Exit:
#line 622
            StatePrintHelper(this).Print("Exit InFEState\n");
            break;
    }
#line 626
}

/**
  \brief State function while the game unloads at the end of the demo (StateGameUnload is the sub state);
         ends the state when it is done.
  \param event  The flow event.
*/
// 0x82C42378
#line 630
void StateMainMenu::UnloadGameState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 636
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: enter UnloadGameState\n");
            break;

        case Event_SubstateExit:
        case Event_RequestExit:
#line 641
            TransitionToExit();
            break;

        case Event_Exit:
#line 655
            StatePrintHelper(this).Print("FLOW: StateMainGameFlow:: exit UnloadGameState\n");
            break;
    }
#line 659
}

/**
  \brief State function of the skater profile prompt: a popup offers "create" and the profiles on the
         memory card (SkaterProfileCallback answers it); then acts on the request the callbacks or the
         memory card flow set.
  \param event  The flow event.
*/
// 0x82C89718
#line 662
void StateMainMenu::DoSkaterMessage(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 668
            StatePrintHelper(this).Print("Enter DoSkaterMessage\n");
            mListSkateProfile = false;
            int numProfiles = EA::Memcard::MemcardManager::Get()->GetNumProfileEntries();
#line 673
            eastl::vector<EA::Memcard::MemcardEntry *> *entries = EA::Memcard::MemcardManager::Get()->GetEntries();
#line 676
            FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            FE::sPopupInfo dialog;
            dialog.SetTitle("ID_SKATER_PROFILE_DIALOG_TITLE");
            dialog.SetDescription("ID_SKATER_PROFILE_DIALOG_MESSAGE");

            // "Create" plus one option per profile.
            if (numProfiles < MAX_NUM_PROFILE_DISPLAYED)
                dialog.SetNumOptions(numProfiles + 1);
            else
                dialog.SetNumOptions(MAX_NUM_PROFILE_DISPLAYED + 1);

            dialog.SetOption(0, "ID_SKATER_PROFILE_CREATE");
            dialog.SetUserData(this);

            int optionCount = 0;
            for (eastl::vector<EA::Memcard::MemcardEntry *>::iterator it = entries->begin(); optionCount < MAX_NUM_PROFILE_DISPLAYED; ++it)
            {
                if (it == entries->end())
                    break;
                if ((*it)->mSaveType == EA::Memcard::SAVETYPE_PROFILE)
                {
                    char option[64];
                    rw::core::stdc::Snprintf(option, sizeof(option), "#%s", (*it)->mFilename);   // '#': not a localization key
#line 701
                    optionCount++;
                    option[sizeof(option) - 1] = '\0';
                    dialog.SetOption(optionCount, option);
                }
            }

#line 700
            dialog.SetSelectCallBack(StateMainMenu::SkaterProfileCallback);
            mSkaterMessageId = fe->OpenPopup(&dialog);

            // A card pulled before this point needs no message.
#line 704
            EA::Memcard::MemcardManager::Get()->ClearCardRemoved();
            break;
        }

        case Event_Update:
#line 714
            if (mMaxProfileCreateAttempt)
            {
                mMaxProfileCreateAttempt = false;
                FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_TooManyProfilesFound, this, StateMainMenu::TooManyProfilesCallback);
            }
            else if (mContinueLoadProfiles)
            {
                mContinueLoadProfiles = false;
                TransitionTo(&StateMainMenu::DoSkaterMessage);
            }
            else if (mDeleteLoadProfiles)
            {
                mDeleteLoadProfiles = false;
#line 728
                TransitionTo(&StateMainMenu::DoSkaterDeleteMessage);
            }
            else if (mDoSignin)
            {
                mDoSignin = false;
                DoSignIn();
            }
            else if (mInFEState)
            {
                mInFEState = false;
#line 738
                TransitionTo(&StateMainMenu::InFEState);
            }
            else if (mListSkateProfile)
            {
                // The memory card flow listed the profiles again.
#line 745
                mListSkateProfile = false;
                TransitionTo(&StateMainMenu::DoSkaterMessage);
            }
            break;

        case Event_RequestExit:
#line 751
            TransitionToExit();
            break;

        case Event_Exit:
#line 756
            StatePrintHelper(this).Print("Exit DoSkaterMessage\n");
            break;
    }
#line 760
}

/**
  \brief State function of the "delete a profile" prompt (too many profiles): a popup lists the profiles
         and "back" (SkaterDeleteProfileCallback answers it); then deletes the picked profile with its data
         (MemcardFlow waits) or goes back to the profile prompt.
  \param event  The flow event.
*/
// 0x82C83588
#line 764
void StateMainMenu::DoSkaterDeleteMessage(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 770
            StatePrintHelper(this).Print("Enter DoSkaterDeleteMessage\n");
            int numProfiles = EA::Memcard::MemcardManager::Get()->GetNumProfileEntries();
#line 774
            eastl::vector<EA::Memcard::MemcardEntry *> *entries = EA::Memcard::MemcardManager::Get()->GetEntries();

            FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            FE::sPopupInfo dialog;
            dialog.SetTitle("ID_SKATER_PROFILE_DIALOG_TITLE");
            dialog.SetDescription("ID_SKATER_PROFILE_DELETE_DIALOG_MESSAGE");
            if (numProfiles < MAX_NUM_PROFILE_DISPLAYED)
                dialog.SetNumOptions(numProfiles + 1);
            else
                dialog.SetNumOptions(MAX_NUM_PROFILE_DISPLAYED + 1);
#line 786
            dialog.SetUserData(this);
#line 787
            int optionCount = 0;
            for (eastl::vector<EA::Memcard::MemcardEntry *>::iterator it = entries->begin(); optionCount < MAX_NUM_PROFILE_DISPLAYED; ++it)
            {
                if (it == entries->end())
                    break;
                if ((*it)->mSaveType == EA::Memcard::SAVETYPE_PROFILE)
                {
                    char option[64];
                    rw::core::stdc::Snprintf(option, sizeof(option), "#%s", (*it)->mFilename);

                    option[sizeof(option) - 1] = '\0';
                    dialog.SetOption(optionCount++, option);
                }
            }

            // The last option goes back to the profile prompt.
            char back[128];
#line 801
            int backLength = EA::Localizer::LocalizerManager::FormatString(back, kLocIdProfileDeleteBack);
            XCORE_ASSERT_MSG(backLength <= 127, "Length of localized cannot exceed 128 characters.");
            // A compile-time check written as a runtime one (its strings are in the binary):
            if (MAX_NUM_PROFILE_DISPLAYED > 6) XCORE_ASSERT_MSG(xFAIL, "If MAX_NUM_PROFILE_DISPLAYED > 6 the menupicker/popup may not support this!");
            dialog.SetOption(MAX_NUM_PROFILE_DISPLAYED, back);
            dialog.SetSelectCallBack(StateMainMenu::SkaterDeleteProfileCallback);
            mSkaterMessageId = fe->OpenPopup(&dialog);
            break;
        }

        case Event_Update:
#line 817
            if (mContinueLoadProfiles)
            {
                mContinueLoadProfiles = false;
                TransitionTo(&StateMainMenu::DoSkaterMessage);
            }
            else if (mDeleteLoadProfiles)
            {
                mDeleteLoadProfiles = false;
#line 827
                Manager &flowMan = SK8App->GetFlowMan();
                StateMessage_Memcard_Start_Flow *startFlow = new (kMemCategory_BE, "FlowMessage", 1) StateMessage_Memcard_Start_Flow();
                startFlow->mEntryState = EA::Memcard::MEMCARD_DELETE_PROFILE_AND_DATA;
                startFlow->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();

                startFlow->mMemcardFile->InitFilename(mProfileToDelete);
                flowMan.SendMessage(startFlow);
                TransitionTo(&StateMainMenu::MemcardFlow);
            }
            break;

        case Event_RequestExit:
#line 841
            TransitionToExit();
            break;

        case Event_Exit:
#line 846
            StatePrintHelper(this).Print("Exit DoSkaterDeleteMessage\n");
            break;
    }
#line 850
}

/**
  \brief State function while the online sign in runs (StateOnlineSignIn is the sub state): the main menu
         follows a failed sign in, or a sign in that left the connection ready.
  \param event  The flow event.
*/
// 0x82C957E8
#line 854
void StateMainMenu::SignInState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 860
            StatePrintHelper(this).Print("Enter SignInState\n");
            break;

        case Event_SubstateExit:
            // Signed in: the main menu (else the sign in failed and its message moves on).
#line 866
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                TransitionTo(&StateMainMenu::MainFEState);
            }
            break;

        case Event_Update:
#line 874
            EA::Thread::ThreadSleep(1);
            // The sign in failed (MESSAGE_SignInFailedCallback): the main menu without it.
            if (mSignInFailedCallback)
            {
                mSignInFailedCallback = false;
                TransitionTo(&StateMainMenu::MainFEState);
            }
            break;

        case Event_RequestExit:
#line 886
            TransitionToExit();
            break;

        case Event_Exit:
#line 891
            StatePrintHelper(this).Print("Exit SignInState\n");
            break;
    }
#line 895
}

/**
  \brief State function while a memory card flow of the profile prompts runs: acts on the request its
         result set (FilterImpl).
  \param event  The flow event.
*/
// 0x82C354D8
#line 900
void StateMainMenu::MemcardFlow(EventType event)
{
    switch (event)
    {
        case Event_Update:
#line 914
            EA::Thread::ThreadSleep(1);
            if (mListSkateProfile)
            {
                mListSkateProfile = false;
                TransitionTo(&StateMainMenu::DoSkaterMessage);
            }
            else if (mInFEState)
            {
                mInFEState = false;
                TransitionTo(&StateMainMenu::InFEState);
            }
            else if (mDoSignin)
            {
                mDoSignin = false;
                DoSignIn();
            }
            break;

        case Event_RequestExit:
#line 935
            TransitionToExit();
            break;
    }
#line 943
}

/**
  \brief Answer of the skater profile popup: option 0 creates a skater (the virtual keyboard asks for its
         name, unless the card holds the most profiles already); any other option loads that profile.
  \param popupid  The dialog.
  \param index    The option picked.
  \param pObject  The StateMainMenu.
*/
// 0x82C7E3F8
#line 965
void StateMainMenu::SkaterProfileCallback(int popupid, int index, void *pObject)
{
#line 969
    if (index != 0)
    {
        // The options list the profile entries (save type SAVETYPE_PROFILE) in order: find the picked
        // one's entry.

#line 996
        eastl::vector<int> profileIndices;
#line 999
        eastl::vector<EA::Memcard::MemcardEntry *> *entries = EA::Memcard::MemcardManager::Get()->GetEntries();
        for (int i = 0; i < (int)entries->size(); i++)
        {
            if (entries->at(i)->mSaveType == EA::Memcard::SAVETYPE_PROFILE)
                profileIndices.push_back(i);
        }

        // Option 0 is "create".
        XCORE_ASSERT_MSG(index - 1 < (int)profileIndices.size(), "Profile Not found, this is bad, no file to load?");

        EA::Memcard::MemcardEntry *entry = entries->at(profileIndices.at(index - 1));

        // Load the profile.
        Manager &flowMan = SK8App->GetFlowMan();
        StateMessage_Memcard_Start_Flow *startFlow = new (kMemCategory_BE, "FlowMessage", 1) StateMessage_Memcard_Start_Flow();
        startFlow->mEntryState = EA::Memcard::MEMCARD_LOAD;
        startFlow->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
        startFlow->mMemcardFile->InitFilename(entry->mFilename);
        startFlow->mMemcardFile->SetDontLoad(false);
        flowMan.SendMessage(startFlow);
    }
    else
    {
#line 974
        int numProfiles = EA::Memcard::MemcardManager::Get()->GetNumProfileEntries();

        if (numProfiles >= MAX_NUM_PROFILE_DISPLAYED)
        {
            static_cast<StateMainMenu *>(pObject)->mMaxProfileCreateAttempt = true;
        }
        else
        {
            // Ask for the new skater's name.
#line 983
            BackEndState_VirtualKeyboard *keyboard = static_cast<BackEndState_VirtualKeyboard *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_VirtualKeyboard));
            keyboard->SetData("ID_KEYBOARD_PROFILE_NAME_HEADER", "", StateMainMenu::KeyboardAcceptCallback, StateMainMenu::KeyboardCancelCallback, BackEndState_VirtualKeyboard::eVKBMask_PS3File, 10, FE::eSk8FEPopup_VKB_ProfileEmptyString);
#line 987
            sBEStateInfo beInfo;
            beInfo.mbKeepPrevious = true;
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_VirtualKeyboard, beInfo);
        }
    }
#line 1022
}

/**
  \brief Answer of the "delete a profile" popup: the last option goes back to the profile prompt, any other
         one marks that profile for deletion (DoSkaterDeleteMessage deletes it).
  \param popupid  The dialog.
  \param index    The option picked.
  \param pObject  The StateMainMenu.
*/
// 0x82C7E808
#line 1026
void StateMainMenu::SkaterDeleteProfileCallback(int popupid, int index, void *pObject)
{
    StateMainMenu *mainMenu = static_cast<StateMainMenu *>(pObject);

#line 1032
    if (index == MAX_NUM_PROFILE_DISPLAYED)
    {
        mainMenu->SetContinueLoadProfiles(true);
    }
    else
    {
#line 1038
        eastl::vector<int> profileIndices;

        eastl::vector<EA::Memcard::MemcardEntry *> *entries = EA::Memcard::MemcardManager::Get()->GetEntries();
        for (int i = 0; i < (int)entries->size(); i++)
        {
            if (entries->at(i)->mSaveType == EA::Memcard::SAVETYPE_PROFILE)
                profileIndices.push_back(i);
        }

        EA::Memcard::MemcardEntry *entry = entries->at(profileIndices.at(index));

        mainMenu->SetDeleteLoadProfiles(true);

        char profileName[64];
        rw::core::stdc::Sprintf(profileName, "%s", entry->mFilename);

        profileName[sizeof(profileName) - 1] = '\0';
        mainMenu->SetDeleteProfileName(profileName);
    }
}

/**
  \brief Answer of the "too many profiles" popup: delete one, or go back to the profile prompt.
  \param popupid  The dialog.
  \param index    The option picked (0: back).
  \param pObject  The StateMainMenu.
*/
// 0x82C20A58
#line 1061
void StateMainMenu::TooManyProfilesCallback(int popupid, int index, void *pObject)
{
    StateMainMenu *mainMenu = static_cast<StateMainMenu *>(pObject);
    if (MAX_NUM_PROFILE_DISPLAYED != 6) XCORE_ASSERT_MSG(xFAIL, "May need to adjust popup if MAX_NUM_PROFILES_DISPLAYED == 6 is no longer the max");
    if (index != 0)
    {
        // Delete a profile to make room.
        mainMenu->SetDeleteLoadProfiles(true);
    }
    else
    {
#line 1087
        mainMenu->SetContinueLoadProfiles(true);
    }
#line 1089
}

/**
  \brief Answer of the virtual keyboard: a name that is not empty or all spaces creates a new profile of
         that name and saves it; else the profile prompt again.
  \param screenId  The keyboard screen.
  \param buffer    The name typed.
*/
// 0x82C72B20
#line 1092
void StateMainMenu::KeyboardAcceptCallback(int screenId, const char *buffer)
{
#line 1096
    bool validName = false;
    if (rw::core::stdc::StringLength(buffer) != 0)
    {

        for (const char *c = buffer; *c != '\0'; c++)
        {
            if (*c != ' ')
            {
                validName = true;
                break;
            }
        }
    }

    if (validName)
    {
        // A fresh profile of that name, saved as a new skater (MEMCARD_NEWSKATER_SAVE).

#line 1116
        BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
        EA::Memcard::Sk8IFEMemcard::Get()->GetCurrentlyActiveProfile()->ResetToDefault();
        profileBackEnd->ResetProfile();

        profileBackEnd->SetProfileName(buffer);
#line 1123
        StateMessage_Memcard_Start_Flow *startFlow = new (kMemCategory_BE, "FlowMessage", 1) StateMessage_Memcard_Start_Flow();
        startFlow->mEntryState = EA::Memcard::MEMCARD_NEWSKATER_SAVE;
        startFlow->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
        SK8App->GetFlowMan().SendMessage(startFlow);
    }
    else
    {
        Sk8::Net::Ptr<StateMessage> profileList = new (kMemCategory_BE, "FlowMessage", 1) StateMessage_Memcard_Profile_List();
        SK8App->GetFlowMan().SendMessage(profileList);
    }
}

/** \brief The virtual keyboard was cancelled: the profile prompt again. */
// 0x82C72E80
#line 1134
void StateMainMenu::KeyboardCancelCallback()
{
    Sk8::Net::Ptr<StateMessage> profileList = new (kMemCategory_BE, "FlowMessage", 1) StateMessage_Memcard_Profile_List();
    SK8App->GetFlowMan().SendMessage(profileList);
}

} // namespace Flow
} // namespace Sk8
