// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::LoadCmdTranslator: the "Load" Apt command translator (loading, legal and press-start screens).

#ifndef FE_GLOBALCMDTRANS_LOADCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_LOADCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;
namespace rw {
namespace core {
namespace timer {

class LimitStopwatch;

} // namespace timer
} // namespace core
} // namespace rw

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls on its loading screens: legal and press-start timeouts, screen preloading, transition interrupts and the loading tips.
class LoadCmdTranslator : public AptBaseCmdTranslator
{
public:
    /// How long the legal and press-start screens wait, in milliseconds.
    enum
    {
        eLegalWaitInMillis = 5000,
        ePressStartWaitInMillis = 4000,
    };

    /// Progress of the press-start screen's load.
    enum ePressStartState
    {
        ePressStartState_Init = 0,
        ePressStartState_LoadStart = 1,
        ePressStartState_LoadComplete = 2,
    };

    static AptNativeFunction *psMethod_LoadScreen;
    static AptNativeFunction *psMethod_LegalScreenLoadComplete;
    static AptNativeFunction *psMethod_QueryLegalTimeout;
    static AptNativeFunction *psMethod_PressStartLoadComplete;
    static AptNativeFunction *psMethod_QueryPressStartTimeout;
    static AptNativeFunction *psMethod_QueryException;
    static AptNativeFunction *psMethod_SetTransitionInterrupt;
    static AptNativeFunction *psMethod_PreloadAptScreen;
    static AptNativeFunction *psMethod_DisableTrackAllocate;
    static AptNativeFunction *psMethod_GetLoadingTipsHeader;
    static AptNativeFunction *psMethod_GetLoadingTipsFooter;
    static AptNativeFunction *psMethod_GetLoadingTipsDescription;
    static AptNativeFunction *psMethod_GetIsInOnlineGame;
    static AptNativeFunction *psMethod_GetImageString;
private:
    static int FirstTimePressStart;
    static rw::core::timer::LimitStopwatch *mTimer;
    static bool isTransitionInterrupt;

public:
    LoadCmdTranslator()
    : AptBaseCmdTranslator("Load")
    {
    }

    virtual ~LoadCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_LoadScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_LegalScreenLoadComplete(AptValue *pThis, int nParams);

    static AptValue *sMethod_QueryLegalTimeout(AptValue *pThis, int nParams);

    static AptValue *sMethod_PressStartLoadComplete(AptValue *pThis, int nParams);

    static AptValue *sMethod_QueryPressStartTimeout(AptValue *pThis, int nParams);

    static AptValue *sMethod_QueryException(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetTransitionInterrupt(AptValue *pThis, int nParams);

    static AptValue *sMethod_PreloadAptScreen(AptValue *pThis, int nParams);

    static AptValue *sMethod_DisableTrackAllocate(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLoadingTipsHeader(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLoadingTipsFooter(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLoadingTipsDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsInOnlineGame(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetImageString(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_LOADCMDTRANSLATOR_H
