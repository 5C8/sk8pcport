// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::DemoMissionCmdTranslator: the demo mission HUD's Apt command translator (crowd intensity and its goal,
/// time left, from the demo mission back end).

#include "demomissioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/missions/be_demomission.h"
#include "be/missions/be_missionmanager.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *DemoMissionCmdTranslator::psMethod_GetCrowdIntensity;
AptNativeFunction *DemoMissionCmdTranslator::psMethod_GetCrowdIntensityGoal;
AptNativeFunction *DemoMissionCmdTranslator::psMethod_GetTimeLeft;
AptNativeFunction *DemoMissionCmdTranslator::psMethod_GetForfeitTimeLeft;
AptNativeFunction *DemoMissionCmdTranslator::psMethod_GetTimeLeftInMinutes;

// 0x837F6E60
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void DemoMissionCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetCrowdIntensity);
    APT_REGISTER_METHOD(GetCrowdIntensityGoal);
    APT_REGISTER_METHOD(GetTimeLeft);
    APT_REGISTER_METHOD(GetForfeitTimeLeft);
    APT_REGISTER_METHOD(GetTimeLeftInMinutes);
}

// 0x837F6F88
/**
  \brief The crowd intensity the player has built up in the demo.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The intensity as an integer.
*/
AptValue *DemoMissionCmdTranslator::sMethod_GetCrowdIntensity(AptValue *pThis, int nParams)
{
    Sk8::BE::DemoMissionBackEnd *demoBE = Sk8::BE::MissionBackEndManager::GetDemoMission();
    int val = demoBE->GetCrowdIntensity();

    return AptValueFactory::CreateInteger(val);
}

// 0x837F6FC8
/**
  \brief The crowd intensity the demo asks the player to reach.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The intensity goal as an integer.
*/
AptValue *DemoMissionCmdTranslator::sMethod_GetCrowdIntensityGoal(AptValue *pThis, int nParams)
{
    Sk8::BE::DemoMissionBackEnd *demoBE = Sk8::BE::MissionBackEndManager::GetDemoMission();
    int val = demoBE->GetCrowdIntensityGoal();

    return AptValueFactory::CreateInteger(val);
}

// 0x837F7008
/**
  \brief The time left in the demo, in seconds.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time as an integer.
*/
AptValue *DemoMissionCmdTranslator::sMethod_GetTimeLeft(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetDemoMission()->GetTimeLeft());
}

// 0x837F7038
/**
  \brief The time left before the demo is forfeited, in seconds.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time as an integer.
*/
AptValue *DemoMissionCmdTranslator::sMethod_GetForfeitTimeLeft(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetDemoMission()->GetForfeitTimeLeft());
}

// 0x837F7068
/**
  \brief The time left in the demo, in whole minutes.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The minutes as an integer.
*/
AptValue *DemoMissionCmdTranslator::sMethod_GetTimeLeftInMinutes(AptValue *pThis, int nParams)
{
    int timeLeft = Sk8::BE::MissionBackEndManager::GetDemoMission()->GetTimeLeft() / 60;

    return AptValueFactory::CreateInteger(timeLeft);
}

} // namespace FE
} // namespace Sk8
