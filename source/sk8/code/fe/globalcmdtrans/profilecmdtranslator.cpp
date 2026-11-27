// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::ProfileCmdTranslator: the "Profile" Apt command translator, which gives the Flash front end the
/// profile's total cash, hero and anti-hero points, whether it is new, and whether it uses metric units.

#include "profilecmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_profile.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *ProfileCmdTranslator::psMethod_GetTotalCash;
AptNativeFunction *ProfileCmdTranslator::psMethod_GetHeroPoints;
AptNativeFunction *ProfileCmdTranslator::psMethod_GetAntiHeroPoints;
AptNativeFunction *ProfileCmdTranslator::psMethod_IsNewProfile;
AptNativeFunction *ProfileCmdTranslator::psMethod_UsingMeters;

// 0x837C8420
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void ProfileCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetHeroPoints);
    APT_REGISTER_METHOD(GetAntiHeroPoints);
    APT_REGISTER_METHOD(GetTotalCash);
    APT_REGISTER_METHOD(IsNewProfile);
    APT_REGISTER_METHOD(UsingMeters);

}

// 0x837C8548
/**
  \brief The profile's total cash.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The cash as an integer.
*/
AptValue *ProfileCmdTranslator::sMethod_GetTotalCash(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    return AptValueFactory::CreateInteger(profileBackEnd->GetTotalCash());
}

// 0x837C8588
/**
  \brief The profile's hero points.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The points as an integer.
*/
AptValue *ProfileCmdTranslator::sMethod_GetHeroPoints(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    return AptValueFactory::CreateInteger(profileBackEnd->GetHeroPoints());
}

// 0x837C85C8
/**
  \brief The profile's anti-hero points.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The points as an integer.
*/
AptValue *ProfileCmdTranslator::sMethod_GetAntiHeroPoints(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    return AptValueFactory::CreateInteger(profileBackEnd->GetAntiHeroPoints());
}

// 0x837C8608
/**
  \brief Whether the profile is new.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *ProfileCmdTranslator::sMethod_IsNewProfile(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    return AptValueFactory::CreateBoolean(profileBackEnd->IsNewProfile());
}

// 0x837C8648
/**
  \brief Whether the profile shows distances in metric units.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *ProfileCmdTranslator::sMethod_UsingMeters(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    bool bResult = false;

    if (profileBackEnd->GetUnits() == BE::eUnitsType_Metric)
    {
        bResult = true;
    }

    return AptValueFactory::CreateBoolean(bResult);
}

} // namespace FE
} // namespace Sk8
