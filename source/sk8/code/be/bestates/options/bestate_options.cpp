// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Options: the in-game pause menu and its settings, audio, display and online submenus.

#include "bestate_options.h"

#include "be/be_cheats.h"
#include "be/be_fe.h"
#include "be/be_game.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/replay/bestate_replay.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_tutorialmission.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "fe/systemhud.hpp"
#include "generated/eventsys/messages/cmsgabandonchallenge.h"
#include "generated/eventsys/messages/cmsgcheatstate.h"
#include "generated/eventsys/messages/cmsghudcontinue.h"
#include "generated/eventsys/messages/cmsgrestartchallenge.h"
#include "generated/eventsys/messages/cmsgrumble.h"
#include "generated/eventsys/messages/cmsgrumblestate.h"
#include "generated/eventsys/messages/cmsgrumblereset.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "net/net.h"
#include "net/NetUtil.h"

/// Button index the confirmation popups pass to their select callbacks for "yes".
enum { kOptionsPopupButtonYes = 1 };

namespace Sk8 {

/// Opens the pause menu: stops the rumble, picks the menu layout (eOptionMenuMode) for the game mode and the
/// running challenge, opens the pause overlay and sets the "in pause menu" presence.
#line 22

// 0x838B9A40
void BackEndState_Options::OnEnter()
{
    SK8App->MemLogLabel("Pause Menu On Enter");

    BackEndState_OptionsBase::OnEnter();

    cMsgRumbleReset msg(true);
    TheSimulation::Get().GetBroadcaster().SendMsg(msg);

    mbQuitting = false;
    mbValidInput = true;
    mQuitPopupId = -1;
    mRefreshScreen = false;

    BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
    onlineBackEnd->UpdateData();

    if (kbEnableDownloadableDEMO)
    {
        // The demo's menus.
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
        switch (gameBackEnd->GetGameMode())
        {
        case BE::CommonBackEnd::GM_PartyPlay:
            mOptionMenuMode = eOptionMenuMode_DemoNoChallenge;
            break;

        case BE::CommonBackEnd::GM_SinglePlayer:
        {
            BE::MissionBackEndManager *misionBackEnd = static_cast<BE::MissionBackEndManager *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_MISSION));
            if (!SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsBasicTutorialsCompleted())
            {
                mOptionMenuMode = eOptionMenuMode_DemoNoChallenge;
            }
            else if (misionBackEnd->GetActiveMissionType() == Challenge::eChallengeTypes_Unknown || TheSimulation::Get().GetChallengeSys().GetActivityManager().CanStartMainChallenge())
            {
                mOptionMenuMode = eOptionMenuMode_DemoNoChallenge;
            }
            else if (misionBackEnd->GetActiveMissionType() == Challenge::eChallengeTypes_DeathRace)
            {
                mOptionMenuMode = eOptionMenuMode_DemoNoChallenge;
            }
            else if (misionBackEnd->GetActiveMissionType() == Challenge::eChallengeTypes_Tutorial)
            {
                BE::TutorialMissionBackEnd *pTutorialMission = misionBackEnd->GetTutorialMission();
                if (pTutorialMission->IsProTutorial())
                {
                    mOptionMenuMode = eOptionMenuMode_DemoChallenge;
                }
                else
                {
                    mOptionMenuMode = eOptionMenuMode_DemoTutorial;
                }
            }
            else
            {
                mOptionMenuMode = eOptionMenuMode_DemoChallenge;
                if (misionBackEnd->GetActiveMissionType() == Challenge::eChallengeTypes_Film)
                    mOptionMenuMode = eOptionMenuMode_DemoChallengeNoEventInfo;
            }
            break;
        }

        default:
            mOptionMenuMode = eOptionMenuMode_Demo;
            break;
        }
    }
    else
    {
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
        switch (gameBackEnd->GetGameMode())
        {
        case BE::CommonBackEnd::GM_ProfileFreeSkate:
            mOptionMenuMode = eOptionMenuMode_FreeSkate;
            break;

        case BE::CommonBackEnd::GM_OnlineChallenge:
            mOptionMenuMode = eOptionMenuMode_OnlineEvent;
            break;

        case BE::CommonBackEnd::GM_OnlineFreeSkate:
            if (onlineBackEnd->GetOnlineGameType() == BE::eONLINE_FREESKATE)
                mOptionMenuMode = eOptionMenuMode_OnlineFreeSkate;
            else
                mOptionMenuMode = eOptionMenuMode_OnlineEvent;
            break;

        case BE::CommonBackEnd::GM_PartyPlay:
            mOptionMenuMode = eOptionMenuMode_PartyPlay;
            break;

        case BE::CommonBackEnd::GM_Tutorial:
            mOptionMenuMode = eOptionMenuMode_Tutorial;
            break;

        case BE::CommonBackEnd::GM_SinglePlayer:
        {
            BE::MissionBackEndManager *misionBackEnd = static_cast<BE::MissionBackEndManager *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_MISSION));
            if (!SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsBasicTutorialsCompleted())
            {
                mOptionMenuMode = eOptionMenuMode_SinglePlayerEventNoChallenge;
            }
            else if (misionBackEnd->IsMissionInactive() || misionBackEnd->GetActiveMissionType() == Challenge::eChallengeTypes_OwnTheSpot || TheSimulation::Get().GetChallengeSys().GetActivityManager().CanStartMainChallenge())
            {
                mOptionMenuMode = eOptionMenuMode_SinglePlayerEventNoChallenge;
            }
            else if (misionBackEnd->GetActiveMissionType() == Challenge::eChallengeTypes_DeathRace)
            {
                mOptionMenuMode = eOptionMenuMode_SinglePlayerEventNoSignUp;
            }
            else if (misionBackEnd->GetActiveMissionType() == Challenge::eChallengeTypes_Tutorial)
            {
                BE::TutorialMissionBackEnd *pTutorialMission = misionBackEnd->GetTutorialMission();
                if (pTutorialMission->IsProTutorial())
                {
                    mOptionMenuMode = eOptionMenuMode_SinglePlayerEvent;
                }
                else
                {
                    mOptionMenuMode = eOptionMenuMode_Tutorial;
                }
            }
            else
            {
                mOptionMenuMode = eOptionMenuMode_SinglePlayerEvent;
                if (misionBackEnd->GetActiveMissionType() == Challenge::eChallengeTypes_Film)
                {
                    // The first film challenge has its own menu (until it is replayed from the logbook).
                    mOptionMenuMode = eOptionMenuMode_SinglePlayerNoEventInfo;
                    unsigned __int64 filmKey = misionBackEnd->GetActiveMissionKey();
                    ChallengeRuntime::cActivity *activity = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetChallenge(filmKey);












                    XCORE_ASSERT(activity);

                    if (rw::core::stdc::StringCompare(activity->Name(), "he_u1_film01") == 0 && !misionBackEnd->GetLogbookReplayFlag())
                    {
                        mOptionMenuMode = eOptionMenuMode_FirstFilmChallenge;
                    }
                }
            }
            break;
        }

        default:
            mOptionMenuMode = eOptionMenuMode_FreeSkateNoProfile;
            break;
        }
    }

    OpenScreen(FE::eSk8FEScreenState_PauseOverlay, NULL);
    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_MENU_INTRO);

    mPresenceHandler = Net::PushPresence("bestate_options");
    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(Net::NP_InPauseMenu);
    }
}

