// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::SignUpPosterCmdTranslator: Apt command translator of the challenge sign-up poster.

#ifndef FE_MISSIONCMDTRANS_SIGNUPPOSTERCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_SIGNUPPOSTERCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "SignUpPoster" object: poster title, subtitle, body and time.
class SignUpPosterCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetTitle;
    static AptNativeFunction *psMethod_GetSubTitle;
    static AptNativeFunction *psMethod_GetBody;
    static AptNativeFunction *psMethod_GetTime;

    SignUpPosterCmdTranslator()
    : AptBaseCmdTranslator("SignUpPoster")
    {
    }

    virtual ~SignUpPosterCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSubTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBody(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTime(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_SIGNUPPOSTERCMDTRANSLATOR_H
