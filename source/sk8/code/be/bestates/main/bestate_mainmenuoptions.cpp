// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MainMenuOptions: the settings screen reached from the main menu.

#include "bestate_mainmenuoptions.h"

#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "generated/eventsys/messages/cmsgfunmetertoggle.h"
#include "generated/eventsys/messages/cmsgrumblestate.h"
#include "input/inputman.h"
#include "input/vibration.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "net/net.h"
#include "net/NetUtil.h"
#include "sim/sim.h"

/// OnlineGameSignOutCallback: the popup button that confirms signing out (name reconstructed).
enum { kMainMenuOptionsSignOut_Confirm = 0 };

namespace Sk8 {

/// Items of the display settings page from the main menu: subtitles, fun meter and units (the rest unused).
BackEndState_OptionsBase::eDisplayItem BackEndState_MainMenuOptions::mDisplaySettingItems[6] =
{
    BackEndState_OptionsBase::eDisplayItem_Subtitle,
    BackEndState_OptionsBase::eDisplayItem_FunMeter,
    BackEndState_OptionsBase::eDisplayItem_Unit,
    BackEndState_OptionsBase::eDisplayItem_None
};

#line 20
// 0x838B6CB0
void BackEndState_MainMenuOptions::OnEnter()
{
    BackEndState_OptionsBase::OnEnter();
    mMenuControl = eMenuControl_Settings;
    mMenuIndex = 0;

    OpenScreen(FE::eSk8FEScreenState_MainMenuOptions, NULL);
}


// 0x838B6D10
void BackEndState_MainMenuOptions::OnLeave()
{
    BackEndState_OptionsBase::OnLeave();
    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_MENU_OUTRO);
    CloseScreen(false);
}

// 0x838B6D60
void BackEndState_MainMenuOptions::OnUpdate(unsigned int dT)
{
}
/// Back leaves a sub page (from the settings page: back to the main menu); left/right toggle the
/// selected option or change the selected audio or brightness setting.
// 0x838B6D70
bool BackEndState_MainMenuOptions::ReceiveInput(int screenid, int keycode, int controller)
{
#if defined(SK8_PC_SETTINGS)
    if (keycode == FE::eAptInput_AptPrevious && PcBack())
    {
        return false;
    }
#endif
    if (keycode == FE::eAptInput_AptPrevious)
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_MENU_CANCEL);

        if (mMenuControl == eMenuControl_Settings)
        {
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetState(FE::eSk8HUDState_MainMenu, -1);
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
#if defined(SK8_PC_SETTINGS)
    else if ((keycode == FE::eAptInput_AptLeft || keycode == FE::eAptInput_AptRight) && MainPcRow(mMenuIndex) >= 0)
    {
        ChangePcRow(MainPcRow(mMenuIndex), keycode == FE::eAptInput_AptLeft ? -1 : 1);
    }
#endif
    else if (keycode == FE::eAptInput_AptLeft || keycode == FE::eAptInput_AptRight)
    {
        if (mMenuControl == eMenuControl_Settings || mMenuControl == eMenuControl_Display || mMenuControl == eMenuControl_Online)
        {
            ToggleOption();
        }
        else if (mMenuControl == eMenuControl_Audio)
        {
            if (keycode == FE::eAptInput_AptLeft)
            {
                ChangeSelectedAudioSetting(eUpdateMode_Down);
            }
            else
            {
                ChangeSelectedAudioSetting(eUpdateMode_Up);
            }
        }
        else if (mMenuControl == eMenuControl_ScreenBrightness)
        {
            if (keycode == FE::eAptInput_AptLeft)
            {
                ChangeBrightnessSetting(eUpdateMode_Down);
            }
            else
            {
                ChangeBrightnessSetting(eUpdateMode_Up);
            }
        }
    }

    return false;
}










/// On the settings page opens the chosen sub page (or the save device popup); on the online page
/// shows the terms of service or signs in/out.
// 0x838B6F48
void BackEndState_MainMenuOptions::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();

#if defined(SK8_PC_SETTINGS)
    if (MainPcRow(index) >= 0)
    {
        ChangePcRow(MainPcRow(index), 0);
        return;
    }
#endif

    if (mMenuControl == eMenuControl_Settings)
    {
        eSettingsMenuMode menuMode = GetSettingsMenuMode();
        switch (mSettingsMenus[menuMode][index])
        {
            case eSettingsItem_Audio:
                mMenuControl = eMenuControl_Audio;
                break;

            case eSettingsItem_Display:
                mMenuControl = eMenuControl_Display;
                break;

            case eSettingsItem_Online:
                mMenuControl = eMenuControl_Online;
                break;

            case eSettingsItem_SaveDevice:
            {
                FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
                fe.OpenPopup(FE::eSk8FEPopup_MemoryCard_SwitchWarning, BackEndState_OptionsBase::DeviceSwitchCallback);
                break;
            }
        }

        mMenuIndex = 0;
        fe.SetScreenState(mScreenId, mMenuControl);
    }
    else if (mMenuControl == eMenuControl_Online)
    {
        eOnlineMenuMode menuMode = GetOnlineMenuMode();
        switch (mOnlineMenus[menuMode][mMenuIndex])
        {
            case eOnlineItem_SignInOut:
                if (Net::IsConnected())
                {
                    SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().PostEvent(Net::InputEvent_Disconnect());
                }
                else
                {
                    Flow::Manager &manager = SK8App->GetFlowMan();
                    Flow::StateMessage_EnterOnline *enterOnline = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_EnterOnline();
                    manager.SendMessage(Net::Ptr<Flow::StateMessage>(enterOnline));
                }
                break;

            case eOnlineItem_Terms:
            {
                Flow::StateMessage_ViewTOS *tos = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_ViewTOS();
                SK8App->GetFlowMan().SendMessage(tos);
                break;
            }
        }
    }
}

