/// Closes a pending quit/leave popup, releases the presence and closes the pause overlay.
// 0x838B9FB8
void BackEndState_Options::OnLeave()
{
    if (mQuitPopupId != -1)
    {
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().ClosePopup(mQuitPopupId);
        mQuitPopupId = -1;
    }

    BackEndState_OptionsBase::OnLeave();
    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_MENU_OUTRO);

    mPresenceHandler = NULL;

    CloseScreen(false);
}
/// Redraws the current menu once a popup asked for it (RefreshScreen).
// 0x838BA058
void BackEndState_Options::OnUpdate(unsigned int dT)
{
    if (mRefreshScreen)
    {
        mRefreshScreen = false;
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.SetScreenState(mScreenId, mMenuControl);
    }
}
// 0x838BA0C0
void BackEndState_Options::OnOutroDone()
{
    // After a confirmed quit, return to the front end.
    if (mbQuitting)
    {
        BE::FEBackEnd *feBackEnd = static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE));
        feBackEnd->SetFEState(BE::FEBackEnd::eFE_STATE_EXIT_GAME);
        SK8App->EnterFE();
        mbQuitting = false;
    }
}
// 0x838BA128
void BackEndState_Options::OnSaveDone()
{
    // Closes the "saving" popup the Save item opened.
    if (mPopupId != -1)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.ClosePopup(mPopupId);
        mPopupId = -1;
    }
}
// 0x838BA180
bool BackEndState_Options::ReceiveInput(int screenid, int keycode, int controller)
{
    // Previous backs out of a submenu (or resumes from the pause menu); Start resumes; Left/Right toggle the selected
    // setting (rumble, autosave, display items, auto sign-in) or change the audio levels or the brightness.
#if defined(SK8_PC_SETTINGS)
    if (keycode == FE::eAptInput_AptPrevious && PcBack())
    {
        return false;
    }
#endif
    if (keycode == FE::eAptInput_AptPrevious)
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_MENU_CANCEL);
        if (mMenuControl == eMenuControl_PauseMenu)
        {
            if (mbValidInput)
            {
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
                mbValidInput = false;
            }
        }
        else if (mMenuControl == eMenuControl_Settings)
        {
            mMenuControl = eMenuControl_PauseMenu;
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.SetScreenState(mScreenId, mMenuControl);
        }
        else if (mMenuControl == eMenuControl_Audio || mMenuControl == eMenuControl_Display || mMenuControl == eMenuControl_Online)
        {
            mMenuControl = eMenuControl_Settings;
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.SetScreenState(mScreenId, mMenuControl);
        }
        else if (mMenuControl == eMenuControl_ScreenBrightness)
        {
            mMenuControl = eMenuControl_Display;
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.SetScreenState(mScreenId, mMenuControl);
        }
    }
    else if (keycode == FE::eAptInput_AptStart)
    {
        if (mbValidInput)
        {
            if (mMenuControl == eMenuControl_PauseMenu)
            {
                StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

                // Resume: leave the options state, or return to it when another state is on top.
                if (be.GetState() == FE::eSk8HUDState_Options)
                {
                    be.PopState(FE::eSk8HUDState_Options);
                    mbValidInput = false;
                }
                else
                {
                    be.PopToState(FE::eSk8HUDState_Options);
                }
            }
        }
    }
