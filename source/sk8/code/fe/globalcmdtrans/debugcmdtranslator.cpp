// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::DebugCmdTranslator: the "Debug" Apt command translator, through which the Flash screens register and
/// deregister their names with Juice and with the front end's debug screen list.

#include "debugcmdtranslator.h"

#include "aptvaluefactory.h"
#include "fe/fe.h"
#include "juice/juiceskatefemanager.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton (owner of the debug screen list).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The Juice skate front-end manager singleton (shows the current screen name).
typedef SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> > TheJuiceSkateFEManager;

AptNativeFunction *DebugCmdTranslator::psMethod_RegisterScreenName;
AptNativeFunction *DebugCmdTranslator::psMethod_DeregisterScreenName;

// 0x837F7E28
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void DebugCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(RegisterScreenName);
    APT_REGISTER_METHOD(DeregisterScreenName);
}

// 0x837F7EB0
/**
  \brief Tells Juice the name of the screen just opened and adds it to the front end's debug screen list.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the screen name.
  \return         Undefined.
*/
#line 32
AptValue *DebugCmdTranslator::sMethod_RegisterScreenName(AptValue *pThis, int nParams)
{
    // Juice keeps its own copy of the name for its debug display.
    eastl::basic_string<char, eastl::allocator> juiceScreenName(GetStringParam(0));
    TheJuiceSkateFEManager::Get().SetScreenName(juiceScreenName.c_str());

    // The binary copies parameter 0 a second time instead of reusing the first copy
    // (kept as it is).
    eastl::basic_string<char, eastl::allocator> screenName(GetStringParam(0));

    XCORE_PRINT("FE", "DebugCmdTranslator::RegisterScreenName %s", screenName.c_str());

    FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.AddScreenToDebugList(screenName.c_str());

    return AptValueFactory::CreateUndefined();
}

// 0x837F7FA0
/**
  \brief Removes a closed screen's name from the front end's debug screen list.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the screen name.
  \return         Undefined.
*/
#line 50
AptValue *DebugCmdTranslator::sMethod_DeregisterScreenName(AptValue *pThis, int nParams)
{
    // Copied: GetStringParam returns a shared string that the next call overwrites.
    eastl::basic_string<char, eastl::allocator> screenName(GetStringParam(0));
    XCORE_PRINT("FE", "DebugCmdTranslator::DeregisterScreenName %s", screenName.c_str());

    FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.RemoveScreenFromDebugList(screenName.c_str());

    return AptValueFactory::CreateUndefined();
}

} // namespace FE
} // namespace Sk8
