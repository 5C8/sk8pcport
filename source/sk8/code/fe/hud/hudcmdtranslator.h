// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::HUDCmdTranslator: the "HUD" Apt command translator.

#ifndef FE_HUD_HUDCMDTRANSLATOR_H
#define FE_HUD_HUDCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the HUD: bones broken and the medical bill (amount, injury level, count and costs).
class HUDCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetNumBonesBroken;
    static AptNativeFunction *psMethod_GetMedicalBillAmount;
    static AptNativeFunction *psMethod_GetMedicalBillInjuryLevel;
    static AptNativeFunction *psMethod_GetMedicalBillInjuryCount;
    static AptNativeFunction *psMethod_GetMedicalBillInjuryCost;
    static AptNativeFunction *psMethod_GetMedicalBillFacePlantCost;
    static AptNativeFunction *psMethod_GetMedicalBillOuchCost;

    HUDCmdTranslator()
    : AptBaseCmdTranslator("HUD")
    {
    }

    virtual ~HUDCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetNumBonesBroken(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMedicalBillAmount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMedicalBillInjuryLevel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMedicalBillInjuryCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMedicalBillInjuryCost(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMedicalBillFacePlantCost(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMedicalBillOuchCost(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_HUD_HUDCMDTRANSLATOR_H