#if defined(SK8_PC_SETTINGS)
    else if ((keycode == FE::eAptInput_AptLeft || keycode == FE::eAptInput_AptRight) && PcRow(mMenuIndex) >= 0)
    {
        ChangePcRow(PcRow(mMenuIndex), keycode == FE::eAptInput_AptLeft ? -1 : 1);
    }
#endif
    else if (keycode == FE::eAptInput_AptLeft || keycode == FE::eAptInput_AptRight)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));

        // Each toggle flips the profile setting, redraws the menu and plays the sound of the new state.
        if (mMenuControl == eMenuControl_Settings)
        {
            BackEndState_OptionsBase::eSettingsMenuMode menuMode = GetSettingsMenuMode();
            switch (mSettingsMenus[menuMode][mMenuIndex])
            {
            case eSettingsItem_Rumble:
            {
                bool setting = profileBackEnd->GetRumble();
                profileBackEnd->SetRumble(!setting);
                fe.SetScreenState(mScreenId, mMenuControl);

                cMsgRumbleState msg(profileBackEnd->GetRumble());
                TheSimulation::Get().GetBroadcaster().SendMsg(msg);

                if (setting)
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_OFF);

                }
                else
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);

                    // A short rumble shows it is on.
                    const float kLowFrequency = 0.5f;
                    const float kHighFrequency = 0.5f;
                    const float kDecayRate = 5.0f;
                    cMsgRumble msg(kLowFrequency, kHighFrequency, kDecayRate, TheSimulation::Get().GetSkaterManager().GetLocalIndex());
                    TheSimulation::Get().GetBroadcaster().SendMsg(msg);
                }
                break;
            }

            case eSettingsItem_Autosave:
            {
                bool setting = profileBackEnd->GetAutoSave();
                profileBackEnd->SetAutoSave(!setting);
                fe.SetScreenState(mScreenId, mMenuControl);

                if (setting)
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_OFF);

                }
                else
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);
                }
                break;
            }
            }
        }
        else if (mMenuControl == eMenuControl_Display)
        {
            switch (mMenuIndex)
            {
            case eDisplayItem_HUD:
            {
                bool setting = profileBackEnd->GetHUD();
                profileBackEnd->SetHUD(!setting);
                fe.SetScreenState(mScreenId, mMenuControl);
                if (setting)
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_OFF);

                }
                else
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);
                }
                break;
            }

            case eDisplayItem_Subtitle:
            {
                bool setting = profileBackEnd->GetSubtitles();
                profileBackEnd->SetSubtitles(!setting);
                fe.SetScreenState(mScreenId, mMenuControl);
                if (setting)
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_OFF);

                }
                else
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);
                }
                break;
            }

            case eDisplayItem_Minimap:
            {
                bool setting = profileBackEnd->GetMiniMap();
                profileBackEnd->SetMiniMap(!setting);
                fe.SetScreenState(mScreenId, mMenuControl);
                if (setting)
                {
                    fe.GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);
                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_OFF);
                }
                else
                {
                    fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);
                }
                break;
            }

            case eDisplayItem_Unit:
            {
                BE::eUnitsType setting = profileBackEnd->GetUnits();
                profileBackEnd->SetUnits((BE::eUnitsType)!setting);
                fe.SetScreenState(mScreenId, mMenuControl);
                if (setting != BE::eUnitsType_Metric)
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_OFF);

                }
                else
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);
                }
                break;
            }

            case eDisplayItem_FunMeter:
            {
                bool setting = profileBackEnd->GetFunMeter();
                profileBackEnd->SetFunMeter(!setting);
                fe.SetScreenState(mScreenId, mMenuControl);
                if (setting)
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_OFF);

                }
                else
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);
                }
                break;
            }
            }
        }
        else if (mMenuControl == eMenuControl_Online)
        {
            BackEndState_OptionsBase::eOnlineMenuMode menuMode = GetOnlineMenuMode();
            switch (mOnlineMenus[menuMode][mMenuIndex])
            {
            case eOnlineItem_AutoSignIn:
            {
                bool setting = profileBackEnd->GetSilentSignIn();
                profileBackEnd->SetSilentSignIn(!setting);
                fe.SetScreenState(mScreenId, mMenuControl);
                if (setting)
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_OFF);

                }
                else
                {

                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);
                }
                break;
            }
            }
        }
        else if (mMenuControl == eMenuControl_Audio)
        {
            if (keycode == FE::eAptInput_AptLeft)
                ChangeSelectedAudioSetting(eUpdateMode_Down);
            else if (keycode == FE::eAptInput_AptRight)
                ChangeSelectedAudioSetting(eUpdateMode_Up);
        }
        else if (mMenuControl == eMenuControl_ScreenBrightness)
        {
            if (keycode == FE::eAptInput_AptLeft)
                ChangeBrightnessSetting(eUpdateMode_Down);
            else if (keycode == FE::eAptInput_AptRight)
                ChangeBrightnessSetting(eUpdateMode_Up);
        }
    }

    return false;
}
























