// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::InputCmdTranslator: the "Input" Apt command translator (front-end controller input).

#ifndef FE_GLOBALCMDTRANS_INPUTCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_INPUTCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls to enable input, push/pop input states, lock and map
/// controllers and handle unplugged controllers.
class InputCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_SetControllerEnable;
    static AptNativeFunction *psMethod_SetLockedController;
    static AptNativeFunction *psMethod_GetLockedController;
    static AptNativeFunction *psMethod_GetUnPluggedControllerID;
    static AptNativeFunction *psMethod_MapPlayerToController;
    static AptNativeFunction *psMethod_PushInputState;
    static AptNativeFunction *psMethod_PopInputState;
    static AptNativeFunction *psMethod_enableUnplugged;
    static AptNativeFunction *psMethod_EnableInput;

    InputCmdTranslator()
    : AptBaseCmdTranslator("Input")
    {
    }

    virtual ~InputCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_SetControllerEnable(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetLockedController(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLockedController(AptValue *nParams, int a2);

    static AptValue *sMethod_GetUnPluggedControllerID(AptValue *nParams, int a2);

    static AptValue *sMethod_MapPlayerToController(AptValue *nParams, int a2);

    static AptValue *sMethod_PushInputState(AptValue *pThis, int nParams);

    static AptValue *sMethod_PopInputState(AptValue *pThis, int nParams);

    static AptValue *sMethod_enableUnplugged(AptValue *pThis, int nParams);

    static AptValue *sMethod_EnableInput(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_INPUTCMDTRANSLATOR_H
