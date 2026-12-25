// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_OptionsBase: pause menu and settings menu items shared by the options states.

#include "bestate_optionsbase.h"

#include "be/be_fe.h"
#include "be/be_game.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "fe/systemhud.hpp"
#include "generated/eventsys/messages/cmsgbrightnessvalue.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "net/net.h"
#include "net/NetUtil.h"

/// Localizer labels (StringHash) of the toggle settings' "<setting>: {0}" texts.
enum
{
    kOptionsBaseLocId_Autosave = 0x8DE7A763,    ///< "ID_SETTINGS_AUTOSAVE"
    kOptionsBaseLocId_Rumble = 0x41649DE2,      ///< "ID_SETTINGS_RUMBLE"
    kOptionsBaseLocId_Subtitle = 0x00E11227,    ///< "ID_SETTINGS_SUBTITLE"
    kOptionsBaseLocId_HUD = 0x906392DC,         ///< "ID_SETTINGS_HUD"
    kOptionsBaseLocId_Minimap = 0xD12D3606,     ///< "ID_SETTINGS_MINIMAP"
    kOptionsBaseLocId_FunMeter = 0x51A0FD2D,    ///< fun meter setting (label not found)
    kOptionsBaseLocId_Unit = 0x9CDCF27B         ///< "ID_SETTINGS_UNIT"
};

/// eSk8FEPopup button of the save device popup that switches the device (DeviceSwitchCallback).
enum { kOptionsBasePopupButton_No = 0 };

namespace Sk8 {

// Pause menu items per eOptionMenuMode; a row ends at the first eOptionMenuItem_None.
BackEndState_OptionsBase::eOptionMenuItem BackEndState_OptionsBase::mOptionMenus[16][16] =
{
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_RestartEvent, eOptionMenuItem_LeaveEvent, eOptionMenuItem_EventInfo, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_RestartEvent, eOptionMenuItem_LeaveEvent, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Save, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_RestartEvent, eOptionMenuItem_LeaveEvent, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_LeaveSession, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_LeaveEvent, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_RestartEvent, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_Replay, eOptionMenuItem_SkipLesson, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_EventInfo, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_Replay, eOptionMenuItem_RestartEvent, eOptionMenuItem_LeaveEvent, eOptionMenuItem_Settings, eOptionMenuItem_EventInfo, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_Replay, eOptionMenuItem_RestartEvent, eOptionMenuItem_LeaveEvent, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Quit },
    { eOptionMenuItem_DebugMenu, eOptionMenuItem_Resume, eOptionMenuItem_RestartEvent, eOptionMenuItem_Replay, eOptionMenuItem_Settings, eOptionMenuItem_Quit }
};

// Settings menu items per eSettingsMenuMode; a row ends at the first eSettingsItem_None.
BackEndState_OptionsBase::eSettingsItem BackEndState_OptionsBase::mSettingsMenus[7][7] =
{
    { eSettingsItem_Audio, eSettingsItem_Display, eSettingsItem_Online, eSettingsItem_Autosave, eSettingsItem_SaveDevice, eSettingsItem_Rumble },
    { eSettingsItem_Audio, eSettingsItem_Display, eSettingsItem_Online, eSettingsItem_Autosave, eSettingsItem_Rumble },
    { eSettingsItem_Audio, eSettingsItem_Display, eSettingsItem_Online, eSettingsItem_SaveDevice, eSettingsItem_Rumble },
    { eSettingsItem_Audio, eSettingsItem_Display, eSettingsItem_Online, eSettingsItem_Rumble },
    { eSettingsItem_Audio, eSettingsItem_Display, eSettingsItem_Online, eSettingsItem_SaveDevice, eSettingsItem_Rumble },
    { eSettingsItem_Audio, eSettingsItem_Display, eSettingsItem_Online, eSettingsItem_Rumble },
    { eSettingsItem_Audio, eSettingsItem_Display, eSettingsItem_Online, eSettingsItem_Rumble }
};

