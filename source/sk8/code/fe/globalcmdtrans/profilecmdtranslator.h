// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::ProfileCmdTranslator: the "Profile" Apt command translator (career totals of the profile).

#ifndef FE_GLOBALCMDTRANS_PROFILECMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_PROFILECMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls for the profile's hero and anti-hero points, total
/// cash, whether it is new, and whether meters are on.
class ProfileCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetHeroPoints;
    static AptNativeFunction *psMethod_GetAntiHeroPoints;
    static AptNativeFunction *psMethod_GetTotalCash;
    static AptNativeFunction *psMethod_IsNewProfile;
    static AptNativeFunction *psMethod_UsingMeters;

    ProfileCmdTranslator()
    : AptBaseCmdTranslator("Profile")
    {
    }

    virtual ~ProfileCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetHeroPoints(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetAntiHeroPoints(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTotalCash(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsNewProfile(AptValue *pThis, int nParams);

    static AptValue *sMethod_UsingMeters(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_PROFILECMDTRANSLATOR_H
