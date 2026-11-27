// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::PauseMenuCmdTranslator: Apt command translator of the pause menu (options, cheats, audio volumes and
/// brightness as percentages, volume mode, online flag, random tip).

#include "pausemenucmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/options/bestate_cheats.h"
#include "be/bestates/options/bestate_options.h"
#include "be/bestates/options/bestate_optionsbase.h"
#include "fe/fe.h"
#include "net/NetUtil.h"
#include "rw/math/random.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

char PauseMenuCmdTranslator::mTipsHALID[64];
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetNumPauseOptions;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetPauseOptionText;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetNumCheatItems;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetCheatDescText;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetCheatDescTitleText;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetCheatItemText;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetCheatUnlockText;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetAudioSetting;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetBrightnessSetting;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetVolumeMode;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetIsOnlineGame;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_GetTip;
AptNativeFunction *PauseMenuCmdTranslator::psMethod_IsToggleOptionSelected;

// 0x837DF1E8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void PauseMenuCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetNumPauseOptions);
    APT_REGISTER_METHOD(GetPauseOptionText);

    APT_REGISTER_METHOD(GetNumCheatItems);
    APT_REGISTER_METHOD(GetCheatDescText);
    APT_REGISTER_METHOD(GetCheatDescTitleText);
    APT_REGISTER_METHOD(GetCheatItemText);
    APT_REGISTER_METHOD(GetCheatUnlockText);

    APT_REGISTER_METHOD(GetAudioSetting);
    APT_REGISTER_METHOD(GetBrightnessSetting);
    APT_REGISTER_METHOD(GetVolumeMode);

    APT_REGISTER_METHOD(GetIsOnlineGame);
    APT_REGISTER_METHOD(GetTip);
    APT_REGISTER_METHOD(IsToggleOptionSelected);
}