/// Toggles the selected option of the settings, display or online page in the profile, refreshes the
/// screen and plays the on/off sound; turning rumble on gives the locked controller a test rumble.
// 0x838B7228
void BackEndState_MainMenuOptions::ToggleOption()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    if (mMenuControl == eMenuControl_Settings)
    {
        eSettingsMenuMode menuMode = GetSettingsMenuMode();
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
                    // Turned off.
                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_OFF);
                }
                else
                {
                    FE::GlobalFEPlaySound(FE::FE_SOUND_OPTIONS_ON);

                    // Turned on: a short test rumble on the controller that pressed start.
                    const float kLowFrequency = 0.5f;
                    const float kHighFrequency = 0.5f;
                    const float kDecayRate = 5.0f;

                    int controllerIndex = fe.GetControllerManager().GetLockedControllerPort();
                    Input::Vibration *pVibration = SK8App->GetInputManager()->GetVibration(controllerIndex);

                    XCORE_ASSERT_MSG(pVibration != NULL, "No Vibration controler for contol index %d.", controllerIndex);
                    pVibration->Rumble(kLowFrequency, kHighFrequency, kDecayRate);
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
        switch (mDisplaySettingItems[mMenuIndex])
        {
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

            case eDisplayItem_Unit:
            {
                // Metric <-> imperial.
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

                cMsgFunMeterToggle msg(profileBackEnd->GetFunMeter());
                SK8App->GetPresThreadBroadcaster().SendMsg(msg);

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
        eOnlineMenuMode menuMode = GetOnlineMenuMode();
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
}

/// Popup callback: the confirm button signs out of online play.
// 0x838B76A8
void BackEndState_MainMenuOptions::OnlineGameSignOutCallback(int popupid, int index, void *pObject)
{
    switch (index)
    {
        case kMainMenuOptionsSignOut_Confirm:
            SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().PostEvent(Net::InputEvent_Disconnect());
            break;
    }
}

/// On the display page the text of the page's own items; otherwise the base class's.
// 0x838B7710
#if defined(SK8_PC_SETTINGS)
int BackEndState_MainMenuOptions::NumDisplaySettingItems()
{
    int count = 0;
    while (count < eDisplayItem_Total && mDisplaySettingItems[count] != eDisplayItem_None)
    {
        ++count;
    }
    return count;
}

int BackEndState_MainMenuOptions::MainPcRow(int index) const
{
    return PcRow(index, mMenuControl == eMenuControl_Display && mPcPage < 0 ? NumDisplaySettingItems() : -1);
}
#endif

const char *BackEndState_MainMenuOptions::GetPauseOptionText(int index) const
{
#if defined(SK8_PC_SETTINGS)
    if (MainPcRow(index) >= 0)
    {
        return PcSettings::GetText(static_cast<PcSettings::Page>(PcPage()), MainPcRow(index));
    }
#endif
    if (mMenuControl == eMenuControl_Display)
    {
        return BackEndState_OptionsBase::GetPauseOptionText(mDisplaySettingItems[index]);
    }
    else
    {
        return BackEndState_OptionsBase::GetPauseOptionText(index);
    }
}

/// On the display page the number of the page's own items (up to eDisplayItem_None); otherwise the base class's.
// 0x838B7778
int BackEndState_MainMenuOptions::GetNumPauseOptions() const
{
#if defined(SK8_PC_SETTINGS)
    if (mMenuControl == eMenuControl_Display && mPcPage < 0)
#else
    if (mMenuControl == eMenuControl_Display)
#endif
    {
        int count = 0;
        for (count = 0; count < eDisplayItem_Total; ++count)
        {
            if (mDisplaySettingItems[count] == eDisplayItem_None)
                break;
        }
#if defined(SK8_PC_SETTINGS)
        count += PcSettings::GetCount(PcSettings::kPage_DisplayExtra);
#endif
        return count;
    }
    else
    {
        return BackEndState_OptionsBase::GetNumPauseOptions();
    }
}

/// On the display page whether the page's own item toggles; otherwise the base class's answer.
// 0x838B7810
bool BackEndState_MainMenuOptions::IsToggleOption(int index) const
{
#if defined(SK8_PC_SETTINGS)
    if (MainPcRow(index) >= 0)
    {
        return PcPage() != PcSettings::kPage_SettingsLinks;
    }
#endif
    if (mMenuControl == eMenuControl_Display)
    {
        return BackEndState_OptionsBase::IsToggleOption(mDisplaySettingItems[index]);
    }
    else
    {
        return BackEndState_OptionsBase::IsToggleOption(index);
    }
}

} // namespace Sk8
