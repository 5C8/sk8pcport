// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::PopupCmdTranslator: the "Popup" Apt command translator, which gives the popup screens the open popup's
/// title, description, options, default selection and cancelability, and the teleporter popup's texts.

#include "popupcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_popup.h"
#include "be/bestates/common/bestate_teleporter.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the popup and teleporter states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *PopupCmdTranslator::psMethod_GetTitle;
AptNativeFunction *PopupCmdTranslator::psMethod_GetDescription;
AptNativeFunction *PopupCmdTranslator::psMethod_GetNumOptions;
AptNativeFunction *PopupCmdTranslator::psMethod_GetDefaultSelection;
AptNativeFunction *PopupCmdTranslator::psMethod_GetOption;
AptNativeFunction *PopupCmdTranslator::psMethod_IsPopupCancelable;
AptNativeFunction *PopupCmdTranslator::psMethod_GetTeleporterPopupTitle;
AptNativeFunction *PopupCmdTranslator::psMethod_GetTeleporterPopupDescription;

// 0x837C30D8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void PopupCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetTitle);
    APT_REGISTER_METHOD(GetDescription);
    APT_REGISTER_METHOD(GetNumOptions);
    APT_REGISTER_METHOD(GetOption);
    APT_REGISTER_METHOD(IsPopupCancelable);
    APT_REGISTER_METHOD(GetDefaultSelection);

    APT_REGISTER_METHOD(GetTeleporterPopupTitle);
    APT_REGISTER_METHOD(GetTeleporterPopupDescription);
}

// 0x837C3298
/**
  \brief The open popup's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string.
*/
AptValue *PopupCmdTranslator::sMethod_GetTitle(AptValue *pThis, int nParams)
{
    BackEndState_Popup *pPopup = static_cast<BackEndState_Popup *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Popup));
    return AptValueFactory::CreateString(pPopup->GetTitle());
}

// 0x837C32D8
/**
  \brief The open popup's description.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The description as a string.
*/
AptValue *PopupCmdTranslator::sMethod_GetDescription(AptValue *pThis, int nParams)
{
    BackEndState_Popup *pPopup = static_cast<BackEndState_Popup *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Popup));
    return AptValueFactory::CreateString(pPopup->GetDescription());
}

// 0x837C3318
/**
  \brief The number of options the open popup offers.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The option count as an integer.
*/
AptValue *PopupCmdTranslator::sMethod_GetNumOptions(AptValue *pThis, int nParams)
{
    BackEndState_Popup *pPopup = static_cast<BackEndState_Popup *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Popup));
    return AptValueFactory::CreateInteger(pPopup->GetNumOptions());
}

// 0x837C3360
/**
  \brief The option the open popup selects first.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The option index as an integer.
*/
AptValue *PopupCmdTranslator::sMethod_GetDefaultSelection(AptValue *pThis, int nParams)
{
    BackEndState_Popup *pPopup = static_cast<BackEndState_Popup *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Popup));
    return AptValueFactory::CreateInteger(pPopup->GetDefaultSelection());
}

// 0x837C33A0
/**
  \brief The text of one of the open popup's options.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the option index.
  \return         The option text as a string.
*/
AptValue *PopupCmdTranslator::sMethod_GetOption(AptValue *pThis, int nParams)
{
    BackEndState_Popup *pPopup = static_cast<BackEndState_Popup *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Popup));
    int index = GetIntParam(0);
    return AptValueFactory::CreateString(pPopup->GetOption(index));
}

// 0x837C33F0
/**
  \brief Whether the open popup can be cancelled.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *PopupCmdTranslator::sMethod_IsPopupCancelable(AptValue *pThis, int nParams)
{
    BackEndState_Popup *pPopup = static_cast<BackEndState_Popup *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Popup));
    return AptValueFactory::CreateBoolean(pPopup->GetIsPopupCancelable());
}

// 0x837C3430
/**
  \brief The teleporter popup's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string.
*/
AptValue *PopupCmdTranslator::sMethod_GetTeleporterPopupTitle(AptValue *pThis, int nParams)
{
    BackEndState_Teleporter *beTeleporter = static_cast<BackEndState_Teleporter *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Teleporter));

    return AptValueFactory::CreateString(beTeleporter->GetTitle());
}

// 0x837C3470
/**
  \brief The teleporter popup's description.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The description as a string.
*/
AptValue *PopupCmdTranslator::sMethod_GetTeleporterPopupDescription(AptValue *pThis, int nParams)
{
    BackEndState_Teleporter *beTeleporter = static_cast<BackEndState_Teleporter *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Teleporter));

    return AptValueFactory::CreateString(beTeleporter->GetDescription());
}

} // namespace FE
} // namespace Sk8
