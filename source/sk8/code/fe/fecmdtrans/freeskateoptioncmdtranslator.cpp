// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::FreeSkateOptionCmdTranslator: the "FreeSkateOption" Apt command translator, which lets the free skate
/// setup screen pick the character, the location and the traffic, pedestrian and security settings through the
/// free skate option back-end state.

#include "freeskateoptioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_freeskateoption.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the free skate option state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_MoreTraffic;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_LessTraffic;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_GetTrafficSetting;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_MorePedestrian;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_LessPedestrian;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_GetPedestrianSetting;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_ToggleSecuritySetting;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_GetSecuritySetting;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_IsSecurityLocked;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_NextCharacter;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_PreviousCharacter;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_GetCharacterName;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_GetCharacterImageFile;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_NextLocation;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_PreviousLocation;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_GetLocationName;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_GetLocationImageFile;
AptNativeFunction *FreeSkateOptionCmdTranslator::psMethod_IsProceedEnabled;

// 0x837DE9A0
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void FreeSkateOptionCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(MoreTraffic);
    APT_REGISTER_METHOD(LessTraffic);
    APT_REGISTER_METHOD(GetTrafficSetting);
    APT_REGISTER_METHOD(MorePedestrian);
    APT_REGISTER_METHOD(LessPedestrian);
    APT_REGISTER_METHOD(GetPedestrianSetting);
    APT_REGISTER_METHOD(ToggleSecuritySetting);
    APT_REGISTER_METHOD(GetSecuritySetting);
    APT_REGISTER_METHOD(IsSecurityLocked);
    APT_REGISTER_METHOD(NextCharacter);
    APT_REGISTER_METHOD(PreviousCharacter);
    APT_REGISTER_METHOD(GetCharacterName);
    APT_REGISTER_METHOD(GetCharacterImageFile);
    APT_REGISTER_METHOD(NextLocation);
    APT_REGISTER_METHOD(PreviousLocation);
    APT_REGISTER_METHOD(GetLocationName);
    APT_REGISTER_METHOD(GetLocationImageFile);
    APT_REGISTER_METHOD(IsProceedEnabled);
}

// 0x837DED68
/**
  \brief Raises the traffic setting one step.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_MoreTraffic(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    freeSkateBE->MoreTraffic();
    return AptValueFactory::CreateUndefined();
}

// 0x837DEDA8
/**
  \brief Lowers the traffic setting one step.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_LessTraffic(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    freeSkateBE->LessTraffic();
    return AptValueFactory::CreateUndefined();
}

// 0x837DEDE8
/**
  \brief The traffic setting.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The setting as a float.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_GetTrafficSetting(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    return AptValueFactory::CreateFloat(freeSkateBE->GetTrafficSetting());
}

// 0x837DEE28
/**
  \brief Raises the pedestrian setting one step.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_MorePedestrian(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    freeSkateBE->MorePedestrian();
    return AptValueFactory::CreateUndefined();
}

// 0x837DEE68
/**
  \brief Lowers the pedestrian setting one step.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_LessPedestrian(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    freeSkateBE->LessPedestrian();
    return AptValueFactory::CreateUndefined();
}

// 0x837DEEA8
/**
  \brief The pedestrian setting.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The setting as a float.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_GetPedestrianSetting(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    return AptValueFactory::CreateFloat(freeSkateBE->GetPedestrianSetting());
}

// 0x837DEEE8
/**
  \brief Toggles the security setting.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_ToggleSecuritySetting(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    freeSkateBE->ToggleSecuritySetting();
    return AptValueFactory::CreateUndefined();
}

// 0x837DEF28
/**
  \brief The security setting (on or off).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The flag as a boolean.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_GetSecuritySetting(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    return AptValueFactory::CreateBoolean(freeSkateBE->GetSecuritySetting());
}

// 0x837DEF68
/**
  \brief Whether the security setting is still locked.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The flag as a boolean.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_IsSecurityLocked(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    return AptValueFactory::CreateBoolean(freeSkateBE->IsSecurityLocked());
}

// 0x837DEFA8
/**
  \brief Selects the next character.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_NextCharacter(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    freeSkateBE->NextCharacter();
    return AptValueFactory::CreateUndefined();
}

// 0x837DEFE8
/**
  \brief Selects the previous character.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_PreviousCharacter(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    freeSkateBE->PreviousCharacter();
    return AptValueFactory::CreateUndefined();
}

// 0x837DF028
/**
  \brief The name of the selected character.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_GetCharacterName(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    return AptValueFactory::CreateString(freeSkateBE->GetCharacterName());
}

// 0x837DF068
/**
  \brief The image file of the selected character.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_GetCharacterImageFile(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    return AptValueFactory::CreateString(freeSkateBE->GetCharacterImageFile());
}

// 0x837DF0A8
/**
  \brief Selects the next location.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_NextLocation(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    freeSkateBE->NextLocation();
    return AptValueFactory::CreateUndefined();
}

// 0x837DF0E8
/**
  \brief Selects the previous location.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_PreviousLocation(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    freeSkateBE->PreviousLocation();
    return AptValueFactory::CreateUndefined();
}

// 0x837DF128
/**
  \brief The name of the selected location.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_GetLocationName(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    return AptValueFactory::CreateString(freeSkateBE->GetLocationName());
}

// 0x837DF168
/**
  \brief The image file of the selected location.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_GetLocationImageFile(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    return AptValueFactory::CreateString(freeSkateBE->GetLocationImageFile());
}

// 0x837DF1A8
/**
  \brief Whether the screen's proceed action is enabled.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The flag as a boolean.
*/
AptValue *FreeSkateOptionCmdTranslator::sMethod_IsProceedEnabled(AptValue *pThis, int nParams)
{
    BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_FreeSkateOption));
    return AptValueFactory::CreateBoolean(freeSkateBE->IsProceedEnabled());
}

} // namespace FE
} // namespace Sk8
