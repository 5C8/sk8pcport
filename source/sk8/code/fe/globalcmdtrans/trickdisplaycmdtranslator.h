// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::TrickDisplayCmdTranslator: the "Tricks" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_TRICKDISPLAYCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_TRICKDISPLAYCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the HUD trick display: the current trick, sequence, momentum and line scores, line
/// timer thresholds and the gesture string.
class TrickDisplayCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetCurrentTrickMetrics;
    static AptNativeFunction *psMethod_GetCurrentTrickStance;
    static AptNativeFunction *psMethod_GetCurrentSequenceScore;
    static AptNativeFunction *psMethod_GetFormattedCurrentSequenceScore;
    static AptNativeFunction *psMethod_GetMomentumScore;
    static AptNativeFunction *psMethod_GetLineScore;
    static AptNativeFunction *psMethod_GetGestureString;
    static AptNativeFunction *psMethod_GetLineTimeRemaining;
    static AptNativeFunction *psMethod_GetSequenceMultiplier;
    static AptNativeFunction *psMethod_GetLineTimerFirstThreshold;
    static AptNativeFunction *psMethod_GetLineTimerSecondThreshold;
    static AptNativeFunction *psMethod_GetLineTimerThirdThreshold;
    static AptNativeFunction *psMethod_GetMomentumMaxPoints;
    static AptNativeFunction *psMethod_GetLineTimerMaxPoints;
    static AptNativeFunction *psMethod_GetLineTimerPoints;
    static AptNativeFunction *psMethod_GetFormatLineScore;
    static AptNativeFunction *psMethod_IsSketchyLanding;

    TrickDisplayCmdTranslator()
    : AptBaseCmdTranslator("Tricks")
    {
    }

    virtual ~TrickDisplayCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetCurrentTrickMetrics(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentTrickStance(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentSequenceScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFormattedCurrentSequenceScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMomentumScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLineScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetGestureString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLineTimeRemaining(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSequenceMultiplier(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLineTimerFirstThreshold(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLineTimerSecondThreshold(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLineTimerThirdThreshold(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMomentumMaxPoints(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLineTimerMaxPoints(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLineTimerPoints(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFormatLineScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsSketchyLanding(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_TRICKDISPLAYCMDTRANSLATOR_H