// Online settings items per eOnlineMenuMode; a row ends at the first eOnlineItem_None.
BackEndState_OptionsBase::eOnlineItem BackEndState_OptionsBase::mOnlineMenus[2][4] =
{
    { eOnlineItem_AutoSignIn, eOnlineItem_Terms, eOnlineItem_SignInOut },
    { eOnlineItem_Terms, eOnlineItem_SignInOut }
};

#line 80
// 0x838B8548
void BackEndState_OptionsBase::OnEnter()
{
#if defined(SK8_PC_SETTINGS)
    mPcPage = -1;
#endif
    AttachListener();
}

// 0x838B8570
void BackEndState_OptionsBase::OnLeave()
{
    DetachListener();
}
// 0x838B8598
bool BackEndState_OptionsBase::OnMenuGetItemEnabled(int menuId, int index)
{
#if defined(SK8_PC_SETTINGS)
    if (PcRow(index) >= 0)
        return PcSettings::IsEnabled(static_cast<PcSettings::Page>(PcPage()), PcRow(index));
#endif

    if (mMenuControl == eMenuControl_Settings)
    {
        eSettingsMenuMode menuMode = GetSettingsMenuMode();
        if (mSettingsMenus[menuMode][index] == eSettingsItem_Autosave && !XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
        {
            return false;
        }
    }


    return true;
}
// 0x838B8628
void BackEndState_OptionsBase::AttachListener()
{
    XCORE_ASSERT(mAttached == false);
    if (!mAttached)
    {
        mAttached = true;
        SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().RegisterListener(this);
    }
}
/// Stops listening to network events.
// 0x838B86D0
void BackEndState_OptionsBase::DetachListener()
{
    XCORE_ASSERT(mAttached == true);
    if (mAttached)
    {

        SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().UnregisterListener(this);
        mAttached = false;
    }
}
// 0x838B8778
void BackEndState_OptionsBase::OnEvent(const Net::OutputEvent &event)
{
    switch (event.mType)
    {
    case Net::OE_Connected:
    case Net::OE_Disconnected:
        RefreshScreen();
        break;
    }
}
/// Text of an item of the current menu: a label, or for toggle settings the label formatted with its value
/// ("ID_COMMON_ON" / "ID_COMMON_OFF").
/// \param index  The item.
/// \return       The label, a static buffer, or "#MISSING".
// 0x838B87D0
const char *BackEndState_OptionsBase::GetPauseOptionText(int index) const
{
    static char formatted[128];
    const char *settings[2] = { "ID_COMMON_OFF", "ID_COMMON_ON" };

#if defined(SK8_PC_SETTINGS)
    const int pcRow = PcRow(index);
    if (pcRow >= 0)
    {
        return PcSettings::GetText(static_cast<PcSettings::Page>(PcPage()), pcRow);
    }
#endif

    if (mMenuControl == eMenuControl_PauseMenu)
    {
        switch (mOptionMenus[mOptionMenuMode][index])
        {
        case eOptionMenuItem_DebugMenu:     return "ID_PAUSEMENU_DEBUGMENU";
        case eOptionMenuItem_Resume:        return "ID_PAUSEMENU_RESUME";
        case eOptionMenuItem_Replay:        return "ID_PAUSEMENU_REPLAY";
        case eOptionMenuItem_RestartEvent:  return "ID_PAUSEMENU_RESTARTEVENT";
        case eOptionMenuItem_LeaveEvent:    return "ID_PAUSEMENU_LEAVEEVENT";
        case eOptionMenuItem_SkipLesson:    return "ID_PAUSEMENU_SKIPLESSON";
        case eOptionMenuItem_ExitTurorial:  return "ID_PAUSEMENU_EXITTUTORIAL";
        case eOptionMenuItem_LeaveSession:  return "ID_PAUSEMENU_LEAVE_ONLINEFREESKATE";
        case eOptionMenuItem_EventInfo:     return "ID_PAUSEMENU_EVENTINFO";
        case eOptionMenuItem_Settings:      return "ID_PAUSEMENU_SETTING";
        case eOptionMenuItem_Cheats:        return "ID_PAUSEMENU_CHEAT";
        case eOptionMenuItem_DisableCheats: return "ID_PAUSEMENU_DISABLECHEAT";
        case eOptionMenuItem_Save:          return "ID_PAUSEMENU_SAVE";
        case eOptionMenuItem_HowToPlay:     return "ID_HOWTOPLAY_HOWTOPLAY";
        case eOptionMenuItem_Quit:          return "ID_PAUSEMENU_QUIT";
        default:                            return "#MISSING";
        }
    }
    else if (mMenuControl == eMenuControl_Settings)
    {
        eSettingsMenuMode menuMode = GetSettingsMenuMode();
        switch (mSettingsMenus[menuMode][index])
        {
        case eSettingsItem_Audio:   return "ID_SETTINGS_AUDIO";
        case eSettingsItem_Display: return "ID_SETTINGS_DISPLAY";
        case eSettingsItem_Online:  return "ID_SETTINGS_ONLINE_SETTINGS";
        case eSettingsItem_SaveDevice: return "ID_SETTINGS_SAVEDEVICE";
        case eSettingsItem_Rumble:
            {
                BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
                EA::Localizer::LocalizerManager::FormatString(formatted, kOptionsBaseLocId_Rumble, settings[profileBackEnd->GetRumble() != false]);
                return formatted;
            }
        case eSettingsItem_Autosave:
            {
                BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
                // Autosave shows off while no user is signed in.
                if (!XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
                {
                    EA::Localizer::LocalizerManager::FormatString(formatted, kOptionsBaseLocId_Autosave, settings[0]);
                }
                else
                {
                    EA::Localizer::LocalizerManager::FormatString(formatted, kOptionsBaseLocId_Autosave, settings[profileBackEnd->GetAutoSave() != false]);
                }
                return formatted;
            }
        default: return "#MISSING";
        }
    }
    else if (mMenuControl == eMenuControl_Display)
    {
        switch (index)
        {
        case eDisplayItem_ScreenBrightness: return "ID_SETTINGS_SCREENBRIGHTNESS";

        case eDisplayItem_HUD:
            {
                BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
                bool isFreeSkate = (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_ProfileFreeSkate || gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_NoProfileFreeSkate) ? true : false;

                // Outside free skate the HUD is always on.
                if (isFreeSkate)
                {
                    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
                    EA::Localizer::LocalizerManager::FormatString(formatted, kOptionsBaseLocId_HUD, settings[profileBackEnd->GetHUD() != false]);
                }
                else
                {
                    EA::Localizer::LocalizerManager::FormatString(formatted, kOptionsBaseLocId_HUD, settings[1]);
                }
                return formatted;
            }

        case eDisplayItem_Subtitle:
            {
                BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
                EA::Localizer::LocalizerManager::FormatString(formatted, kOptionsBaseLocId_Subtitle, settings[profileBackEnd->GetSubtitles() != false]);
                return formatted;
            }

        case eDisplayItem_Minimap:
            {
                BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
                EA::Localizer::LocalizerManager::FormatString(formatted, kOptionsBaseLocId_Minimap, settings[profileBackEnd->GetMiniMap() != false]);
                return formatted;
            }

        case eDisplayItem_Unit:
            {
                BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
                const char *units[2] = { "ID_SETTINGS_METERS", "ID_SETTINGS_FEET" };
                EA::Localizer::LocalizerManager::FormatString(formatted, kOptionsBaseLocId_Unit, units[profileBackEnd->GetUnits() != BE::eUnitsType_Metric]);
                return formatted;
            }

        case eDisplayItem_FunMeter:
            {
                BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
                EA::Localizer::LocalizerManager::FormatString(formatted, kOptionsBaseLocId_FunMeter, settings[profileBackEnd->GetFunMeter() != false]);
                return formatted;
            }

        default: return "#MISSING";
        }
    }
    else if (mMenuControl == eMenuControl_Online)
    {
        BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
        eOnlineMenuMode menuMode = GetOnlineMenuMode();
        switch (mOnlineMenus[menuMode][index])
        {
        case eOnlineItem_AutoSignIn:

            if (profileBackEnd->GetSilentSignIn())
            {
                return "ID_ONLINESETTINGS_SILENT_SIGNIN_ON";
            }
            else
            {
                return "ID_ONLINESETTINGS_SILENT_SIGNIN_OFF";
            }

        case eOnlineItem_Terms:
            return "ID_ONLINESETTINGS_TOS";
        case eOnlineItem_SignInOut:
            if (Net::IsConnected())
            {
                return "ID_ONLINESETTINGS_SIGNOUT";
            }
            else
            {
                return "ID_ONLINESETTINGS_SIGNIN";
            }
        default:
            return "#MISSING";
        }
    }
    else if (mMenuControl == eMenuControl_Audio)
    {
        switch (index)
        {
        case eAudioSettingsItem_Music:      return "ID_SETTINGS_MUSIC";
        case eAudioSettingsItem_SFX:        return "ID_SETTINGS_SFX";
        case eAudioSettingsItem_Dialogue:   return "ID_SETTINGS_DIALOGUE";
        default:                            return "#MISSING";
        }
    }
    else if (mMenuControl == eMenuControl_ScreenBrightness)
    {
        switch (index)
        {
        case 0:
            return "ID_SETTINGS_SCREENBRIGHTNESS";
            break;
        default:
            return "#MISSING";
        }
    }

    return "#MISSING";
}


int BackEndState_OptionsBase::GetNumPauseOptions() const
{
    int count = GameNumPauseOptions();
#if defined(SK8_PC_SETTINGS)
    if (mPcPage >= 0)
    {
        return PcSettings::GetCount(static_cast<PcSettings::Page>(mPcPage));
    }
    if (PcPage() >= 0)
    {
        if (PcPage() == PcSettings::kPage_SettingsLinks)
            PcSettings::SetSettingsGameRows(count);
        count += PcSettings::GetCount(static_cast<PcSettings::Page>(PcPage()));
    }
#endif
    return count;
}

#if defined(SK8_PC_SETTINGS)
int BackEndState_OptionsBase::PcPage() const
{
    if (mPcPage >= 0)
    {
        return mPcPage;
    }
    switch (mMenuControl)
    {
    case eMenuControl_Display:   return PcSettings::kPage_DisplayExtra;
    case eMenuControl_Settings:  return PcSettings::kPage_SettingsLinks;
    case eMenuControl_PauseMenu: return PcSettings::kPage_PauseOnline;   // none but an online game's host's
    default:                     return -1;
    }
}

int BackEndState_OptionsBase::PcRow(int index, int gameRows) const
{
    const int page = PcPage();
    if (page < 0)
    {
        return -1;
    }
    if (mPcPage >= 0)
    {
        gameRows = 0;   // a PC page has only PC rows
    }
    else if (gameRows < 0)
    {
        gameRows = GameNumPauseOptions();
    }
    const int row = index - gameRows;
    return row >= 0 && row < PcSettings::GetCount(static_cast<PcSettings::Page>(page)) ? row : -1;
}

void BackEndState_OptionsBase::ChangePcRow(int pcRow, int dir)
{
    const int page = PcPage();
    if (page == PcSettings::kPage_SettingsLinks)
    {
        // The link rows open their page with A only (Left / Right do nothing, as on the game's submenu items). The
        // PC pages stay within the menu's 8 visible rows, like every list of the game: refreshing a longer,
        // scrolled list loses the selected row's text.
        if (dir != 0)
        {
            return;
        }
        FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);
        PcPickerToTop();
        mPcPage = pcRow == 0 ? PcSettings::kPage_Video : pcRow == 1 ? PcSettings::kPage_Controls : PcSettings::kPage_Mods;
        mMenuControl = pcRow == 0 ? eMenuControl_Display : eMenuControl_Settings;
        mMenuIndex = 0;
    }
    else if (page == PcSettings::kPage_PauseOnline)
    {
#if defined(SK8_ONLINE_ON)
        // CHALLENGE OPTIONS opens its page with A (drawn with the Settings screen state, as CONTROLLER SETTINGS is);
        // END CHALLENGE asks in a popup of its own, the menu staying as it is.
        if (dir != 0 || !PcSettings::IsEnabled(PcSettings::kPage_PauseOnline, pcRow) || !Sk8Online::PauseRowSelect(pcRow))
        {
            return;
        }
        FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);
        PcPickerToTop();
        mPcPage = PcSettings::kPage_ChallengeOptions;
        mMenuControl = eMenuControl_Settings;
        mMenuIndex = 0;
#else
        return;
#endif
    }
    else if (PcSettings::IsModsLinkRow(static_cast<PcSettings::Page>(page), pcRow) ||
             PcSettings::IsEffectsLinkRow(static_cast<PcSettings::Page>(page), pcRow))
    {
        // the MODS link moved to the end of CONTROLLER SETTINGS (pc_settings.h SetSettingsGameRows), and DISPLAY
        // SETTINGS' EFFECTS row: open with A
        if (dir != 0)
        {
            return;
        }
        const bool effects = PcSettings::IsEffectsLinkRow(static_cast<PcSettings::Page>(page), pcRow);
        FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);
        PcPickerToTop();
        mPcPage = effects ? PcSettings::kPage_Effects : PcSettings::kPage_Mods;
        mMenuControl = effects ? eMenuControl_Display : eMenuControl_Settings;
        mMenuIndex = 0;
    }
    else
    {
        PcSettings::Change(static_cast<PcSettings::Page>(page), pcRow, dir);
    }
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.SetScreenState(mScreenId, mMenuControl);
}

