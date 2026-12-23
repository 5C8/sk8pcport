// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_OptionsBase: base of the pause and options menu back-end states.

#ifndef BE_BESTATES_OPTIONS_BESTATE_OPTIONSBASE_H
#define BE_BESTATES_OPTIONS_BESTATE_OPTIONSBASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/cac/bestate_cacdetails.h"
#include "pc_settings.h"

namespace Sk8 {
namespace Net {

class OutputEvent;

} // namespace Net

// One brightness step: ten steps over twice MAX_SCREEN_BRIGHTNESS (bestate_cacdetails.h). The /Od units
// compute it in a dynamic initializer from MAX_SCREEN_BRIGHTNESS's storage (0x841FDAF0).
const float BRIGHTNESS_STEP_SIZE = (MAX_SCREEN_BRIGHTNESS * 2.0f) / 10.0f;

/// Base of the pause and options menu states: the pause menu items per menu mode (free skate,
/// events, online, party play, tutorial, demo), the settings, audio, display and online submenus,
/// screen brightness, and the online status (a Net event listener).
class BackEndState_OptionsBase : public BackEndState, protected Net::IEventListener
{
public:
    enum eOptionMenuMode
    {
        eOptionMenuMode_FreeSkate = 0,
        eOptionMenuMode_FreeSkateNoProfile = 1,
        eOptionMenuMode_SinglePlayerEvent = 2,
        eOptionMenuMode_SinglePlayerNoEventInfo = 3,
        eOptionMenuMode_SinglePlayerEventNoChallenge = 4,
        eOptionMenuMode_SinglePlayerEventNoSignUp = 5,
        eOptionMenuMode_OnlineFreeSkate = 6,
        eOptionMenuMode_OnlineEvent = 7,
        eOptionMenuMode_PartyPlay = 8,
        eOptionMenuMode_Tutorial = 9,
        eOptionMenuMode_Demo = 10,
        eOptionMenuMode_DemoChallenge = 11,
        eOptionMenuMode_DemoChallengeNoEventInfo = 12,
        eOptionMenuMode_DemoNoChallenge = 13,
        eOptionMenuMode_DemoTutorial = 14,
        eOptionMenuMode_FirstFilmChallenge = 15,
        eOptionMenuMode_Total = 16,
    };

    enum eOptionMenuItem
    {
        eOptionMenuItem_None = 0,
        eOptionMenuItem_DebugMenu = 1,
        eOptionMenuItem_Resume = 2,
        eOptionMenuItem_Replay = 3,
        eOptionMenuItem_Settings = 4,
        eOptionMenuItem_EventInfo = 5,
        eOptionMenuItem_RestartEvent = 6,
        eOptionMenuItem_LeaveEvent = 7,
        eOptionMenuItem_SkipLesson = 8,
        eOptionMenuItem_ExitTurorial = 9,
        eOptionMenuItem_LeaveSession = 10,
        eOptionMenuItem_HowToPlay = 11,
        eOptionMenuItem_Cheats = 12,
        eOptionMenuItem_DisableCheats = 13,
        eOptionMenuItem_Save = 14,
        eOptionMenuItem_Quit = 15,
        eOptionMenuItem_Total = 16,
    };

    enum eSettingsMenuMode
    {
        eSettingsMenuMode_Career_SignedIn = 0,
        eSettingsMenuMode_Career_SignedOut = 1,
        eSettingsMenuMode_SignedIn = 2,
        eSettingsMenuMode_SignedOut = 3,
        eSettingsMenuMode_Online_SignedIn = 4,
        eSettingsMenuMode_Online_SignedOut = 5,
        eSettingsMenuMode_DEMO = 6,
        eSettingsMenuMode_Total = 7,
    };

    enum eSettingsItem
    {
        eSettingsItem_None = 0,
        eSettingsItem_Audio = 1,
        eSettingsItem_Display = 2,
        eSettingsItem_Online = 3,
        eSettingsItem_Autosave = 4,
        eSettingsItem_SaveDevice = 5,
        eSettingsItem_Rumble = 6,
        eSettingsItem_Total = 7,
    };

    enum eDisplayItem
    {
        eDisplayItem_ScreenBrightness = 0,
        eDisplayItem_DemoTotal = 1,
        eDisplayItem_Subtitle = 1,
        eDisplayItem_CareerTotal = 2,
        eDisplayItem_HUD = 2,
        eDisplayItem_Minimap = 3,
        eDisplayItem_FunMeter = 4,
        eDisplayItem_InGameTotal = 5,
        eDisplayItem_Unit = 5,
        eDisplayItem_Total = 6,
        eDisplayItem_None = 7,
    };

