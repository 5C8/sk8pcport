// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::FlowCmdTranslator: the "Flow" Apt command translator, which gives the Flash screen flow its first
/// screen, records screen changes in the front-end back end and passes the online infrastructure status on.

#include "flowcmdtranslator.h"

#include "aptvaluefactory.h"
#include "AptValue/aptboolean.h"
#include "AptValue/aptstring.h"
#include "be/be_fe.h"
#include "fe/apt/aptfontintegration.h"
#include "fe/apt/aptintegration.h"
#include "fe/apt/aptloadingintegration.h"
#include "fe/fe.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton (registers the screen templates).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The Apt integration singleton (owner of the font integration).
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;

AptNativeFunction *FlowCmdTranslator::psMethod_InitialScreen;
AptNativeFunction *FlowCmdTranslator::psMethod_RequiresBackground;
AptNativeFunction *FlowCmdTranslator::psMethod_ScreenChange;
AptNativeFunction *FlowCmdTranslator::psMethod_GetScreenBuffer;
AptNativeFunction *FlowCmdTranslator::psMethod_LogCurrentScreen;
AptNativeFunction *FlowCmdTranslator::psMethod_LogCurrentTransition;
AptNativeFunction *FlowCmdTranslator::psMethod_LogLoadStart;
AptNativeFunction *FlowCmdTranslator::psMethod_LogLoadFinished;
AptNativeFunction *FlowCmdTranslator::psMethod_RegisterTemplates;
AptNativeFunction *FlowCmdTranslator::psMethod_InfrastructureStatus;

// 0x837BF238
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void FlowCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(InitialScreen);
    APT_REGISTER_METHOD(RequiresBackground);
    APT_REGISTER_METHOD(ScreenChange);
    APT_REGISTER_METHOD(GetScreenBuffer);
    APT_REGISTER_METHOD(LogCurrentScreen);
    APT_REGISTER_METHOD(LogCurrentTransition);
    APT_REGISTER_METHOD(LogLoadStart);
    APT_REGISTER_METHOD(LogLoadFinished);
    APT_REGISTER_METHOD(RegisterTemplates);
    APT_REGISTER_METHOD(InfrastructureStatus);
}

// 0x837BF460
/**
  \brief The screen the flow opens first.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The game intro screen's path as a string.
*/
AptValue *FlowCmdTranslator::sMethod_InitialScreen(AptValue *pThis, int nParams)
{
    // The PDB lines show a block of code between this and the return (lines 57-67) that compiled to
    // nothing in this build; the intro screen is always the first one.
    AptString *pString = AptString::Create("source\\screens\\main\\gameintro");
    return pString;
}

// 0x837BF498
/**
  \brief Whether the first screen needs the background movie.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Always false.
*/
AptValue *FlowCmdTranslator::sMethod_RequiresBackground(AptValue *pThis, int nParams)
{
    return AptBoolean::Create(false);
}

// 0x837BF4C8
/**
  \brief Called by the flow on a screen change: garbage-collects on the next load and, when the name is the
         front-end back end's current screen, stores it again and tells the font integration.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the screen name.
  \return         Undefined.
*/
AptValue *FlowCmdTranslator::sMethod_ScreenChange(AptValue *pThis, int nParams)
{
    AptLoadingIntegration::SetGCOnNextLoad(true);

    eastl::basic_string<char, eastl::allocator> screenName(GetStringParam(0));

    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
    // The binary acts only when the name EQUALS the current screen name (compare() == 0); a change of
    // screen would be the opposite test. Kept as it is.
    if (screenName.compare(feBackEnd->GetCurrentScreenName()) == 0)
    {
        feBackEnd->SetCurrentScreenName(screenName.c_str());

        TheAptIntegration::Get().getAptFontInt()->ChangeScreen(screenName);
    }

    return GetUndefinedValue();
}

// 0x837BF578
/**
  \brief The screens the flow keeps loaded.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array holding the game intro screen's path.
*/
AptValue *FlowCmdTranslator::sMethod_GetScreenBuffer(AptValue *pThis, int nParams)
{
    const int numBuffer = 1;
    AptValue *pData[numBuffer];

    pData[0] = AptValueFactory::CreateString("source\\screens\\main\\gameintro");

    return AptValueFactory::CreateArray(numBuffer, pData);
}

// 0x837BF5C0
/**
  \brief Screen logging hook; the logging itself (PDB lines 144-162) is compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the screen file name.
  \return         Undefined.
*/
AptValue *FlowCmdTranslator::sMethod_LogCurrentScreen(AptValue *pThis, int nParams)
{
    // Only the copy of the name survives.
    eastl::basic_string<char, eastl::allocator> fileName(GetStringParam(0));
    return GetUndefinedValue();
}

// 0x837BF610
/**
  \brief Transition logging hook; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FlowCmdTranslator::sMethod_LogCurrentTransition(AptValue *pThis, int nParams)
{
    return GetUndefinedValue();
}

// 0x837BF638
/**
  \brief Load-start logging hook; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FlowCmdTranslator::sMethod_LogLoadStart(AptValue *pThis, int nParams)
{
    return GetUndefinedValue();
}

// 0x837BF660
/**
  \brief Load-finished logging hook; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FlowCmdTranslator::sMethod_LogLoadFinished(AptValue *pThis, int nParams)
{
    return GetUndefinedValue();
}

// 0x837BF688
/**
  \brief Registers the front end's screen templates with Apt.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *FlowCmdTranslator::sMethod_RegisterTemplates(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.RegisterScreenTemplates();
    return GetUndefinedValue();
}

// 0x837BF6C0
/**
  \brief Passes the online infrastructure status the Flash screens track to the front-end back end.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the status (a BE::eFEAptScreenState).
  \return         Undefined.
*/
#line 240
AptValue *FlowCmdTranslator::sMethod_InfrastructureStatus(AptValue *pThis, int nParams)
{
    int infStatus = GetIntParam(0);
    XCORE_ASSERT((infStatus >= 0) && (infStatus < static_cast<int>(BE::eFEAptScreenState_Count)));

    BE::eFEAptScreenState status = static_cast<BE::eFEAptScreenState>(infStatus);

    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
    feBackEnd->SetAptScreenStatus(status);

    return GetUndefinedValue();
}

} // namespace FE
} // namespace Sk8
