// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::CreditsCmdTranslator: Apt command translator of the credits screen.

#ifndef FE_OVERLAYCMDTRANS_CREDITSCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_CREDITSCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FECredits" object: credit lines, settings, movie restart, going back.
class CreditsCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GotoPrevious;
    static AptNativeFunction *psMethod_GetSettings;
    static AptNativeFunction *psMethod_GetLine;
    static AptNativeFunction *psMethod_RestartMovie;

    CreditsCmdTranslator()
    : AptBaseCmdTranslator("FECredits")
    {
    }

    virtual ~CreditsCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GotoPrevious(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSettings(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLine(AptValue *pThis, int nParams);

    static AptValue *sMethod_RestartMovie(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_CREDITSCMDTRANSLATOR_H