/// Passes the selection to the handler of the current menu (the brightness screen has none).
// 0x838BA920
void BackEndState_Options::OnMenuSelect(int menuId, int index, const char *pItemText)
{
#if defined(SK8_PC_SETTINGS)
    if (PcRow(index) >= 0)
    {
        ChangePcRow(PcRow(index), 0);
        return;
    }
#endif
    switch (mMenuControl)
    {
    case eMenuControl_PauseMenu:
        OnMenuSelectPause(menuId, index, pItemText);
        break;
    case eMenuControl_Settings:
        OnMenuSelectSettings(menuId, index, pItemText);
        break;
    case eMenuControl_Audio:
        OnMenuSelectAudio(menuId, index, pItemText);
        break;
    case eMenuControl_Display:
        OnMenuSelectDisplay(menuId, index, pItemText);
        break;
    case eMenuControl_Online:
        OnMenuSelectOnline(menuId, index, pItemText);
        break;
    }
}



// 0x838BAA08
void BackEndState_Options::OnMenuSelectPause(int menuId, int index, const char *pItemText)
{
    // Runs the pause menu item at index of the current layout (mOptionMenus[mOptionMenuMode]).
    mMenuIndex = 0;

    switch (mOptionMenus[mOptionMenuMode][index])
    {
    case eOptionMenuItem_DebugMenu:
    {
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
        GameModule *mo = static_cast<GameModule *>(SK8App->GetActiveModule());
        mo->LoadDebugMenu();
        break;
    }

    case eOptionMenuItem_Resume:
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
        break;

    case eOptionMenuItem_Replay:
    {
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_Replay);
        BackEndState_Replay *replay = static_cast<BackEndState_Replay *>(SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
        replay->SetReplayBar(BackEndState_Replay::eReplayType_REPLAY_BUFFER);
        break;
    }

    case eOptionMenuItem_RestartEvent:
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.OpenPopup(FE::eSk8FEPopup_RestartEventConfirmation, RestartEventPopupCallback);
        break;
    }

    case eOptionMenuItem_LeaveEvent:
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        mQuitPopupId = fe.OpenPopup(FE::eSk8FEPopup_LeaveEventConfirmation, this, LeaveEventPopupCallback);
        break;
    }

    case eOptionMenuItem_SkipLesson:
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.OpenPopup(FE::eSk8FEPopup_SkipEventConfirmation, SkipEventPopupCallback);
        break;
    }

    case eOptionMenuItem_ExitTurorial:
    {
        // Shipped as is: the popup gets no user data, yet LeaveEventPopupCallback writes through pObject.
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.OpenPopup(FE::eSk8FEPopup_ExitTutorialConfirmation, LeaveEventPopupCallback);
        break;
    }

    case eOptionMenuItem_LeaveSession:
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        mQuitPopupId = fe.OpenPopup(FE::eSk8FEPopup_LeaveSessionConfirmation, this, LeaveSessionPopupCallback);
        break;
    }

    case eOptionMenuItem_EventInfo:
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_ChallengeInfo);
        break;

    case eOptionMenuItem_Settings:
    {
        mMenuControl = eMenuControl_Settings;
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.SetScreenState(mScreenId, mMenuControl);
        break;
    }

    case eOptionMenuItem_Cheats:
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_Cheats);
        break;

    case eOptionMenuItem_DisableCheats:
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.OpenPopup(FE::eSk8FEPopup_DisableCheatConfirmation, DisableCheatPopupCallback);
        break;
    }

    case eOptionMenuItem_Save:
    {
        // Saves the active profile; OnSaveDone closes the popup.
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
        if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_SinglePlayer)
        {
            SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().UpdateClosestTrainStation();
        }

        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_Memcard_Start_Flow();
        msg->mEntryState = EA::Memcard::MEMCARD_OPTIONS_SAVE;
        msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
        manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));

        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        mPopupId = fe.OpenPopup(FE::eSk8FEPopup_MemoryCard_Saving);
        break;
    }

    case eOptionMenuItem_HowToPlay:
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_HowToPlay);
        break;

    case eOptionMenuItem_Quit:
    {
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();

        // Only the "no data loss" popup id is kept for OnLeave.
        if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_SinglePlayer && !kbEnableDownloadableDEMO)
        {
            fe.OpenPopup(FE::eSk8FEPopup_QuitGameConfirmation, this, QuitPopupCallback);
        }
        else if (kbEnableDownloadableDEMO)
        {
            fe.OpenPopup(FE::eSk8FEPopup_ExitDemoConfirmation, this, QuitPopupCallback);
        }
        else
        {
            mQuitPopupId = fe.OpenPopup(FE::eSk8FEPopup_QuitGameConfirmationNoDataLoss, this, QuitPopupCallback);
        }
        break;
    }
    }
}










