    enum eOnlineMenuMode
    {
        eOnlineMenuMode_Game = 0,
        eOnlineMenuMode_Demo = 1,
        eOnlineMenuMode_Total = 2,
    };

    enum eOnlineItem
    {
        eOnlineItem_None = 0,
        eOnlineItem_AutoSignIn = 1,
        eOnlineItem_Terms = 2,
        eOnlineItem_SignInOut = 3,
        eOnlineItem_Total = 4,
    };

    enum eMenuControl
    {
        eMenuControl_PauseMenu = 0,
        eMenuControl_Settings = 1,
        eMenuControl_Audio = 2,
        eMenuControl_Display = 3,
        eMenuControl_Online = 4,
        eMenuControl_ScreenBrightness = 5,
    };

    enum eAudioSettingsItem
    {
        eAudioSettingsItem_Music = 0,
        eAudioSettingsItem_SFX = 1,
        eAudioSettingsItem_Dialogue = 2,
        eAudioSettingsItem_Total = 3,
    };

    enum eUpdateMode
    {
        eUpdateMode_Up = 0,
        eUpdateMode_Down = 1,
    };

protected:
    BackEndState_OptionsBase::eOptionMenuMode mOptionMenuMode;
    BackEndState_OptionsBase::eMenuControl mMenuControl;
    int mMenuIndex;
    static BackEndState_OptionsBase::eOptionMenuItem mOptionMenus[16][16];
    static BackEndState_OptionsBase::eSettingsItem mSettingsMenus[7][7];
    static BackEndState_OptionsBase::eOnlineItem mOnlineMenus[2][4];
    bool mbValidInput;
private:
    bool mAttached;

public:
    // 0x838EAF80
    BackEndState_OptionsBase()
        : mOptionMenuMode(eOptionMenuMode_FreeSkate),
          mMenuControl(eMenuControl_PauseMenu),
          mMenuIndex(0),
          mAttached(false)
#if defined(SK8_PC_SETTINGS)
          , mPcPage(-1)
#endif
    {
    }

    // 0x838EB008
    virtual void OnMenuHilight(int menuId, int index, const char *pItemText)
    {
        mMenuIndex = index;
    }

    virtual bool OnMenuGetItemEnabled(int menuId, int index);

    const char *GetPauseOptionText(int index) const;

    int GetNumPauseOptions() const;

    bool IsToggleOption(int index) const;

    void UpdateOnlineStatus();

    virtual void OnEnter();

    virtual void OnLeave();

protected:
    const BackEndState_OptionsBase::eSettingsMenuMode GetSettingsMenuMode() const;

    const BackEndState_OptionsBase::eOnlineMenuMode GetOnlineMenuMode() const;

    void ChangeSelectedAudioSetting(BackEndState_OptionsBase::eUpdateMode mode);

    void ChangeBrightnessSetting(BackEndState_OptionsBase::eUpdateMode mode);

    void RefreshScreen();

    static void DeviceSwitchCallback(int popupid, int index, void *pObject);

#if defined(SK8_PC_SETTINGS)
    /// PC port: the PC row (pc_settings.h) at index of the current page, or -1 (one of the game's rows, or a page
    /// without PC rows). gameRows: the number of the game's own rows on the page; -1 = this class's count.
    int PcRow(int index, int gameRows = -1) const;

    /// The PcSettings::Page whose rows the current menu shows (after the game's rows, or alone on a PC page), or -1.
    int PcPage() const;

    /// Left / Right (dir -1 / +1) or A (0) on a PC row: changes it (or, A on a link row, opens its PC page) and
    /// shows the menu again.
    void ChangePcRow(int pcRow, int dir);

    /// Back on a PC page: to the Settings menu (EFFECTS: to DISPLAY SETTINGS). False when no PC page is open.
    bool PcBack();

    /// Moves the movie's menu selection to the first row (before a PC page opens or closes).
    void PcPickerToTop();

    /// The open PC page (PcSettings::kPage_Video / kPage_Controls, drawn with the Display / Settings screen state),
    /// or -1.
    int mPcPage;
#endif

private:
    /// The number of the game's own items of the current menu (GetNumPauseOptions without the PC rows).
    int GameNumPauseOptions() const;

    void AttachListener();

    void DetachListener();

    virtual void OnEvent(const Net::OutputEvent &event);

    // 0x838EB028
    virtual void OnMessage(const Net::Ptr<Net::Message> &message, __int64 srcId)
    {
    }
};

} // namespace Sk8

#endif // BE_BESTATES_OPTIONS_BESTATE_OPTIONSBASE_H
