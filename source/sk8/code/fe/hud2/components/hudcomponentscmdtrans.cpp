// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::HUD::HUDComponentsCmdTranslator: the "HUDComponents" Apt command translator, which gives the HUD component
/// screens their data (test component time, timer text and colour, objective failure).

#include "hudcomponentscmdtrans.h"

#include "aptvaluefactory.h"
#include "objectivehud.h"
#include "testcomponent.h"
#include "timerhud.h"
#include "fe/fe.h"

namespace Sk8 {
namespace HUD {

/// The front-end manager singleton (owner of the HUD manager).
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;

AptNativeFunction *HUDComponentsCmdTranslator::psMethod_Test_GetTime;
AptNativeFunction *HUDComponentsCmdTranslator::psMethod_Timer_GetData;
AptNativeFunction *HUDComponentsCmdTranslator::psMethod_Objective_GetData;

// 0x8382A0E8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void HUDComponentsCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(Test_GetTime);
    APT_REGISTER_METHOD(Timer_GetData);
    APT_REGISTER_METHOD(Objective_GetData);
}

// 0x8382A1A8
/**
  \brief The time text of the test HUD component.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time as a string.
*/
AptValue *HUDComponentsCmdTranslator::sMethod_Test_GetTime(AptValue *pThis, int nParams)
{
    Sk8::FE::FrontEndManager &fe = TheFrontEndManager::Instance();

    const TestComponent &testComp = static_cast<const TestComponent &>(fe.GetHUDManager2().GetHUD(eHUDComponent_Test));

    return AptValueFactory::CreateString(testComp.GetTimeBuf());
}

// 0x8382A1F8
/**
  \brief The timer HUD's data.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of the time text (string) and the timer colour (integer eTimerColour).
*/
AptValue *HUDComponentsCmdTranslator::sMethod_Timer_GetData(AptValue *pThis, int nParams)
{
    Sk8::FE::FrontEndManager &fe = TheFrontEndManager::Instance();

    const TimerHUD &timer = static_cast<const TimerHUD &>(fe.GetHUDManager2().GetHUD(eHUDComponent_Timer));

    AptValue *values[2];
    values[0] = AptValueFactory::CreateString(timer.GetTimeBuf());
    values[1] = AptValueFactory::CreateInteger(timer.GetTimerColour());

    return AptValueFactory::CreateArray(2, values);
}

// 0x8382A268
/**
  \brief Whether the objective HUD shows a failed objective.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *HUDComponentsCmdTranslator::sMethod_Objective_GetData(AptValue *pThis, int nParams)
{
    Sk8::FE::FrontEndManager &fe = TheFrontEndManager::Instance();

    const ObjectiveHUD &objectiveHUD = static_cast<const ObjectiveHUD &>(fe.GetHUDManager2().GetHUD(eHUDComponent_Objective));

    return AptValueFactory::CreateBoolean(objectiveHUD.IsFailed());
}

} // namespace HUD
} // namespace Sk8
