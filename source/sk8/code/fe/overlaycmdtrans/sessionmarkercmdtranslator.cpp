// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SessionMarkerCmdTranslator: Apt command translator of the session marker menu (set, remove, go back).

#include "sessionmarkercmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_game.h"
#include "be/bestates/bestate_manager.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *SessionMarkerCmdTranslator::psMethod_GotoPrevious;
AptNativeFunction *SessionMarkerCmdTranslator::psMethod_SetSessionMarker;
AptNativeFunction *SessionMarkerCmdTranslator::psMethod_RemoveSessionMarker;
AptNativeFunction *SessionMarkerCmdTranslator::psMethod_IsActiveSessionMarker;

// 0x837EE860
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void SessionMarkerCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GotoPrevious);
    APT_REGISTER_METHOD(IsActiveSessionMarker);
    APT_REGISTER_METHOD(SetSessionMarker);
    APT_REGISTER_METHOD(RemoveSessionMarker);
}

// 0x837EE950
/**
  \brief Closes the menu (pops the back-end state).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *SessionMarkerCmdTranslator::sMethod_GotoPrevious(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PopState();
    return AptValueFactory::CreateUndefined();
}

// 0x837EE980
/**
  \brief Closes the menu and sets the session marker.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *SessionMarkerCmdTranslator::sMethod_SetSessionMarker(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PopState();

    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    gameBackEnd->SetSessionMarkerState(true);
    return AptValueFactory::CreateUndefined();
}

// 0x837EE9C8
/**
  \brief Removes the session marker and closes the menu.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *SessionMarkerCmdTranslator::sMethod_RemoveSessionMarker(AptValue *pThis, int nParams)
{
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    gameBackEnd->SetSessionMarkerState(false);
    TheStateManagerBackEnd::Instance().PopState();
    return AptValueFactory::CreateUndefined();
}

// 0x837EEA10
/**
  \brief Whether a session marker is set.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *SessionMarkerCmdTranslator::sMethod_IsActiveSessionMarker(AptValue *pThis, int nParams)
{
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    bool isActive = gameBackEnd->GetSessionMarkerState();
    return AptValueFactory::CreateBoolean(isActive);
}

} // namespace FE
} // namespace Sk8
