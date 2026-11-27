// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::LanguageCmdTranslator: the "FELanguage" Apt command translator (language selection and localized text).

#ifndef FE_FECMDTRANS_LANGUAGECMDTRANSLATOR_H
#define FE_FECMDTRANS_LANGUAGECMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls to set the language, fetch localized strings and
/// time the language reload.
class LanguageCmdTranslator : public AptBaseCmdTranslator
{
public:
    /// Progress of a language switch (sState).
    enum eLanguageState
    {
        eLanguageState_Init = 0,
        eLanguageState_LoadStart = 1,
        eLanguageState_LoadComplete = 2,
    };

    static AptNativeFunction *psMethod_SetLanguage;
    static AptNativeFunction *psMethod_GetLanguage;
    static AptNativeFunction *psMethod_GetLocaleText;
    static AptNativeFunction *psMethod_GetLocalizedFormatString;
    static AptNativeFunction *psMethod_GetLocalizedTime;
    static AptNativeFunction *psMethod_QueryLanguageTimeout;
    static AptNativeFunction *psMethod_QueryLanguageResetTimeout;
    static AptNativeFunction *psMethod_IsNorthAmerica;
private:
    static LanguageCmdTranslator::eLanguageState sState;
    static int sTimerStart;

public:
    LanguageCmdTranslator()
    : AptBaseCmdTranslator("FELanguage")
    {
    }

    virtual ~LanguageCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_SetLanguage(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLanguage(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocaleText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedFormatString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_QueryLanguageTimeout(AptValue *pThis, int nParams);

    static AptValue *sMethod_QueryLanguageResetTimeout(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsNorthAmerica(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_FECMDTRANS_LANGUAGECMDTRANSLATOR_H