/// Opens the audio, display or online submenu, or the save device switch popup.
// 0x838BAE68
void BackEndState_Options::OnMenuSelectSettings(int menuId, int index, const char *pItemText)
{
    BackEndState_OptionsBase::eSettingsMenuMode menuMode = GetSettingsMenuMode();
    switch (mSettingsMenus[menuMode][index])
    {
    case eSettingsItem_Audio:
    {
        mMenuIndex = 0;
        mMenuControl = eMenuControl_Audio;
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.SetScreenState(mScreenId, mMenuControl);
        break;
    }

    case eSettingsItem_Display:
    {
        mMenuIndex = 0;
        mMenuControl = eMenuControl_Display;
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.SetScreenState(mScreenId, mMenuControl);
        break;
    }

    case eSettingsItem_Online:
    {
        mMenuIndex = 0;
        mMenuControl = eMenuControl_Online;
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.SetScreenState(mScreenId, mMenuControl);
        break;
    }

    case eSettingsItem_SaveDevice:
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.OpenPopup(FE::eSk8FEPopup_MemoryCard_SwitchWarning, DeviceSwitchCallback);
        break;
    }
    }
}









// 0x838BAFF0
void BackEndState_Options::OnMenuSelectAudio(int menuId, int index, const char *pItemText)
{
    // The audio levels change with Left/Right (ReceiveInput); a selection only logs.
    XCORE_PRINT("FE", "BackEndState_Options::OnMenuSelectAudio menuId = %d, index = %d, pItemText = %s\n", menuId, index, pItemText);
}
/// The brightness item opens the brightness screen.
// 0x838BB058
void BackEndState_Options::OnMenuSelectDisplay(int menuId, int index, const char *pItemText)
{
    switch (index)
    {
    case eDisplayItem_ScreenBrightness:
    {
        mMenuIndex = 0;
        mMenuControl = eMenuControl_ScreenBrightness;
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.SetScreenState(mScreenId, mMenuControl);
        break;
    }
    }
}


