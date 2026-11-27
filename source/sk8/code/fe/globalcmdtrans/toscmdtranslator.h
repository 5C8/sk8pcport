// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::TOSCmdTranslator: the "tos" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_TOSCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_TOSCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the online terms of service screen: whether the text is loaded, its words in ranges, the
/// header text, the TOS state and closing the screen.
class TOSCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetIsReady;
    static AptNativeFunction *psMethod_GetWordRange;
    static AptNativeFunction *psMethod_GetNumWords;
    static AptNativeFunction *psMethod_GetTOSstate;
    static AptNativeFunction *psMethod_SetTOSclosed;
    static AptNativeFunction *psMethod_GetHeaderText;

    TOSCmdTranslator()
    : AptBaseCmdTranslator("tos")
    {
    }

    virtual ~TOSCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetIsReady(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetWordRange(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumWords(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTOSstate(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetTOSclosed(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetHeaderText(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_TOSCMDTRANSLATOR_H
