// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::FreeSkateOptionCmdTranslator: the "FreeSkateOption" Apt command translator (free skate setup screen).

#ifndef FE_FECMDTRANS_FREESKATEOPTIONCMDTRANSLATOR_H
#define FE_FECMDTRANS_FREESKATEOPTIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls to pick free skate traffic, pedestrian and security
/// settings, the skater and the start location.
class FreeSkateOptionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_MoreTraffic;
    static AptNativeFunction *psMethod_LessTraffic;
    static AptNativeFunction *psMethod_GetTrafficSetting;
    static AptNativeFunction *psMethod_MorePedestrian;
    static AptNativeFunction *psMethod_LessPedestrian;
    static AptNativeFunction *psMethod_GetPedestrianSetting;
    static AptNativeFunction *psMethod_ToggleSecuritySetting;
    static AptNativeFunction *psMethod_GetSecuritySetting;
    static AptNativeFunction *psMethod_IsSecurityLocked;
    static AptNativeFunction *psMethod_NextCharacter;
    static AptNativeFunction *psMethod_PreviousCharacter;
    static AptNativeFunction *psMethod_GetCharacterName;
    static AptNativeFunction *psMethod_GetCharacterImageFile;
    static AptNativeFunction *psMethod_NextLocation;
    static AptNativeFunction *psMethod_PreviousLocation;
    static AptNativeFunction *psMethod_GetLocationName;
    static AptNativeFunction *psMethod_GetLocationImageFile;
    static AptNativeFunction *psMethod_IsProceedEnabled;

    FreeSkateOptionCmdTranslator()
    : AptBaseCmdTranslator("FreeSkateOption")
    {
    }

    virtual ~FreeSkateOptionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_MoreTraffic(AptValue *pThis, int nParams);

    static AptValue *sMethod_LessTraffic(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTrafficSetting(AptValue *pThis, int nParams);

    static AptValue *sMethod_MorePedestrian(AptValue *pThis, int nParams);

    static AptValue *sMethod_LessPedestrian(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPedestrianSetting(AptValue *pThis, int nParams);

    static AptValue *sMethod_ToggleSecuritySetting(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSecuritySetting(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsSecurityLocked(AptValue *pThis, int nParams);

    static AptValue *sMethod_NextCharacter(AptValue *pThis, int nParams);

    static AptValue *sMethod_PreviousCharacter(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCharacterName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCharacterImageFile(AptValue *pThis, int nParams);

    static AptValue *sMethod_NextLocation(AptValue *pThis, int nParams);

    static AptValue *sMethod_PreviousLocation(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocationName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocationImageFile(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsProceedEnabled(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_FECMDTRANS_FREESKATEOPTIONCMDTRANSLATOR_H