// The movie keeps the menu's selected index over a screen state change of the same state and restores a state's
// last index when it comes back to it; a PC page with fewer rows would then select a row past its end (an arrow
// without text). The selection goes to the top first, with the movie's own Up input.
void BackEndState_OptionsBase::PcPickerToTop()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    const int port = fe.GetControllerManager().GetLockedControllerPort();
    for (int i = mMenuIndex; i > 0; --i)
    {
        fe.SetScreenInput(mScreenId, FE::eAptInput_AptUp, port);
    }
}

bool BackEndState_OptionsBase::PcBack()
{
    if (mPcPage < 0)
    {
        return false;
    }
    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_MENU_CANCEL);
    PcPickerToTop();
    // EFFECTS goes back to DISPLAY SETTINGS, CHALLENGE OPTIONS to the pause menu, the other PC pages to the Settings
    // menu.
    mMenuControl = mPcPage == PcSettings::kPage_Effects            ? eMenuControl_Display
                   : mPcPage == PcSettings::kPage_ChallengeOptions ? eMenuControl_PauseMenu
                                                                   : eMenuControl_Settings;
    mPcPage = -1;
    mMenuIndex = 0;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.SetScreenState(mScreenId, mMenuControl);
    return true;
}
#endif

// 0x838B8F50 (GetNumPauseOptions; the PC rows are added above)
int BackEndState_OptionsBase::GameNumPauseOptions() const
{
    int count = 0;

    if (mMenuControl == eMenuControl_PauseMenu)
    {
        for (count = 0; count < eOptionMenuItem_Total; count++)
        {
            if (mOptionMenus[mOptionMenuMode][count] == eOptionMenuItem_None)
            {
                break;
            }
        }
    }
    else if (mMenuControl == eMenuControl_Settings)
    {
        for (count = 0; count < eSettingsItem_Total; count++)
        {
            eSettingsMenuMode menuMode = GetSettingsMenuMode();
            if (mSettingsMenus[menuMode][count] == eSettingsItem_None)
            {
                break;
            }
        }
    }
    else if (mMenuControl == eMenuControl_Display)
    {
        if (kbEnableDownloadableDEMO)
        {
            count = eDisplayItem_DemoTotal;
        }
        else
        {
            BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
            if (feBackEnd->GetFEState() == BE::FEBackEnd::eFE_STATE_IN_FE)
            {
                count = eDisplayItem_Total;
            }
            else
            {
                // Career modes have no HUD, mini map, fun meter or unit settings.
                BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
                switch (gameBackEnd->GetGameMode())
                {
                case BE::CommonBackEnd::GM_SinglePlayer:
                case BE::CommonBackEnd::GM_PartyPlay:
                case BE::CommonBackEnd::GM_Tutorial:
                    count = eDisplayItem_CareerTotal;
                    break;
                default:

                    count = eDisplayItem_InGameTotal;
                    break;
                }
            }
        }
    }
    else if (mMenuControl == eMenuControl_Online)
    {
        for (count = 0; count < eOnlineItem_Total; count++)
        {
            eOnlineMenuMode menuMode = GetOnlineMenuMode();
            if (mOnlineMenus[menuMode][count] == eOnlineItem_None)
            {
                break;
            }
        }
    }
    else if (mMenuControl == eMenuControl_Audio)
    {
        count = eAudioSettingsItem_Total;
    }
    else if (mMenuControl == eMenuControl_ScreenBrightness)
    {
        count = 1;
    }

    return count;
}


