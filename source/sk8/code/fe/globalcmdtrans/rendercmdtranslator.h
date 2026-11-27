// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::RenderCmdTranslator: the "Render" Apt command translator (the front end's render effect).

#ifndef FE_GLOBALCMDTRANS_RENDERCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_RENDERCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native function the Flash screens call to turn the front end's render effect on and off.
class RenderCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_SetEffect;

    RenderCmdTranslator()
    : AptBaseCmdTranslator("Render")
    {
    }

    virtual ~RenderCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_SetEffect(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_RENDERCMDTRANSLATOR_H
