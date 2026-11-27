// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::FollowMeMissionCmdTranslator: the follow-me mission HUD's Apt command translator (title, description,
/// distance to the skater being followed and its limit, from the follow-me mission back end).

#include "followmemissioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/missions/be_followmemission.h"
#include "be/missions/be_missionmanager.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *FollowMeMissionCmdTranslator::psMethod_GetTitle;
AptNativeFunction *FollowMeMissionCmdTranslator::psMethod_GetDescription;
AptNativeFunction *FollowMeMissionCmdTranslator::psMethod_GetDistance;
AptNativeFunction *FollowMeMissionCmdTranslator::psMethod_GetMaxDistance;

// 0x837F5D90
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void FollowMeMissionCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetTitle);
    APT_REGISTER_METHOD(GetDescription);
    APT_REGISTER_METHOD(GetDistance);
    APT_REGISTER_METHOD(GetMaxDistance);
}

// 0x837F5E80
/**
  \brief The follow-me mission's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string.
*/
AptValue *FollowMeMissionCmdTranslator::sMethod_GetTitle(AptValue *pThis, int nParams)
{
    const char *pTitle = Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetTitle();
    return AptValueFactory::CreateString(pTitle);
}

// 0x837F5ED0
/**
  \brief The follow-me mission's description.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The description as a string.
*/
AptValue *FollowMeMissionCmdTranslator::sMethod_GetDescription(AptValue *pThis, int nParams)
{
    const char *pDesc = Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetDescription();
    return AptValueFactory::CreateString(pDesc);
}

// 0x837F5F20
/**
  \brief The player's distance from the skater being followed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The distance, truncated to an integer.
*/
AptValue *FollowMeMissionCmdTranslator::sMethod_GetDistance(AptValue *pThis, int nParams)
{
    const int dist = static_cast<int>(Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetDistance());
    return AptValueFactory::CreateInteger(dist);
}

// 0x837F5F68
/**
  \brief The greatest distance the player may fall behind before failing.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The distance as an integer.
*/
AptValue *FollowMeMissionCmdTranslator::sMethod_GetMaxDistance(AptValue *pThis, int nParams)
{
    const int dist = Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetMaxDistance();
    return AptValueFactory::CreateInteger(dist);
}

} // namespace FE
} // namespace Sk8