// 0x838B91B8
bool BackEndState_OptionsBase::IsToggleOption(int index) const
{
#if defined(SK8_PC_SETTINGS)
    if (PcRow(index) >= 0)
        return PcPage() != PcSettings::kPage_SettingsLinks && PcPage() != PcSettings::kPage_PauseOnline;
#endif

    if (mMenuControl == eMenuControl_Settings)
    {
        eSettingsMenuMode menuMode = GetSettingsMenuMode();
        switch (mSettingsMenus[menuMode][index])
        {
        case eSettingsItem_Autosave:
        case eSettingsItem_Rumble:
            return true;
        }
    }
    else if (mMenuControl == eMenuControl_Display)
    {
        switch (index)
        {
        case eDisplayItem_Subtitle:
        case eDisplayItem_HUD:
        case eDisplayItem_Minimap:
        case eDisplayItem_FunMeter:
        case eDisplayItem_Unit:
            return true;
        }
    }
    else if (mMenuControl == eMenuControl_Online)
    {
        eOnlineMenuMode menuMode = GetOnlineMenuMode();
        switch (mOnlineMenus[menuMode][index])
        {
        case eOnlineItem_AutoSignIn:
            return true;
        }
    }
    else if (mMenuControl == eMenuControl_Audio)
    {
        return true;
    }
    else if (mMenuControl == eMenuControl_ScreenBrightness)
    {
        return true;
    }

    return false;
}












