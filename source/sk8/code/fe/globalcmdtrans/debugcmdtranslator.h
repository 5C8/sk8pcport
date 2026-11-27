// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::DebugCmdTranslator: the "Debug" Apt command translator (front-end screen name registration for debugging).

#ifndef FE_GLOBALCMDTRANS_DEBUGCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_DEBUGCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls to register and deregister screen names for debug output.
class DebugCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_RegisterScreenName;
    static AptNativeFunction *psMethod_DeregisterScreenName;

    DebugCmdTranslator()
    : AptBaseCmdTranslator("Debug")
    {
    }

    virtual ~DebugCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_RegisterScreenName(AptValue *pThis, int nParams);

    static AptValue *sMethod_DeregisterScreenName(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_DEBUGCMDTRANSLATOR_H
