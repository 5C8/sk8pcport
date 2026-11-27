// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::AdidasPromotionCmdTranslator: Apt command translator of the adidas promotion code overlay.

#ifndef FE_OVERLAYCMDTRANS_ADIDASPROMOTIONCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_ADIDASPROMOTIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FEAdidasPromotion" object: title, message, promotion code and its ready state.
class AdidasPromotionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetPromotionCode;
    static AptNativeFunction *psMethod_GetTitle;
    static AptNativeFunction *psMethod_GetMessage;
    static AptNativeFunction *psMethod_GetCodeReady;

    AdidasPromotionCmdTranslator()
    : AptBaseCmdTranslator("FEAdidasPromotion")
    {
    }

    virtual ~AdidasPromotionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetPromotionCode(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMessage(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCodeReady(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_ADIDASPROMOTIONCMDTRANSLATOR_H