// 0x838B9318
const BackEndState_OptionsBase::eOnlineMenuMode BackEndState_OptionsBase::GetOnlineMenuMode() const
{
    if (kbEnableDownloadableDEMO)
    {
        return eOnlineMenuMode_Demo;
    }
    else
    {
        return eOnlineMenuMode_Game;
    }
}

// 0x838B9360
const BackEndState_OptionsBase::eSettingsMenuMode BackEndState_OptionsBase::GetSettingsMenuMode() const
{
    if (kbEnableDownloadableDEMO)
    {
        return eSettingsMenuMode_DEMO;
    }
    else
    {
        BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
        BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
        if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_SinglePlayer || feBackEnd->GetFEState() == BE::FEBackEnd::eFE_STATE_IN_FE)
        {

            if (XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
            {
                return eSettingsMenuMode_Career_SignedIn;
            }
            else
            {
                return eSettingsMenuMode_Career_SignedOut;
            }
        }
        else if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_OnlineFreeSkate || gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_OnlineChallenge)
        {

            if (XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
            {
                return eSettingsMenuMode_Online_SignedIn;
            }
            else
            {
                return eSettingsMenuMode_Online_SignedOut;
            }
        }
        else
        {
            if (XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
            {
                return eSettingsMenuMode_SignedIn;
            }
            else
            {
                return eSettingsMenuMode_SignedOut;
            }
        }
    }
}










/// Shows the online menu again when its sign in state changed.
// 0x838B9478
void BackEndState_OptionsBase::UpdateOnlineStatus()
{
    if (mMenuControl == eMenuControl_Online)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.SetScreenState(mScreenId, mMenuControl);
    }
}

