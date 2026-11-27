// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MainMenuOptionsCmdTranslator: Apt command translator of the pause / main menu options overlay (option
/// list and toggles, audio volumes and brightness as percentages, online flag, random loading tip).

#include "mainmenuoptionscmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_mainmenuoptions.h"
#include "net/NetUtil.h"
#include "rw/math/random.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

char MainMenuOptionsCmdTranslator::mTipsHALID[64];
AptNativeFunction *MainMenuOptionsCmdTranslator::psMethod_GetNumOptions;
AptNativeFunction *MainMenuOptionsCmdTranslator::psMethod_GetOptionText;
AptNativeFunction *MainMenuOptionsCmdTranslator::psMethod_GetAudioSetting;
AptNativeFunction *MainMenuOptionsCmdTranslator::psMethod_GetBrightnessSetting;
AptNativeFunction *MainMenuOptionsCmdTranslator::psMethod_GetIsOnlineGame;
AptNativeFunction *MainMenuOptionsCmdTranslator::psMethod_GetTip;
AptNativeFunction *MainMenuOptionsCmdTranslator::psMethod_IsToggleOptionSelected;

// 0x837F3F10
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void MainMenuOptionsCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetNumOptions);
    APT_REGISTER_METHOD(GetOptionText);

    APT_REGISTER_METHOD(GetAudioSetting);
    APT_REGISTER_METHOD(GetBrightnessSetting);

    APT_REGISTER_METHOD(GetIsOnlineGame);
    APT_REGISTER_METHOD(GetTip);
    APT_REGISTER_METHOD(IsToggleOptionSelected);
}

// 0x837F40A0
/**
  \brief The number of menu options.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *MainMenuOptionsCmdTranslator::sMethod_GetNumOptions(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_MainMenuOptions *options = static_cast<Sk8::BackEndState_MainMenuOptions *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MainMenuOptions));
    int numPauseOptions = options->GetNumPauseOptions();
    return AptValueFactory::CreateInteger(numPauseOptions);
}

// 0x837F40E8
/**
  \brief A menu option's text.
  \param pThis    Unused.
  \param nParams  One: the option index (parameter 0).
  \return         The text as a string.
*/
AptValue *MainMenuOptionsCmdTranslator::sMethod_GetOptionText(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_MainMenuOptions *options = static_cast<Sk8::BackEndState_MainMenuOptions *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MainMenuOptions));
    const char *pOption = options->GetPauseOptionText(index);
    return AptValueFactory::CreateString(pOption);
}

// 0x837F4140
/**
  \brief An audio volume (music, sound effects or dialogue) as a percentage.
  \param pThis    Unused.
  \param nParams  One: the setting (eAudioSettingsItem, parameter 0).
  \return         The volume (0 to 100) as an integer; 0 for an unknown setting.
*/
AptValue *MainMenuOptionsCmdTranslator::sMethod_GetAudioSetting(AptValue *pThis, int nParams)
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

// 0x837F4260
/**
  \brief The screen brightness as a percentage of its range (-MAX_SCREEN_BRIGHTNESS to +MAX_SCREEN_BRIGHTNESS).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The percentage as an integer.
*/
AptValue *MainMenuOptionsCmdTranslator::sMethod_GetBrightnessSetting(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    float setting = profileBackEnd->GetScreenBrightness();

    // Map [-MAX, +MAX] onto [0, 1].
    float scaledsetting = (setting + MAX_SCREEN_BRIGHTNESS) / (2.0f * MAX_SCREEN_BRIGHTNESS);
    int convertedsetting = static_cast<int>(scaledsetting * 100.0f);

    return AptValueFactory::CreateInteger(convertedsetting);
}

// 0x837F4308
/**
  \brief Whether an online game is running.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *MainMenuOptionsCmdTranslator::sMethod_GetIsOnlineGame(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateBoolean(Sk8::Net::IsInOnlineGame());
}

// 0x837F4338
/**
  \brief Picks a random menu tip.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The tip's string ID ("ID_PAUSEMENU_HINT_01" to "_15") as a string.
*/
AptValue *MainMenuOptionsCmdTranslator::sMethod_GetTip(AptValue *pThis, int nParams)
{
    const int MAX_TIPS = 15;
    int index = rw::math::Random() % MAX_TIPS;
    rw::core::stdc::Sprintf(mTipsHALID, "ID_PAUSEMENU_HINT_%02d", index + 1);
    return AptValueFactory::CreateString(mTipsHALID);
}

// 0x837F43A8
/**
  \brief Whether a menu option is an on/off toggle that is on.
  \param pThis    Unused.
  \param nParams  One: the option index (parameter 0).
  \return         A boolean.
*/
AptValue *MainMenuOptionsCmdTranslator::sMethod_IsToggleOptionSelected(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_MainMenuOptions *options = static_cast<Sk8::BackEndState_MainMenuOptions *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MainMenuOptions));

    return AptValueFactory::CreateBoolean(options->IsToggleOption(index));
}

} // namespace FE
} // namespace Sk8
