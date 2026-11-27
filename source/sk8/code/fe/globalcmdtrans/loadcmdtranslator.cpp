// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::LoadCmdTranslator: the "Load" Apt command translator, which times the legal and press-start screens,
/// preloads Apt screens, records transition interrupts and gives the loading screens their tips.

#include "loadcmdtranslator.h"

#include "aptvaluefactory.h"
#include "AptValue/aptboolean.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_loading.h"
#include "fe/apt/aptintegration.h"
#include "net/NetUtil.h"
#include "rw/core/timer/detail/inlines.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the loading tips state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;
/// The Apt integration singleton (preloads the Apt screens).
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;

/// How long the legal screen and the press-start screen wait before timing out, in milliseconds.
enum
{
    kLegalScreenTimeLimit = 5000,
    kPressStartTimeLimit = 4000
};

/// Values of LoadCmdTranslator::FirstTimePressStart.
enum
{
    kPressStart_NotLoaded = 0, ///< The press-start screen has not been loaded yet.
    kPressStart_Waiting = 1,   ///< Loaded the first time; mTimer runs.
    kPressStart_TimedOut = 2   ///< Timed out once; from then on it always times out at once.
};

bool LoadCmdTranslator::isTransitionInterrupt;
int LoadCmdTranslator::FirstTimePressStart;
AptNativeFunction *LoadCmdTranslator::psMethod_LoadScreen;
AptNativeFunction *LoadCmdTranslator::psMethod_LegalScreenLoadComplete;
AptNativeFunction *LoadCmdTranslator::psMethod_QueryLegalTimeout;
AptNativeFunction *LoadCmdTranslator::psMethod_PressStartLoadComplete;
AptNativeFunction *LoadCmdTranslator::psMethod_QueryPressStartTimeout;
AptNativeFunction *LoadCmdTranslator::psMethod_QueryException;
AptNativeFunction *LoadCmdTranslator::psMethod_SetTransitionInterrupt;
AptNativeFunction *LoadCmdTranslator::psMethod_PreloadAptScreen;
AptNativeFunction *LoadCmdTranslator::psMethod_DisableTrackAllocate;
AptNativeFunction *LoadCmdTranslator::psMethod_GetLoadingTipsHeader;
AptNativeFunction *LoadCmdTranslator::psMethod_GetLoadingTipsFooter;
AptNativeFunction *LoadCmdTranslator::psMethod_GetLoadingTipsDescription;
AptNativeFunction *LoadCmdTranslator::psMethod_GetIsInOnlineGame;
AptNativeFunction *LoadCmdTranslator::psMethod_GetImageString;
// 0x841FDA18: dynamic initializer
rw::core::timer::LimitStopwatch *LoadCmdTranslator::mTimer = new (kMemCategory_FE, "LimitStopwatch", EA::Allocator::MEM_PERM) rw::core::timer::LimitStopwatch(rw::core::timer::Stopwatch::UnitsMilliseconds);

// 0x837C0CE0
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void LoadCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(LoadScreen);
    APT_REGISTER_METHOD(LegalScreenLoadComplete);
    APT_REGISTER_METHOD(QueryLegalTimeout);
    APT_REGISTER_METHOD(PressStartLoadComplete);
    APT_REGISTER_METHOD(QueryPressStartTimeout);
    APT_REGISTER_METHOD(QueryException);
    APT_REGISTER_METHOD(SetTransitionInterrupt);
    APT_REGISTER_METHOD(PreloadAptScreen);
    APT_REGISTER_METHOD(DisableTrackAllocate);

    APT_REGISTER_METHOD(GetLoadingTipsHeader);
    APT_REGISTER_METHOD(GetLoadingTipsFooter);
    APT_REGISTER_METHOD(GetLoadingTipsDescription);

    APT_REGISTER_METHOD(GetIsInOnlineGame);
    APT_REGISTER_METHOD(GetImageString);
}

// 0x837C0FD8
/**
  \brief Called when the flow loads a screen; only checks the name in this build.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the screen name.
  \return         Undefined.
*/
#line 51
AptValue *LoadCmdTranslator::sMethod_LoadScreen(AptValue *pThis, int nParams)
{

    eastl::basic_string<char, eastl::allocator> screenName(GetStringParam(0));
    XCORE_ASSERT(!screenName.empty());

    return AptValueFactory::CreateUndefined();
}