// 0x837DF4B0
/**
  \brief The number of pause menu options.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetNumPauseOptions(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Options *options = static_cast<Sk8::BackEndState_Options *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Options));
    int numPauseOptions = options->GetNumPauseOptions();
    return AptValueFactory::CreateInteger(numPauseOptions);
}

// 0x837DF4F8
/**
  \brief A pause menu option's text.
  \param pThis    Unused.
  \param nParams  One: the option index (parameter 0).
  \return         The text as a string.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetPauseOptionText(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_Options *options = static_cast<Sk8::BackEndState_Options *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Options));
    const char *pOption = options->GetPauseOptionText(index);
    return AptValueFactory::CreateString(pOption);
}

// 0x837DF550
/**
  \brief The number of cheats in the cheats menu.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetNumCheatItems(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Cheats *cheats = static_cast<Sk8::BackEndState_Cheats *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Cheats));
    int numOptions = cheats->GetNumCheatItems();
    return AptValueFactory::CreateInteger(numOptions);
}

// 0x837DF598
/**
  \brief A cheat's description.
  \param pThis    Unused.
  \param nParams  One: the cheat index (parameter 0).
  \return         The text as a string.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetCheatDescText(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_Cheats *cheats = static_cast<Sk8::BackEndState_Cheats *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Cheats));
    const char *pOption = cheats->GetCheatDescText(index);
    return AptValueFactory::CreateString(pOption);
}

// 0x837DF5F0
/**
  \brief A cheat's description title.
  \param pThis    Unused.
  \param nParams  One: the cheat index (parameter 0).
  \return         The text as a string.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetCheatDescTitleText(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_Cheats *cheats = static_cast<Sk8::BackEndState_Cheats *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Cheats));
    const char *pOption = cheats->GetCheatDescTitleText(index);
    return AptValueFactory::CreateString(pOption);
}

// 0x837DF648
/**
  \brief A cheat's menu text.
  \param pThis    Unused.
  \param nParams  One: the cheat index (parameter 0).
  \return         The text as a string.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetCheatItemText(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_Cheats *cheats = static_cast<Sk8::BackEndState_Cheats *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Cheats));
    const char *pOption = cheats->GetCheatItemText(index);
    return AptValueFactory::CreateString(pOption);
}

// 0x837DF6A0
/**
  \brief The text shown when a cheat is unlocked.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetCheatUnlockText(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Cheats *cheats = static_cast<Sk8::BackEndState_Cheats *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Cheats));
    const char *pOption = cheats->GetCheatUnlockText();
    return AptValueFactory::CreateString(pOption);
}

// 0x837DF6E8
/**
  \brief An audio volume (music, sound effects or dialogue) as a percentage.
  \param pThis    Unused.
  \param nParams  One: the setting (eAudioSettingsItem, parameter 0).
  \return         The volume (0 to 100) as an integer; 0 for an unknown setting.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetAudioSetting(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_OptionsBase::eAudioSettingsItem index = static_cast<Sk8::BackEndState_OptionsBase::eAudioSettingsItem>(GetIntParam(0));
    int setting;

    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    profileBackEnd->GetMusicVolume();  // result unused (in the binary too)

    switch (index)
    {
    case Sk8::BackEndState_OptionsBase::eAudioSettingsItem_Music:
        {
            setting = static_cast<int>(profileBackEnd->GetMusicVolume() * 100.0f);
        }
        break;
    case Sk8::BackEndState_OptionsBase::eAudioSettingsItem_SFX:
        {
            setting = static_cast<int>(profileBackEnd->GetSFXVolume() * 100.0f);
        }
        break;
    case Sk8::BackEndState_OptionsBase::eAudioSettingsItem_Dialogue:
        {
            setting = static_cast<int>(profileBackEnd->GetDialogueVolume() * 100.0f);
        }
        break;
    default:
        setting = 0;
        break;
    }
    return AptValueFactory::CreateInteger(setting);
}

// 0x837DF808
/**
  \brief The screen brightness as a percentage of its range (-MAX_SCREEN_BRIGHTNESS to +MAX_SCREEN_BRIGHTNESS).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The percentage as an integer.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetBrightnessSetting(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    float setting = profileBackEnd->GetScreenBrightness();

    // Map [-MAX, +MAX] onto [0, 1].
    float scaledsetting = (setting + MAX_SCREEN_BRIGHTNESS) / (2.0f * MAX_SCREEN_BRIGHTNESS);
    int convertedsetting = static_cast<int>(scaledsetting * 100.0f);

    return AptValueFactory::CreateInteger(convertedsetting);
}

// 0x837DF8B0
/**
  \brief The audio volume mode.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The mode (eVolumeMode) as an integer.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetVolumeMode(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    Sk8::BE::eVolumeMode mode = profileBackEnd->GetVolumeMode();

    return AptValueFactory::CreateInteger(mode);
}

// 0x837DF8F8
/**
  \brief Whether an online game is running.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetIsOnlineGame(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateBoolean(Sk8::Net::IsInOnlineGame());
}

// 0x837DF928
/**
  \brief Picks a random pause menu tip; the downloadable demo re-rolls (up to 100 times) tips about features it lacks.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The tip's string ID ("ID_PAUSEMENU_HINT_01" to "_36") as a string.
*/
AptValue *PauseMenuCmdTranslator::sMethod_GetTip(AptValue *pThis, int nParams)
{
    const int MAX_TIPS = 36;
    int index = rw::math::Random() % MAX_TIPS;
    if (kbEnableDownloadableDEMO)
    {
        // Tip numbers the demo must not show.
        int ommit[15] = { 5, 6, 7, 8, 10, 12, 14, 15, 16, 17, 18, 22, 23, 35, 36 };
        int size = 15;
        int exitCount = 100;
        while (exitCount != 0)
        {
            exitCount--;
            bool found = false;
            for (int i = 0; i < size; i++)
            {
                if (index + 1 == ommit[i])
                {
                    index = rw::math::Random() % MAX_TIPS;
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                // The tip is allowed: stop.
                exitCount = 0;
            }
        }
    }
    rw::core::stdc::Sprintf(mTipsHALID, "ID_PAUSEMENU_HINT_%02d", index + 1);
    return AptValueFactory::CreateString(mTipsHALID);
}

// 0x837DFAE0
/**
  \brief Whether a pause menu option is an on/off toggle that is on.
  \param pThis    Unused.
  \param nParams  One: the option index (parameter 0).
  \return         A boolean.
*/
AptValue *PauseMenuCmdTranslator::sMethod_IsToggleOptionSelected(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_Options *options = static_cast<Sk8::BackEndState_Options *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Options));

    return AptValueFactory::CreateBoolean(options->IsToggleOption(index));
}

} // namespace FE
} // namespace Sk8