// 0x838B94D0
void BackEndState_OptionsBase::ChangeSelectedAudioSetting(BackEndState_OptionsBase::eUpdateMode mode)
{
    XCORE_ASSERT(mode==eUpdateMode_Up || mode==eUpdateMode_Down);
    XCORE_ASSERT(mMenuIndex>=0 && mMenuIndex<eAudioSettingsItem_Total);

    float dV = (mode == eUpdateMode_Up) ? 0.1f : -0.1f;
    static const float kMaxValue = 1.0f;
    static const float kMinValue = 0.0f;

    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    switch (mMenuIndex)
    {
    case eAudioSettingsItem_Music:
        {
            float settings = profileBackEnd->GetMusicVolume();

            settings += dV;
            if (settings >= kMaxValue)
            {
                settings = kMaxValue;
            }
            if (settings <= kMinValue)
            {
                settings = kMinValue;
            }

            profileBackEnd->SetMusicVolume(settings);
            if (mode == eUpdateMode_Up)
            {
                FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_MUSIC_UP);
            }
            else
            {
                FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_MUSIC_DOWN);
            }
        }
        break;

    case eAudioSettingsItem_SFX:
        {
            float settings = profileBackEnd->GetSFXVolume();

            settings += dV;
            if (settings >= kMaxValue)
            {
                settings = kMaxValue;
            }
            if (settings <= kMinValue)
            {
                settings = kMinValue;
            }

            profileBackEnd->SetSFXVolume(settings);
            if (mode == eUpdateMode_Up)
            {
                FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_SFX_UP);
            }
            else
            {
                FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_SFX_DOWN);
            }
        }
        break;

    case eAudioSettingsItem_Dialogue:
        {
            float settings = profileBackEnd->GetDialogueVolume();

            settings += dV;
            if (settings >= kMaxValue)
            {
                settings = kMaxValue;
            }
            if (settings <= kMinValue)
            {
                settings = kMinValue;
            }

            profileBackEnd->SetDialogueVolume(settings);
            if (mode == eUpdateMode_Up)
            {
                FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_SPEECH_UP);
            }
            else
            {
                FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_SPEECH_DOWN);
            }
        }
        break;
    }
}
// 0x838B97B8
void BackEndState_OptionsBase::ChangeBrightnessSetting(BackEndState_OptionsBase::eUpdateMode mode)
{

    XCORE_ASSERT(mode==eUpdateMode_Up || mode==eUpdateMode_Down);

    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    float dV = (mode == eUpdateMode_Up) ? BRIGHTNESS_STEP_SIZE : -BRIGHTNESS_STEP_SIZE;

    float setting = profileBackEnd->GetScreenBrightness();

    setting += dV;

    if (setting >= MAX_SCREEN_BRIGHTNESS)
    {
        setting = MAX_SCREEN_BRIGHTNESS;
    }
    if (setting <= -MAX_SCREEN_BRIGHTNESS)
    {
        setting = -MAX_SCREEN_BRIGHTNESS;
    }

    if (mode == eUpdateMode_Up)
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_BRIGHTNESS_RIGHT);
    }
    else
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_BRIGHTNESS_LEFT);
    }

    profileBackEnd->SetScreenBrightness(setting);

    cMsgBrightnessValue msg(setting);
    SK8App->GetPresThreadBroadcaster().SendMsg(msg);
}
// 0x838B9930
void BackEndState_OptionsBase::RefreshScreen()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.SetScreenState(mScreenId, mMenuControl);
}


// 0x838B9978
void BackEndState_OptionsBase::DeviceSwitchCallback(int popupid, int index, void *pObject)
{

    if (index != kOptionsBasePopupButton_No)
    {
        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_Memcard_Start_Flow();
        msg->mEntryState = EA::Memcard::MEMCARD_CHANGE_DEVICE;
        manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
    }

}

} // namespace Sk8
