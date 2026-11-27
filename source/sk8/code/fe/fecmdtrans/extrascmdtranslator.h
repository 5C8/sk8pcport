// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::ExtrasCmdTranslator: the "FEExtras" Apt command translator.

#ifndef FE_FECMDTRANS_EXTRASCMDTRANSLATOR_H
#define FE_FECMDTRANS_EXTRASCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the Extras menu: number of options and each option's text.
class ExtrasCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetNumOptions;
    static AptNativeFunction *psMethod_GetOptionText;

    ExtrasCmdTranslator()
    : AptBaseCmdTranslator("FEExtras")
    {
    }

    virtual ~ExtrasCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetNumOptions(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOptionText(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_FECMDTRANS_EXTRASCMDTRANSLATOR_H