/// Terms of service, or sign in/out (signing out of an online game asks first). Shipped as is: the item comes from
/// mMenuIndex, not from index.
// 0x838BB0D8
void BackEndState_Options::OnMenuSelectOnline(int menuId, int index, const char *pItemText)
{
    BackEndState_OptionsBase::eOnlineMenuMode menuMode = GetOnlineMenuMode();
    switch (mOnlineMenus[menuMode][mMenuIndex])
    {
    case eOnlineItem_Terms:
    {
        Flow::StateMessage_ViewTOS *tos = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_ViewTOS();
        SK8App->GetFlowMan().SendMessage(tos);
        break;
    }

    case eOnlineItem_SignInOut:
        if (Net::IsConnected())
        {
            if (Net::IsInOnlineGame())
            {
                FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
                fe.OpenPopup(FE::eSk8FEPopup_OnlineGameSignOutConfirmation, this, OnlineGameSignOutCallback);
            }
            else
            {
                SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().PostEvent(Net::InputEvent_Disconnect());
            }
        }
        else
        {
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_EnterOnline *enterOnline = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_EnterOnline();
            manager.SendMessage(Net::Ptr<Flow::StateMessage>(enterOnline));
        }
        break;
    }
}









/// Disables Replay in the pause menu when no user is signed in or in a public online game, and the HUD
/// display item outside free skate.
// 0x838BB2D0
bool BackEndState_Options::OnMenuGetItemEnabled(int menuId, int index)
{
#if defined(SK8_PC_SETTINGS)
    if (PcRow(index) >= 0)
        return PcSettings::IsEnabled(static_cast<PcSettings::Page>(PcPage()), PcRow(index));
#endif
    if (mMenuControl == eMenuControl_PauseMenu && mOptionMenus[mOptionMenuMode][index] == eOptionMenuItem_Replay)
    {
        if (!XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
        {
            return false;
        }

        if (Net::IsInOnlineGame() && !Net::IsLocalPlayerInPrivateGame())
            return false;
    }

    if (mMenuControl == eMenuControl_Display && index == eDisplayItem_HUD)
    {
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
        bool isFreeSkate = (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_ProfileFreeSkate || gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_NoProfileFreeSkate) ? true : false;
        if (!isFreeSkate)
        {
            return false;
        }
    }

    return true;
}




/// Quit confirmed: abandons the challenge and leaves the pause menu; OnOutroDone then enters the front end.
// 0x838BB3F8
void BackEndState_Options::QuitPopupCallback(int popupid, int index, void *pObject)
{
    BackEndState_Options *me = static_cast<BackEndState_Options *>(pObject);
    switch (index)
    {
    default:

        me->RefreshScreen();

        break;

    case kOptionsPopupButtonYes:
    {

        TheSimulation::Get().GetChallengeSys().QuittingToFE();

        cMsgAbandonChallenge msg(true);
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
        me->mbQuitting = true;

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetDisablePushAndSet(true);
        break;
    }
    }

    me->mQuitPopupId = -1;
}
// 0x838BB4C0
void BackEndState_Options::RefreshScreen()
{
    mRefreshScreen = true;
}
/// Button 0 signs out (disconnects); button 1 cancels.
// 0x838BB4D8
void BackEndState_Options::OnlineGameSignOutCallback(int popupid, int index, void *pObject)
{
    switch (index)
    {
    case 0:
        SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().PostEvent(Net::InputEvent_Disconnect());
        break;

    case 1:
    {
        BackEndState_Options *me = static_cast<BackEndState_Options *>(pObject);
        me->RefreshScreen();
        break;
    }
    }
}


/// Restart confirmed: leaves the pause menu and restarts the challenge, through a restart loading screen
/// unless it is a local film or best trick challenge, which restarts in place (cMsgRestartChallenge).
// 0x838BB568
void BackEndState_Options::RestartEventPopupCallback(int popupid, int index, void *pObject)
{
    switch (index)
    {
    default:
        break;

    case kOptionsPopupButtonYes:
    {
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();

        bool bringUpRestartLoadScreen = true;

        if (!TheSimulation::Get().IsNetworkGame())
        {
            Challenge::Sk8ChallengeSystem &challengeSystem = TheSimulation::Get().GetChallengeSys();
            ChallengeRuntime::cActivity *mainActivity = challengeSystem.GetActivityManager().GetMainChallenge();

            if (mainActivity != NULL)
            {
                switch (mainActivity->ChallengeType())
                {
                case Challenge::eChallengeTypes_Film:
                case Challenge::eChallengeTypes_BestTrick:
                    bringUpRestartLoadScreen = false;
                    break;
                }
            }
        }

        if (bringUpRestartLoadScreen == true)
        {
            SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_RestartChallenge());
        }
        else
        {
            cMsgRestartChallenge msg(0);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        }
        break;
    }
    }
}








