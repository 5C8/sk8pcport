// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::FlowCmdTranslator: the "Flow" Apt command translator (front-end screen flow).

#ifndef FE_GLOBALCMDTRANS_FLOWCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_FLOWCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls on screen changes and loads: initial screen, background
/// requirement, screen buffer, flow logging, template registration and infrastructure status.
class FlowCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_InitialScreen;
    static AptNativeFunction *psMethod_RequiresBackground;
    static AptNativeFunction *psMethod_ScreenChange;
    static AptNativeFunction *psMethod_GetScreenBuffer;
    static AptNativeFunction *psMethod_LogCurrentScreen;
    static AptNativeFunction *psMethod_LogCurrentTransition;
    static AptNativeFunction *psMethod_LogLoadStart;
    static AptNativeFunction *psMethod_LogLoadFinished;
    static AptNativeFunction *psMethod_RegisterTemplates;
    static AptNativeFunction *psMethod_InfrastructureStatus;

    FlowCmdTranslator()
    : AptBaseCmdTranslator("Flow")
    {
    }

    virtual ~FlowCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_InitialScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_RequiresBackground(AptValue *pThis, int nParams);

    static AptValue *sMethod_ScreenChange(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetScreenBuffer(AptValue *pThis, int nParams);

    static AptValue *sMethod_LogCurrentScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_LogCurrentTransition(AptValue *pThis, int nParams);

    static AptValue *sMethod_LogLoadStart(AptValue *pThis, int nParams);

    static AptValue *sMethod_LogLoadFinished(AptValue *pThis, int nParams);

    static AptValue *sMethod_RegisterTemplates(AptValue *pThis, int nParams);

    static AptValue *sMethod_InfrastructureStatus(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_FLOWCMDTRANSLATOR_H
