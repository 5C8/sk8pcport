// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::UtilCmdTranslator: the "Util" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_UTILCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_UTILCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Utility native functions for ActionScript: asserts, the locale, locale-formatted currency, numbers and times,
/// and the platform icon folder.
class UtilCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_Assert;
    static AptNativeFunction *psMethod_GetLocale;
    static AptNativeFunction *psMethod_GetLocalCurrency;
    static AptNativeFunction *psMethod_GetLocalNumber;
    static AptNativeFunction *psMethod_GetLocalTime;
    static AptNativeFunction *psMethod_GetLocalTimeWithMilliseconds;
    static AptNativeFunction *psMethod_GetLocalTimeFromTicks;
    static AptNativeFunction *psMethod_GetLocalTimeFromTicksWithMilliseconds;
    static AptNativeFunction *psMethod_GetLocalTimeFromMilliseconds;
    static AptNativeFunction *psMethod_GetLocalTimeFromMillisecondsWithMilliseconds;
    static AptNativeFunction *psMethod_GetIconPlatformFolder;

    UtilCmdTranslator()
    : AptBaseCmdTranslator("Util")
    {
    }

    virtual ~UtilCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_Assert(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocale(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalCurrency(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalNumber(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalTimeWithMilliseconds(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalTimeFromTicks(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalTimeFromTicksWithMilliseconds(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalTimeFromMilliseconds(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalTimeFromMillisecondsWithMilliseconds(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIconPlatformFolder(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_UTILCMDTRANSLATOR_H