// 0x837C1058
/**
  \brief Starts the legal screen's timeout.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *LoadCmdTranslator::sMethod_LegalScreenLoadComplete(AptValue *pThis, int nParams)
{
    mTimer->Reset();
    mTimer->SetTimeLimit(kLegalScreenTimeLimit, false);

    return AptValueFactory::CreateUndefined();
}

// 0x837C10A8
/**
  \brief Whether the legal screen has been shown long enough; stops the timer once it has.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *LoadCmdTranslator::sMethod_QueryLegalTimeout(AptValue *pThis, int nParams)
{
    bool timeUp = mTimer->IsTimeUp();

    if (timeUp)
    {
        mTimer->Stop();
    }

    return AptValueFactory::CreateBoolean(timeUp);
}

// 0x837C1108
/**
  \brief Starts the press-start screen's timeout, the first time the screen loads only.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *LoadCmdTranslator::sMethod_PressStartLoadComplete(AptValue *pThis, int nParams)
{
    if (FirstTimePressStart == kPressStart_NotLoaded)
    {
        FirstTimePressStart = kPressStart_Waiting;

        mTimer->Reset();
        mTimer->SetTimeLimit(kPressStartTimeLimit, false);
    }

    return AptValueFactory::CreateUndefined();
}

// 0x837C1180
/**
  \brief Whether the press-start screen has timed out; stops the timer once it has.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *LoadCmdTranslator::sMethod_QueryPressStartTimeout(AptValue *pThis, int nParams)
{
    bool showPressStart = false;

    switch (FirstTimePressStart)
    {
        case kPressStart_NotLoaded:
            showPressStart = false;
            break;

        case kPressStart_Waiting:
            showPressStart = mTimer->IsTimeUp();
            break;

        case kPressStart_TimedOut:
            showPressStart = true;
    }

    if (showPressStart)
    {
        FirstTimePressStart = kPressStart_TimedOut;
        mTimer->Stop();
    }

    return AptBoolean::Create(showPressStart);
}

// 0x837C1250
/**
  \brief Whether an exception screen is pending; never in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Always false.
*/
AptValue *LoadCmdTranslator::sMethod_QueryException(AptValue *pThis, int nParams)
{
    return AptBoolean::Create(false);
}

// 0x837C1280
/**
  \brief Records whether the running screen transition was interrupted.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the flag.
  \return         Undefined.
*/
AptValue *LoadCmdTranslator::sMethod_SetTransitionInterrupt(AptValue *pThis, int nParams)
{
    isTransitionInterrupt = GetBoolParam(0);
    return AptValueFactory::CreateUndefined();
}

// 0x837C12C0
/**
  \brief Preloads an Apt screen, handing it to Apt once loaded.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the screen file name.
  \return         Undefined.
*/
AptValue *LoadCmdTranslator::sMethod_PreloadAptScreen(AptValue *pThis, int nParams)
{
    eastl::basic_string<char, eastl::allocator> fileName(GetStringParam(0));

    TheAptIntegration::Get().PreloadAptScreen(fileName.c_str(), ePreloadState_ReleaseToApt, true);

    return AptValueFactory::CreateUndefined();
}

// 0x837C1338
/**
  \brief Disables the font track allocation; not implemented (asserts).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 161
AptValue *LoadCmdTranslator::sMethod_DisableTrackAllocate(AptValue *pThis, int nParams)
{

    XCORE_ASSERT_MSG(false, "Disbale Track Allocate Not yet implemented in AptFontIntegration - required by LoadCmdTranslator");

    return AptValueFactory::CreateUndefined();
}

// 0x837C1390
/**
  \brief The header of the current loading tip.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *LoadCmdTranslator::sMethod_GetLoadingTipsHeader(AptValue *pThis, int nParams)
{
    BackEndState_LoadingTips *tips = static_cast<BackEndState_LoadingTips *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_LoadingTips));
    return AptValueFactory::CreateString(tips->GetTipsHeader());
}

// 0x837C13D0
/**
  \brief The footer of the current loading tip.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *LoadCmdTranslator::sMethod_GetLoadingTipsFooter(AptValue *pThis, int nParams)
{
    BackEndState_LoadingTips *tips = static_cast<BackEndState_LoadingTips *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_LoadingTips));
    return AptValueFactory::CreateString(tips->GetTipsFooter());
}

// 0x837C1410
/**
  \brief The text of the current loading tip.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *LoadCmdTranslator::sMethod_GetLoadingTipsDescription(AptValue *pThis, int nParams)
{
    BackEndState_LoadingTips *tips = static_cast<BackEndState_LoadingTips *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_LoadingTips));
    return AptValueFactory::CreateString(tips->GetTipsDesc());
}

// 0x837C1450
/**
  \brief Whether the player is in an online game.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *LoadCmdTranslator::sMethod_GetIsInOnlineGame(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateBoolean(Net::IsInOnlineGame());
}

// 0x837C1480
/**
  \brief The image of the current loading tip.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The image file name as a string.
*/
AptValue *LoadCmdTranslator::sMethod_GetImageString(AptValue *pThis, int nParams)
{
    BackEndState_LoadingTips *tips = static_cast<BackEndState_LoadingTips *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_LoadingTips));
    return AptValueFactory::CreateString(tips->GetImageString());
}

} // namespace FE
} // namespace Sk8