/// Leave confirmed: an online game returns to the front end's smartphone; the challenge is abandoned and the pause
/// menu left.
// 0x838BB6F8
void BackEndState_Options::LeaveEventPopupCallback(int popupid, int index, void *pObject)
{
    BackEndState_Options *me = static_cast<BackEndState_Options *>(pObject);

    switch (index)
    {
    default:
    {
        BackEndState_Options *me = static_cast<BackEndState_Options *>(pObject);
        me->RefreshScreen();
        break;
    }

    case kOptionsPopupButtonYes:
    {
        BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
        switch (gameBackEnd->GetGameMode())
        {
        case BE::CommonBackEnd::GM_OnlineFreeSkate:
        case BE::CommonBackEnd::GM_OnlineChallenge:
            onlineBackEnd->UpdateData();
            SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_EnterMainFE_OpenSmartPhone());
            break;
        }

        cMsgAbandonChallenge msg(false);
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
        break;
    }
    }

    me->mQuitPopupId = -1;
}




/// Skip confirmed: continues the lesson's HUD flow and leaves the pause menu.
// 0x838BB848
void BackEndState_Options::SkipEventPopupCallback(int popupid, int index, void *pObject)
{
    switch (index)
    {
    default:
        break;

    case kOptionsPopupButtonYes:
    {
        cMsgHUDContinue msg;
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
        break;
    }
    }
}
/// Leave session confirmed: back to free skate in the front end's smartphone, abandoning the challenge.
// 0x838BB8C8
void BackEndState_Options::LeaveSessionPopupCallback(int popupid, int index, void *pObject)
{
    BackEndState_Options *me = static_cast<BackEndState_Options *>(pObject);

    switch (index)
    {
    default:
    {
        BackEndState_Options *me = static_cast<BackEndState_Options *>(pObject);
        me->RefreshScreen();
        break;
    }

    case kOptionsPopupButtonYes:
    {
        BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
        onlineBackEnd->UpdateData();

        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_ProfileFreeSkate);

        SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_EnterMainFE_OpenSmartPhone());

        cMsgAbandonChallenge msg(false);
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetDisablePushAndSet(true);
        break;
    }
    }

    me->mQuitPopupId = -1;
}
// 0x838BBA08
void BackEndState_Options::DisableCheatPopupCallback(int popupid, int index, void *pObject)
{
    // Disable cheats confirmed: deactivate them all and tell the presentation thread.
    switch (index)
    {
    default:
        break;

    case kOptionsPopupButtonYes:
    {
        BE::CheatsBackEnd *cheatsBackEnd = static_cast<BE::CheatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_CHEATS));
        cheatsBackEnd->DeactivateAllCheats();

        cMsgCheatState msg(cheatsBackEnd->AreThereCheatsActivated());
        SK8App->GetPresThreadBroadcaster().SendMsg(msg);
        break;
    }
    }
}

} // namespace Sk8
